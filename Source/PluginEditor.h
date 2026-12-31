#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class TonebenchLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TonebenchLookAndFeel();
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider& slider) override;
};

struct KnobControl
{
    const char* paramId;
    const char* labelText;
    const char* unitText;
    float step;
    juce::Label nameLabel;
    juce::Slider slider;
    juce::TextButton minusButton { "-" };
    juce::TextButton plusButton { "+" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class TonebenchAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit TonebenchAudioProcessorEditor (TonebenchAudioProcessor&);
    ~TonebenchAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    TonebenchAudioProcessor& audioProcessor;
    TonebenchLookAndFeel lookAndFeel;

    juce::ComboBox presetBox;
    std::array<KnobControl, 12> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonebenchAudioProcessorEditor)
};
