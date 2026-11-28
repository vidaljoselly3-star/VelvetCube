#pragma once

#include <JuceHeader.h>
#include <functional>
#include <memory>
#include "PluginProcessor.h"

//==============================================================================
class VelvetLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VelvetLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool isDown, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
};

//==============================================================================
class LevelMeter : public juce::Component, private juce::Timer
{
public:
    LevelMeter (const juce::String& title, std::atomic<float>& source);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { repaint(); }
    juce::String title;
    std::atomic<float>& src;
    float shown = 0.0f;
};

//==============================================================================
class EchoDisplay : public juce::Component, private juce::Timer
{
public:
    explicit EchoDisplay (VelvetCubeAudioProcessor& p);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override { repaint(); }
    VelvetCubeAudioProcessor& proc;
};

//==============================================================================
class VelvetKnob : public juce::Component
{
public:
    explicit VelvetKnob (const juce::String& title);
    void resized() override;
    void refresh();

    juce::Slider slider;
    std::function<juce::String()> subText;

private:
    juce::Label nameLabel, subLabel, valueLabel;
};

//==============================================================================
class VelvetCubeAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VelvetCubeAudioProcessorEditor (VelvetCubeAudioProcessor&);
    ~VelvetCubeAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void rebuildTimeAttachment (bool sync);

    using SliderAtt = juce::SliderParameterAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    VelvetCubeAudioProcessor& proc;
    VelvetLookAndFeel laf;

    LevelMeter meterIn, meterOut;
    EchoDisplay echo;
    juce::ComboBox presetBox;

    VelvetKnob kTime, kFb, kMix, kAge, kWow, kLow, kHigh;
    juce::ToggleButton bSync, bPing, bLofi, bBypass;

    std::unique_ptr<SliderAtt> aTime, aFb, aMix, aAge, aWow, aLow, aHigh;
    std::unique_ptr<ButtonAtt> aSync, aPing, aLofi, aBypass;

    bool lastSync = false;
    juce::Rectangle<int> cardBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetCubeAudioProcessorEditor)
};
