#pragma once
#include <juce_dsp/juce_dsp.h>

namespace aza
{
// Pitch FX -> Distorsion -> Filtro -> Chorus -> Delay -> Reverb.
// Cada efecto entra y sale con una rampa para que no suenen clicks.
class EffectsChain
{
public:
    struct Settings
    {
        bool pitchFx = false, dist = false, filter = false, chorus = false, delay = false, reverb = false;
        int pitchFxMode = 0, filterType = 0;
        float drive = 0.4f, cutoff = 12000.0f, chorusAmt = 0.3f, delayFb = 0.35f, reverbAmt = 0.18f;
        double delaySeconds = 0.25;
    };

    void prepare (double sampleRate, int maxBlock);
    void reset();
    void process (juce::AudioBuffer<float>& block, int numSamples, const Settings& s);

private:
    void robot    (juce::AudioBuffer<float>&, int n, const Settings&);
    void distort  (juce::AudioBuffer<float>&, int n, const Settings&);
    void filtering(juce::AudioBuffer<float>&, int n, const Settings&);
    void chorusing(juce::AudioBuffer<float>&, int n, const Settings&);
    void echo     (juce::AudioBuffer<float>&, int n, const Settings&);
    void reverbing(juce::AudioBuffer<float>&, int n, const Settings&);

    double sr = 44100.0;
    juce::SmoothedValue<float> mPitch, mDist, mFilter, mChorus, mDelay, mReverb;
    juce::SmoothedValue<float> sDrive, sCutoff, sDelaySamples;

    // robot
    juce::AudioBuffer<float> comb;
    int combPos = 0;
    double carrier = 0;
    // filtro
    juce::dsp::StateVariableTPTFilter<float> main, telHp, telLp;
    // chorus
    juce::AudioBuffer<float> chorusLine;
    int chorusPos = 0;
    double lfo = 0;
    // delay
    juce::AudioBuffer<float> delayLine;
    int delayPos = 0;
    float damp[2] = {};
    // reverb
    juce::Reverb reverb;
    juce::AudioBuffer<float> scratch;
};
}
