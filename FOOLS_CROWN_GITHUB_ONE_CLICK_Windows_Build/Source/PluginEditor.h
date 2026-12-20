#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class FoolsCrownAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit FoolsCrownAudioProcessorEditor (FoolsCrownAudioProcessor&);
    ~FoolsCrownAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    FoolsCrownAudioProcessor& audioProcessor;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    std::array<Knob, 11> knobs;
    const std::array<const char*, 11> ids {{
        "input", "gate", "drive", "bass", "mid", "treble",
        "presence", "master", "delay", "reverb", "cab"
    }};
    const std::array<const char*, 11> names {{
        "INPUT", "NOISE GATE", "DRIVE", "BASS", "MIDDLE", "TREBLE",
        "PRESENCE", "MASTER", "DELAY", "REVERB", "CAB"
    }};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FoolsCrownAudioProcessorEditor)
};
