#include "PluginProcessor.h"
#include "ui/PluginEditor.h"

using namespace aza;

namespace
{
    enum P { speed, gate, pitch, mix, output, stutterOn, reverbOn, delayOn, pitchFxOn, distOn, filterOn,
             chorusOn, repeats, reverse, pitchStep, pitchFx, filterType, cutoff, drive, reverbAmt,
             delayTime, delayFb, chorusAmt, midiMode };

    const char* const order[] = { ID::speed, ID::gate, ID::pitch, ID::mix, ID::output, ID::stutterOn,
        ID::reverbOn, ID::delayOn, ID::pitchFxOn, ID::distOn, ID::filterOn, ID::chorusOn, ID::repeats,
        ID::reverse, ID::pitchStep, ID::pitchFx, ID::filterType, ID::cutoff, ID::drive, ID::reverbAmt,
        ID::delayTime, ID::delayFb, ID::chorusAmt, ID::midiMode };

    constexpr int chunkSize = 256;

    // Techo de seguridad: transparente hasta -1 dBFS, curva suave despues, nunca supera -0.1 dBFS.
    inline float protect (float x)
    {
        constexpr float knee = 0.891f, ceiling = 0.989f;
        const float a = std::abs (x);
        if (a <= knee) return x;
        const float y = knee + (ceiling - knee) * std::tanh ((a - knee) / (ceiling - knee));
        return std::copysign (y, x);
    }
}

AzaStutterProcessor::AzaStutterProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "AzaStutter", createParameterLayout())
{
    static_assert (std::size (order) == 24);
    for (size_t i = 0; i < p.size(); ++i)
        p[i] = apvts.getRawParameterValue (order[i]);
}

bool AzaStutterProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return in == out || (in == juce::AudioChannelSet::mono() && out == juce::AudioChannelSet::stereo());
}

void AzaStutterProcessor::prepareToPlay (double sampleRate, int)
{
    stutter.prepare (sampleRate, 2);
    shifter.prepare (sampleRate);
    effects.prepare (sampleRate, chunkSize);
    dry.setSize (2, chunkSize);
    wet.setSize (2, chunkSize);
    for (auto* s : { &smoothPitch, &smoothMix, &smoothGain, &smoothTape })
        s->reset (sampleRate, 0.02);
    reset();
}

void AzaStutterProcessor::reset()
{
    sync.reset();
    midiGate.reset();
    stutter.reset();
    shifter.reset();
    effects.reset();
    smoothPitch.setCurrentAndTargetValue (p[pitch]->load());
    smoothMix.setCurrentAndTargetValue (p[mix]->load() * 0.01f);
    smoothGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p[output]->load()));
    smoothTape.setCurrentAndTargetValue (0.0f);
}

void AzaStutterProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    if (total == 0 || buffer.getNumChannels() == 0 || dry.getNumSamples() == 0) return;

    if (getTotalNumInputChannels() == 1 && buffer.getNumChannels() > 1)
        buffer.copyFrom (1, 0, buffer, 0, 0, total);

    const auto timing = sync.process (getPlayHead(), total, getSampleRate());
    const double samplesPerBeat = getSampleRate() * 60.0 / timing.bpm;

    // se divide el bloque en los eventos MIDI para que la activacion sea precisa a la muestra
    auto it = midi.begin();
    int start = 0;
    while (start < total)
    {
        while (it != midi.end() && (*it).samplePosition <= start)
        {
            midiGate.handle ((*it).getMessage());
            ++it;
        }
        int end = juce::jmin (total, start + chunkSize);
        if (it != midi.end()) end = juce::jmin (end, (*it).samplePosition);

        processChunk (buffer, start, end - start, timing.ppq + start / samplesPerBeat,
                      samplesPerBeat, midiGate.isOpen());
        start = end;
    }
    for (; it != midi.end(); ++it)
        midiGate.handle ((*it).getMessage());
}

void AzaStutterProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int num,
                                        double ppq, double samplesPerBeat, bool midiOpen)
{
    const int ch = juce::jmin (2, buffer.getNumChannels());
    auto on = [this] (int i) { return p[(size_t) i]->load() > 0.5f; };
    auto val = [this] (int i) { return p[(size_t) i]->load(); };

    for (int c = 0; c < 2; ++c)
        dry.copyFrom (c, 0, buffer, juce::jmin (c, ch - 1), start, num);

    static constexpr int repeatCounts[] = { 2, 3, 4, 6, 8, 16 };
    StutterEngine::Settings s;
    s.speed = (int) val (speed);
    s.repeats = repeatCounts[juce::jlimit (0, 5, (int) val (repeats))];
    s.gate = val (gate) * 0.01f;
    s.reverse = on (reverse);
    s.on = on (stutterOn) && (! on (midiMode) || midiOpen);

    const bool fxPitch = on (pitchFxOn);
    const int fxMode = (int) val (pitchFx);
    const float step = val (pitchStep);
    const float octave = fxPitch && fxMode == 1 ? -12.0f : (fxPitch && fxMode == 2 ? 12.0f : 0.0f);
    smoothPitch.setTargetValue (val (pitch) + octave);
    smoothTape.setTargetValue (fxPitch && fxMode == 3 ? 1.0f : 0.0f);

    for (int i = 0; i < num; ++i)
    {
        float frame[2] = { dry.getSample (0, i), dry.getSample (1, i) };
        stutter.processSample (frame, 2, ppq + i / samplesPerBeat, samplesPerBeat, s);

        const float rep = s.on ? (float) stutter.getRepeatIndex() : 0.0f;
        const float tape = smoothTape.getNextValue();
        // Tape Stop: el tono cae a lo largo de cada corte
        const float drop = tape * -12.0f * stutter.getSegmentProgress() * stutter.getSegmentProgress();
        const float semis = juce::jlimit (-24.0f, 24.0f, smoothPitch.getNextValue() + step * rep + drop);
        shifter.processSample (frame, 2, semis);

        wet.setSample (0, i, frame[0]);
        wet.setSample (1, i, frame[1]);
    }

    EffectsChain::Settings e;
    e.pitchFx = fxPitch;               e.pitchFxMode = fxMode;
    e.dist = on (distOn);              e.drive = val (drive) * 0.01f;
    e.filter = on (filterOn);          e.filterType = (int) val (filterType);  e.cutoff = val (cutoff);
    e.chorus = on (chorusOn);          e.chorusAmt = val (chorusAmt) * 0.01f;
    e.delay = on (delayOn);            e.delayFb = val (delayFb) * 0.01f;
    static constexpr double delayBeats[] = { 1.0, 0.75, 0.5, 0.25 };
    e.delaySeconds = delayBeats[juce::jlimit (0, 3, (int) val (delayTime))] * samplesPerBeat / getSampleRate();
    e.reverb = on (reverbOn);          e.reverbAmt = val (reverbAmt) * 0.01f;
    effects.process (wet, num, e);

    smoothMix.setTargetValue (val (mix) * 0.01f);
    smoothGain.setTargetValue (juce::Decibels::decibelsToGain (val (output)));
    float peak = 0.0f;
    for (int i = 0; i < num; ++i)
    {
        const float m = smoothMix.getNextValue();
        const float g = smoothGain.getNextValue();
        for (int c = 0; c < ch; ++c)
        {
            const float d = dry.getSample (c, i);
            float w = wet.getSample (c, i);
            if (! std::isfinite (w)) w = 0.0f;
            const float y = protect ((d + m * (w - d)) * g);
            buffer.setSample (c, start + i, y);
            peak = juce::jmax (peak, std::abs (y));
        }
    }
    uiLevel.store (juce::jmax (peak, uiLevel.load() * 0.92f));
    uiStuttering.store (s.on);
}

juce::AudioProcessorEditor* AzaStutterProcessor::createEditor() { return new AzaStutterEditor (*this); }

void AzaStutterProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void AzaStutterProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AzaStutterProcessor(); }
