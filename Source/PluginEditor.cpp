#include "PluginEditor.h"
#include <cmath>

using namespace pauta;

namespace
{
    // Todo el dibujo del editor usa un lienzo virtual de 960 x 640
    constexpr float kW = 960.0f;
    constexpr float kH = 640.0f;

    const char* kBullet = "\xE2\x80\xA2";

    juce::String bulletText (const juce::String& a, const juce::String& b, const juce::String& c = {})
    {
        auto s = a + " " + juce::String::fromUTF8 (kBullet) + " " + b;
        if (c.isNotEmpty())
            s += " " + juce::String::fromUTF8 (kBullet) + " " + c;
        return s;
    }

    juce::Font sans (float h, bool bold = true, float kerning = 0.0f)
    {
        juce::Font f (juce::FontOptions ("Segoe UI", h, bold ? juce::Font::bold : juce::Font::plain));
        return kerning > 0.0f ? f.withExtraKerningFactor (kerning) : f;
    }

    juce::Font serif (float h)
    {
        return juce::Font (juce::FontOptions ("Times New Roman", h, juce::Font::bold)).withExtraKerningFactor (0.06f);
    }

    void drawScrew (juce::Graphics& g, float cx, float cy, float r)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff0d890), cx - r * 0.3f, cy - r * 0.3f,
                                                 juce::Colour (0xff6a4e18), cx + r, cy + r, true));
        g.fillEllipse (cx - r, cy - r, 2.0f * r, 2.0f * r);
        g.setColour (juce::Colour (0xff2a1f08));
        g.drawEllipse (cx - r, cy - r, 2.0f * r, 2.0f * r, 1.2f);

        juce::Path slot;
        slot.addRoundedRectangle (-r * 0.72f, -r * 0.13f, r * 1.44f, r * 0.26f, 1.0f);
        g.setColour (juce::Colour (0xff1c1505));
        g.fillPath (slot, juce::AffineTransform::rotation (0.6f).translated (cx, cy));
        g.fillPath (slot, juce::AffineTransform::rotation (0.6f + juce::MathConstants<float>::halfPi).translated (cx, cy));
    }

    // Posicion de la aguja (0..1) para cada valor del VU: escala no lineal como un VU real
    float vuFrac (float v)
    {
        static const float tbl[][2] = { { -20.f, 0.00f }, { -10.f, 0.25f }, { -7.f, 0.37f }, { -5.f, 0.46f },
                                        { -3.f, 0.57f }, { -2.f, 0.63f }, { -1.f, 0.69f }, { 0.f, 0.76f },
                                        { 1.f, 0.83f }, { 2.f, 0.91f }, { 3.f, 1.00f } };
        constexpr int n = (int) (sizeof (tbl) / sizeof (tbl[0]));
        v = juce::jlimit (-20.0f, 3.0f, v);
        for (int i = 1; i < n; ++i)
            if (v <= tbl[i][0])
            {
                const float t = (v - tbl[i - 1][0]) / (tbl[i][0] - tbl[i - 1][0]);
                return tbl[i - 1][1] + t * (tbl[i][1] - tbl[i - 1][1]);
            }
        return 1.0f;
    }

    float vuAngle (float v)
    {
        return juce::degreesToRadians (-55.0f + 110.0f * vuFrac (v));
    }
}

