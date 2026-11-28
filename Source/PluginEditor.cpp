#include "PluginEditor.h"
#include <cmath>

using namespace juce;

namespace
{
    const Colour cream1 (0xffece6da), cream2 (0xffcfcac2), cardC (0xfff7f4ee),
                 inkC (0xff3b362f), muteC (0xff8a8378), lineC (0xffd9d3c8),
                 orA (0xfff28a2e), orB (0xffffb067);

    Font mkFont (float h, bool bold = false)
    {
        auto o = FontOptions (h);
        if (bold) o = o.withStyle ("Bold");
        return Font (o);
    }
}

//==============================================================================
// LookAndFeel
//==============================================================================
VelvetLookAndFeel::VelvetLookAndFeel()
{
    setColour (ComboBox::textColourId, inkC);
    setColour (PopupMenu::backgroundColourId, cardC);
    setColour (PopupMenu::textColourId, inkC);
    setColour (PopupMenu::highlightedBackgroundColourId, orA);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (Label::textColourId, inkC);
    setColour (Label::textWhenEditingColourId, inkC);
    setColour (Label::backgroundWhenEditingColourId, Colour (0xffebe6db));
    setColour (Label::outlineWhenEditingColourId, orA);
    setColour (TextEditor::textColourId, inkC);
    setColour (TextEditor::backgroundColourId, Colour (0xffebe6db));
    setColour (TextEditor::highlightColourId, orB);
}

void VelvetLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                          float a0, float a1, Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float arcR = r - 2.0f;

    Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, a0, a1, true);
    g.setColour (Colour (0xffdcd5c8));
    g.strokePath (track, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float a = a0 + pos * (a1 - a0);
    if (pos > 0.003f)
    {
        Path v;
        v.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, a0, a, true);
        g.setColour (orA);
        g.strokePath (v, PathStrokeType (4.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    const float kr = r - 8.0f;
    g.setGradientFill (ColourGradient (Colour (0xfffffdf8), c.x - kr * 0.3f, c.y - kr * 0.4f,
                                       Colour (0xffd9d2c4), c.x + kr * 0.6f, c.y + kr * 0.8f, true));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (Colour (0xffa79f90));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.0f);

    const Point<float> dir (std::sin (a), -std::cos (a));
    Path ptr;
    ptr.startNewSubPath (c + dir * (kr * 0.12f));
    ptr.lineTo (c + dir * (kr * 0.85f));
    g.setColour (inkC);
    g.strokePath (ptr, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
}

void VelvetLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (6.0f, 4.0f);
    const bool on = b.getToggleState();
    const float rad = r.getHeight() * 0.5f;

    if (on)
    {
        g.setColour (orA.withAlpha (0.30f));
        g.fillRoundedRectangle (r.expanded (3.0f), rad + 3.0f);
    }

    g.setGradientFill (on ? ColourGradient (orB, 0.0f, r.getY(), orA, 0.0f, r.getBottom(), false)
                          : ColourGradient (Colour (0xfffbf9f4), 0.0f, r.getY(),
                                            Colour (0xffe0dacd), 0.0f, r.getBottom(), false));
    g.fillRoundedRectangle (r, rad);
    g.setColour (on ? Colour (0xffd87218) : Colour (0xffb9b2a5));
    g.drawRoundedRectangle (r, rad, 1.0f);

    g.setColour (on ? Colours::white : inkC);
    g.setFont (mkFont (11.0f, true));
    g.drawText (b.getButtonText(), r.toNearestInt(), Justification::centred);
}

void VelvetLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (1.0f);
    g.setColour (cardC);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (lineC);
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);

    Path arrow;
    const float ax = (float) w - 18.0f, ay = (float) h * 0.5f;
    arrow.startNewSubPath (ax - 4.0f, ay - 2.0f);
    arrow.lineTo (ax, ay + 2.0f);
    arrow.lineTo (ax + 4.0f, ay - 2.0f);
    g.setColour (muteC);
    g.strokePath (arrow, PathStrokeType (1.6f));
}

Font VelvetLookAndFeel::getComboBoxFont (ComboBox&) { return mkFont (13.0f); }

