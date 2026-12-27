#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "../PluginProcessor.h"
#include "Widgets.h"
#include "SettingsPanel.h"

// Todo se dibuja en las coordenadas de la imagen de referencia (1481 x 909)
// y se escala al tamano de la ventana, asi el diseno nunca se deforma.
class AzaCanvas final : public juce::Component, private juce::Timer
{
public:
    explicit AzaCanvas (AzaStutterProcessor&);
    ~AzaCanvas() override;

    static constexpr int width = 1481, height = 909;

    void paint (juce::Graphics&) override;
    void toggleSettings();

private:
    void timerCallback() override;
    void showMenu();
    void promptSave();

    AzaStutterProcessor& proc;
    AzaLookAndFeel lnf;
    juce::Image panel, glowL, glowR;

    juce::OwnedArray<Knob> knobs;
    juce::OwnedArray<LedButton> leds;
    std::unique_ptr<StutterButton> stutterButton;
    HotSpot prev { "Preset anterior" }, next { "Preset siguiente" }, menu { "Menu" }, gear { "Configuracion" },
            presetBox { "Elegir preset" };
    PresetList list;
    std::unique_ptr<SettingsPanel> settings;
    std::unique_ptr<juce::AlertWindow> dialog;

    juce::String shownPreset;
    float glow = 0.0f;
};

class AzaStutterEditor final : public juce::AudioProcessorEditor
{
public:
    explicit AzaStutterEditor (AzaStutterProcessor&);
    void resized() override;
    AzaCanvas& getCanvas() { return canvas; }

private:
    AzaStutterProcessor& proc;
    AzaCanvas canvas;
    juce::TooltipWindow tooltips { this, 600 };
};
