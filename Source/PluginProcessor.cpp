#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    float getParam(juce::AudioProcessorValueTreeState& s, const char* id)
    {
        if (auto* p = s.getRawParameterValue(id)) return p->load();
        return 0.0f;
    }
}

AbyssVoice::AbyssVoice(juce::AudioProcessorValueTreeState& state) : apvts(state) {}
bool AbyssVoice::canPlaySound(juce::SynthesiserSound* sound) { return dynamic_cast<AbyssSound*>(sound) != nullptr; }

void AbyssVoice::startNote(int midiNote, float velocity, juce::SynthesiserSound*, int)
{
    currentLevel = juce::MidiMessage::getMidiNoteInHertz(midiNote);
    velocityLevel = velocity;
    phaseA = phaseB = phaseC = subPhase = lfoPhase = 0.0;
    envParams.attack = getParam(apvts, "ATTACK");
    envParams.decay = getParam(apvts, "DECAY");
    envParams.sustain = getParam(apvts, "SUSTAIN");
    envParams.release = getParam(apvts, "RELEASE");
    ampEnv.setSampleRate(getSampleRate());
    ampEnv.setParameters(envParams);
    ampEnv.noteOn();
}

void AbyssVoice::stopNote(float, bool allowTailOff)
{
    if (allowTailOff) ampEnv.noteOff();
    else { ampEnv.reset(); clearCurrentNote(); }
}

float AbyssVoice::oscillator(int shape, double phase, float) const
{
    const auto p = static_cast<float>(phase);
    switch (shape)
    {
        case 1: return 2.0f * p - 1.0f; // saw
        case 2: return 1.0f - 4.0f * std::abs(p - 0.5f); // triangle
        case 3: return p < 0.5f ? 1.0f : -1.0f; // pulse
        default: return std::sin(twoPi * p);
    }
}

void AbyssVoice::renderNextBlock(juce::AudioBuffer<float>& output, int start, int count)
{
    if (! isVoiceActive()) return;
    const auto sr = getSampleRate();
    if (sr <= 0.0) return;
    const float shapeA = getParam(apvts, "WAVE_A");
    const float shapeB = getParam(apvts, "WAVE_B");
    const float shapeC = getParam(apvts, "WAVE_C");
    const float mixA = getParam(apvts, "MIX_A");
    const float mixB = getParam(apvts, "MIX_B");
    const float mixC = getParam(apvts, "MIX_C");
    const float detune = getParam(apvts, "DETUNE");
    const float sub = getParam(apvts, "SUB");
    const float texture = getParam(apvts, "TEXTURE");
    const float lfoRate = getParam(apvts, "LFO_RATE");
    const float lfoDepth = getParam(apvts, "LFO_DEPTH");
    const float baseFreq = currentLevel;
    const float panOffset = 0.17f;

    for (int i = 0; i < count; ++i)
    {
        const float env = ampEnv.getNextSample();
        if (! ampEnv.isActive()) { clearCurrentNote(); break; }
        const float lfo = std::sin(twoPi * static_cast<float>(lfoPhase));
        lfoPhase += static_cast<double>(lfoRate) / sr;
        lfoPhase -= std::floor(lfoPhase);
        const float mod = 1.0f + lfo * lfoDepth * 0.025f;
        const double incA = (baseFreq * mod) / sr;
        const double incB = (baseFreq * std::pow(2.0, detune / 1200.0)) / sr;
        const double incC = (baseFreq * std::pow(2.0, -detune / 1200.0)) / sr;
        const double incSub = (baseFreq * 0.5) / sr;
        const float a = oscillator(static_cast<int>(shapeA), phaseA, 0.0f) * mixA;
        const float b = oscillator(static_cast<int>(shapeB), phaseB, 0.0f) * mixB;
        const float c = oscillator(static_cast<int>(shapeC), phaseC, 0.0f) * mixC;
        const float subTone = std::sin(twoPi * static_cast<float>(subPhase)) * sub;
        const float noise = (random.nextFloat() * 2.0f - 1.0f) * texture;
        const float sample = (a + b + c + subTone + noise) * env * velocityLevel * 0.18f;
        const int pos = start + i;
        if (output.getNumChannels() > 0) output.addSample(0, pos, sample * (1.0f - panOffset));
        if (output.getNumChannels() > 1) output.addSample(1, pos, sample * (1.0f + panOffset));
        phaseA += incA; phaseB += incB; phaseC += incC; subPhase += incSub;
        phaseA -= std::floor(phaseA); phaseB -= std::floor(phaseB);
        phaseC -= std::floor(phaseC); subPhase -= std::floor(subPhase);
    }
}

AbyssAudioProcessor::AbyssAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "ABYSS_STATE", createParameterLayout())
{
    synth.setNoteStealingEnabled(true);
    for (int i = 0; i < 16; ++i) synth.addVoice(new AbyssVoice(apvts));
    synth.addSound(new AbyssSound());
}

