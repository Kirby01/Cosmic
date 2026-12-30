#pragma once
#include "PluginProcessor.h"

class CosmicAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit CosmicAudioProcessorEditor(CosmicAudioProcessor&);
    ~CosmicAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    struct DialLook final : juce::LookAndFeel_V4
    {
        DialLook(const juce::Image& i, int x, int y, int r, bool small = false)
            : image(i), sourceX(x), sourceY(y), radius(r), compact(small) {}
        void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h,
                              float position, float start, float end, juce::Slider&) override;
        juce::Image image;
        int sourceX, sourceY, radius;
        bool compact;
    };
    struct SwitchLook final : juce::LookAndFeel_V4
    {
        void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    };

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    juce::Image artwork;
    DialLook amountLook, diffusionLook, fluxLook, outputLook;
    SwitchLook switchLook;
    juce::Slider amount, diffusion, flux, output;
    juce::ToggleButton delta;
    std::unique_ptr<SliderAttachment> amountLink, diffusionLink, fluxLink, outputLink;
    std::unique_ptr<ButtonAttachment> deltaLink;
    juce::TooltipWindow tooltips{this, 650};
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CosmicAudioProcessorEditor)
};
