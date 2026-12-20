#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr int maxDelaySeconds = 2;
    float getParam (juce::AudioProcessorValueTreeState& state, const char* id)
    {
        if (auto* p = state.getRawParameterValue (id))
            return p->load();
        return 0.0f;
    }
}

FoolsCrownAudioProcessor::FoolsCrownAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "FOOLS_CROWN_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout FoolsCrownAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto addFloat = [&p](const char* id, const char* name, NormalisableRange<float> range, float def)
    {
        p.push_back (std::make_unique<AudioParameterFloat>(ParameterID{id, 1}, name, range, def));
    };

    addFloat ("input", "Input", { -18.0f, 18.0f, 0.1f }, 0.0f);
    addFloat ("gate", "Gate", { -90.0f, -20.0f, 0.5f }, -78.0f);
    addFloat ("drive", "Drive", { 0.0f, 10.0f, 0.01f }, 5.5f);
    addFloat ("bass", "Bass", { -12.0f, 12.0f, 0.1f }, 0.0f);
    addFloat ("mid", "Mid", { -12.0f, 12.0f, 0.1f }, 0.0f);
    addFloat ("treble", "Treble", { -12.0f, 12.0f, 0.1f }, 0.0f);
    addFloat ("presence", "Presence", { -12.0f, 12.0f, 0.1f }, 1.5f);
    addFloat ("master", "Master", { -24.0f, 6.0f, 0.1f }, -3.0f);
    addFloat ("delay", "Delay", { 0.0f, 100.0f, 0.1f }, 0.0f);
    addFloat ("reverb", "Reverb", { 0.0f, 100.0f, 0.1f }, 8.0f);
    addFloat ("cab", "Cab", { 0.0f, 100.0f, 0.1f }, 75.0f);
    return { p.begin(), p.end() };
}

void FoolsCrownAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    delayBuffer.setSize (2, juce::jmax (1, (int) (sampleRate * maxDelaySeconds)));
    delayBuffer.clear();
    delayWritePosition = 0;
    lowStateL = lowStateR = midStateL = midStateR = 0.0f;

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = 0.55f;
    rp.damping = 0.45f;
    rp.wetLevel = 0.25f;
    rp.dryLevel = 0.75f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) juce::jmax (1, samplesPerBlock);
    spec.numChannels = (juce::uint32) getTotalNumOutputChannels();
    reverb.prepare (spec);
    reverb.reset();
}

void FoolsCrownAudioProcessor::releaseResources()
{
    delayBuffer.setSize (0, 0);
}

bool FoolsCrownAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == out) && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void FoolsCrownAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();
    if (channels == 0) return;

    const float inputDb = getParam (parameters, "input");
    const float gateDb = getParam (parameters, "gate");
    const float drive = getParam (parameters, "drive");
    const float bass = getParam (parameters, "bass");
    const float mid = getParam (parameters, "mid");
    const float treble = getParam (parameters, "treble");
    const float presence = getParam (parameters, "presence");
    const float masterDb = getParam (parameters, "master");
    const float delayAmount = getParam (parameters, "delay") / 100.0f;
    const float reverbAmount = getParam (parameters, "reverb") / 100.0f;
    const float cabAmount = getParam (parameters, "cab") / 100.0f;

    const float inputGain = juce::Decibels::decibelsToGain (inputDb);
    const float outputGain = juce::Decibels::decibelsToGain (masterDb);
    const float threshold = juce::Decibels::decibelsToGain (gateDb);
    const float driveGain = 1.0f + drive * 1.8f;
    const float norm = 1.0f / std::tanh (driveGain);
    const float lowCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 180.0f / (float) currentSampleRate);
    const float midCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * 1100.0f / (float) currentSampleRate);
    const float cabCoeff = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * (9000.0f - cabAmount * 4300.0f) / (float) currentSampleRate);
    const float bassGain = juce::Decibels::decibelsToGain (bass * 0.75f);
    const float midGain = juce::Decibels::decibelsToGain (mid * 0.75f);
    const float highGain = juce::Decibels::decibelsToGain ((treble + presence * 0.55f) * 0.65f);

    float blockPeak = 0.0f;
    for (int c = 0; c < channels; ++c)
        blockPeak = juce::jmax (blockPeak, buffer.getMagnitude (c, 0, samples));

    const float gateGain = blockPeak < threshold ? 0.08f : 1.0f;
    const int delayLength = juce::jlimit (1, delayBuffer.getNumSamples() - 1,
        (int) (currentSampleRate * (0.12 + delayAmount * 0.42)));

    for (int i = 0; i < samples; ++i)
    {
        float l = buffer.getSample (0, i) * inputGain;
        float r = channels > 1 ? buffer.getSample (1, i) * inputGain : l;

        l = std::tanh (l * driveGain) * norm * gateGain;
        r = std::tanh (r * driveGain) * norm * gateGain;

        lowStateL += lowCoeff * (l - lowStateL);
        lowStateR += lowCoeff * (r - lowStateR);
        midStateL += midCoeff * (l - midStateL);
        midStateR += midCoeff * (r - midStateR);

        const float lowL = lowStateL;
        const float lowR = lowStateR;
        const float midL = midStateL - lowStateL;
        const float midR = midStateR - lowStateR;
        const float highL = l - midStateL;
        const float highR = r - midStateR;

        l = (lowL * bassGain + midL * midGain + highL * highGain);
        r = (lowR * bassGain + midR * midGain + highR * highGain);

        const int readPosition = (delayWritePosition - delayLength + delayBuffer.getNumSamples()) % delayBuffer.getNumSamples();
        const float delayedL = delayBuffer.getSample (0, readPosition);
        const float delayedR = delayBuffer.getSample (1, readPosition);
        delayBuffer.setSample (0, delayWritePosition, l + delayedL * 0.22f);
        delayBuffer.setSample (1, delayWritePosition, r + delayedR * 0.22f);
        l += delayedL * delayAmount * 0.42f;
        r += delayedR * delayAmount * 0.42f;
        delayWritePosition = (delayWritePosition + 1) % delayBuffer.getNumSamples();

        lowStateL += cabCoeff * (l - lowStateL);
        lowStateR += cabCoeff * (r - lowStateR);
        l = l * (1.0f - cabAmount * 0.22f) + lowStateL * cabAmount * 0.22f;
        r = r * (1.0f - cabAmount * 0.22f) + lowStateR * cabAmount * 0.22f;

        buffer.setSample (0, i, l * outputGain);
        if (channels > 1) buffer.setSample (1, i, r * outputGain);
    }

    if (channels > 1)
    {
        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        auto rp = reverb.getParameters();
        rp.wetLevel = reverbAmount * 0.65f;
        rp.dryLevel = 1.0f - reverbAmount * 0.35f;
        reverb.setParameters (rp);
        reverb.process (context);
    }
}

juce::AudioProcessorEditor* FoolsCrownAudioProcessor::createEditor()
{
    return new FoolsCrownAudioProcessorEditor (*this);
}

void FoolsCrownAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void FoolsCrownAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new FoolsCrownAudioProcessor();
}
