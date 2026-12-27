#pragma once
#include "Widgets.h"
#include "../Parameters.h"

// Ajustes avanzados (engranaje). Se abre sobre la zona de perillas sin cambiar el diseno.
class SettingsPanel final : public juce::Component
{
public:
    explicit SettingsPanel (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void()> onClose;

private:
    struct Row
    {
        juce::Label label;
        std::unique_ptr<juce::Component> control;
        std::unique_ptr<juce::SliderParameterAttachment> slider;
        std::unique_ptr<juce::ComboBoxParameterAttachment> combo;
        std::unique_ptr<juce::ButtonParameterAttachment> toggle;
    };
    juce::OwnedArray<Row> rows;
    juce::TextButton close { "X" };
};
