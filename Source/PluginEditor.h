#pragma once

#include "PluginProcessor.h"

namespace pauta
{
    inline const juce::Colour kGoldLight { 0xfff3d98a };
    inline const juce::Colour kGold      { 0xffd4a94a };
    inline const juce::Colour kGoldDark  { 0xff8a6a24 };
    inline const juce::Colour kBlack     { 0xff0b0a08 };
    inline const juce::Colour kPanel     { 0xff100e0b };
}

//==============================================================================
// Estilo dorado/negro: perillas, botones grandes y botones pequenos
class GoldLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
};

//==============================================================================
// Medidor VU con la escala -20 ... +3
class MeterComponent : public juce::Component
{
public:
    void setValue (float v);
    void paint (juce::Graphics&) override;

private:
    float value = -20.0f;
};

//==============================================================================
// Selector de presets: flechas + nombre (clic en el nombre abre la lista)
class PresetBar : public juce::Component
{
public:
    explicit PresetBar (LaPautaC2Processor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    LaPautaC2Processor& proc;
};

//==============================================================================
class LaPautaC2Editor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit LaPautaC2Editor (LaPautaC2Processor&);
    ~LaPautaC2Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setLimit (bool shouldLimit);

    LaPautaC2Processor& proc;
    GoldLookAndFeel laf;

    juce::Slider gainKnob, peakKnob;
    juce::TextButton compressBtn { "COMPRESS" }, limitBtn { "LIMIT" };
    juce::ToggleButton meterBtn, analogBtn, bypassBtn;
    MeterComponent meter;
    PresetBar presetBar;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAtt> gainAtt, peakAtt;
    std::unique_ptr<ButtonAtt> meterAtt, analogAtt, bypassAtt;

    float meterVal = -20.0f;
    int lastPreset = -1;
    bool lastLimit = false;
    float scale = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaC2Editor)
};
