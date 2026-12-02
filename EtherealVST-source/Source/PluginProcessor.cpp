#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout EtherealProcessor::createLayout()
{
    using juce::NormalisableRange;
    using juce::ParameterID;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Every range is deliberately limited so the instrument can only ever
    // sound soft, slow, wide and washed in space.
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "attack", 1 },  "Bloom",
                 NormalisableRange<float> (0.6f, 10.0f, 0.01f, 0.5f), 2.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "release", 1 }, "Fade",
                 NormalisableRange<float> (2.0f, 15.0f, 0.01f, 0.6f), 6.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "detune", 1 },  "Drift",
                 NormalisableRange<float> (2.0f, 30.0f, 0.01f), 12.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "shimmer", 1 }, "Shimmer",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.4f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "bright", 1 },  "Veil",
                 NormalisableRange<float> (300.0f, 8000.0f, 1.0f, 0.4f), 2200.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "motion", 1 },  "Motion",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.4f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "chorus", 1 },  "Halo",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "space", 1 },   "Space",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));
    p.push_back (std::make_unique<juce::AudioParameterFloat> (ParameterID { "volume", 1 },  "Volume",
                 NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));

    return { p.begin(), p.end() };
}

EtherealProcessor::EtherealProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (int i = 0; i < 8; ++i)
        synth.addVoice (new EtherealVoice (apvts));
    synth.addSound (new EtherealSound());
}

bool EtherealProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void EtherealProcessor::prepareToPlay (double sr, int blockSize)
{
    sampleRateHz = sr;
    synth.setCurrentPlaybackSampleRate (sr);

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) blockSize, 2 };

    filter.prepare (spec);
    filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setResonance (0.7f);
    filter.reset();

    chorus.prepare (spec);
    chorus.setRate (0.25f);
    chorus.setDepth (0.5f);
    chorus.setCentreDelay (20.0f);
    chorus.setFeedback (0.1f);
    chorus.reset();

    reverb.prepare (spec);
    reverb.reset();
}

void EtherealProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    buffer.clear();
    synth.renderNextBlock (buffer, midi, 0, numSamples);

    const float bright = *apvts.getRawParameterValue ("bright");
    const float motion = *apvts.getRawParameterValue ("motion");
    const float halo   = *apvts.getRawParameterValue ("chorus");
    const float space  = *apvts.getRawParameterValue ("space");
    const float volume = *apvts.getRawParameterValue ("volume");

    juce::dsp::AudioBlock<float> block (buffer);

    // Slowly drifting low-pass "veil": two very slow LFOs modulate the cutoff.
    constexpr int chunk = 32;
    const float twoPi = juce::MathConstants<float>::twoPi;
    for (int pos = 0; pos < numSamples; pos += chunk)
    {
        const int len = juce::jmin (chunk, numSamples - pos);
        const float lfo = 0.6f * std::sin (lfoPhaseA) + 0.4f * std::sin (lfoPhaseB);
        lfoPhaseA += twoPi * 0.13f * (float) len / (float) sampleRateHz;
        lfoPhaseB += twoPi * 0.057f * (float) len / (float) sampleRateHz;
        if (lfoPhaseA > twoPi) lfoPhaseA -= twoPi;
        if (lfoPhaseB > twoPi) lfoPhaseB -= twoPi;

        const float cutoff = juce::jlimit (120.0f, 16000.0f, bright * std::pow (2.0f, lfo * motion * 1.2f));
        filter.setCutoffFrequency (cutoff);

        auto sub = block.getSubBlock ((size_t) pos, (size_t) len);
        juce::dsp::ProcessContextReplacing<float> ctx (sub);
        filter.process (ctx);
    }

    juce::dsp::ProcessContextReplacing<float> full (block);

    chorus.setMix (0.15f + 0.55f * halo);
    chorus.process (full);

    // Reverb is always present: even at Space = 0 it stays large and wet.
    juce::Reverb::Parameters rp;
    rp.roomSize   = 0.80f + 0.18f * space;
    rp.damping    = 0.35f;
    rp.wetLevel   = 0.35f + 0.40f * space;
    rp.dryLevel   = 0.60f - 0.35f * space;
    rp.width      = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);
    reverb.process (full);

    // Output gain + gentle soft clip so it can never get harsh.
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            d[i] = std::tanh (d[i] * volume * 1.5f);
    }
}

juce::AudioProcessorEditor* EtherealProcessor::createEditor()
{
    return new EtherealEditor (*this);
}

void EtherealProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void EtherealProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EtherealProcessor();
}
