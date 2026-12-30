#include "PluginProcessor.h"
#include "PluginEditor.h"

CosmicAudioProcessor::CosmicAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "COSMIC_STATE", createLayout())
{
    diffusion = parameters.getRawParameterValue("diffusion");
    fluxLimit = parameters.getRawParameterValue("flux");
    excitation = parameters.getRawParameterValue("excitation");
    delta = parameters.getRawParameterValue("delta");
    output = parameters.getRawParameterValue("output");
    setLatencySamples(cosmic::DSP::passes);
}

juce::AudioProcessorValueTreeState::ParameterLayout CosmicAudioProcessor::createLayout()
{
    using P = juce::AudioParameterFloat;
    using ID = juce::ParameterID;
    using R = juce::NormalisableRange<float>;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<P>(ID{"diffusion", 1}, "Diffusion", R{0.0f, 100.0f, 0.1f}, 20.0f));
    p.add(std::make_unique<P>(ID{"flux", 1}, "Flux Limit", R{0.001f, 0.5f, 0.001f}, 0.05f));
    p.add(std::make_unique<P>(ID{"excitation", 1}, "Excitation", R{0.0f, 400.0f, 0.1f}, 100.0f));
    p.add(std::make_unique<juce::AudioParameterBool>(ID{"delta", 1}, "Delta Listen", false));
    p.add(std::make_unique<P>(ID{"output", 1}, "Output", R{-18.0f, 18.0f, 0.1f}, 0.0f));
    return p;
}

void CosmicAudioProcessor::prepareToPlay(double, int)
{
    reset();
    setLatencySamples(cosmic::DSP::passes);
}

void CosmicAudioProcessor::reset() { dsp.reset(); }

bool CosmicAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
            && layouts.getMainInputChannelSet() == out;
}

template<typename Sample>
void CosmicAudioProcessor::render(juce::AudioBuffer<Sample>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    // JUCE delivers parameter values at block boundaries. No extra smoothing,
    // clipping, filtering or oversampling is applied.
    dsp.setSettings({static_cast<double>(diffusion->load()),
                     static_cast<double>(fluxLimit->load()),
                     static_cast<double>(excitation->load()),
                     delta->load() >= 0.5f,
                     static_cast<double>(output->load())});
    const int channels = juce::jmin(2, getTotalNumInputChannels(), buffer.getNumChannels());
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* samples = buffer.getWritePointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            samples[i] = static_cast<Sample>(dsp.process(static_cast<double>(samples[i]), ch));
    }
    for (int ch = channels; ch < buffer.getNumChannels(); ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());
}

void CosmicAudioProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&) { render(b); }
void CosmicAudioProcessor::processBlock(juce::AudioBuffer<double>& b, juce::MidiBuffer&) { render(b); }

void CosmicAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary(*xml, destination);
}

void CosmicAudioProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* CosmicAudioProcessor::createEditor()
{
    return new CosmicAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CosmicAudioProcessor(); }
