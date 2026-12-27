#include "Parameters.h"

namespace aza
{
juce::StringArray speedNames()
{
    // Ordenadas de lenta a rapida. 1/8 es el indice 8 (centro de la perilla).
    return { "1/1", "1/2D", "1/2", "1/4D", "1/2T", "1/4", "1/8D", "1/4T",
             "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T",
             "Dembow", "Trap Roll", "Acelerar" };
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto pid = [] (const char* s) { return ParameterID { s, 1 }; };

    auto number = [&] (const char* id, const char* name, float lo, float hi, float step, float def,
                       std::function<String (float)> text)
    {
        l.add (std::make_unique<AudioParameterFloat> (
            pid (id), name, NormalisableRange<float> (lo, hi, step), def,
            AudioParameterFloatAttributes().withStringFromValueFunction (
                [text] (float v, int) { return text (v); })));
    };
    auto toggle = [&] (const char* id, const char* name, bool def)
    {
        l.add (std::make_unique<AudioParameterBool> (pid (id), name, def));
    };
    auto choice = [&] (const char* id, const char* name, const StringArray& items, int def)
    {
        l.add (std::make_unique<AudioParameterChoice> (pid (id), name, items, def));
    };

    auto percent = [] (float v) { return String (roundToInt (v)) + "%"; };

    choice (ID::speed, "Stutter Speed", speedNames(), 8);
    number (ID::gate,   "Gate Time",   0.0f, 100.0f, 1.0f, 50.0f, percent);
    number (ID::pitch,  "Pitch Shift", -24.0f, 24.0f, 0.1f, 0.0f,
            [] (float v) { return String (v, 1) + " st"; });
    number (ID::mix,    "Mix",         0.0f, 100.0f, 1.0f, 100.0f, percent);
    number (ID::output, "Output",      -24.0f, 24.0f, 0.1f, 0.0f,
            [] (float v) { return String (v, 1) + " dB"; });

    toggle (ID::stutterOn, "Stutter On", true);
    toggle (ID::reverbOn,  "Reverb",     true);
    toggle (ID::delayOn,   "Delay",      false);
    toggle (ID::pitchFxOn, "Pitch FX",   false);
    toggle (ID::distOn,    "Distortion", false);
    toggle (ID::filterOn,  "Filter",     true);
    toggle (ID::chorusOn,  "Chorus",     true);

    choice (ID::repeats, "Repeticiones", { "2", "3", "4", "6", "8", "16" }, 2);
    toggle (ID::reverse, "Reverse", false);
    number (ID::pitchStep, "Tono por repeticion", -12.0f, 12.0f, 0.5f, 0.0f,
            [] (float v) { return String (v, 1) + " st"; });
    choice (ID::pitchFx, "Modo Pitch FX", { "Robot", "Octava abajo", "Octava arriba", "Tape Stop" }, 0);
    choice (ID::filterType, "Tipo de filtro", { "Pasa bajos", "Pasa altos", "Telefono" }, 0);
    l.add (std::make_unique<AudioParameterFloat> (
        pid (ID::cutoff), "Corte del filtro", NormalisableRange<float> (80.0f, 18000.0f, 1.0f, 0.3f), 12000.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (
            [] (float v, int) { return String (roundToInt (v)) + " Hz"; })));
    number (ID::drive,     "Drive",             0.0f, 100.0f, 1.0f, 40.0f, percent);
    number (ID::reverbAmt, "Cantidad de reverb", 0.0f, 100.0f, 1.0f, 18.0f, percent);
    choice (ID::delayTime, "Tiempo de delay", { "1/4", "1/8D", "1/8", "1/16" }, 2);
    number (ID::delayFb,   "Feedback de delay", 0.0f, 85.0f, 1.0f, 35.0f, percent);
    number (ID::chorusAmt, "Cantidad de chorus", 0.0f, 100.0f, 1.0f, 30.0f, percent);
    toggle (ID::midiMode,  "Stutter solo con nota MIDI", false);
    return l;
}
}
