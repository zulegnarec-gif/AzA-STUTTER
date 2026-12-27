#include "StutterEngine.h"

namespace aza
{
namespace
{
    constexpr double divisions[] = { 4.0, 3.0, 2.0, 1.5, 4.0 / 3.0, 1.0, 0.75, 2.0 / 3.0,
                                     0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 1.0 / 12.0 };
    constexpr int numDivisions = (int) std::size (divisions);

    // Patrones de un compas: { duracion en negras, es captura nueva }
    struct Step { double length; bool capture; };

    constexpr Step dembow[] = { { 0.75, true }, { 0.75, false }, { 0.5, false },
                                { 0.75, true }, { 0.75, false }, { 0.5, false } };
    constexpr Step trapRoll[] = { { 0.5, true }, { 0.5, false }, { 0.25, false }, { 0.25, false },
                                  { 0.25, false }, { 0.25, false }, { 0.5, true }, { 0.5, false },
                                  { 0.125, false }, { 0.125, false }, { 0.125, false }, { 0.125, false },
                                  { 0.125, false }, { 0.125, false }, { 0.125, false }, { 0.125, false } };
    constexpr Step accel[] = { { 1.0, true }, { 1.0, false }, { 0.5, false }, { 0.5, false },
                               { 0.25, false }, { 0.25, false }, { 0.125, false }, { 0.125, false },
                               { 0.125, false }, { 0.125, false } };
}

StutterEngine::Segment StutterEngine::locate (double ppq, int speed, int repeats)
{
    Segment seg;
    ppq = juce::jmax (0.0, ppq);

    if (speed < numDivisions)
    {
        const double d = divisions[juce::jmax (0, speed)];
        const auto index = (long long) std::floor (ppq / d + 1.0e-9);
        const int n = juce::jmax (2, repeats);
        seg.repeatIndex = (int) (index % n);
        seg.startPpq = (double) index * d;
        seg.sinceCapture = seg.repeatIndex * d;
        seg.length = d;
        return seg;
    }

    const Step* steps = dembow;
    int count = (int) std::size (dembow);
    if (speed == numDivisions + 1) { steps = trapRoll; count = (int) std::size (trapRoll); }
    if (speed >= numDivisions + 2) { steps = accel;    count = (int) std::size (accel); }

    const auto bar = (long long) std::floor (ppq / 4.0 + 1.0e-9);
    const double inBar = ppq - bar * 4.0;
    double start = 0, captureStart = 0;
    int repeat = 0;

    for (int i = 0; i < count; ++i)
    {
        if (steps[i].capture) { captureStart = start; repeat = 0; }
        else ++repeat;

        if (inBar < start + steps[i].length - 1.0e-9 || i == count - 1)
        {
            seg.startPpq = (double) bar * 4.0 + start;
            seg.sinceCapture = start - captureStart;
            seg.length = steps[i].length;
            seg.repeatIndex = repeat;
            return seg;
        }
        start += steps[i].length;
    }
    return seg;
}

void StutterEngine::prepare (double sampleRate, int numChannels)
{
    sr = sampleRate;
    // 16 s: cubre 16 repeticiones largas; potencia de 2 para indexar rapido
    size = juce::nextPowerOfTwo ((int) (sampleRate * 16.0));
    mask = size - 1;
    buffer.setSize (juce::jmax (1, numChannels), size);
    fadeLen = juce::jmax (16, (int) (sampleRate * 0.004));
    amount.reset (sampleRate, 0.012);
    gateEnv.reset (sampleRate, 0.0015);
    reset();
}

void StutterEngine::reset()
{
    buffer.clear();
    written = 0;
    readPos = oldPos = 0;
    readDir = oldDir = 1;
    fadeLeft = 0;
    amount.setCurrentAndTargetValue (0.0f);
    gateEnv.setCurrentAndTargetValue (1.0f);
    lastRepeat = 0;
    progress = 0;
}

float StutterEngine::read (int channel, double position) const
{
    // no leer nunca por delante de lo escrito ni mas atras que el buffer
    position = juce::jlimit ((double) juce::jmax (0LL, written - size + 2),
                             (double) (written - 1), position);
    const auto i = (long long) position;
    const float f = (float) (position - (double) i);
    const float* d = buffer.getReadPointer (channel);
    const float a = d[(int) (i & mask)];
    if (f <= 0.0f) return a;
    return a + f * (d[(int) ((i + 1) & mask)] - a);
}

void StutterEngine::processSample (float* frame, int numChannels, double ppq,
                                   double samplesPerBeat, const Settings& s)
{
    numChannels = juce::jmin (numChannels, buffer.getNumChannels());
    for (int c = 0; c < numChannels; ++c)
        buffer.setSample (c, (int) (written & mask), frame[c]);
    const auto now = written++;

    amount.setTargetValue (s.on ? 1.0f : 0.0f);
    const float wetAmount = amount.getNextValue();

    const auto seg = locate (ppq, s.speed, s.repeats);
    const double tBeats = juce::jmax (0.0, ppq - seg.startPpq);

    const double t = tBeats * samplesPerBeat;                 // muestras dentro del segmento
    const double len = seg.length * samplesPerBeat;
    const double sinceCapture = (seg.sinceCapture + tBeats) * samplesPerBeat;

    // ---- posicion de lectura ----
    double target = (double) now;
    int dir = 1;
    if (seg.repeatIndex > 0 && s.on)
    {
        const double captureStart = std::floor ((double) now - sinceCapture + 0.5);
        if (s.reverse) { target = captureStart + juce::jmax (0.0, len - 1.0 - t); dir = -1; }
        else           { target = captureStart + t; }
        if (target < 0.0 || captureStart < 0.0) { target = (double) now; dir = 1; }
    }

    // un salto de la cabeza de lectura dispara un crossfade
    if (std::abs (target - (readPos + readDir)) > 2.0 && now > 0)
    {
        oldPos = readPos;
        oldDir = readDir;
        fadeLeft = fadeLen;
    }
    readPos = target;
    readDir = dir;

    // ---- gate con rampas, para que no haya clicks ----
    float g = 1.0f;
    if (s.gate < 0.995f)
    {
        const double open = len * juce::jmax (0.05f, s.gate);
        const double ramp = juce::jmin ((double) fadeLen, open * 0.25);
        g = (float) juce::jlimit (0.0, 1.0, juce::jmin (t / ramp, (open - t) / ramp));
    }
    gateEnv.setTargetValue (g);
    const float env = gateEnv.getNextValue();

    float fadeIn = 1.0f;
    if (fadeLeft > 0)
    {
        oldPos += oldDir;
        fadeIn = 1.0f - (float) fadeLeft / (float) fadeLen;
        --fadeLeft;
    }

    for (int c = 0; c < numChannels; ++c)
    {
        float v = read (c, readPos);
        if (fadeIn < 1.0f)
            v = v * fadeIn + read (c, oldPos) * (1.0f - fadeIn);
        frame[c] += wetAmount * (v * env - frame[c]);
    }

    lastRepeat = seg.repeatIndex;
    progress = len > 0 ? (float) juce::jlimit (0.0, 1.0, t / len) : 0.0f;
}
}