//==============================================================================
// GoldLookAndFeel
//==============================================================================
void GoldLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                        float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const float r = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);

    const float ringR = r * 0.90f;
    const float kr = r * 0.70f;

    // sombra / aro negro
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff25211a), c.x - ringR * 0.3f, c.y - ringR * 0.4f,
                                             juce::Colour (0xff040403), c.x + ringR, c.y + ringR, true));
    g.fillEllipse (c.x - ringR, c.y - ringR, 2.0f * ringR, 2.0f * ringR);
    g.setColour (kGoldDark.withAlpha (0.35f));
    g.drawEllipse (c.x - ringR, c.y - ringR, 2.0f * ringR, 2.0f * ringR, 1.2f);

    // marcas de inicio / fin del recorrido
    for (float a : { startAngle, endAngle })
    {
        const float sx = std::sin (a), sy = -std::cos (a);
        g.setColour (kGold.withAlpha (0.65f));
        g.drawLine (c.x + sx * r * 0.93f, c.y + sy * r * 0.93f, c.x + sx * r * 1.0f, c.y + sy * r * 1.0f, 1.4f);
    }

    // marca del valor actual sobre el aro
    {
        const float sx = std::sin (angle), sy = -std::cos (angle);
        g.setColour (kGoldLight);
        g.drawLine (c.x + sx * kr * 1.12f, c.y + sy * kr * 1.12f, c.x + sx * ringR * 0.98f, c.y + sy * ringR * 0.98f, 2.0f);
    }

    // cuerpo dorado
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff2d98a), c.x - kr * 0.35f, c.y - kr * 0.4f,
                                             juce::Colour (0xff8a6620), c.x + kr * 0.9f, c.y + kr * 0.95f, true));
    g.fillEllipse (c.x - kr, c.y - kr, 2.0f * kr, 2.0f * kr);

    // efecto cepillado (circulos concentricos finos)
    for (int i = 1; i <= 8; ++i)
    {
        const float rr = kr * (float) i / 9.0f;
        g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.07f));
        g.drawEllipse (c.x - rr, c.y - rr, 2.0f * rr, 2.0f * rr, 0.7f);
    }

    g.setColour (juce::Colour (0xff4a3810));
    g.drawEllipse (c.x - kr, c.y - kr, 2.0f * kr, 2.0f * kr, 2.0f);
    g.setColour (juce::Colour (0xaaffefb0));
    g.drawEllipse (c.x - kr * 0.96f, c.y - kr * 0.96f, 1.92f * kr, 1.92f * kr, 1.1f);

    // indicador
    const float dx = std::sin (angle), dy = -std::cos (angle);
    const float px = -dy, py = dx;
    const float lw = juce::jmax (2.0f, r * 0.05f);
    g.setColour (juce::Colour (0xff2c1f06));
    g.drawLine (c.x + dx * kr * 0.22f, c.y + dy * kr * 0.22f, c.x + dx * kr * 0.92f, c.y + dy * kr * 0.92f, lw);
    g.setColour (juce::Colour (0x99fff1b8));
    g.drawLine (c.x + dx * kr * 0.22f + px * lw, c.y + dy * kr * 0.22f + py * lw,
                c.x + dx * kr * 0.92f + px * lw, c.y + dy * kr * 0.92f + py * lw, 1.0f);
}

void GoldLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                            bool highlighted, bool down)
{
    auto bounds = b.getLocalBounds().toFloat().reduced (4.0f);
    const float cr = bounds.getHeight() * 0.18f;
    const bool on = b.getToggleState();

    if (on)
    {
        g.setColour (kGoldLight.withAlpha (0.22f));
        g.fillRoundedRectangle (bounds.expanded (3.0f), cr + 3.0f);
    }

    g.setGradientFill (juce::ColourGradient (kGoldLight, bounds.getX(), bounds.getY(),
                                             kGoldDark, bounds.getX(), bounds.getBottom(), false));
    g.fillRoundedRectangle (bounds, cr);

    auto inner = bounds.reduced (bounds.getHeight() * 0.07f);
    if (on)
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfffbeaa8), inner.getCentreX(), inner.getCentreY(),
                                                 juce::Colour (0xffc99b38), inner.getX(), inner.getY(), true));
    else
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff26221b), inner.getX(), inner.getY(),
                                                 juce::Colour (0xff0b0a08), inner.getX(), inner.getBottom(), false));
    g.fillRoundedRectangle (inner, cr * 0.8f);

    if (highlighted)
    {
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.fillRoundedRectangle (inner, cr * 0.8f);
    }
    if (down)
    {
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.fillRoundedRectangle (inner, cr * 0.8f);
    }
}

void GoldLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (sans ((float) b.getHeight() * 0.36f, true, 0.02f));
    g.setColour (b.getToggleState() ? juce::Colour (0xff1a1305) : kGoldLight);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}

void GoldLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto bounds = b.getLocalBounds().toFloat().reduced (1.0f);
    const float cr = bounds.getHeight() * 0.25f;
    const bool on = b.getToggleState();

    if (on)
        g.setGradientFill (juce::ColourGradient (kGoldLight, bounds.getX(), bounds.getY(),
                                                 kGoldDark, bounds.getX(), bounds.getBottom(), false));
    else
        g.setColour (juce::Colour (0xff15130f));
    g.fillRoundedRectangle (bounds, cr);

    g.setColour (highlighted ? kGoldLight : kGold);
    g.drawRoundedRectangle (bounds, cr, 1.5f);

    g.setFont (sans ((float) b.getHeight() * 0.42f, true, 0.03f));
    g.setColour (on ? juce::Colour (0xff1a1305) : kGoldLight);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}

