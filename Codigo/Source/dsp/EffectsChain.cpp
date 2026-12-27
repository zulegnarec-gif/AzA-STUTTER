#include "EffectsChain.h"

namespace aza
{
namespace
{
    inline float tapLine (const juce::AudioBuffer<float>& b, int ch, int writePos, float delaySamples)
    {
        const int size = b.getNumSamples();
        float r = (float) writePos - delaySamples;
        while (r < 0) r += (float) size;
        const int i = (int) r;
        const float f = r - (float) i;
        const float* x = b.getReadPointer (ch);
        const float a = x[i % size];
        return a + f * (x[(i + 1) % size] - a);
    }
}

void EffectsChain::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    for (auto* m : { &mPitch, &mDist, &mFilter, &mChorus, &mDelay, &mReverb })
        m->reset (sampleRate, 0.02);
    sDrive.reset (sampleRate, 0.03);
    sCutoff.reset (sampleRate, 0.03);
    sDelaySamples.reset (sampleRate, 0.08);

    comb.setSize (2, (int) (sampleRate * 0.02) + 4);
    chorusLine.setSize (2, (int) (sampleRate * 0.05) + 4);
    delayLine.setSize (2, (int) (sampleRate * 2.0) + 4);
    scratch.setSize (2, juce::jmax (1, maxBlock));

    const juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) juce::jmax (1, maxBlock), 2 };
    for (auto* f : { &main, &telHp, &telLp }) f->prepare (spec);
    telHp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    telLp.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    telHp.setCutoffFrequency (450.0f);
    telLp.setCutoffFrequency ((float) juce::jmin (3200.0, sampleRate * 0.45));
    reverb.setSampleRate (sampleRate);
    reset();
}

void EffectsChain::reset()
{
    comb.clear(); chorusLine.clear(); delayLine.clear(); scratch.clear();
    combPos = chorusPos = delayPos = 0;
    carrier = lfo = 0;
    damp[0] = damp[1] = 0;
    main.reset(); telHp.reset(); telLp.reset();
    reverb.reset();
    for (auto* m : { &mPitch, &mDist, &mFilter, &mChorus, &mDelay, &mReverb })
        m->setCurrentAndTargetValue (0.0f);
    sDrive.setCurrentAndTargetValue (0.4f);
    sCutoff.setCurrentAndTargetValue (12000.0f);
    sDelaySamples.setCurrentAndTargetValue ((float) (sr * 0.25));
}

void EffectsChain::process (juce::AudioBuffer<float>& b, int n, const Settings& s)
{
    mPitch.setTargetValue  (s.pitchFx && s.pitchFxMode == 0 ? 1.0f : 0.0f);
    mDist.setTargetValue   (s.dist   ? 1.0f : 0.0f);
    mFilter.setTargetValue (s.filter ? 1.0f : 0.0f);
    mChorus.setTargetValue (s.chorus ? 1.0f : 0.0f);
    mDelay.setTargetValue  (s.delay  ? 1.0f : 0.0f);
    mReverb.setTargetValue (s.reverb ? 1.0f : 0.0f);
    sDrive.setTargetValue (s.drive);
    sCutoff.setTargetValue (juce::jlimit (80.0f, (float) (sr * 0.45), s.cutoff));
    sDelaySamples.setTargetValue ((float) juce::jlimit (32.0, (double) delayLine.getNumSamples() - 2,
                                                        s.delaySeconds * sr));

    auto active = [] (const juce::SmoothedValue<float>& m) { return m.isSmoothing() || m.getTargetValue() > 0.0f; };

    if (active (mPitch))  robot (b, n, s);     else comb.clear();
    if (active (mDist))   distort (b, n, s);
    if (active (mFilter)) filtering (b, n, s); else { main.reset(); telHp.reset(); telLp.reset(); }
    if (active (mChorus)) chorusing (b, n, s); else chorusLine.clear();
    if (active (mDelay))  echo (b, n, s);      else { delayLine.clear(); damp[0] = damp[1] = 0; }
    if (active (mReverb)) reverbing (b, n, s); else reverb.reset();
}

void EffectsChain::robot (juce::AudioBuffer<float>& b, int n, const Settings&)
{
    const int ch = juce::jmin (2, b.getNumChannels());
    const int size = comb.getNumSamples();
    const float d = (float) (sr / 110.0);   // resonancia metalica en La2
    for (int i = 0; i < n; ++i)
    {
        const float m = mPitch.getNextValue();
        const float osc = (float) std::sin (carrier);
        carrier += juce::MathConstants<double>::twoPi * 55.0 / sr;
        if (carrier > juce::MathConstants<double>::twoPi) carrier -= juce::MathConstants<double>::twoPi;
        for (int c = 0; c < ch; ++c)
        {
            const float x = b.getSample (c, i);
            const float y = x + 0.65f * tapLine (comb, c, combPos, d);
            comb.setSample (c, combPos, y);
            const float robotised = y * (0.35f + 0.65f * osc) * 0.8f;
            b.setSample (c, i, x + m * (robotised - x));
        }
        combPos = (combPos + 1) % size;
    }
}

