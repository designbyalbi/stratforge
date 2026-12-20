#pragma once
#include "PluginProcessor.h"

//==============================================================================
class StratLookAndFeel : public juce::LookAndFeel_V4
{
public:
    StratLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override;
    static juce::Colour accent() { return juce::Colour (0xffff7a2f); }
};

//==============================================================================
class StratForgeEditor : public juce::AudioProcessorEditor
{
public:
    explicit StratForgeEditor (StratForgeProcessor&);
    ~StratForgeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    struct Section
    {
        juce::String title;
        std::vector<int> knobs;
        juce::ComboBox* combo = nullptr;
        juce::Label* comboLabel = nullptr;
        juce::Rectangle<int> area;
    };

    void addSection (const juce::String& title, std::vector<int> knobs,
                     juce::ComboBox* combo = nullptr, juce::Label* comboLabel = nullptr);

    StratForgeProcessor& proc;
    StratLookAndFeel laf;

    std::vector<std::unique_ptr<Knob>> knobs;     // indexed by ParamIndex (null for choice params)
    std::vector<Section> sections;

    juce::ComboBox presetBox, distBox, cabBox;
    juce::Label presetLabel, distLabel, cabLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> distAttach, cabAttach;

    juce::MidiKeyboardComponent keyboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StratForgeEditor)
};
