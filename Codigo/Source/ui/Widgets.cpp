#include "Widgets.h"
#include "BinaryData.h"

using namespace azaui;

namespace azaui
{
juce::Font font (float height, bool bold)
{
    static auto regular = juce::Typeface::createSystemTypefaceFor (BinaryData::LiberationSansRegular_ttf,
                                                                   BinaryData::LiberationSansRegular_ttfSize);
    static auto heavy = juce::Typeface::createSystemTypefaceFor (BinaryData::LiberationSansBold_ttf,
                                                                 BinaryData::LiberationSansBold_ttfSize);
    return juce::Font (juce::FontOptions (bold ? heavy : regular).withHeight (height));
}
}

AzaLookAndFeel::AzaLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, panelDark);
    setColour (juce::PopupMenu::textColourId, white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, yellow);
    setColour (juce::PopupMenu::highlightedTextColourId, black);
    setColour (juce::PopupMenu::headerTextColourId, yellow);
    setColour (juce::ComboBox::backgroundColourId, black);
    setColour (juce::ComboBox::outlineColourId, gold);
    setColour (juce::ComboBox::textColourId, white);
    setColour (juce::ComboBox::arrowColourId, yellow);
    setColour (juce::Slider::thumbColourId, yellow);
    setColour (juce::Slider::trackColourId, gold);
    setColour (juce::Slider::backgroundColourId, black);
    setColour (juce::Slider::textBoxTextColourId, white);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, white);
    setColour (juce::AlertWindow::backgroundColourId, panelDark);
    setColour (juce::AlertWindow::textColourId, white);
    setColour (juce::AlertWindow::outlineColourId, yellow);
    setColour (juce::TextEditor::backgroundColourId, black);
    setColour (juce::TextEditor::textColourId, white);
    setColour (juce::TextEditor::highlightColourId, gold.withAlpha (0.5f));
    setColour (juce::TextEditor::focusedOutlineColourId, yellow);
    setColour (juce::TextButton::buttonColourId, black);
    setColour (juce::TextButton::textColourOffId, yellow);
    setColour (juce::TooltipWindow::backgroundColourId, panelDark);
    setColour (juce::TooltipWindow::textColourId, white);
    setColour (juce::TooltipWindow::outlineColourId, gold);
}

juce::Typeface::Ptr AzaLookAndFeel::getTypefaceForFont (const juce::Font& f)
{
    return font (f.getHeight(), f.isBold()).getTypefacePtr();
}

void AzaLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    auto led = r.removeFromLeft (r.getHeight()).reduced (r.getHeight() * 0.22f);
    g.setColour (b.getToggleState() ? yellow : juce::Colour (0xff55534c));
    g.fillRoundedRectangle (led, 4.0f);
    g.setColour (over ? yellow : white);
    g.setFont (font (24.0f));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (8.0f), juce::Justification::centredLeft);
}

// ---------------- Knob ----------------
void Knob::Dial::paint (juce::Graphics& g)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const float prop = (float) valueToProportionOfLength (getValue());
    const float angle = juce::degreesToRadians (-135.0f + 270.0f * prop);

    juce::Path pointer;
    pointer.addRoundedRectangle (-4.5f, -54.0f, 9.0f, 47.0f, 4.0f);
    const auto t = juce::AffineTransform::rotation (angle).translated (c.x, c.y);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillPath (pointer, t.translated (1.5f, 2.0f));
    g.setColour (white);
    g.fillPath (pointer, t);

    if (hasKeyboardFocus (true) || isMouseOverOrDragging())
    {
        g.setColour (yellow.withAlpha (0.16f));
        g.drawEllipse (juce::Rectangle<float> (146.0f, 146.0f).withCentre (c), 3.0f);
    }
}

bool Knob::Dial::hitTest (int x, int y)
{
    return juce::Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) < 84.0f;
}

Knob::Knob (juce::RangedAudioParameter& p, juce::Point<int> c, juce::Rectangle<int> box)
    : centre (c), valueBox (box), param (p)
{
    setInterceptsMouseClicks (false, true);
    dial.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    dial.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    dial.setMouseDragSensitivity (220);
    dial.setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    dial.setTitle (p.getName (64));
    addAndMakeVisible (dial);

    value.setJustificationType (juce::Justification::centred);
    value.setFont (font (33.0f));
    value.setColour (juce::Label::textColourId, white);
    value.setColour (juce::Label::textWhenEditingColourId, yellow);
    value.setMinimumHorizontalScale (0.7f);
    value.setEditable (false, true);      // doble clic para escribir el valor
    addAndMakeVisible (value);

    attachment = std::make_unique<juce::SliderParameterAttachment> (p, dial);
    dial.setDoubleClickReturnValue (true, p.convertFrom0to1 (p.getDefaultValue()));
    dial.onValueChange = [this] { value.setText (param.getCurrentValueAsText(), juce::dontSendNotification);
                                  dial.repaint(); };
    value.onTextChange = [this]
    {
        param.beginChangeGesture();
        param.setValueNotifyingHost (param.getValueForText (value.getText()));
        param.endChangeGesture();
        value.setText (param.getCurrentValueAsText(), juce::dontSendNotification);
    };
    dial.onValueChange();
}