//==============================================================================
// MeterComponent
//==============================================================================
void MeterComponent::setValue (float v)
{
    if (std::abs (v - value) > 0.004f)
    {
        value = v;
        repaint();
    }
}

void MeterComponent::paint (juce::Graphics& g)
{
    const float s = (float) getWidth() / 274.0f;
    g.addTransform (juce::AffineTransform::scale (s));

    const juce::Rectangle<float> all (0.0f, 0.0f, 274.0f, 126.0f);

    // marco dorado
    g.setGradientFill (juce::ColourGradient (kGoldLight, 0.0f, 0.0f, kGoldDark, 0.0f, 126.0f, false));
    g.fillRoundedRectangle (all, 5.0f);
    g.setColour (juce::Colour (0xff17120a));
    g.fillRoundedRectangle (all.reduced (5.0f), 3.0f);

    // cara del VU
    const auto face = all.reduced (9.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff3e2a6), face.getX(), face.getY(),
                                             juce::Colour (0xffd6bb70), face.getX(), face.getBottom(), false));
    g.fillRect (face);

    g.saveState();
    g.reduceClipRegion (face.toNearestInt());

    const float cx = 137.0f, cy = 128.0f, r = 100.0f;

    // arco verde / rojo
    {
        juce::Path green, red;
        green.addCentredArc (cx, cy, r, r, 0.0f, vuAngle (-20.0f), vuAngle (0.0f), true);
        red.addCentredArc (cx, cy, r, r, 0.0f, vuAngle (0.0f), vuAngle (3.0f), true);
        g.setColour (juce::Colour (0xff2f7d34));
        g.strokePath (green, juce::PathStrokeType (2.5f));
        g.setColour (juce::Colour (0xffc0392b));
        g.strokePath (red, juce::PathStrokeType (3.5f));
    }

    // marcas y numeros
    static const int majors[] = { -20, -10, -7, -5, -3, 0, 1, 3 };
    for (int v = -20; v <= 3; ++v)
    {
        bool major = false;
        for (int m : majors) if (m == v) major = true;
        if (! major && v < -10 && v != -15) continue;

        const float a = vuAngle ((float) v);
        const float sx = std::sin (a), sy = -std::cos (a);
        const float len = major ? 8.0f : 4.5f;
        g.setColour (v >= 0 ? juce::Colour (0xffb5301f) : juce::Colour (0xff2b2210));
        g.drawLine (cx + sx * r, cy + sy * r, cx + sx * (r - len), cy + sy * (r - len), major ? 1.4f : 0.9f);
    }
    for (int v : majors)
    {
        const float a = vuAngle ((float) v);
        const juce::Point<float> p (cx + std::sin (a) * (r + 11.0f), cy - std::cos (a) * (r + 11.0f));
        g.setFont (sans (10.5f, true));
        g.setColour (v >= 0 ? juce::Colour (0xffb5301f) : juce::Colour (0xff2b2210));
        juce::String t = v > 0 ? "+" + juce::String (v) : juce::String (v);
        g.drawText (t, juce::Rectangle<float> (26.0f, 13.0f).withCentre (p), juce::Justification::centred, false);
    }

    // aguja
    {
        const float a = vuAngle (value);
        const float sx = std::sin (a), sy = -std::cos (a);
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.drawLine (cx + 1.5f, cy + 1.0f, cx + sx * 108.0f + 1.5f, cy + sy * 108.0f + 1.0f, 1.6f);
        g.setColour (juce::Colour (0xff15100a));
        g.drawLine (cx, cy, cx + sx * 108.0f, cy + sy * 108.0f, 1.7f);
    }

    // base negra de la aguja
    g.setColour (juce::Colour (0xff0d0b07));
    g.fillEllipse (cx - 27.0f, cy - 27.0f, 54.0f, 54.0f);

    // brillo del cristal
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.20f), 0.0f, face.getY(),
                                             juce::Colours::white.withAlpha (0.0f), 0.0f, face.getCentreY(), false));
    g.fillRect (face);

    // sombra interior
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRect (face, 2.0f);

    g.restoreState();
}

