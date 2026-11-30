#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

//==============================================================================
// Presets de uso comun en la industria
//                       nombre                           peak  gain  limit analog
const std::vector<C2Preset>& LaPautaC2Processor::getPresets()
{
    static const std::vector<C2Preset> presets =
    {
        { "Init (Default)",                 40.0f, 50.0f, false, true  },

        // Voces
        { "Vocal - Lead Pop",               52.0f, 58.0f, false, true  },
        { "Vocal - Rap / Hip-Hop Lead",     58.0f, 58.0f, true,  true  },
        { "Vocal - Soft / R&B",             42.0f, 55.0f, false, true  },
        { "Vocal - Backing / Doubles",      55.0f, 52.0f, false, true  },
        { "Vocal - Smash (Parallel)",       80.0f, 66.0f, true,  true  },
        { "Vocal - Podcast / Broadcast",    60.0f, 60.0f, false, true  },
        { "Voice-Over / Dialog",            55.0f, 58.0f, false, true  },

        // Bajo
        { "Bass - Electric Smooth",         50.0f, 55.0f, false, true  },
        { "Bass - Tight Limiter",           62.0f, 56.0f, true,  true  },
        { "Bass - 808 / Synth Bass",        45.0f, 52.0f, false, true  },

        // Guitarras, teclas y cuerdas
        { "Guitar - Electric",              45.0f, 54.0f, false, true  },
        { "Guitar - Acoustic Strum",        40.0f, 53.0f, false, true  },
        { "Piano / Keys",                   35.0f, 52.0f, false, true  },
        { "Synth / Pad Leveler",            38.0f, 50.0f, false, true  },
        { "Strings / Brass",                32.0f, 50.0f, false, true  },

        // Bateria
        { "Drums - Bus Glue",               30.0f, 52.0f, false, true  },
        { "Drums - Overheads / Room",       40.0f, 55.0f, false, true  },
        { "Drums - Punch (Kick / Snare)",   48.0f, 54.0f, true,  true  },

        // Mezcla / master
        { "Mix Bus - Gentle Glue",          20.0f, 50.0f, false, true  },
        { "Master - Soft Touch",            14.0f, 50.0f, false, true  },
        { "Parallel - Crush",               90.0f, 68.0f, true,  true  },
    };
    return presets;
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout LaPautaC2Processor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "gain", 1 }, "Gain",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "peak", 1 }, "Peak Reduction",
                                                       NormalisableRange<float> (0.0f, 100.0f, 0.1f), 40.0f));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "limit", 1 }, "Limit", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "meterout", 1 }, "Meter Out", false));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "analog", 1 }, "Analog", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { "bypass", 1 }, "Bypass", false));
    return layout;
}

//==============================================================================
LaPautaC2Processor::LaPautaC2Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    peakP   = apvts.getRawParameterValue ("peak");
    gainP   = apvts.getRawParameterValue ("gain");
    limitP  = apvts.getRawParameterValue ("limit");
    analogP = apvts.getRawParameterValue ("analog");
    bypassP = apvts.getRawParameterValue ("bypass");
}

juce::AudioProcessorParameter* LaPautaC2Processor::getBypassParameter() const
{
    return apvts.getParameter ("bypass");
}

bool LaPautaC2Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

//==============================================================================
int LaPautaC2Processor::getNumPrograms() { return (int) getPresets().size(); }

const juce::String LaPautaC2Processor::getProgramName (int index)
{
    const auto& p = getPresets();
    if (index < 0 || index >= (int) p.size())
        return {};
    return p[(size_t) index].name;
}

void LaPautaC2Processor::setCurrentProgram (int index)
{
    const auto& p = getPresets();
    if (index < 0 || index >= (int) p.size())
        return;

    currentPreset = index;
    const auto& pr = p[(size_t) index];

    auto set = [this] (const char* id, float v)
    {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
    };

    set ("peak",   pr.peak);
    set ("gain",   pr.gain);
    set ("limit",  pr.limit  ? 1.0f : 0.0f);
    set ("analog", pr.analog ? 1.0f : 0.0f);
}

