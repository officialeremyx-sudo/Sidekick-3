#pragma once
#include "PluginProcessor.h"

namespace theme
{
    const juce::Colour bg      (0xff070b17);
    const juce::Colour bgDeep  (0xff050813);
    const juce::Colour panel   (0xff0d1428);
    const juce::Colour grid    (0xff12254a);
    const juce::Colour dim     (0xff0b4a7a);
    const juce::Colour neon    (0xff00d1ff);
    const juce::Colour blue    (0xff3d7bff);
    const juce::Colour text    (0xffb8e6ff);
}

struct NeonLookAndFeel : public juce::LookAndFeel_V4
{
    NeonLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool, int, int, int, int, juce::ComboBox&) override;
};

class CurveEditor : public juce::Component, private juce::Timer
{
public:
    explicit CurveEditor (SidekickAudioProcessor& p);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    void timerCallback() override { repaint(); }
    void drawAt (juce::Point<float>);
    SidekickAudioProcessor& proc;
    int lastIdx = -1;
    float lastVal = 1.0f;
};

struct Knob : public juce::Component
{
    Knob (juce::AudioProcessorValueTreeState&, const juce::String& id, const juce::String& title, const juce::String& suffix);
    void resized() override;
    juce::Label name;
    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class SidekickAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SidekickAudioProcessorEditor (SidekickAudioProcessor&);
    ~SidekickAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    SidekickAudioProcessor& proc;
    NeonLookAndFeel laf;
    CurveEditor curveEditor;

    juce::ComboBox modeBox, rateBox, presetBox;
    juce::TextButton bassBtn { "BASS ALIGN" }, zcBtn { "ZERO-X" }, polBtn { "POL +/-" };
    Knob mix, atk, rel, dur, thresh, out, xover, lowMix, align;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt, rateAtt, presetAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bassAtt, zcAtt, polAtt;

    void setupCombo (juce::ComboBox&, const juce::String& paramId);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SidekickAudioProcessorEditor)
};
