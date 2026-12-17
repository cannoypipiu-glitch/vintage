#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

struct SamplerModel { const char* name; float bits; float rate; bool compand; float drive; };

// name, bits, sample rate, companding (mu-law), input drive
inline const SamplerModel kModels[8] = {
    { "SP1200",  12.f, 26040.f, true,  1.6f },
    { "S950",    12.f, 39375.f, false, 1.3f },
    { "MPC60",   12.f, 40000.f, true,  1.4f },
    { "SP404",   16.f, 32000.f, false, 1.5f },
    { "EMAX",    12.f, 27800.f, false, 1.3f },
    { "DR-660", 16.f, 32000.f, false, 1.2f },
    { "S612",   12.f, 32000.f, false, 1.4f },
    { "DEFAULT", 16.f, 48000.f, false, 1.0f },
};

// 4-pole OTA ladder lowpass, SSM2044 style: saturating stages + resonance feedback
struct SSM2044
{
    float s[4] {};
    float y4 = 0.f;
    void reset() { for (auto& v : s) v = 0.f; y4 = 0.f; }
    float process(float x, float g, float k)
    {
        const float G = g / (1.f + g);
        float in = std::tanh(x - k * y4);
        for (int i = 0; i < 4; ++i)
        {
            const float v = (in - s[i]) * G;
            const float y = v + s[i];
            s[i] = y + v;
            in = std::tanh(y);
        }
        y4 = in;
        return in;
    }
};

class VintageSamplerProcessor : public juce::AudioProcessor,
                                private juce::AudioProcessorValueTreeState::Listener,
                                private juce::AsyncUpdater
{
public:
    VintageSamplerProcessor();
    ~VintageSamplerProcessor() override;

    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Vintage Sampler"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> lastFilter { 0 }; // 0 = LP, 1 = HP (last one moved, shown on right display)

private:
    void parameterChanged(const juce::String&, float) override;
    void handleAsyncUpdate() override;

    int appliedModel = 7;
    double sr = 44100.0;
    float phase[2] {}, held[2] {};
    SSM2044 lp[2];
    float hpState[2] {};
};
