#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <vector>

// Preset: Peak Reduction (0-100), Gain (0-100), modo Limit, Analog
struct C2Preset
{
    const char* name;
    float peak;
    float gain;
    bool limit;
    bool analog;
};

class LaPautaC2Processor : public juce::AudioProcessor
{
public:
    LaPautaC2Processor();
    ~LaPautaC2Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "La Pauta C2"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override;

    static const std::vector<C2Preset>& getPresets();
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;

    // Para el medidor VU de la interfaz
    std::atomic<float> grMeterDb { 0.0f };    // reduccion de ganancia (dB, positivo)
    std::atomic<float> outMeterDb { -80.0f }; // nivel de salida RMS (dBFS)

private:
    std::atomic<float>* peakP   = nullptr;
    std::atomic<float>* gainP   = nullptr;
    std::atomic<float>* limitP  = nullptr;
    std::atomic<float>* analogP = nullptr;
    std::atomic<float>* bypassP = nullptr;

    int currentPreset = 0;

    // DSP
    double sr = 44100.0;
    float detPow = 0.0f;   // potencia del detector (RMS corto)
    float gr = 0.0f;       // reduccion de ganancia actual (dB)
    float mem = 0.0f;      // memoria de la celda optica (dB)
    float outPow = 0.0f;

    float detCoef = 0.0f, attCompress = 0.0f, attLimit = 0.0f;
    float memUp = 0.0f, memDown = 0.0f, outCoef = 0.0f;

    float dcX1[2] { 0.0f, 0.0f };
    float dcY1[2] { 0.0f, 0.0f };

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> makeup;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaC2Processor)
};
