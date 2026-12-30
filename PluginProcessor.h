#pragma once
#include <JuceHeader.h>
#include "CosmicDSP.h"

class CosmicAudioProcessor final : public juce::AudioProcessor
{
public:
    CosmicAudioProcessor();
    ~CosmicAudioProcessor() override = default;

    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock(juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Cosmic"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return getSampleRate() > 0.0 ? 12.0 / getSampleRate() : 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    template<typename Sample> void render(juce::AudioBuffer<Sample>&);
    cosmic::DSP dsp;
    std::atomic<float>* diffusion = nullptr;
    std::atomic<float>* fluxLimit = nullptr;
    std::atomic<float>* excitation = nullptr;
    std::atomic<float>* delta = nullptr;
    std::atomic<float>* output = nullptr;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CosmicAudioProcessor)
};