//==============================================================================
// PresetBar
//==============================================================================
void PresetBar::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colour (0xff0f0d0a));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (kGoldDark);
    g.drawRoundedRectangle (b, 4.0f, 1.5f);

    const float aw = (float) getHeight() * 1.1f;
    const float cy = b.getCentreY();
    const float t = (float) getHeight() * 0.22f;

    g.setColour (kGold);
    juce::Path left, right;
    left.addTriangle (aw * 0.62f, cy - t, aw * 0.62f, cy + t, aw * 0.32f, cy);
    right.addTriangle (b.getRight() - aw * 0.62f, cy - t, b.getRight() - aw * 0.62f, cy + t,
                       b.getRight() - aw * 0.32f, cy);
    g.fillPath (left);
    g.fillPath (right);

    g.setColour (kGoldLight);
    g.setFont (sans ((float) getHeight() * 0.50f, true, 0.02f));
    g.drawText (proc.getProgramName (proc.getCurrentProgram()),
                getLocalBounds().withTrimmedLeft ((int) aw).withTrimmedRight ((int) aw),
                juce::Justification::centred, true);
}

void PresetBar::mouseUp (const juce::MouseEvent& e)
{
    const int n = proc.getNumPrograms();
    const int cur = proc.getCurrentProgram();
    const float aw = (float) getHeight() * 1.1f;

    if ((float) e.x < aw)
    {
        proc.setCurrentProgram ((cur - 1 + n) % n);
        repaint();
    }
    else if ((float) e.x > (float) getWidth() - aw)
    {
        proc.setCurrentProgram ((cur + 1) % n);
        repaint();
    }
    else
    {
        juce::PopupMenu menu;
        for (int i = 0; i < n; ++i)
            menu.addItem (i + 1, proc.getProgramName (i), true, i == cur);

        juce::Component::SafePointer<PresetBar> safe (this);
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [safe] (int result)
                            {
                                if (safe != nullptr && result > 0)
                                {
                                    safe->proc.setCurrentProgram (result - 1);
                                    safe->repaint();
                                }
                            });
    }
}

//==============================================================================
// Editor
//==============================================================================
LaPautaC2Editor::LaPautaC2Editor (LaPautaC2Processor& p)
    : AudioProcessorEditor (&p), proc (p), presetBar (p)
{
    setLookAndFeel (&laf);

    auto setupKnob = [this] (juce::Slider& s, float def)
    {
        s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setRotaryParameters (1.25f * juce::MathConstants<float>::pi,
                               2.75f * juce::MathConstants<float>::pi, true);
        s.setDoubleClickReturnValue (true, def);
        s.setPopupDisplayEnabled (true, false, this);
        s.setNumDecimalPlacesToDisplay (1);
        addAndMakeVisible (s);
    };
    setupKnob (gainKnob, 50.0f);
    setupKnob (peakKnob, 40.0f);

    gainAtt = std::make_unique<SliderAtt> (proc.apvts, "gain", gainKnob);
    peakAtt = std::make_unique<SliderAtt> (proc.apvts, "peak", peakKnob);

    compressBtn.setClickingTogglesState (false);
    limitBtn.setClickingTogglesState (false);
    compressBtn.onClick = [this] { setLimit (false); };
    limitBtn.onClick    = [this] { setLimit (true); };
    addAndMakeVisible (compressBtn);
    addAndMakeVisible (limitBtn);

    meterBtn.setButtonText ("METER: GR");
    analogBtn.setButtonText ("ANALOG");
    bypassBtn.setButtonText ("BYPASS");
    addAndMakeVisible (meterBtn);
    addAndMakeVisible (analogBtn);
    addAndMakeVisible (bypassBtn);
    meterAtt  = std::make_unique<ButtonAtt> (proc.apvts, "meterout", meterBtn);
    analogAtt = std::make_unique<ButtonAtt> (proc.apvts, "analog", analogBtn);
    bypassAtt = std::make_unique<ButtonAtt> (proc.apvts, "bypass", bypassBtn);

    addAndMakeVisible (meter);
    addAndMakeVisible (presetBar);

    setResizable (true, true);
    setResizeLimits (640, 427, 1920, 1280);
    getConstrainer()->setFixedAspectRatio ((double) kW / (double) kH);
    setSize (960, 640);

    startTimerHz (30);
}

LaPautaC2Editor::~LaPautaC2Editor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void LaPautaC2Editor::setLimit (bool shouldLimit)
{
    if (auto* prm = proc.apvts.getParameter ("limit"))
    {
        prm->beginChangeGesture();
        prm->setValueNotifyingHost (shouldLimit ? 1.0f : 0.0f);
        prm->endChangeGesture();
    }
    compressBtn.setToggleState (! shouldLimit, juce::dontSendNotification);
    limitBtn.setToggleState (shouldLimit, juce::dontSendNotification);
}