juce::AudioProcessorValueTreeState::ParameterLayout AbyssAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto addFloat = [&p](const char* id, const char* name, NormalisableRange<float> range, float def)
    { p.push_back(std::make_unique<AudioParameterFloat>(ParameterID{id, 1}, name, range, def)); };
    auto addChoice = [&p](const char* id, const char* name, StringArray choices, int def)
    { p.push_back(std::make_unique<AudioParameterChoice>(ParameterID{id, 1}, name, choices, def)); };
    addChoice("WAVE_A", "Osc A Wave", {"Sine", "Saw", "Triangle", "Pulse"}, 0);
    addChoice("WAVE_B", "Osc B Wave", {"Sine", "Saw", "Triangle", "Pulse"}, 1);
    addChoice("WAVE_C", "Osc C Wave", {"Sine", "Saw", "Triangle", "Pulse"}, 2);
    addFloat("MIX_A", "Osc A", {0.0f, 1.0f}, 0.65f);
    addFloat("MIX_B", "Osc B", {0.0f, 1.0f}, 0.25f);
    addFloat("MIX_C", "Osc C", {0.0f, 1.0f}, 0.15f);
    addFloat("DETUNE", "Detune", {0.0f, 35.0f}, 9.0f);
    addFloat("SUB", "Sub", {0.0f, 1.0f}, 0.35f);
    addFloat("TEXTURE", "Noise Texture", {0.0f, 0.35f}, 0.025f);
    addFloat("ATTACK", "Attack", {0.005f, 8.0f}, 1.2f);
    addFloat("DECAY", "Decay", {0.05f, 8.0f}, 2.8f);
    addFloat("SUSTAIN", "Sustain", {0.0f, 1.0f}, 0.72f);
    addFloat("RELEASE", "Release", {0.05f, 12.0f}, 4.5f);
    addFloat("CUTOFF", "Filter Cutoff", {80.0f, 18000.0f, 0.0f, 0.35f}, 4200.0f);
    addFloat("RESONANCE", "Resonance", {0.1f, 1.0f}, 0.25f);
    addFloat("REVERB", "Dark Reverb", {0.0f, 1.0f}, 0.55f);
    addFloat("DELAY", "Delay", {0.0f, 1.0f}, 0.18f);
    addFloat("LFO_RATE", "LFO Rate", {0.02f, 8.0f}, 0.12f);
    addFloat("LFO_DEPTH", "LFO Depth", {0.0f, 1.0f}, 0.35f);
    return AudioProcessorValueTreeState::ParameterLayout(p.begin(), p.end());
}

void AbyssAudioProcessor::prepareToPlay(double sr, int block)
{
    currentSampleRate = sr;
    synth.setCurrentPlaybackSampleRate(sr);
    synthBuffer.setSize(2, block);
    juce::dsp::ProcessSpec spec { sr, static_cast<juce::uint32>(block), 2 };
    filterL.prepare(spec); filterR.prepare(spec);
    filterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    delay.prepare(spec);
    chorus.prepare(spec);
    chorus.setRate(0.08f);
    chorus.setDepth(0.28f);
    chorus.setCentreDelay(24.0f);
    chorus.setFeedback(0.08f);
    chorus.setMix(0.18f);
    delay.setMaximumDelayInSamples(static_cast<int>(sr * 1.5));
    delay.setDelay(static_cast<float>(sr * 0.42));
    reverb.reset();
}

void AbyssAudioProcessor::releaseResources() {}
bool AbyssAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void AbyssAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    synth.renderNextBlock(buffer, midi, 0, buffer.getNumSamples());
    const float cutoff = getParam(apvts, "CUTOFF");
    const float resonance = getParam(apvts, "RESONANCE");
    filterL.setCutoffFrequency(cutoff); filterR.setCutoffFrequency(cutoff);
    filterL.setResonance(resonance); filterR.setResonance(resonance);
    const float rev = getParam(apvts, "REVERB");
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.92f; rp.damping = 0.72f; rp.wetLevel = rev * 0.55f;
    rp.dryLevel = 1.0f - rev * 0.22f; rp.width = 1.0f;
    reverb.setParameters(rp);
    const float delayMix = getParam(apvts, "DELAY");
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        float l = filterL.processSample(0, buffer.getSample(0, i));
        float r = filterR.processSample(0, buffer.getSample(1, i));
        const float dl = delay.popSample(0), dr = delay.popSample(1);
        delay.pushSample(0, l + dl * 0.48f);
        delay.pushSample(1, r + dr * 0.48f);
        buffer.setSample(0, i, l + dl * delayMix * 0.55f);
        buffer.setSample(1, i, r + dr * delayMix * 0.55f);
    }
    reverb.processStereo(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples());
    juce::dsp::AudioBlock<float> block(buffer);
    chorus.process(juce::dsp::ProcessContextReplacing<float>(block));
}

juce::AudioProcessorEditor* AbyssAudioProcessor::createEditor() { return new AbyssAudioProcessorEditor(*this); }
void AbyssAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}
void AbyssAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(apvts.state.getType())) apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AbyssAudioProcessor(); }
