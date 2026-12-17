#pragma once
#include "PluginProcessor.h"

class VintageSamplerEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VintageSamplerEditor(VintageSamplerProcessor&);
    ~VintageSamplerEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override { repaint(leftDisp.getUnion(rightDisp)); }
    void drawDisplay(juce::Graphics&, juce::Rectangle<int>, const juce::String&);

    VintageSamplerProcessor& proc;
    juce::Slider knob, bitsS, rateS, lpS, hpS;
    using Att = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Att> aKnob, aBits, aRate, aLp, aHp;
    juce::Rectangle<int> leftDisp, rightDisp;
};
