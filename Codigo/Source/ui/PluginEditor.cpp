#include "PluginEditor.h"
#include "BinaryData.h"

using namespace azaui;
using namespace aza;

AzaCanvas::AzaCanvas (AzaStutterProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    setSize (width, height);
    setOpaque (true);
    panel = juce::ImageCache::getFromMemory (BinaryData::panel_png, BinaryData::panel_pngSize);
    glowL = juce::ImageCache::getFromMemory (BinaryData::onda_izq_png, BinaryData::onda_izq_pngSize);
    glowR = juce::ImageCache::getFromMemory (BinaryData::onda_der_png, BinaryData::onda_der_pngSize);

    auto& s = proc.apvts;
    const char* knobIds[] = { ID::speed, ID::gate, ID::pitch, ID::mix, ID::output };
    const juce::Point<int> centres[] = { { 235, 416 }, { 490, 416 }, { 743, 415 }, { 996, 416 }, { 1247, 415 } };
    const juce::Rectangle<int> boxes[] = { { 157, 512, 157, 45 }, { 415, 513, 151, 45 }, { 669, 513, 147, 45 },
                                           { 918, 513, 151, 45 }, { 1172, 513, 148, 45 } };
    for (int i = 0; i < 5; ++i)
    {
        auto* k = knobs.add (new Knob (*s.getParameter (knobIds[i]), centres[i], boxes[i]));
        addAndMakeVisible (k);
        k->setBounds (getLocalBounds());
    }

    const std::pair<const char*, juce::Rectangle<int>> fx[] = {
        { ID::reverbOn, { 55, 656, 203, 58 } },  { ID::delayOn, { 55, 719, 203, 58 } },
        { ID::filterOn, { 55, 783, 203, 58 } },  { ID::pitchFxOn, { 288, 656, 208, 58 } },
        { ID::distOn, { 288, 719, 208, 58 } },   { ID::chorusOn, { 288, 783, 208, 58 } } };
    for (const auto& [id, r] : fx)
    {
        auto* b = leds.add (new LedButton (*s.getParameter (id)));
        b->setBounds (r);
        addAndMakeVisible (b);
    }

    stutterButton = std::make_unique<StutterButton> (*s.getParameter (ID::stutterOn));
    stutterButton->setBounds (611, 639, 271, 200);
    addAndMakeVisible (*stutterButton);

    struct { juce::Button& b; juce::Rectangle<int> r; } spots[] = {
        { prev, { 428, 180, 58, 56 } },  { next, { 1004, 180, 58, 56 } },
        { presetBox, { 490, 180, 510, 56 } },
        { menu, { 1258, 78, 62, 60 } },  { gear, { 1352, 76, 64, 64 } },
        { list.up, { 1398, 666, 42, 40 } }, { list.down, { 1398, 802, 42, 40 } } };
    for (auto& sp : spots)
    {
        sp.b.setBounds (sp.r);
        addAndMakeVisible (sp.b);
    }

    list.setBounds (999, 657, 386, 204);
    addAndMakeVisible (list);
    list.onChoose = [this] (const juce::String& n) { proc.presets.load (n); timerCallback(); };
    list.up.onClick = [this] { list.scroll (-1); };
    list.down.onClick = [this] { list.scroll (1); };
    prev.onClick = [this] { proc.presets.step (-1); timerCallback(); };
    next.onClick = [this] { proc.presets.step (1); timerCallback(); };
    menu.onClick = [this] { showMenu(); };
    gear.onClick = [this] { toggleSettings(); };
    presetBox.onClick = [this]
    {
        juce::PopupMenu m;
        juce::StringArray names = proc.presets.allNames();
        juce::Component::SafePointer<AzaCanvas> safe (this);
        for (int i = 0; i < names.size(); ++i)
            m.addItem (i + 1, names[i], true, names[i] == proc.presets.currentName());
        m.setLookAndFeel (&lnf);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (presetBox).withParentComponent (getParentComponent()),
                         [safe, names] (int r)
                         {
                             if (safe != nullptr && r > 0) safe->proc.presets.load (names[r - 1]);
                         });
    };

    settings = std::make_unique<SettingsPanel> (s);
    settings->setBounds (150, 242, 1181, 380);
    settings->onClose = [this] { toggleSettings(); };
    addChildComponent (*settings);

    timerCallback();
    startTimerHz (30);
}

AzaCanvas::~AzaCanvas()
{
    stopTimer();
    dialog.reset();
    setLookAndFeel (nullptr);
}

void AzaCanvas::toggleSettings()
{
    settings->setVisible (! settings->isVisible());
    if (settings->isVisible()) settings->toFront (false);
}

