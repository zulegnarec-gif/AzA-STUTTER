#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <bitset>

namespace aza
{
struct Timing
{
    double bpm = 120.0;
    double ppq = 0.0;   // posicion en negras al inicio del bloque
};

// Sincronia con el DAW. Con el transporte parado sigue un reloj propio al BPM del host.
class HostSync
{
public:
    void reset() { freePpq = 0.0; lastBpm = 120.0; }

    Timing process (juce::AudioPlayHead* head, int numSamples, double sampleRate)
    {
        Timing t;
        t.bpm = lastBpm;
        t.ppq = freePpq;

        if (head != nullptr)
            if (auto pos = head->getPosition())
            {
                if (auto b = pos->getBpm())
                    if (*b > 1.0) t.bpm = *b;
                if (auto p = pos->getPpqPosition())
                    if (pos->getIsPlaying()) t.ppq = *p;
            }

        lastBpm = t.bpm;
        freePpq = t.ppq + numSamples * t.bpm / (60.0 * sampleRate);
        return t;
    }

private:
    double freePpq = 0.0, lastBpm = 120.0;
};

// Modo MIDI: el stutter se activa mientras haya alguna nota pulsada.
class MidiGate
{
public:
    void reset() { held.reset(); }
    void handle (const juce::MidiMessage& m)
    {
        if (m.isNoteOn())        held.set ((size_t) m.getNoteNumber());
        else if (m.isNoteOff())  held.reset ((size_t) m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) held.reset();
    }
    bool isOpen() const { return held.any(); }

private:
    std::bitset<128> held;
};
}
