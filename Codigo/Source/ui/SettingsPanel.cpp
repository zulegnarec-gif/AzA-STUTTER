#include "SettingsPanel.h"

SettingsPanel::SettingsPanel (juce::AudioProcessorValueTreeState& s)
{
    using namespace aza;
    const std::pair<const char*, const char*> items[] = {
        { ID::repeats, "Repeticiones" },       { ID::filterType, "Tipo de filtro" },
        { ID::reverse, "Reverse" },            { ID::cutoff, "Corte del filtro" },
        { ID::pitchStep, "Tono por repetición" }, { ID::drive, "Distorsión (drive)" },
        { ID::pitchFx, "Modo Pitch FX" },      { ID::reverbAmt, "Reverb" },
        { ID::delayTime, "Tiempo de delay" },  { ID::delayFb, "Feedback del delay" },
        { ID::midiMode, "Activar con nota MIDI" }, { ID::chorusAmt, "Chorus" } };

    for (const auto& [id, text] : items)
    {
        auto* row = rows.add (new Row());
        auto* param = s.getParameter (id);
        row->label.setText (juce::String::fromUTF8 (text), juce::dontSendNotification);
        row->label.setFont (azaui::font (25.0f));
        addAndMakeVisible (row->label);

        if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (param))
        {
            auto box = std::make_unique<juce::ComboBox>();
            box->addItemList (choice->choices, 1);
            row->combo = std::make_unique<juce::ComboBoxParameterAttachment> (*param, *box);
            row->control = std::move (box);
        }
        else if (dynamic_cast<juce::AudioParameterBool*> (param) != nullptr)
        {
            auto button = std::make_unique<juce::ToggleButton> ("Activado");
            row->toggle = std::make_unique<juce::ButtonParameterAttachment> (*param, *button);
            row->control = std::move (button);
        }
        else
        {
            auto slider = std::make_unique<juce::Slider> (juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight);
            slider->setTextBoxStyle (juce::Slider::TextBoxRight, false, 110, 34);
            row->slider = std::make_unique<juce::SliderParameterAttachment> (*param, *slider);
            row->control = std::move (slider);
        }
        row->control->setTitle (row->label.getText());
        addAndMakeVisible (*row->control);
    }
    close.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (close);
}

void SettingsPanel::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2.0f);
    g.setColour (azaui::panelDark);
    g.fillRoundedRectangle (r, 18.0f);
    g.setColour (azaui::yellow);
    g.drawRoundedRectangle (r, 18.0f, 3.0f);
    g.setFont (azaui::font (28.0f, true));
    g.drawText (juce::String::fromUTF8 ("CONFIGURACIÓN"), getLocalBounds().removeFromTop (58).withTrimmedLeft (28),
                juce::Justification::centredLeft);
}

void SettingsPanel::resized()
{
    close.setBounds (getWidth() - 60, 12, 44, 38);
    const int colW = (getWidth() - 40) / 2;
    for (int i = 0; i < rows.size(); ++i)
    {
        juce::Rectangle<int> r (24 + (i % 2) * colW, 66 + (i / 2) * 50, colW - 24, 40);
        rows[i]->label.setBounds (r.removeFromLeft (270));
        rows[i]->control->setBounds (r);
    }
}