void AzaCanvas::timerCallback()
{
    const auto name = proc.presets.currentName();
    if (name != shownPreset)
    {
        shownPreset = name;
        list.update (proc.presets.allNames(), name);
        repaint (640, 186, 370, 46);
    }

    // si no llega audio, el indicador se apaga solo
    const float level = proc.uiLevel.load();
    proc.uiLevel.store (level * 0.85f);
    const float g = juce::jlimit (0.0f, 1.0f, std::sqrt (level));
    const bool active = proc.uiStuttering.load() && level > 0.002f;
    if (std::abs (g - glow) > 0.01f || active != stutterButton->active)
    {
        glow = g;
        stutterButton->active = active;
        stutterButton->level = level;
        stutterButton->repaint();
        repaint (7, 250, 134, 320);
        repaint (1341, 250, 134, 320);
    }
}

void AzaCanvas::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageAt (panel, 0, 0);
    if (glow > 0.01f)
    {
        g.setOpacity (glow);
        g.drawImageAt (glowL, 7, 250);
        g.drawImageAt (glowR, 1341, 250);
        g.setOpacity (1.0f);
    }
    g.setColour (yellow);
    g.setFont (font (36.0f));
    g.drawFittedText (shownPreset, 658, 186, 330, 46, juce::Justification::centredLeft, 1, 0.7f);
}

void AzaCanvas::showMenu()
{
    juce::String current = proc.presets.currentName();
    juce::Component::SafePointer<AzaCanvas> safe (this);
    juce::PopupMenu m;
    m.addSectionHeader ("AzA-STUTTER " JucePlugin_VersionString);
    m.addItem (1, "Guardar preset como...");
    m.addItem (2, "Eliminar preset de usuario", proc.presets.isUserPreset (current));
    m.addItem (3, "Abrir carpeta de presets");
    m.addSeparator();
    m.addItem (4, "Restaurar Trap Stutter 1");
    juce::PopupMenu sizes;
    const int percents[] = { 45, 52, 65, 80, 100 };
    for (int i = 0; i < 5; ++i)
        sizes.addItem (10 + i, juce::String (width * percents[i] / 100) + " x " + juce::String (height * percents[i] / 100));
    m.addSubMenu (juce::String::fromUTF8 ("Tamaño de ventana"), sizes);
    m.setLookAndFeel (&lnf);

    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (menu).withParentComponent (getParentComponent()),
        [safe, current] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& c = *safe;
            if (r == 1) c.promptSave();
            if (r == 2) { c.proc.presets.deleteUser (current); c.shownPreset.clear(); }
            if (r == 3) { PresetManager::userFolder().createDirectory(); PresetManager::userFolder().revealToUser(); }
            if (r == 4) c.proc.presets.load ("Trap Stutter 1");
            if (r >= 10 && r <= 14)
                if (auto* ed = c.findParentComponentOfClass<juce::AudioProcessorEditor>())
                {
                    const int pc[] = { 45, 52, 65, 80, 100 };
                    ed->setSize (width * pc[r - 10] / 100, height * pc[r - 10] / 100);
                }
        });
}

void AzaCanvas::promptSave()
{
    dialog = std::make_unique<juce::AlertWindow> ("Guardar preset", "Nombre del preset:",
                                                  juce::MessageBoxIconType::NoIcon);
    dialog->setLookAndFeel (&lnf);
    dialog->addTextEditor ("name", proc.presets.isUserPreset (proc.presets.currentName())
                                       ? proc.presets.currentName() : "Mi preset");
    dialog->addButton ("Guardar", 1, juce::KeyPress (juce::KeyPress::returnKey));
    dialog->addButton ("Cancelar", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    // dentro de la ventana del plugin, para que ningun DAW la esconda detras
    auto* parent = getParentComponent();
    parent->addAndMakeVisible (*dialog);
    dialog->centreWithSize (dialog->getWidth(), dialog->getHeight());
    dialog->enterModalState (true, juce::ModalCallbackFunction::create (
        [safe = juce::Component::SafePointer<AzaCanvas> (this)] (int r)
        {
            if (safe == nullptr || safe->dialog == nullptr) return;
            if (r == 1 && safe->proc.presets.saveUser (safe->dialog->getTextEditorContents ("name")))
                safe->shownPreset.clear();
            safe->dialog->setVisible (false);
        }), false);
}

AzaStutterEditor::AzaStutterEditor (AzaStutterProcessor& p)
    : juce::AudioProcessorEditor (p), proc (p), canvas (p)
{
    addAndMakeVisible (canvas);
    const int saved = (int) proc.apvts.state.getProperty ("uiWidth", 770);
    setResizable (true, true);
    setResizeLimits (667, 409, 1481, 909);
    getConstrainer()->setFixedAspectRatio ((double) AzaCanvas::width / AzaCanvas::height);
    const int w = juce::jlimit (667, 1481, saved);
    setSize (w, juce::roundToInt (w * (double) AzaCanvas::height / AzaCanvas::width));
}

void AzaStutterEditor::resized()
{
    const float scale = (float) getWidth() / (float) AzaCanvas::width;
    canvas.setTransform (juce::AffineTransform::scale (scale));
    proc.apvts.state.setProperty ("uiWidth", getWidth(), nullptr);
}
