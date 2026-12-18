#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class AbyssAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit AbyssAudioProcessorEditor(AbyssAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    AbyssAudioProcessor& processor;
    juce::Label title, subtitle;
    juce::Slider oscA, oscB, oscC, detune, sub, texture;
    juce::Slider attack, decay, sustain, release;
    juce::Slider cutoff, resonance, reverb, delay, lfoRate, lfoDepth;
    juce::ComboBox waveA, waveB, waveC;
    juce::Label labels[18];
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ComboAttachment>> comboAttachments;
    void setupSlider(juce::Slider&, int labelIndex, const juce::String&, const juce::String&);
    void attach(juce::Slider&, const juce::String&);
    void attach(juce::ComboBox&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AbyssAudioProcessorEditor)
};