//==============================================================================
void LaPautaC2Processor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    const auto fs = (float) sr;

    auto coef = [fs] (float seconds) { return 1.0f - std::exp (-1.0f / (seconds * fs)); };

    detCoef     = coef (0.005f);   // deteccion RMS corta
    attCompress = coef (0.010f);   // ataque de la celda optica (Compress)
    attLimit    = coef (0.004f);   // ataque (Limit)
    memUp       = coef (0.50f);    // memoria de la celda: sube rapido
    memDown     = coef (3.00f);    // ... y baja lento (release dependiente del programa)
    outCoef     = coef (0.30f);    // ballistica VU de salida

    detPow = 0.0f;
    gr = 0.0f;
    mem = 0.0f;
    outPow = 0.0f;
    for (int i = 0; i < 2; ++i) { dcX1[i] = 0.0f; dcY1[i] = 0.0f; }

    makeup.reset (sr, 0.03);
    makeup.setCurrentAndTargetValue (juce::Decibels::decibelsToGain ((gainP->load() - 50.0f) * 0.4f));
}

void LaPautaC2Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int numSamples = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    if (bypassP->load() > 0.5f)
    {
        grMeterDb.store (0.0f);
        outMeterDb.store (-80.0f);
        return;
    }

    const float peak   = peakP->load();
    const float gainK  = gainP->load();
    const bool  limit  = limitP->load() > 0.5f;
    const bool  analog = analogP->load() > 0.5f;

    // Peak Reduction controla cuanto senal llega al detector (umbral efectivo)
    const float thr    = 6.0f - 0.5f * peak;
    const float ratio  = limit ? 12.0f : 3.0f;
    const float knee   = limit ? 6.0f : 12.0f;
    const float slope  = 1.0f - 1.0f / ratio;
    const float att    = limit ? attLimit : attCompress;
    const float relBase  = limit ? 0.050f : 0.060f;
    const float relRange = limit ? 1.200f : 2.000f;

    makeup.setTargetValue (juce::Decibels::decibelsToGain ((gainK - 50.0f) * 0.4f));

    // Saturacion "analogica" suave y ligeramente asimetrica (ganancia unitaria en senales pequenas)
    constexpr float drive = 1.25f;
    constexpr float bias  = 0.08f;
    const float biasTanh  = std::tanh (bias);
    const float norm      = 1.0f / (drive * (1.0f - biasTanh * biasTanh));

    float* data[2] = { buffer.getWritePointer (0), numCh > 1 ? buffer.getWritePointer (1) : nullptr };

    float relCoef = 0.0f;

    for (int n = 0; n < numSamples; ++n)
    {
        // Detector con enlace estereo
        float lvl = std::abs (data[0][n]);
        if (numCh > 1)
            lvl = juce::jmax (lvl, std::abs (data[1][n]));

        detPow += (lvl * lvl - detPow) * detCoef;
        const float inDb = 10.0f * std::log10 (detPow + 1.0e-12f);

        // Curva de compresion con rodilla suave
        const float over = inDb - thr;
        float target = 0.0f;
        if (over > knee * 0.5f)
            target = over * slope;
        else if (over > -knee * 0.5f)
        {
            const float t = over + knee * 0.5f;
            target = slope * (t * t) / (2.0f * knee);
        }

        // Celda optica: ataque rapido, release que depende de cuanto se ha comprimido
        if (target > gr)
        {
            gr += (target - gr) * att;
        }
        else
        {
            if ((n & 15) == 0)
            {
                const float memNorm = juce::jlimit (0.0f, 1.0f, mem / 12.0f);
                const float tau = relBase + relRange * memNorm;
                relCoef = 1.0f - std::exp (-1.0f / (tau * (float) sr));
            }
            gr += (target - gr) * relCoef;
        }
        mem += (gr - mem) * (gr > mem ? memUp : memDown);

        const float g = juce::Decibels::decibelsToGain (-gr) * makeup.getNextValue();

        float outMax = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
        {
            float x = data[ch][n] * g;

            if (analog)
            {
                x = (std::tanh (drive * x + bias) - biasTanh) * norm;

                // bloqueador de DC
                const float y = x - dcX1[ch] + 0.9995f * dcY1[ch];
                dcX1[ch] = x;
                dcY1[ch] = y;
                x = y;
            }

            data[ch][n] = x;
            outMax = juce::jmax (outMax, std::abs (x));
        }

        outPow += (outMax * outMax - outPow) * outCoef;
    }

    grMeterDb.store (gr);
    outMeterDb.store (10.0f * std::log10 (outPow + 1.0e-12f));
}

//==============================================================================
juce::AudioProcessorEditor* LaPautaC2Processor::createEditor()
{
    return new LaPautaC2Editor (*this);
}

void LaPautaC2Processor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LaPautaC2Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, getNumPrograms() - 1, (int) vt.getProperty ("preset", 0));
            apvts.replaceState (vt);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LaPautaC2Processor();
}