void VelvetLookAndFeel::drawLabel (Graphics& g, Label& l)
{
    if (l.getProperties().contains ("value"))
    {
        g.setColour (Colour (0xffebe6db));
        g.fillRoundedRectangle (l.getLocalBounds().toFloat(), 9.0f);
        if (! l.isBeingEdited())
        {
            g.setColour (l.findColour (Label::textColourId));
            g.setFont (l.getFont());
            g.drawText (l.getText(), l.getLocalBounds(), Justification::centred, false);
        }
    }
    else
    {
        LookAndFeel_V4::drawLabel (g, l);
    }
}

//==============================================================================
// Medidor
//==============================================================================
LevelMeter::LevelMeter (const String& t, std::atomic<float>& s) : title (t), src (s)
{
    startTimerHz (30);
}

void LevelMeter::paint (Graphics& g)
{
    const float db = Decibels::gainToDecibels (src.load(), -80.0f);
    const float frac = jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    shown = jmax (frac, shown - 0.04f);

    auto b = getLocalBounds();
    g.setColour (muteC);
    g.setFont (mkFont (9.0f, true));
    g.drawText (title, b.removeFromTop (14), Justification::centred);
    g.drawText ("dB", b.removeFromBottom (14), Justification::centred);

    auto bar = b.reduced ((b.getWidth() - 14) / 2, 6);
    const int n = 22;
    const float segH = (float) bar.getHeight() / (float) n;

    for (int i = 0; i < n; ++i)
    {
        const bool on = (float) i < shown * (float) n;
        Colour c (0xffe3ddd1);
        if (on) c = i > 17 ? Colour (0xffe0603c) : i > 14 ? Colour (0xffe3c04f) : Colour (0xff8fae6d);
        g.setColour (c);
        const float y = (float) bar.getBottom() - (float) (i + 1) * segH;
        g.fillRoundedRectangle ((float) bar.getX(), y + 1.0f, (float) bar.getWidth(), segH - 2.0f, 1.5f);
    }
}

//==============================================================================
// Visualizacion del eco
//==============================================================================
EchoDisplay::EchoDisplay (VelvetCubeAudioProcessor& p) : proc (p)
{
    startTimerHz (30);
}

