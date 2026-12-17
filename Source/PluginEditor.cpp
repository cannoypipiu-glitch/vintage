#include "PluginEditor.h"

VintageSamplerEditor::VintageSamplerEditor(VintageSamplerProcessor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    const auto bg = juce::Colour(0xff1f4e8c), dark = juce::Colour(0xff26272b), grey = juce::Colour(0xff9a9a9a);

    knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    knob.setRotaryParameters(juce::degreesToRadians(225.f), juce::degreesToRadians(495.f), true);
    knob.setColour(juce::Slider::rotarySliderFillColourId, dark);
    knob.setColour(juce::Slider::rotarySliderOutlineColourId, dark);
    knob.setColour(juce::Slider::thumbColourId, grey);

    for (auto* s : { &bitsS, &rateS, &lpS, &hpS })
    {
        s->setSliderStyle(juce::Slider::LinearVertical);
        s->setColour(juce::Slider::backgroundColourId, dark);
        s->setColour(juce::Slider::trackColourId, dark);
        s->setColour(juce::Slider::thumbColourId, juce::Colour(0xff3a3b40));
    }
    for (auto* s : { &knob, &bitsS, &rateS, &lpS, &hpS }) { s->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0); addAndMakeVisible(*s); }

    aKnob = std::make_unique<Att>(proc.apvts, "model", knob);
    aBits = std::make_unique<Att>(proc.apvts, "bits", bitsS);
    aRate = std::make_unique<Att>(proc.apvts, "rate", rateS);
    aLp   = std::make_unique<Att>(proc.apvts, "lp", lpS);
    aHp   = std::make_unique<Att>(proc.apvts, "hp", hpS);

    setSize(720, 360);
    startTimerHz(20);
    juce::ignoreUnused(bg);
}

void VintageSamplerEditor::resized()
{
    leftDisp  = { 20, 20, 190, 50 };
    rightDisp = { getWidth() - 210, 20, 190, 50 };
    bitsS.setBounds(40, 90, 50, 220);
    rateS.setBounds(120, 90, 50, 220);
    knob.setBounds(260, 70, 200, 200);
    lpS.setBounds(getWidth() - 170, 90, 50, 220);
    hpS.setBounds(getWidth() - 90, 90, 50, 220);
}

void VintageSamplerEditor::drawDisplay(juce::Graphics& g, juce::Rectangle<int> r, const juce::String& text)
{
    g.setColour(juce::Colour(0xff4a1414));
    g.fillRect(r);
    g.setColour(juce::Colour(0xffc0302a));
    g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 30.f, juce::Font::bold)));
    g.drawFittedText(text, r.reduced(8, 4), juce::Justification::centred, 1);
}

void VintageSamplerEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1f4e8c));

    // left display: selected sampler name
    const int m = juce::jlimit(0, 7, (int) *proc.apvts.getRawParameterValue("model"));
    drawDisplay(g, leftDisp, kModels[m].name);

    // right display: filter amount (last filter fader moved), in %
    const bool isLP = proc.lastFilter.load() == 0;
    const float v = *proc.apvts.getRawParameterValue(isLP ? "lp" : "hp");
    drawDisplay(g, rightDisp, juce::String(isLP ? "LP " : "HP ") + juce::String(juce::roundToInt(v * 100.f)));

    // labels + LEDs
    g.setColour(juce::Colours::white.withAlpha(0.6f));
    g.setFont(13.f);
    const int y = getHeight() - 38;
    g.drawText("BITS", 25, y, 80, 16, juce::Justification::centred);
    g.drawText("RATE", 105, y, 80, 16, juce::Justification::centred);
    g.drawText("LP", getWidth() - 185, y, 80, 16, juce::Justification::centred);
    g.drawText("HP", getWidth() - 105, y, 80, 16, juce::Justification::centred);
    for (int i = 0; i < 4; ++i)
    {
        const int x = i < 2 ? 65 + i * 80 : getWidth() - 145 + (i - 2) * 80;
        g.setColour(i % 2 == 0 ? juce::Colour(0xff8a1c1c) : juce::Colour(0xff3a9a1c));
        g.fillEllipse((float) x - 7, (float) getHeight() - 16, 14.f, 14.f);
    }
}
