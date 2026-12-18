#pragma once
#include <JuceHeader.h>

class AbyssVoice final : public juce::SynthesiserVoice
{
public:
    explicit AbyssVoice(juce::AudioProcessorValueTreeState& state);
    bool canPlaySound(juce::SynthesiserSound* sound) override;
    void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override;
    void stopNote(float velocity, bool allowTailOff) override;
    void pitchWheelMoved(int) override {}
    void controllerMoved(int, int) override {}
    void renderNextBlock(juce::AudioBuffer<float>&, int startSample, int numSamples) override;

private:
    float oscillator(int shape, double phase, float detune) const;
    juce::AudioProcessorValueTreeState& apvts;
    juce::ADSR ampEnv;
    juce::ADSR::Parameters envParams;
    double phaseA = 0.0, phaseB = 0.0, phaseC = 0.0, subPhase = 0.0, lfoPhase = 0.0;
    float currentLevel = 0.0f;
    float velocityLevel = 0.0f;
    juce::Random random;
};

class AbyssSound final : public juce::SynthesiserSound
{
public:
    bool appliesToNote(int) override { return true; }
    bool appliesToChannel(int) override { return true; }
};

class AbyssAudioProcessor final : public juce::AudioProcessor
{
public:
    AbyssAudioProcessor();
    ~AbyssAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ABYSS"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double get tailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::Synthesiser synth;
    juce::dsp::StateVariableTPTFilter<float> filterL, filterR;
    juce::Reverb reverb;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delay { 192000 };
    juce::AudioBuffer<float> synthBuffer;
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AbyssAudioProcessor)
};