void EchoDisplay::paint (Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (Colour (0xff2b2722));
    g.fillRoundedRectangle (bounds, 8.0f);

    auto get = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    const float fb   = get ("feedback") / 100.0f;
    const float age  = get ("age") / 100.0f;
    const float wow  = get ("wow") / 100.0f;
    const float lc   = std::log (get ("lowcut") / 20.0f) / std::log (50.0f);
    const float hc   = std::log (get ("highcut") / 1000.0f) / std::log (20.0f);
    const bool pp    = get ("pingpong") > 0.5f;
    const bool lofi  = get ("lofi") > 0.5f;
    const bool byp   = get ("bypass") > 0.5f;
    const double t   = Time::getMillisecondCounterHiRes() * 0.001;

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (getLocalBounds());
        const float W = 1000.0f, H = 236.0f;
        g.addTransform (AffineTransform::scale (bounds.getWidth() / W, bounds.getHeight() / H));

        g.setColour (Colour (0xff4a443b));
        for (int i = 1; i < 8; ++i)
            g.drawLine ((float) i * W / 8.0f, 0.0f, (float) i * W / 8.0f, H, 1.0f);

        const float base = H - 24.0f, hs = H - 60.0f;
        auto bar = [&] (float px, float h, Colour c, float w)
        {
            g.setColour (c);
            g.fillRoundedRectangle (px - w * 0.5f, base - h, w, h, 3.0f);
        };

        bar (60.0f, hs, Colour (0xffe9e2d3), 14.0f);

        const int N = 9;
        float gain = 1.0f;
        const float hp = lc * 0.4f;

        for (int n = 1; n <= N; ++n)
        {
            const bool osc = fb > 0.97f;
            gain *= jmin (fb, 1.0f);
            if (osc) gain = 0.85f + 0.1f * (float) std::sin (t * 5.0 + n);

            const float dark = std::pow (1.0f - 0.14f * (1.0f + age * 1.2f + (1.0f - hc) * 1.4f), (float) (n - 1));
            const float h = byp ? 0.0f : hs * gain * (osc ? 1.0f : dark) * (1.0f - hp * 0.4f);
            const float wob = wow * 10.0f * (float) std::sin (t * (3.0 + wow * 4.0) + n * 1.7);
            const float px = 60.0f + (float) n * (W - 130.0f) / (float) N + wob;
            const bool left = pp ? (n % 2 == 1) : true;

            Colour col = pp ? (left ? orA : Colour (0xff8fb0c8)) : orA;
            if (lofi) col = col.withAlpha (0.67f);

            bar (px, jmax (2.0f, h), col, 14.0f - (float) n * 0.6f - (lofi ? 3.0f : 0.0f));

            if (lofi)
            {
                g.setColour (Colour (0xff2b2722));
                for (int q = 0; q < 8; ++q)
                    g.fillRect (px - 8.0f, base - h + (float) q * (h / 8.0f), 16.0f, 2.0f);
            }

            if (age > 0.3f && h > 10.0f)
            {
                const float sat = age * 8.0f * (float) std::sin (t * 6.0 + n);
                g.setColour (Colour (0x55ffd2a6));
                g.drawLine (px - 8.0f, base - h - sat, px + 8.0f, base - h + sat, 1.0f);
            }

            if (pp)
            {
                g.setColour (Colour (0xffa79d8b));
                g.setFont (mkFont (18.0f));
                g.drawText (left ? "L" : "R", Rectangle<float> (px - 12.0f, H - 22.0f, 24.0f, 20.0f), Justification::centred);
            }
        }
    }

    g.setColour (Colour (0xffa79d8b));
    g.setFont (mkFont (9.0f));
    g.drawText ("ECHO / FEEDBACK", getLocalBounds().reduced (10, 6), Justification::topLeft);

    String info = String (roundToInt (proc.currentDelayMs.load())) + " ms";
    if (get ("sync") > 0.5f)
        info = String (VelvetCubePresets::noteNames[jlimit (0, VelvetCubePresets::numNotes - 1, roundToInt (get ("note")))])
               + " - " + info;
    if (pp) info += " - PING PONG";

    g.setColour (orB);
    g.setFont (mkFont (10.0f));
    g.drawText (info, getLocalBounds().reduced (10, 6), Justification::topRight);
}

