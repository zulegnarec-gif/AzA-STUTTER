#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

namespace aza
{
// Captura la voz en un buffer circular y la repite en rejilla ritmica.
// Toda la memoria se reserva en prepare(); process() no asigna nada.
class StutterEngine
{
public:
    struct Settings
    {
        int speed = 8;        // indice de speedNames()
        int repeats = 4;      // reproducciones por fragmento capturado (incluida la original)
        float gate = 0.5f;    // 0..1
        bool reverse = false;
        bool on = true;
    };

    struct Segment
    {
        double startPpq = 0;     // inicio del corte en la cancion (negras)
        double sinceCapture = 0; // negras entre la captura y el inicio del corte
        double length = 0.5;     // duracion (negras)
        int repeatIndex = 0;     // 0 = audio en directo
    };

    void prepare (double sampleRate, int numChannels);
    void reset();

    // Procesa un frame estereo en la posicion musical ppq.
    void processSample (float* frame, int numChannels, double ppq, double samplesPerBeat, const Settings& s);

    int getRepeatIndex() const { return lastRepeat; }
    float getSegmentProgress() const { return progress; }

    static Segment locate (double ppq, int speed, int repeats);

private:
    float read (int channel, double position) const;

    juce::AudioBuffer<float> buffer;
    int size = 0, mask = 0;
    long long written = 0;
    double sr = 44100.0;

    // voz actual y voz saliente (para el crossfade)
    double readPos = 0, oldPos = 0;
    int readDir = 1, oldDir = 1;
    int fadeLeft = 0, fadeLen = 128;

    juce::SmoothedValue<float> amount, gateEnv;
    int lastRepeat = 0;
    float progress = 0;
};
}
