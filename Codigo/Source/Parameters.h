#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace aza
{
// Identificadores estables: no cambiarlos (la automatizacion del DAW depende de ellos)
namespace ID
{
    inline constexpr const char* speed      = "speed";
    inline constexpr const char* gate       = "gate";
    inline constexpr const char* pitch      = "pitch";
    inline constexpr const char* mix        = "mix";
    inline constexpr const char* output     = "output";
    inline constexpr const char* stutterOn  = "stutter_on";
    inline constexpr const char* reverbOn   = "reverb_on";
    inline constexpr const char* delayOn    = "delay_on";
    inline constexpr const char* pitchFxOn  = "pitchfx_on";
    inline constexpr const char* distOn     = "dist_on";
    inline constexpr const char* filterOn   = "filter_on";
    inline constexpr const char* chorusOn   = "chorus_on";
    // ajustes avanzados (panel del engranaje)
    inline constexpr const char* repeats    = "repeats";
    inline constexpr const char* reverse    = "reverse";
    inline constexpr const char* pitchStep  = "pitch_step";
    inline constexpr const char* pitchFx    = "pitchfx_mode";
    inline constexpr const char* filterType = "filter_type";
    inline constexpr const char* cutoff     = "cutoff";
    inline constexpr const char* drive      = "drive";
    inline constexpr const char* reverbAmt  = "reverb_amount";
    inline constexpr const char* delayTime  = "delay_time";
    inline constexpr const char* delayFb    = "delay_feedback";
    inline constexpr const char* chorusAmt  = "chorus_amount";
    inline constexpr const char* midiMode   = "midi_mode";
}

juce::StringArray speedNames();
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