//==============================================================================
// Perilla con etiqueta, subtexto y valor editable (doble clic)
//==============================================================================
VelvetKnob::VelvetKnob (const String& title)
{
    addAndMakeVisible (slider);
    slider.setSliderStyle (Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (degreesToRadians (225.0f), degreesToRadians (495.0f), true);
    slider.onValueChange = [this] { refresh(); };

    nameLabel.setText (title, dontSendNotification);
    nameLabel.setFont (mkFont (10.0f, true));
    nameLabel.setJustificationType (Justification::centred);
    nameLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (nameLabel);

    subLabel.setFont (mkFont (8.0f));
    subLabel.setColour (Label::textColourId, muteC);
    subLabel.setJustificationType (Justification::centred);
    subLabel.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (subLabel);

    valueLabel.getProperties().set ("value", true);
    valueLabel.setFont (Font (FontOptions (Font::getDefaultMonospacedFontName(), 12.0f, Font::plain)));
    valueLabel.setJustificationType (Justification::centred);
    valueLabel.setEditable (false, true);   // doble clic para escribir el valor
    valueLabel.onTextChange = [this]
    {
        slider.setValue (slider.getValueFromText (valueLabel.getText()), sendNotificationSync);
        refresh();
    };
    addAndMakeVisible (valueLabel);
}

void VelvetKnob::resized()
{
    auto b = getLocalBounds();
    slider.setBounds (b.removeFromTop (74).withSizeKeepingCentre (74, 74));
    nameLabel.setBounds (b.removeFromTop (14));
    subLabel.setBounds (b.removeFromTop (12));
    b.removeFromTop (2);
    valueLabel.setBounds (b.removeFromTop (22).withSizeKeepingCentre (74, 22));
}

void VelvetKnob::refresh()
{
    valueLabel.setText (slider.getTextFromValue (slider.getValue()), dontSendNotification);
    subLabel.setText (subText ? subText() : String(), dontSendNotification);
}

//==============================================================================
// Editor
//==============================================================================
VelvetCubeAudioProcessorEditor::VelvetCubeAudioProcessorEditor (VelvetCubeAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p),
      meterIn ("IN", p.inLevel), meterOut ("OUT", p.outLevel), echo (p),
      kTime ("TIME"), kFb ("FEEDBACK"), kMix ("MIX"), kAge ("TAPE AGE"),
      kWow ("WOW & FLUTTER"), kLow ("LOW CUT"), kHigh ("HIGH CUT")
{
    setLookAndFeel (&laf);
    setSize (820, 500);

    addAndMakeVisible (meterIn);
    addAndMakeVisible (meterOut);
    addAndMakeVisible (echo);

    // Presets
    for (size_t i = 0; i < VelvetCubePresets::presets.size(); ++i)
        presetBox.addItem (VelvetCubePresets::presets[i].name, (int) i + 1);
    presetBox.setSelectedId (proc.getCurrentPreset() + 1, dontSendNotification);
    presetBox.onChange = [this]
    {
        const int i = presetBox.getSelectedId() - 1;
        if (i >= 0) proc.applyPreset (i);
    };
    addAndMakeVisible (presetBox);

    // Perillas
    for (auto* k : { &kTime, &kFb, &kMix, &kAge, &kWow, &kLow, &kHigh })
        addAndMakeVisible (*k);

    kTime.subText = [this]
    {
        return proc.apvts.getRawParameterValue ("sync")->load() > 0.5f
                   ? String (roundToInt (proc.currentDelayMs.load())) + " MS"
                   : String ("5-1000 MS");
    };
    kFb.subText = [this]
    {
        return proc.apvts.getRawParameterValue ("feedback")->load() >= 97.0f ? "AUTO-OSCILA" : "REPETICIONES";
    };
    kMix.subText  = [] { return String ("DRY / WET"); };
    kAge.subText  = [] { return String ("SATURACION"); };
    kWow.subText  = [] { return String ("MODULACION"); };

    aFb   = std::make_unique<SliderAtt> (*proc.apvts.getParameter ("feedback"), kFb.slider,   nullptr);
    aMix  = std::make_unique<SliderAtt> (*proc.apvts.getParameter ("mix"),      kMix.slider,  nullptr);
    aAge  = std::make_unique<SliderAtt> (*proc.apvts.getParameter ("age"),      kAge.slider,  nullptr);
    aWow  = std::make_unique<SliderAtt> (*proc.apvts.getParameter ("wow"),      kWow.slider,  nullptr);
    aLow  = std::make_unique<SliderAtt> (*proc.apvts.getParameter ("lowcut"),   kLow.slider,  nullptr);
    aHigh = std::make_unique<SliderAtt> (*proc.apvts.getParameter ("highcut"),  kHigh.slider, nullptr);

    lastSync = proc.apvts.getRawParameterValue ("sync")->load() > 0.5f;
    rebuildTimeAttachment (lastSync);

    for (auto* k : { &kFb, &kMix, &kAge, &kWow, &kLow, &kHigh })
        k->refresh();

    // Pastillas
    bSync.setButtonText ("SYNC");
    bPing.setButtonText ("PING PONG");
    bLofi.setButtonText ("LO-FI");
    bBypass.setButtonText ("BYPASS");
    for (auto* b : { &bSync, &bPing, &bLofi, &bBypass })
        addAndMakeVisible (*b);

    aSync   = std::make_unique<ButtonAtt> (proc.apvts, "sync",     bSync);
    aPing   = std::make_unique<ButtonAtt> (proc.apvts, "pingpong", bPing);
    aLofi   = std::make_unique<ButtonAtt> (proc.apvts, "lofi",     bLofi);
    aBypass = std::make_unique<ButtonAtt> (proc.apvts, "bypass",   bBypass);

    startTimerHz (15);
}

VelvetCubeAudioProcessorEditor::~VelvetCubeAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void VelvetCubeAudioProcessorEditor::rebuildTimeAttachment (bool sync)
{
    aTime.reset();
    aTime = std::make_unique<SliderAtt> (*proc.apvts.getParameter (sync ? "note" : "time"), kTime.slider, nullptr);
    kTime.refresh();
}

void VelvetCubeAudioProcessorEditor::timerCallback()
{
    // Cambia la perilla Time entre ms y notas cuando cambia SYNC (boton o preset)
    const bool s = proc.apvts.getRawParameterValue ("sync")->load() > 0.5f;
    if (s != lastSync)
    {
        lastSync = s;
        rebuildTimeAttachment (s);
    }

    kTime.refresh();
    kFb.refresh();

    if (auto idx = proc.getCurrentPreset(); presetBox.getSelectedId() != idx + 1)
        presetBox.setSelectedId (idx + 1, dontSendNotification);
}

void VelvetCubeAudioProcessorEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (cream1, 0.0f, 0.0f, cream2, (float) getWidth(), (float) getHeight(), false));
    g.fillAll();

    // Titulo y firma
    g.setColour (inkC);
    g.setFont (Font (FontOptions ("Georgia", 28.0f, Font::bold)));
    g.drawText ("VelvetCube", 22, 16, 400, 34, Justification::topLeft);

    AttributedString sig;
    sig.append ("VELVET SUITE", mkFont (10.0f, true), inkC);
    sig.append ("  |  by Vidal", mkFont (10.0f), muteC);
    sig.draw (g, Rectangle<float> (24.0f, 52.0f, 300.0f, 14.0f));

    // Tarjeta central
    auto card = cardBounds.toFloat();
    g.setColour (Colours::black.withAlpha (0.10f));
    g.fillRoundedRectangle (card.translated (0.0f, 2.0f), 12.0f);
    g.setColour (cardC);
    g.fillRoundedRectangle (card, 12.0f);
    g.setColour (Colours::white.withAlpha (0.7f));
    g.drawRoundedRectangle (card.reduced (0.5f), 12.0f, 1.0f);

    // Grupo TONE
    auto tb = kLow.getBounds().getUnion (kHigh.getBounds()).expanded (4, 0).withTop (kLow.getY() - 4).toFloat();
    Path box, dashed;
    box.addRoundedRectangle (tb, 10.0f);
    const float dl[] = { 3.0f, 3.0f };
    PathStrokeType (1.0f).createDashedStroke (dashed, box, dl, 2);
    g.setColour (lineC.darker (0.1f));
    g.fillPath (dashed);

    g.setColour (cardC);
    g.fillRect (Rectangle<float> (tb.getCentreX() - 22.0f, tb.getY() - 6.0f, 44.0f, 12.0f));
    g.setColour (muteC);
    g.setFont (mkFont (8.0f, true));
    g.drawText ("TONE", Rectangle<float> (tb.getCentreX() - 22.0f, tb.getY() - 6.0f, 44.0f, 12.0f), Justification::centred);
}

void VelvetCubeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (22, 18);

    auto top = area.removeFromTop (58);
    presetBox.setBounds (top.removeFromRight (210).removeFromTop (34));

    area.removeFromTop (4);
    cardBounds = area.removeFromTop (340);

    auto in = cardBounds.reduced (16, 14);
    meterIn.setBounds (in.removeFromLeft (34));
    meterOut.setBounds (in.removeFromRight (34));
    in.reduce (14, 0);

    echo.setBounds (in.removeFromTop (118));
    in.removeFromTop (30);

    auto row = in.withHeight (126);
    const int kw = row.getWidth() / 7;
    for (auto* k : { &kTime, &kFb, &kMix, &kAge, &kWow, &kLow, &kHigh })
        k->setBounds (row.removeFromLeft (kw));

    area.removeFromTop (14);
    auto pr = area.removeFromTop (34).withSizeKeepingCentre (4 * 126 + 3 * 8, 34);
    for (auto* b : { &bSync, &bPing, &bLofi, &bBypass })
    {
        b->setBounds (pr.removeFromLeft (126));
        pr.removeFromLeft (8);
    }

    repaint();
}
