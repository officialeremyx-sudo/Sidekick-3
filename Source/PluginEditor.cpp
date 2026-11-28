#include "PluginEditor.h"

using namespace juce;

//==============================================================================
NeonLookAndFeel::NeonLookAndFeel()
{
    setColour (ComboBox::backgroundColourId, theme::bgDeep);
    setColour (ComboBox::textColourId, theme::neon);
    setColour (ComboBox::outlineColourId, theme::dim);
    setColour (ComboBox::arrowColourId, theme::neon);
    setColour (PopupMenu::backgroundColourId, theme::bgDeep);
    setColour (PopupMenu::textColourId, theme::text);
    setColour (PopupMenu::highlightedBackgroundColourId, theme::dim);
    setColour (PopupMenu::highlightedTextColourId, Colours::white);
    setColour (TextButton::buttonColourId, theme::bgDeep);
    setColour (TextButton::buttonOnColourId, theme::blue);
    setColour (TextButton::textColourOffId, theme::text);
    setColour (TextButton::textColourOnId, Colours::white);
    setColour (Slider::textBoxTextColourId, theme::neon);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, theme::text);
}

void NeonLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, Slider&)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (8.0f);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = startAngle + pos * (endAngle - startAngle);

    Path track;  track.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, endAngle, true);
    Path value;  value.addCentredArc (c.x, c.y, r, r, 0.0f, startAngle, ang, true);

    g.setColour (theme::grid);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    g.setColour (theme::neon.withAlpha (0.14f));
    g.strokePath (value, PathStrokeType (10.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (theme::neon.withAlpha (0.32f));
    g.strokePath (value, PathStrokeType (6.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (theme::neon);
    g.strokePath (value, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float br = r * 0.66f;
    g.setColour (theme::bgDeep);
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (theme::dim);
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.0f);

    Path pointer;
    pointer.addRoundedRectangle (-1.5f, -br, 3.0f, br * 0.55f, 1.0f);
    g.setColour (Colours::white);
    g.fillPath (pointer, AffineTransform::rotation (ang).translated (c.x, c.y));
}

void NeonLookAndFeel::drawButtonBackground (Graphics& g, Button& btn, const Colour&, bool, bool)
{
    auto b = btn.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = btn.getToggleState();
    if (on)
    {
        g.setColour (theme::neon.withAlpha (0.18f));
        g.fillRoundedRectangle (b.expanded (1.5f), 6.0f);
    }
    g.setColour (on ? theme::blue.withAlpha (0.55f) : theme::bgDeep);
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (on ? theme::neon : theme::dim);
    g.drawRoundedRectangle (b, 5.0f, 1.2f);
}

void NeonLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto b = Rectangle<float> (0.0f, 0.0f, (float) w, (float) h).reduced (0.5f);
    g.setColour (theme::bgDeep);
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (theme::dim);
    g.drawRoundedRectangle (b, 5.0f, 1.2f);
    Path arrow;
    const float cx = (float) w - 14.0f, cy = (float) h * 0.5f;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (theme::neon);
    g.fillPath (arrow);
}

//==============================================================================
CurveEditor::CurveEditor (SidekickAudioProcessor& p) : proc (p) { startTimerHz (30); }

void CurveEditor::paint (Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (theme::bgDeep);
    g.fillRoundedRectangle (b, 6.0f);

    auto inner = b.reduced (3.0f);
    g.setColour (theme::grid);
    for (int i = 1; i < 4; ++i)
    {
        const float fx = inner.getX() + inner.getWidth() * (float) i / 4.0f;
        const float fy = inner.getY() + inner.getHeight() * (float) i / 4.0f;
        g.drawLine (fx, inner.getY(), fx, inner.getBottom(), 1.0f);
        g.drawLine (inner.getX(), fy, inner.getRight(), fy, 1.0f);
    }

    Path line;
    for (int i = 0; i < sk::kCurveSize; ++i)
    {
        const float x = inner.getX() + inner.getWidth() * (float) i / (float) (sk::kCurveSize - 1);
        const float y = inner.getBottom() - proc.curve.get (i) * inner.getHeight();
        if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
    }
    Path fill (line);
    fill.lineTo (inner.getRight(), inner.getBottom());
    fill.lineTo (inner.getX(), inner.getBottom());
    fill.closeSubPath();

    g.setGradientFill (ColourGradient (theme::neon.withAlpha (0.38f), 0.0f, inner.getY(),
                                       theme::blue.withAlpha (0.02f), 0.0f, inner.getBottom(), false));
    g.fillPath (fill);

    g.setColour (theme::neon.withAlpha (0.12f));
    g.strokePath (line, PathStrokeType (9.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (theme::neon.withAlpha (0.30f));
    g.strokePath (line, PathStrokeType (5.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (theme::neon);
    g.strokePath (line, PathStrokeType (2.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float ph = proc.uiPhase.load();
    if (ph >= 0.0f)
    {
        const float px = inner.getX() + inner.getWidth() * ph;
        const float py = inner.getBottom() - proc.curve.lookup (ph) * inner.getHeight();
        g.setColour (Colours::white.withAlpha (0.55f));
        g.drawLine (px, inner.getY(), px, inner.getBottom(), 1.2f);
        g.setColour (theme::neon.withAlpha (0.35f));
        g.fillEllipse (px - 8.0f, py - 8.0f, 16.0f, 16.0f);
        g.setColour (Colours::white);
        g.fillEllipse (px - 3.5f, py - 3.5f, 7.0f, 7.0f);
    }

    // gain-reduction bar
    const float gain = proc.uiGain.load();
    auto bar = Rectangle<float> (inner.getRight() - 10.0f, inner.getY() + 4.0f, 6.0f, inner.getHeight() - 8.0f);
    g.setColour (theme::grid);
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (theme::blue);
    g.fillRoundedRectangle (bar.withTop (bar.getBottom() - bar.getHeight() * jlimit (0.0f, 1.0f, gain)), 3.0f);

    g.setColour (theme::dim);
    g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.2f);
}

void CurveEditor::drawAt (Point<float> p)
{
    auto inner = getLocalBounds().toFloat().reduced (3.0f);
    const int idx = jlimit (0, sk::kCurveSize - 1,
                            roundToInt ((p.x - inner.getX()) / inner.getWidth() * (float) (sk::kCurveSize - 1)));
    const float val = jlimit (0.0f, 1.0f, 1.0f - (p.y - inner.getY()) / inner.getHeight());

    if (lastIdx < 0) { lastIdx = idx; lastVal = val; }

    if (idx == lastIdx)
        proc.curve.set (idx, val);
    else
    {
        const int a = jmin (lastIdx, idx), c = jmax (lastIdx, idx);
        for (int i = a; i <= c; ++i)
        {
            const float t = (float) (i - lastIdx) / (float) (idx - lastIdx);
            proc.curve.set (i, lastVal + (val - lastVal) * t);
        }
    }
    lastIdx = idx;
    lastVal = val;
    repaint();
}

void CurveEditor::mouseDown (const MouseEvent& e)
{
    if (e.mods.isRightButtonDown()) { proc.resetCurveToPreset(); repaint(); return; }
    lastIdx = -1;
    drawAt (e.position);
}
void CurveEditor::mouseDrag (const MouseEvent& e) { if (! e.mods.isRightButtonDown()) drawAt (e.position); }
void CurveEditor::mouseDoubleClick (const MouseEvent&) { proc.resetCurveToPreset(); repaint(); }

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& s, const String& id, const String& title, const String& suffix)
{
    name.setText (title, dontSendNotification);
    name.setJustificationType (Justification::centred);
    name.setFont (Font (FontOptions (11.0f, Font::bold)));
    name.setColour (Label::textColourId, theme::text);

    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 74, 15);
    slider.setTextValueSuffix (suffix);
    slider.setDoubleClickReturnValue (true, s.getParameter (id)->convertFrom0to1 (s.getParameter (id)->getDefaultValue()));

    addAndMakeVisible (name);
    addAndMakeVisible (slider);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
}

void Knob::resized()
{
    auto b = getLocalBounds();
    name.setBounds (b.removeFromTop (14));
    slider.setBounds (b);
}

//==============================================================================
SidekickAudioProcessorEditor::SidekickAudioProcessorEditor (SidekickAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), curveEditor (p),
      mix (p.apvts, "mix", "MIX", " %"), atk (p.apvts, "atk", "ATTACK", " ms"),
      rel (p.apvts, "rel", "RELEASE", " ms"), dur (p.apvts, "dur", "DURATION", " ms"),
      thresh (p.apvts, "thresh", "THRESHOLD", " dB"), out (p.apvts, "out", "OUTPUT", " dB"),
      xover (p.apvts, "xover", "CROSSOVER", " Hz"), lowMix (p.apvts, "lowmix", "LOW MIX", " %"),
      align (p.apvts, "align", "ALIGN", " ms")
{
    setLookAndFeel (&laf);

    setupCombo (modeBox, "mode");
    setupCombo (rateBox, "rate");
    setupCombo (presetBox, "preset");
    modeAtt   = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "mode", modeBox);
    rateAtt   = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "rate", rateBox);
    presetAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "preset", presetBox);

    for (auto* b : { &bassBtn, &zcBtn, &polBtn })
    {
        b->setClickingTogglesState (true);
        addAndMakeVisible (*b);
    }
    bassAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "bass", bassBtn);
    zcAtt   = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "zc", zcBtn);
    polAtt  = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "pol", polBtn);

    addAndMakeVisible (curveEditor);
    for (auto* k : { &mix, &atk, &rel, &dur, &thresh, &out, &xover, &lowMix, &align })
        addAndMakeVisible (*k);

    setSize (880, 390);
}

