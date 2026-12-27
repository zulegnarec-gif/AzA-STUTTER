#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace aza
{
// Presets de fabrica + presets del usuario (XML en la carpeta de datos del usuario).
// Se usa solo desde el hilo de la interfaz.
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& s) : apvts (s) {}

    static juce::StringArray factoryNames();
    juce::StringArray allNames() const;          // fabrica y despues usuario
    juce::String currentName() const;
    bool isUserPreset (const juce::String& name) const;

    bool load (const juce::String& name);
    void step (int delta);
    bool saveUser (const juce::String& name);
    bool deleteUser (const juce::String& name);
    static juce::File userFolder();

private:
    void set (const juce::String& id, float value);
    juce::AudioProcessorValueTreeState& apvts;
};
}