void LaPautaC2Editor::timerCallback()
{
    const bool outMode = proc.apvts.getRawParameterValue ("meterout")->load() > 0.5f;
    const bool limit   = proc.apvts.getRawParameterValue ("limit")->load() > 0.5f;

    const float target = outMode ? juce::jlimit (-20.0f, 3.0f, proc.outMeterDb.load() + 18.0f)
                                 : juce::jlimit (-20.0f, 3.0f, -proc.grMeterDb.load());

    meterVal += (target - meterVal) * 0.35f;
    meter.setValue (meterVal);

    compressBtn.setToggleState (! limit, juce::dontSendNotification);
    limitBtn.setToggleState (limit, juce::dontSendNotification);
    meterBtn.setButtonText (outMode ? "METER: OUT" : "METER: GR");

    if (limit != lastLimit)
    {
        lastLimit = limit;
        repaint();
    }

    if (proc.getCurrentProgram() != lastPreset)
    {
        lastPreset = proc.getCurrentProgram();
        presetBar.repaint();
    }
}

void LaPautaC2Editor::resized()
{
    scale = (float) getWidth() / kW;

    auto R = [this] (float x, float y, float w, float h)
    {
        return juce::Rectangle<int> (juce::roundToInt (x * scale), juce::roundToInt (y * scale),
                                     juce::roundToInt (w * scale), juce::roundToInt (h * scale));
    };

    meter.setBounds (R (343.0f, 140.0f, 274.0f, 126.0f));
    gainKnob.setBounds (R (297.0f, 292.0f, 128.0f, 128.0f));
    peakKnob.setBounds (R (534.0f, 292.0f, 128.0f, 128.0f));
    compressBtn.setBounds (R (266.0f, 458.0f, 178.0f, 74.0f));
    limitBtn.setBounds (R (515.0f, 458.0f, 178.0f, 74.0f));
    presetBar.setBounds (R (540.0f, 92.0f, 320.0f, 26.0f));

    meterBtn.setBounds (R (128.0f, 176.0f, 110.0f, 28.0f));
    analogBtn.setBounds (R (722.0f, 176.0f, 110.0f, 28.0f));
    bypassBtn.setBounds (R (722.0f, 214.0f, 110.0f, 28.0f));
}

