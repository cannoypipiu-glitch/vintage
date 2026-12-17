#include "PluginProcessor.h"
#include "PluginEditor.h"

static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    l.add(std::make_unique<AudioParameterInt>(ParameterID{ "model", 1 }, "Sampler", 0, 7, 7));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{ "bits", 1 }, "Bits",
          NormalisableRange<float>(4.f, 16.f, 0.01f), 16.f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{ "rate", 1 }, "Sample Rate",
          NormalisableRange<float>(4000.f, 48000.f, 1.f, 0.5f), 48000.f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{ "lp", 1 }, "Low Pass",
          NormalisableRange<float>(0.f, 1.f, 0.001f), 1.f));
    l.add(std::make_unique<AudioParameterFloat>(ParameterID{ "hp", 1 }, "High Pass",
          NormalisableRange<float>(0.f, 1.f, 0.001f), 0.f));
    return l;
}

VintageSamplerProcessor::VintageSamplerProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", makeLayout())
{
    for (auto id : { "model", "lp", "hp" }) apvts.addParameterListener(id, this);
}

VintageSamplerProcessor::~VintageSamplerProcessor()
{
    for (auto id : { "model", "lp", "hp" }) apvts.removeParameterListener(id, this);
    cancelPendingUpdate();
}

void VintageSamplerProcessor::parameterChanged(const juce::String& id, float)
{
    if (id == "model") triggerAsyncUpdate();
    else if (id == "lp") lastFilter = 0;
    else if (id == "hp") lastFilter = 1;
}

// Knob turned: load the model's bits / sample rate preset into the faders
void VintageSamplerProcessor::handleAsyncUpdate()
{
    const int m = juce::jlimit(0, 7, (int) *apvts.getRawParameterValue("model"));
    if (m == appliedModel) return;
    appliedModel = m;
    auto setP = [this](const char* id, float v) {
        auto* p = apvts.getParameter(id);
        p->setValueNotifyingHost(p->convertTo0to1(v));
    };
    setP("bits", kModels[m].bits);
    setP("rate", kModels[m].rate);
}

void VintageSamplerProcessor::prepareToPlay(double sampleRate, int)
{
    sr = sampleRate;
    for (int c = 0; c < 2; ++c) { phase[c] = 1.f; held[c] = 0.f; lp[c].reset(); hpState[c] = 0.f; }
}

bool VintageSamplerProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == l.getMainInputChannelSet()
        && (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
         || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono());
}

void VintageSamplerProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const auto& M = kModels[juce::jlimit(0, 7, (int) *apvts.getRawParameterValue("model"))];
    const float bits = *apvts.getRawParameterValue("bits");
    const float rate = *apvts.getRawParameterValue("rate");
    const float lpV  = *apvts.getRawParameterValue("lp");
    const float hpV  = *apvts.getRawParameterValue("hp");

    const float lpHz = juce::jmin(40.f * std::pow(500.f, lpV), (float) sr * 0.45f); // 40 Hz .. 20 kHz
    const float hpHz = 20.f * std::pow(100.f, hpV);                                // 20 Hz .. 2 kHz
    const float gLP  = std::tan(juce::MathConstants<float>::pi * lpHz / (float) sr);
    const float gHP  = std::tan(juce::MathConstants<float>::pi * hpHz / (float) sr);
    const float GHP  = gHP / (1.f + gHP);
    const float reso = 0.35f; // SSM2044-ish mild resonance

    const float levels = std::pow(2.f, bits) * 0.5f;
    const float inc = rate / (float) sr;
    const float norm = std::tanh(M.drive);
    constexpr float mu = 255.f;
    const float lnMu = std::log1p(mu);

    for (int ch = 0; ch < juce::jmin(2, buf.getNumChannels()); ++ch)
    {
        auto* d = buf.getWritePointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            float x = d[i];

            // sample-rate reduction (zero-order hold, no anti-alias = vintage aliasing)
            phase[ch] += inc;
            if (phase[ch] >= 1.f)
            {
                phase[ch] -= std::floor(phase[ch]);
                float s = (M.drive > 1.f) ? std::tanh(x * M.drive) / norm : x;
                s = juce::jlimit(-1.f, 1.f, s);
                if (M.compand) // mu-law companding (SP1200 / MPC60 grit)
                    s = (s < 0.f ? -1.f : 1.f) * std::log1p(mu * std::abs(s)) / lnMu;
                s = std::round(s * levels) / levels; // bit depth
                if (M.compand)
                    s = (s < 0.f ? -1.f : 1.f) * (std::exp(std::abs(s) * lnMu) - 1.f) / mu;
                held[ch] = s;
            }
            float y = held[ch];

            // low pass (SSM2044 style)
            y = lp[ch].process(y, gLP, reso);

            // high pass (one-pole)
            const float v = (y - hpState[ch]) * GHP;
            const float low = v + hpState[ch];
            hpState[ch] = low + v;
            d[i] = y - low;
        }
    }
}

juce::AudioProcessorEditor* VintageSamplerProcessor::createEditor() { return new VintageSamplerEditor(*this); }

void VintageSamplerProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, dest);
}

void VintageSamplerProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            appliedModel = juce::jlimit(0, 7, (int) *apvts.getRawParameterValue("model")); // don't overwrite saved faders
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VintageSamplerProcessor(); }
