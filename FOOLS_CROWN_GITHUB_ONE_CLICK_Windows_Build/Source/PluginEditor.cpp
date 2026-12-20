#include "PluginEditor.h"

namespace
{
    const juce::Colour bg       { 0xff09090d };
    const juce::Colour panel    { 0xff17151f };
    const juce::Colour steel    { 0xff777985 };
    const juce::Colour violet  { 0xff9b68d8 };
    const juce::Colour pale     { 0xffe6e1eb };
}

FoolsCrownAudioProcessorEditor::FoolsCrownAudioProcessorEditor (FoolsCrownAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setSize (1040, 650);

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 20);
        k.slider.setColour (juce::Slider::rotarySliderFillColourId, violet);
        k.slider.setColour (juce::Slider::rotarySliderOutlineColourId, steel);
        k.slider.setColour (juce::Slider::thumbColourId, pale);
        k.slider.setColour (juce::Slider::textBoxTextColourId, pale);
        k.slider.setColour (juce::Slider::textBoxBackgroundColourId, panel);
        k.slider.setColour (juce::Slider::textBoxOutlineColourId, steel.withAlpha (0.35f));
        addAndMakeVisible (k.slider);

        k.label.setText (names[i], juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        k.label.setColour (juce::Label::textColourId, pale);
        k.label.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        addAndMakeVisible (k.label);

        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
            (audioProcessor.parameters, ids[i], k.slider);
    }
}

void FoolsCrownAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto bounds = getLocalBounds();

    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff24202e), 0, 0,
        juce::Colour (0xff09090d), 0, (float) getHeight(), false));
    g.fillRect (bounds);

    g.setColour (steel.withAlpha (0.65f));
    g.drawRect (bounds.reduced (8), 2);

    auto header = bounds.removeFromTop (112).reduced (22, 12);
    g.setColour (panel);
    g.fillRoundedRectangle (header.toFloat(), 10.0f);
    g.setColour (violet.withAlpha (0.8f));
    g.drawRoundedRectangle (header.toFloat(), 10.0f, 1.5f);

    g.setColour (pale);
    g.setFont (juce::Font (juce::FontOptions (34.0f, juce::Font::bold)));
    g.drawText ("FOOL'S CROWN", header.removeFromTop (48), juce::Justification::centred, false);
    g.setColour (violet);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText ("THE FOOL AMP   //   GUITAR AMPLIFIER & EFFECTS", header, juce::Justification::centred, false);

    auto amp = juce::Rectangle<float> (28.0f, 142.0f, (float) getWidth() - 56.0f, 104.0f);
    g.setColour (juce::Colour (0xff111116));
    g.fillRoundedRectangle (amp, 8.0f);
    g.setColour (steel);
    g.drawRoundedRectangle (amp, 8.0f, 2.0f);

    g.setColour (juce::Colour (0xff2b2634));
    g.fillRoundedRectangle (amp.reduced (9.0f), 5.0f);
    g.setColour (violet.withAlpha (0.75f));
    g.drawLine (amp.getX() + 18.0f, amp.getBottom() - 12.0f,
                amp.getRight() - 18.0f, amp.getBottom() - 12.0f, 2.0f);

    g.setColour (juce::Colour (0xffd18a58));
    for (int i = 0; i < 5; ++i)
    {
        const float x = amp.getX() + 100.0f + i * 175.0f;
        g.fillEllipse (x, amp.getY() + 18.0f, 13.0f, 30.0f);
        g.setColour (juce::Colour (0xffffbd78).withAlpha (0.18f));
        g.fillEllipse (x - 6.0f, amp.getY() + 12.0f, 25.0f, 42.0f);
        g.setColour (juce::Colour (0xffd18a58));
    }

    g.setColour (pale);
    g.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
    g.drawText ("THE FOOL", amp.reduced (18.0f).toNearestInt(), juce::Justification::centred, false);

    g.setColour (steel.withAlpha (0.4f));
    g.drawLine (22.0f, 266.0f, (float) getWidth() - 22.0f, 266.0f, 1.0f);

    g.setColour (violet);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText ("SIGNAL CHAIN  /  SHAPE YOUR SOUND", 28, 273, getWidth() - 56, 22,
                juce::Justification::centredLeft, false);

    g.setColour (pale.withAlpha (0.5f));
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("DESIGNED FOR LOUD IDEAS  •  FOOLS CROWN AUDIO  •  BUILD 0.1",
                20, getHeight() - 24, getWidth() - 40, 14, juce::Justification::centred, false);
}

void FoolsCrownAudioProcessorEditor::resized()
{
    const int top = 300;
    const int margin = 24;
    const int gap = 10;
    const int cellW = (getWidth() - margin * 2 - gap * 5) / 6;
    const int cellH = 150;

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int row = (int) i / 6;
        const int col = (int) i % 6;
        const int x = margin + col * (cellW + gap);
        const int y = top + row * (cellH + 10);
        auto& k = knobs[i];
        k.label.setBounds (x, y, cellW, 22);
        k.slider.setBounds (x + 3, y + 22, cellW - 6, 116);
    }
}
