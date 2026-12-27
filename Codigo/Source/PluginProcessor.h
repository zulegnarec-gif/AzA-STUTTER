#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Parameters.h"
#include "host/HostSync.h"
#include "dsp/StutterEngine.h"
#include "dsp/PitchShifter.h"
#include "dsp/EffectsChain.h"
#include "presets/PresetManager.h"

class AzaStutterProcessor final : public juce::AudioProcessor
{
public:
    AzaStutterProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AzA-STUTTER"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    aza::PresetManager presets { apvts };

    // para los indicadores de la interfaz
    std::atomic<float> uiLevel { 0.0f };
    std::atomic<bool> uiStuttering { false };

private:
    void processChunk (juce::AudioBuffer<float>&, int start, int num, double ppq,
                       double samplesPerBeat, bool midiOpen);

    aza::HostSync sync;
    aza::MidiGate midiGate;
    aza::StutterEngine stutter;
    aza::PitchShifter shifter;
    aza::EffectsChain effects;

    juce::AudioBuffer<float> dry, wet;
    juce::SmoothedValue<float> smoothPitch, smoothMix, smoothGain, smoothTape;
    std::array<std::atomic<float>*, 24> p {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AzaStutterProcessor)
};