void Knob::resized()
{
    dial.setBounds (juce::Rectangle<int> (170, 170).withCentre (centre));
    value.setBounds (valueBox);
}

// ---------------- botones ----------------
LedButton::LedButton (juce::RangedAudioParameter& p)
    : juce::Button (p.getName (64)), attachment (p, *this)
{
    setClickingTogglesState (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    attachment.sendInitialUpdate();
}

void LedButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    // el LED esta centrado en (38, 28) dentro del boton de la imagen
    const auto led = juce::Rectangle<float> (31.0f, 26.0f).withCentre ({ 38.0f, 28.0f });
    g.setColour (black);
    g.fillRoundedRectangle (led.expanded (3.0f), 7.0f);
    if (getToggleState())
    {
        for (int i = 5; i >= 1; --i)
        {
            g.setColour (yellow.withAlpha (0.07f));
            g.fillRoundedRectangle (led.expanded ((float) i * 2.2f), 7.0f + (float) i);
        }
        g.setGradientFill ({ juce::Colour (0xfffff45a), led.getCentre(), gold, led.getTopLeft(), true });
    }
    else
        g.setColour (juce::Colour (0xff66645d));
    g.fillRoundedRectangle (led, 5.0f);

    if (over || down)
    {
        g.setColour (yellow.withAlpha (down ? 0.16f : 0.08f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (3.0f), 10.0f);
    }
}

StutterButton::StutterButton (juce::RangedAudioParameter& p)
    : juce::Button ("STUTTER ON/OFF"), attachment (p, *this)
{
    on  = juce::ImageCache::getFromMemory (BinaryData::boton_on_png,  BinaryData::boton_on_pngSize);
    off = juce::ImageCache::getFromMemory (BinaryData::boton_off_png, BinaryData::boton_off_pngSize);
    setClickingTogglesState (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    attachment.sendInitialUpdate();
}

void StutterButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    g.drawImageAt (getToggleState() ? on : off, 0, 0);
    // indicador de actividad: barra de nivel bajo el icono
    if (getToggleState() && active)
    {
        const float w = 190.0f * juce::jlimit (0.0f, 1.0f, std::sqrt (level));
        g.setColour (black.withAlpha (0.85f));
        g.fillRoundedRectangle (juce::Rectangle<float> (w, 6.0f).withCentre ({ 135.0f, 180.0f }), 3.0f);
    }
    if (over || down)
    {
        g.setColour (juce::Colours::white.withAlpha (down ? 0.18f : 0.08f));
        g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (8.0f), 14.0f);
    }
}

// ---------------- lista de presets ----------------
void PresetList::update (const juce::StringArray& n, const juce::String& c)
{
    const bool changed = c != current || n != names;
    if (! changed) return;
    names = n;
    current = c;
    const int i = names.indexOf (current);
    if (i >= 0)
    {
        if (i < first) first = i;
        if (i >= first + visibleRows) first = i - visibleRows + 1;
    }
    scroll (0);
}

void PresetList::scroll (int rows)
{
    first = juce::jlimit (0, juce::jmax (0, names.size() - visibleRows), first + rows);
    repaint();
}

void PresetList::paint (juce::Graphics& g)
{
    const float row = (float) getHeight() / visibleRows;
    for (int i = 0; i < visibleRows && first + i < names.size(); ++i)
    {
        const auto& name = names[first + i];
        auto r = juce::Rectangle<float> (0, row * (float) i, (float) getWidth(), row);
        const bool selected = name == current;
        if (selected)
        {
            g.setColour (yellow);
            g.fillRect (r);
        }
        g.setColour (selected ? black : white);
        g.setFont (font (selected ? 30.0f : 28.0f, selected));
        g.drawText (name, r.withTrimmedLeft (14.0f), juce::Justification::centredLeft, true);
    }
}

void PresetList::mouseDown (const juce::MouseEvent& e)
{
    const int i = first + (int) (e.position.y / ((float) getHeight() / visibleRows));
    if (juce::isPositiveAndBelow (i, names.size()) && onChoose)
        onChoose (names[i]);
}

void PresetList::mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    wheel += w.deltaY * (w.isReversed ? -1.0f : 1.0f);
    if (std::abs (wheel) >= 0.08f)
    {
        scroll (wheel > 0 ? -1 : 1);
        wheel = 0;
    }
}
