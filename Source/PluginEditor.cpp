#include "PluginEditor.h"

AbyssAudioProcessorEditor::AbyssAudioProcessorEditor(AbyssAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 590);
    title.setText("ABYSS", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(38.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff1eeee));
    addAndMakeVisible(title);
    subtitle.setText("EXTREME SOUND ENGINE  /  ATMOSPHERIC SERIES  0.1", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xffb66b72));
    addAndMakeVisible(subtitle);

    setupSlider(oscA, 0, "OSC A LEVEL", "MIX_A");
    setupSlider(oscB, 1, "OSC B LEVEL", "MIX_B");
    setupSlider(oscC, 2, "OSC C LEVEL", "MIX_C");
    setupSlider(detune, 3, "DETUNE", "DETUNE");
    setupSlider(sub, 4, "SUB", "SUB");
    setupSlider(texture, 5, "NOISE TEXTURE", "TEXTURE");
    setupSlider(attack, 6, "ATTACK", "ATTACK");
    setupSlider(decay, 7, "DECAY", "DECAY");
    setupSlider(sustain, 8, "SUSTAIN", "SUSTAIN");
    setupSlider(release, 9, "RELEASE", "RELEASE");
    setupSlider(cutoff, 10, "FILTER CUTOFF", "CUTOFF");
    setupSlider(resonance, 11, "RESONANCE", "RESONANCE");
    setupSlider(reverb, 12, "DARK REVERB", "REVERB");
    setupSlider(delay, 13, "DELAY", "DELAY");
    setupSlider(lfoRate, 14, "LFO RATE", "LFO_RATE");
    setupSlider(lfoDepth, 15, "LFO DEPTH", "LFO_DEPTH");

    auto setupCombo = [this](juce::ComboBox& box, const juce::String& id)
    {
        box.addItemList({"SINE", "SAW", "TRIANGLE", "PULSE"}, 1);
        box.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff171719));
        box.setColour(juce::ComboBox::textColourId, juce::Colour(0xffeeeeee));
        box.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff623038));
        addAndMakeVisible(box); attach(box, id);
    };
    setupCombo(waveA, "WAVE_A"); setupCombo(waveB, "WAVE_B"); setupCombo(waveC, "WAVE_C");
}

void AbyssAudioProcessorEditor::setupSlider(juce::Slider& s, int index, const juce::String& name, const juce::String& id)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 66, 18);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffa43d4b));
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff343438));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe6b9bd));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffdddddd));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff343438));
    labels[index].setText(name, juce::dontSendNotification);
    labels[index].setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    labels[index].setJustificationType(juce::Justification::centred);
    labels[index].setColour(juce::Label::textColourId, juce::Colour(0xffc9bfc0));
    addAndMakeVisible(labels[index]); addAndMakeVisible(s); attach(s, id);
}

void AbyssAudioProcessorEditor::attach(juce::Slider& s, const juce::String& id)
{ sliderAttachments.push_back(std::make_unique<SliderAttachment>(processor.apvts, id, s)); }
void AbyssAudioProcessorEditor::attach(juce::ComboBox& c, const juce::String& id)
{ comboAttachments.push_back(std::make_unique<ComboAttachment>(processor.apvts, id, c)); }

void AbyssAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0b0b0d));
    g.setColour(juce::Colour(0xff7d2935)); g.fillRect(0, 0, getWidth(), 3);
    g.setColour(juce::Colour(0xff17171b)); g.fillRoundedRectangle(18.0f, 92.0f, 864.0f, 205.0f, 8.0f);
    g.fillRoundedRectangle(18.0f, 310.0f, 864.0f, 112.0f, 8.0f);
    g.fillRoundedRectangle(18.0f, 435.0f, 864.0f, 138.0f, 8.0f);
    g.setColour(juce::Colour(0xffa43d4b));
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("01  /  OSCILLATOR MATRIX", 32, 100, 260, 18, juce::Justification::left);
    g.drawText("02  /  ENVELOPE", 32, 318, 200, 18, juce::Justification::left);
    g.drawText("03  /  SPACE & MOVEMENT", 32, 443, 260, 18, juce::Justification::left);
    g.setColour(juce::Colour(0xff303035));
    g.drawHorizontalLine(292, 30.0f, 870.0f);
}

void AbyssAudioProcessorEditor::resized()
{
    title.setBounds(28, 12, 240, 48); subtitle.setBounds(31, 59, 420, 20);
    const int x0 = 36, gap = 106, y1 = 130;
    juce::Slider* osc[] = {&oscA, &oscB, &oscC, &detune, &sub, &texture};
    for (int i = 0; i < 6; ++i) { labels[i].setBounds(x0 + i * gap, y1, 94, 18); osc[i]->setBounds(x0 + i * gap, y1 + 17, 94, 112); }
    waveA.setBounds(49, 265, 76, 22); waveB.setBounds(155, 265, 76, 22); waveC.setBounds(261, 265, 76, 22);
    juce::Slider* env[] = {&attack, &decay, &sustain, &release};
    for (int i = 0; i < 4; ++i) { labels[6+i].setBounds(150 + i * 160, 338, 120, 16); env[i]->setBounds(150 + i * 160, 351, 120, 67); }
    juce::Slider* fx[] = {&cutoff, &resonance, &reverb, &delay, &lfoRate, &lfoDepth};
    for (int i = 0; i < 6; ++i) { labels[10+i].setBounds(36 + i * 140, 463, 120, 16); fx[i]->setBounds(36 + i * 140, 478, 120, 86); }
}