void EffectsChain::distort (juce::AudioBuffer<float>& b, int n, const Settings&)
{
    const int ch = juce::jmin (2, b.getNumChannels());
    for (int i = 0; i < n; ++i)
    {
        const float m = mDist.getNextValue();
        const float gain = 1.0f + 24.0f * sDrive.getNextValue();
        const float makeup = 0.7f / std::tanh (gain * 0.35f + 0.35f);
        for (int c = 0; c < ch; ++c)
        {
            const float x = b.getSample (c, i);
            b.setSample (c, i, x + m * (std::tanh (x * gain) * makeup * 0.75f - x));
        }
    }
}

void EffectsChain::filtering (juce::AudioBuffer<float>& b, int n, const Settings& s)
{
    const int ch = juce::jmin (2, b.getNumChannels());
    main.setType (s.filterType == 1 ? juce::dsp::StateVariableTPTFilterType::highpass
                                    : juce::dsp::StateVariableTPTFilterType::lowpass);
    for (int i = 0; i < n; ++i)
    {
        const float m = mFilter.getNextValue();
        const float cut = sCutoff.getNextValue();
        if ((i & 15) == 0) main.setCutoffFrequency (cut);
        for (int c = 0; c < ch; ++c)
        {
            const float x = b.getSample (c, i);
            const float y = s.filterType == 2 ? 1.4f * telLp.processSample (c, telHp.processSample (c, x))
                                              : main.processSample (c, x);
            b.setSample (c, i, x + m * (y - x));
        }
    }
}

void EffectsChain::chorusing (juce::AudioBuffer<float>& b, int n, const Settings& s)
{
    const int ch = juce::jmin (2, b.getNumChannels());
    const int size = chorusLine.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float m = mChorus.getNextValue() * s.chorusAmt;
        lfo += juce::MathConstants<double>::twoPi * 0.8 / sr;
        if (lfo > juce::MathConstants<double>::twoPi) lfo -= juce::MathConstants<double>::twoPi;
        for (int c = 0; c < ch; ++c)
        {
            const float x = b.getSample (c, i);
            chorusLine.setSample (c, chorusPos, x);
            const float ms = 14.0f + 5.0f * (float) std::sin (lfo + c * 1.6);
            const float y = tapLine (chorusLine, c, chorusPos, (float) (sr * 0.001) * ms);
            b.setSample (c, i, x * (1.0f - 0.35f * m) + y * 0.8f * m);
        }
        chorusPos = (chorusPos + 1) % size;
    }
}

void EffectsChain::echo (juce::AudioBuffer<float>& b, int n, const Settings& s)
{
    const int ch = juce::jmin (2, b.getNumChannels());
    const int size = delayLine.getNumSamples();
    for (int i = 0; i < n; ++i)
    {
        const float m = mDelay.getNextValue();
        const float d = sDelaySamples.getNextValue();
        for (int c = 0; c < ch; ++c)
        {
            const float x = b.getSample (c, i);
            const float y = tapLine (delayLine, c, delayPos, d);
            damp[c] += 0.45f * (y - damp[c]);
            delayLine.setSample (c, delayPos, x * m + damp[c] * s.delayFb);
            b.setSample (c, i, x + 0.45f * m * y);
        }
        delayPos = (delayPos + 1) % size;
    }
}

void EffectsChain::reverbing (juce::AudioBuffer<float>& b, int n, const Settings& s)
{
    const int ch = juce::jmin (2, b.getNumChannels());
    for (int c = 0; c < ch; ++c)
        scratch.copyFrom (c, 0, b, c, 0, n);

    juce::Reverb::Parameters p;
    p.roomSize = 0.55f; p.damping = 0.45f; p.width = 1.0f;
    p.wetLevel = 0.33f; p.dryLevel = 0.0f; p.freezeMode = 0.0f;
    reverb.setParameters (p);

    if (ch > 1) reverb.processStereo (scratch.getWritePointer (0), scratch.getWritePointer (1), n);
    else        reverb.processMono (scratch.getWritePointer (0), n);

    for (int i = 0; i < n; ++i)
    {
        const float m = mReverb.getNextValue() * s.reverbAmt * 1.6f;
        for (int c = 0; c < ch; ++c)
            b.setSample (c, i, b.getSample (c, i) + m * scratch.getSample (c, i));
    }
}
}
