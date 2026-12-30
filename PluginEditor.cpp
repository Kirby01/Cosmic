#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
constexpr float artWidth = 1536.0f, artHeight = 1024.0f;
const auto ink = juce::Colour::fromRGB(53, 46, 39);
const auto paper = juce::Colour::fromRGB(224, 205, 176);
}

CosmicAudioProcessorEditor::CosmicAudioProcessorEditor(CosmicAudioProcessor& processor)
    : AudioProcessorEditor(&processor),
      artwork(juce::ImageCache::getFromMemory(BinaryData::CosmicArtwork_png,
                                                BinaryData::CosmicArtwork_pngSize)),
      amountLook(artwork, 412, 804, 70),
      diffusionLook(artwork, 742, 804, 70),
      fluxLook(artwork, 1074, 804, 70),
      outputLook(artwork, 1374, 895, 25, true)
{
    auto setup = [this](juce::Slider& slider, DialLook& look, const juce::String& name,
                        const juce::String& tip, double reset, int decimals,
                        const juce::String& suffix)
    {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                   juce::MathConstants<float>::pi * 2.75f, true);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setDoubleClickReturnValue(true, reset);
        slider.setScrollWheelEnabled(true);
        slider.setName(name);
        slider.setTitle(name);
        slider.setDescription(tip);
        slider.setTooltip(tip + " — double-click to reset.");
        slider.setNumDecimalPlacesToDisplay(decimals);
        slider.setTextValueSuffix(suffix);
        slider.setLookAndFeel(&look);
        addAndMakeVisible(slider);
    };
    setup(amount, amountLook, "Excitation", "Amount of diffusion residual added", 100, 1, "%");
    setup(diffusion, diffusionLook, "Diffusion", "Strength of each diffusion pass", 20, 1, "%");
    setup(flux, fluxLook, "Flux Limit", "Sample-difference scale for the flux limiter", 0.05, 3, "");
    setup(output, outputLook, "Output", "Final output gain", 0, 1, " dB");

    delta.setName("Delta Listen");
    delta.setTitle("Delta Listen");
    delta.setDescription("Hear only the added excitation");
    delta.setTooltip("Listen to the added signal only");
    delta.setLookAndFeel(&switchLook);
    addAndMakeVisible(delta);

    auto& state = processor.parameters;
    amountLink = std::make_unique<SliderAttachment>(state, "excitation", amount);
    diffusionLink = std::make_unique<SliderAttachment>(state, "diffusion", diffusion);
    fluxLink = std::make_unique<SliderAttachment>(state, "flux", flux);
    outputLink = std::make_unique<SliderAttachment>(state, "output", output);
    deltaLink = std::make_unique<ButtonAttachment>(state, "delta", delta);

    setResizable(true, true);
    setResizeLimits(660, 440, 1536, 1024);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio(1.5);
    setSize(960, 640);
}

CosmicAudioProcessorEditor::~CosmicAudioProcessorEditor()
{
    amount.setLookAndFeel(nullptr);
    diffusion.setLookAndFeel(nullptr);
    flux.setLookAndFeel(nullptr);
    output.setLookAndFeel(nullptr);
    delta.setLookAndFeel(nullptr);
}

void CosmicAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(paper);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    if (artwork.isValid())
        g.drawImage(artwork, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
    else
    {
        g.setColour(ink);
        g.setFont(juce::Font(44.0f));
        g.drawFittedText("COSMIC", getLocalBounds().removeFromTop(getHeight() / 3),
                         juce::Justification::centred, 1);
    }
}

void CosmicAudioProcessorEditor::resized()
{
    auto align = [this](juce::Component& c, float x, float y, float w, float h)
    {
        const float sx = getWidth() / artWidth, sy = getHeight() / artHeight;
        c.setBounds(juce::Rectangle<float>(x, y, w, h).transformedBy(
                     juce::AffineTransform::scale(sx, sy)).toNearestInt());
    };
    align(amount,    312, 704, 200, 200);
    align(diffusion, 642, 704, 200, 200);
    align(flux,      974, 704, 200, 200);
    align(output,   1330, 851,  88,  88);
    align(delta,    1335, 736,  78,  46);
}

