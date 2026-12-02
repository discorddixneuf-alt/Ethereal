#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>

// One sound that every note can play.
struct EtherealSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

// A pad voice made of 5 slightly detuned, stereo-spread additive oscillators.
// Pure sine partials (no aliasing, no harshness) plus an optional "shimmer"
// of high partials, shaped by a slow attack and a very long release.
class EtherealVoice : public juce::SynthesiserVoice
{
public:
    explicit EtherealVoice (juce::AudioProcessorValueTreeState& s) : apvts (s)
    {
        for (int i = 0; i < numOsc; ++i)
        {
            const float pos   = (float) i / (float) (numOsc - 1);
            const float angle = (0.12f + 0.76f * pos) * juce::MathConstants<float>::halfPi;
            gainL[i] = std::cos (angle);
            gainR[i] = std::sin (angle);
        }
    }

    bool canPlaySound (juce::SynthesiserSound* s) override
    {
        return dynamic_cast<EtherealSound*> (s) != nullptr;
    }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        baseFreq = juce::MidiMessage::getMidiNoteInHertz (midiNote);
        level    = 0.35f + 0.65f * velocity;

        juce::Random rng;
        for (auto& p : phase)
            p = rng.nextFloat() * juce::MathConstants<float>::twoPi;

        adsr.setSampleRate (getSampleRate());
        updateEnvelope();
        adsr.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            updateEnvelope();
            adsr.noteOff();
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! adsr.isActive())
        {
            clearCurrentNote();
            return;
        }

        const float detuneCents = *apvts.getRawParameterValue ("detune");
        const float shimmer     = *apvts.getRawParameterValue ("shimmer");
        const double sr         = getSampleRate();
        const float twoPi       = juce::MathConstants<float>::twoPi;

        float inc[numOsc];
        for (int i = 0; i < numOsc; ++i)
        {
            const float cents = ((float) i - (float) (numOsc - 1) * 0.5f) * 0.5f * detuneCents;
            const float ratio = std::pow (2.0f, cents / 1200.0f);
            inc[i] = twoPi * (float) (baseFreq * ratio / sr);
        }

        const float norm = 0.11f * level;
        const bool stereo = out.getNumChannels() > 1;

        for (int n = 0; n < num; ++n)
        {
            const float env = adsr.getNextSample();
            float l = 0.0f, r = 0.0f;

            for (int i = 0; i < numOsc; ++i)
            {
                const float p = phase[i];
                const float s = std::sin (p)
                              + 0.18f * std::sin (2.0f * p)
                              + shimmer * (0.45f * std::sin (3.0f * p) + 0.30f * std::sin (4.0f * p));
                l += s * gainL[i];
                r += s * gainR[i];

                phase[i] += inc[i];
                if (phase[i] >= twoPi) phase[i] -= twoPi;
            }

            out.addSample (0, start + n, l * env * norm);
            if (stereo)
                out.addSample (1, start + n, r * env * norm);

            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    static constexpr int numOsc = 5;

    void updateEnvelope()
    {
        juce::ADSR::Parameters p;
        p.attack  = *apvts.getRawParameterValue ("attack");
        p.decay   = 2.5f;
        p.sustain = 0.85f;
        p.release = *apvts.getRawParameterValue ("release");
        adsr.setParameters (p);
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::ADSR adsr;
    float phase[numOsc] {};
    float gainL[numOsc] {}, gainR[numOsc] {};
    double baseFreq = 440.0;
    float level = 1.0f;
};