SidekickAudioProcessorEditor::~SidekickAudioProcessorEditor() { setLookAndFeel (nullptr); }

void SidekickAudioProcessorEditor::setupCombo (ComboBox& box, const String& paramId)
{
    if (auto* choice = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (paramId)))
        box.addItemList (choice->choices, 1);
    box.setJustificationType (Justification::centredLeft);
    addAndMakeVisible (box);
}

void SidekickAudioProcessorEditor::paint (Graphics& g)
{
    g.fillAll (theme::bg);

    // title with neon glow
    auto titleArea = Rectangle<int> (16, 6, 260, 36);
    g.setFont (Font (FontOptions (28.0f, Font::bold)));
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (theme::neon.withAlpha (0.10f));
        g.drawText ("SIDEKICK", titleArea.expanded (i), Justification::centredLeft);
    }
    g.setColour (theme::neon);
    g.drawText ("SIDEKICK", titleArea, Justification::centredLeft);

    g.setFont (Font (FontOptions (13.0f, Font::bold)));
    g.setColour (theme::blue);
    g.drawText ("by Eremyx", Rectangle<int> (150, 16, 140, 20), Justification::centredLeft);

    g.setColour (theme::neon);
    g.fillRect (0, 46, getWidth(), 1);

    auto section = [&] (Rectangle<int> r, const String& title, bool hot)
    {
        g.setColour (theme::panel);
        g.fillRoundedRectangle (r.toFloat(), 8.0f);
        g.setColour (hot ? theme::neon : theme::dim);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.0f, 1.2f);
        if (title.isNotEmpty())
        {
            g.setFont (Font (FontOptions (10.0f, Font::bold)));
            g.setColour (hot ? theme::neon : theme::blue);
            g.drawText (title, r.getX() + 10, r.getY() + 4, 140, 14, Justification::centredLeft);
        }
    };

    section ({ 12, 56, 160, 322 }, "TRIGGER", false);
    section ({ 182, 56, 436, 322 }, "CURVE  -  DRAW WITH MOUSE  /  DOUBLE-CLICK = RESET", false);
    section ({ 628, 56, 240, 150 }, "", false);
    section ({ 628, 214, 240, 164 }, "BASS ALIGN", true);

    g.setFont (Font (FontOptions (10.0f, Font::bold)));
    g.setColour (theme::blue);
    g.drawText ("MODE", 24, 76, 100, 14, Justification::centredLeft);
    g.drawText ("RATE", 24, 128, 100, 14, Justification::centredLeft);
    g.drawText ("CURVE PRESET", 24, 180, 120, 14, Justification::centredLeft);

    g.setFont (Font (FontOptions (9.5f)));
    g.setColour (theme::dim.brighter (0.6f));
    g.drawFittedText ("Sidechain: route your kick into this plugin's sidechain input in your DAW. "
                      "MIDI: any note-on triggers the curve.",
                      Rectangle<int> (20, 236, 144, 130), Justification::topLeft, 8);
}

void SidekickAudioProcessorEditor::resized()
{
    modeBox.setBounds   (22, 92, 140, 26);
    rateBox.setBounds   (22, 144, 140, 26);
    presetBox.setBounds (22, 196, 140, 26);
    curveEditor.setBounds (194, 78, 412, 288);

    const int kw = 76;
    mix.setBounds    (634,       60,  kw, 70);
    atk.setBounds    (634 + 80,  60,  kw, 70);
    rel.setBounds    (634 + 160, 60,  kw, 70);
    dur.setBounds    (634,       132, kw, 70);
    thresh.setBounds (634 + 80,  132, kw, 70);
    out.setBounds    (634 + 160, 132, kw, 70);

    bassBtn.setBounds (638, 234, 110, 22);
    zcBtn.setBounds   (754, 234, 52, 22);
    polBtn.setBounds  (810, 234, 52, 22);
    xover.setBounds   (634,       262, kw, 110);
    lowMix.setBounds  (634 + 80,  262, kw, 110);
    align.setBounds   (634 + 160, 262, kw, 110);
}
