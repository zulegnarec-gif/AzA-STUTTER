#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_processors/juce_audio_processors.h>

namespace azaui
{
    const juce::Colour yellow { 0xffffd800 }, gold { 0xffe0ab12 }, black { 0xff0b0b09 },
                       panelDark { 0xff141310 }, white { 0xfff4f4f2 };
    juce::Font font (float height, bool bold = false);
}

class AzaLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    AzaLookAndFeel();
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
};

// Perilla: la tapa y el arco vienen de la imagen; aqui se dibuja el indicador y el valor.
class Knob final : public juce::Component
{
public:
    Knob (juce::RangedAudioParameter&, juce::Point<int> centre, juce::Rectangle<int> valueBox);
    void resized() override;

private:
    struct Dial final : public juce::Slider
    {
        void paint (juce::Graphics&) override;
        bool hitTest (int x, int y) override;
    };
    juce::Point<int> centre;
    juce::Rectangle<int> valueBox;
    juce::RangedAudioParameter& param;
    Dial dial;
    juce::Label value;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;
};

// LED de un boton de efecto (todo el boton es clicable)
class LedButton final : public juce::Button
{
public:
    LedButton (juce::RangedAudioParameter&);
    void paintButton (juce::Graphics&, bool over, bool down) override;
private:
    juce::ButtonParameterAttachment attachment;
};

class StutterButton final : public juce::Button
{
public:
    StutterButton (juce::RangedAudioParameter&);
    void paintButton (juce::Graphics&, bool over, bool down) override;
    bool active = false;   // el audio se esta repitiendo ahora
    float level = 0.0f;
private:
    juce::Image on, off;
    juce::ButtonParameterAttachment attachment;
};

// zona clicable transparente sobre un icono de la imagen
class HotSpot final : public juce::Button
{
public:
    explicit HotSpot (const juce::String& tip) : juce::Button (tip)
    {
        setTooltip (tip);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        if (over || down)
        {
            g.setColour (azaui::yellow.withAlpha (down ? 0.22f : 0.10f));
            g.fillRoundedRectangle (getLocalBounds().toFloat(), 10.0f);
        }
    }
};

class PresetList final : public juce::Component
{
public:
    std::function<void (const juce::String&)> onChoose;
    void update (const juce::StringArray& names, const juce::String& current);
    void scroll (int rows);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    static constexpr int visibleRows = 6;
private:
    juce::StringArray names;
    juce::String current;
    int first = 0;
    float wheel = 0;
public:
    HotSpot up { "Subir" }, down { "Bajar" };
};