void LaPautaC2Editor::paint (juce::Graphics& g)
{
    g.fillAll (kBlack);
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / kW));

    // laterales con textura de rejilla
    for (auto side : { juce::Rectangle<float> (0.0f, 0.0f, 72.0f, kH), juce::Rectangle<float> (888.0f, 0.0f, 72.0f, kH) })
    {
        g.setColour (juce::Colour (0xff12100c));
        g.fillRect (side);

        g.saveState();
        g.reduceClipRegion (side.toNearestInt());
        g.setColour (kGoldDark.withAlpha (0.12f));
        for (float d = -kH; d < kH + 72.0f; d += 5.0f)
        {
            g.drawLine (side.getX() + d, 0.0f, side.getX() + d + kH, kH, 0.6f);
            g.drawLine (side.getX() + d + kH, 0.0f, side.getX() + d, kH, 0.6f);
        }
        g.restoreState();
    }

    g.setColour (juce::Colour (0xff2a2418));
    g.drawRect (0.0f, 0.0f, kW, kH, 3.0f);

    // placa del titulo
    {
        const juce::Rectangle<float> title (72.0f, 15.0f, 816.0f, 67.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1811), 0.0f, title.getY(),
                                                 juce::Colour (0xff0d0b08), 0.0f, title.getBottom(), false));
        g.fillRect (title);
        g.setColour (kGold);
        g.drawRect (title, 2.0f);
        g.setColour (kGoldDark);
        g.drawRect (title.reduced (5.0f), 1.0f);

        g.setFont (serif (50.0f));
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawText ("LA PAUTA C2", title.translated (2.0f, 2.5f), juce::Justification::centred, false);
        g.setColour (juce::Colour (0xffe6c46a));
        g.drawText ("LA PAUTA C2", title, juce::Justification::centred, false);
    }

    // subtitulo
    g.setColour (juce::Colour (0xff0e0c09));
    g.fillRect (75.0f, 88.0f, 810.0f, 34.0f);
    g.setFont (sans (17.0f, true, 0.07f));
    g.setColour (juce::Colour (0xffd9b45a));
    g.drawText ("CLA-2A STYLE COMPRESSOR " + juce::String::fromUTF8 (kBullet) + " VST3",
                juce::Rectangle<float> (95.0f, 88.0f, 420.0f, 34.0f), juce::Justification::centredLeft, false);

    // panel principal
    g.setColour (kPanel);
    g.fillRect (78.0f, 128.0f, 804.0f, 458.0f);

    const juce::Rectangle<float> frame (97.0f, 142.0f, 765.0f, 408.0f);
    g.setColour (kGold.withAlpha (0.85f));
    g.drawRect (frame, 1.5f);
    g.setColour (kPanel);
    g.fillRect (326.0f, 139.0f, 307.0f, 6.0f);   // hueco del marco alrededor del VU

    // adornos de esquina
    g.setColour (kGoldDark);
    for (float fx : { 0.0f, 1.0f })
        for (float fy : { 0.0f, 1.0f })
        {
            const float sx = fx == 0.0f ? 1.0f : -1.0f;
            const float sy = fy == 0.0f ? 1.0f : -1.0f;
            const float x0 = frame.getX() + fx * frame.getWidth();
            const float y0 = frame.getY() + fy * frame.getHeight();
            g.drawLine (x0 + sx * 7.0f, y0 + sy * 7.0f, x0 + sx * 36.0f, y0 + sy * 7.0f, 1.0f);
            g.drawLine (x0 + sx * 7.0f, y0 + sy * 7.0f, x0 + sx * 7.0f, y0 + sy * 36.0f, 1.0f);
            g.drawEllipse (x0 + sx * 40.0f - 2.0f, y0 + sy * 7.0f - 2.0f, 4.0f, 4.0f, 1.0f);
            g.drawEllipse (x0 + sx * 7.0f - 2.0f, y0 + sy * 40.0f - 2.0f, 4.0f, 4.0f, 1.0f);
        }

    // tornillos del panel
    drawScrew (g, 103.0f, 148.0f, 9.0f);
    drawScrew (g, 855.0f, 148.0f, 9.0f);
    drawScrew (g, 103.0f, 543.0f, 9.0f);
    drawScrew (g, 855.0f, 543.0f, 9.0f);

    // etiquetas
    g.setColour (juce::Colour (0xffd9b45a));
    g.setFont (sans (26.0f, true, 0.05f));
    g.drawText ("VU", juce::Rectangle<float> (430.0f, 270.0f, 100.0f, 36.0f), juce::Justification::centred, false);

    g.setFont (sans (19.0f, true, 0.05f));
    g.drawText ("GAIN", juce::Rectangle<float> (292.0f, 422.0f, 140.0f, 28.0f), juce::Justification::centred, false);
    g.drawText ("PEAK REDUCTION", juce::Rectangle<float> (500.0f, 422.0f, 200.0f, 28.0f), juce::Justification::centred, false);

    // estado inferior
    const bool limit = proc.apvts.getRawParameterValue ("limit")->load() > 0.5f;
    g.setFont (sans (13.5f, true, 0.06f));
    g.setColour (juce::Colour (0xffc9a24c));
    g.drawText (bulletText (limit ? "MODE: LIMIT" : "MODE: COMPRESS",
                            limit ? "RATIO ~12:1" : "RATIO ~3:1",
                            "OPTICAL"),
                juce::Rectangle<float> (112.0f, 558.0f, 520.0f, 22.0f), juce::Justification::centredLeft, false);

    // placa inferior
    {
        const juce::Rectangle<float> foot (74.0f, 587.0f, 812.0f, 38.0f);
        g.setColour (juce::Colour (0xff0d0b08));
        g.fillRect (foot);
        g.setColour (kGoldDark);
        g.drawRect (foot, 2.0f);

        g.setFont (sans (15.0f, true, 0.07f));
        g.setColour (juce::Colour (0xffd9b45a));
        g.drawText (bulletText ("LA PAUTA AUDIO", "C2 COMPRESSOR"),
                    foot.reduced (22.0f, 0.0f), juce::Justification::centredLeft, false);
        g.drawText (bulletText ("VST3", "64-BIT", "STEREO"),
                    foot.reduced (22.0f, 0.0f), juce::Justification::centredRight, false);
    }

    // tornillos de las esquinas
    drawScrew (g, 30.0f, 28.0f, 13.0f);
    drawScrew (g, 930.0f, 28.0f, 13.0f);
    drawScrew (g, 30.0f, 612.0f, 13.0f);
    drawScrew (g, 930.0f, 612.0f, 13.0f);
}