void CosmicAudioProcessorEditor::DialLook::drawRotarySlider(
    juce::Graphics& g, int x, int y, int w, int h, float pos,
    float start, float end, juce::Slider& slider)
{
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    const float scale = juce::jmin(w, h) / (compact ? 88.0f : 200.0f);
    const float r = radius * scale;
    const float rotation = start + pos * (end - start) - juce::MathConstants<float>::twoPi;
    const auto face = juce::Rectangle<float>(cx - r, cy - r, 2 * r, 2 * r);

    // Original graphite knob artwork is the live knob face. Rotate only the
    // circular inner disc, not the embossed outer edge, background or tick marks.
    g.saveState();
    juce::Path clip;
    clip.addEllipse(face);
    g.reduceClipRegion(clip);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.addTransform(juce::AffineTransform::rotation(rotation, cx, cy));
    if (image.isValid())
        g.drawImage(image, juce::roundToInt(cx-r), juce::roundToInt(cy-r),
                    juce::roundToInt(2*r), juce::roundToInt(2*r),
                    sourceX-radius, sourceY-radius, 2*radius, 2*radius);
    else
    {
        g.setColour(paper); g.fillEllipse(face);
        g.setColour(ink); g.drawEllipse(face, 1.0f);
        g.drawLine(cx, cy-r*0.85f, cx, cy-r*0.35f, 2.0f);
    }
    g.restoreState();

    // A small, upright numeric readout remains legible while the face rotates.
    const auto value = slider.getTextFromValue(slider.getValue());
    const float fontSize = juce::jmax(8.0f, (compact ? 12.0f : 20.0f) * scale);
    const auto readout = juce::Rectangle<float>(cx-r*0.81f, cy+r*0.20f, r*1.62f, fontSize*1.35f);
    g.setColour(paper.withAlpha(0.88f));
    g.fillRoundedRectangle(readout, 2.0f);
    g.setColour(ink);
    g.setFont(juce::Font(fontSize));
    g.drawFittedText(value, readout.toNearestInt(), juce::Justification::centred, 1, 0.65f);

    if (slider.hasKeyboardFocus(false))
    {
        g.setColour(ink.withAlpha(0.65f));
        g.drawEllipse(face.expanded(2.0f), 1.0f);
    }
}

void CosmicAudioProcessorEditor::SwitchLook::drawToggleButton(
    juce::Graphics& g, juce::ToggleButton& b, bool hover, bool)
{
    const float s = b.getWidth() / 78.0f;
    const auto track = b.getLocalBounds().toFloat().withSizeKeepingCentre(65*s, 34*s);
    const auto thumbR = 14.0f*s;
    const bool on = b.getToggleState();
    g.setColour(on ? juce::Colour::fromRGB(91, 105, 77) : juce::Colour::fromRGB(118, 106, 88));
    g.fillRoundedRectangle(track, track.getHeight()/2);
    g.setColour(ink);
    g.drawRoundedRectangle(track, track.getHeight()/2, juce::jmax(0.8f, s));
    const float tx = on ? track.getRight()-thumbR-3*s : track.getX()+thumbR+3*s;
    auto knob = juce::Rectangle<float>(tx-thumbR, track.getCentreY()-thumbR, 2*thumbR, 2*thumbR);
    g.setColour(ink.withAlpha(0.4f)); g.fillEllipse(knob.translated(0, 1.5f*s));
    g.setColour(hover ? paper.brighter(0.13f) : paper); g.fillEllipse(knob);
    g.setColour(ink); g.drawEllipse(knob, juce::jmax(0.8f, s));
}
