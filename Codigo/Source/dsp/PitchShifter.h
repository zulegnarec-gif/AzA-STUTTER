#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

namespace aza
{
// Pitch shifter granular de dos cabezas sobre una linea de retardo (grano de 40 ms).
// Con 0 semitonos la senal pasa intacta y sin retardo.
class PitchShifter
{
public:
    void prepare (double sampleRate)
    {
        window = (float) (sampleRate * 0.040);
        const int size = juce::nextPowerOfTwo ((int) window + 8);
        mask = size - 1;
        delay.setSize (2, size);
        blend.reset (sampleRate, 0.015);
        reset();
    }

    void reset()
    {
        delay.clear();
        pos = 0;
        phase = 0.0f;
        blend.setCurrentAndTargetValue (0.0f);
    }

    void processSample (float* frame, int numChannels, float semitones)
    {
        for (int c = 0; c < numChannels; ++c)
            delay.setSample (c, pos, frame[c]);

        const bool active = std::abs (semitones) > 0.05f;
        blend.setTargetValue (active ? 1.0f : 0.0f);
        const float amt = blend.getNextValue();

        if (active)
            ratio = std::pow (2.0f, semitones / 12.0f);

        if (amt > 0.0f)
        {
            phase += (1.0f - ratio) / window;
            phase -= std::floor (phase);
            const float p2 = phase < 0.5f ? phase + 0.5f : phase - 0.5f;
            const float s1 = std::sin (juce::MathConstants<float>::pi * phase);
            const float g1 = s1 * s1, g2 = 1.0f - g1;

            for (int c = 0; c < numChannels; ++c)
            {
                const float v = g1 * tap (c, phase * window + 1.0f) + g2 * tap (c, p2 * window + 1.0f);
                frame[c] += amt * (v - frame[c]);
            }
        }
        pos = (pos + 1) & mask;
    }

private:
    float tap (int c, float d) const
    {
        const float r = (float) pos - d + (float) (mask + 1);
        const int i = (int) r;
        const float f = r - (float) i;
        const float* x = delay.getReadPointer (c);
        return x[i & mask] + f * (x[(i + 1) & mask] - x[i & mask]);
    }

    juce::AudioBuffer<float> delay;
    juce::SmoothedValue<float> blend;
    float window = 1764.0f, phase = 0.0f, ratio = 1.0f;
    int mask = 0, pos = 0;
};
}
