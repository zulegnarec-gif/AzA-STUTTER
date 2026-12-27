#include "PresetManager.h"
#include "../Parameters.h"

namespace aza
{
namespace
{
    // bits de efectos
    enum { RV = 1, DL = 2, PF = 4, DS = 8, FL = 16, CH = 32 };

    struct Factory
    {
        const char* name;
        int speed; float gate, pitch, mix, out; int fx;
        int repeats; bool reverse; float step; int fxMode, filterType; float cutoff, drive, reverb;
        int delayTime; float delayFb, chorus;
    };

    // speed: 0=1/1 2=1/2 5=1/4 8=1/8 9=1/8T 10=1/16 11=1/16T 12=1/32 13=1/32T 14=Dembow 15=TrapRoll 16=Acelerar
    // repeats: 0=2 1=3 2=4 3=6 4=8 5=16
    const Factory factory[] =
    {
     // nombre              spd gate pitch  mix  out  efectos        rep rev  step fx ft  corte  drv rvb dt  fb  cho
      { "Trap Stutter 1",    8,  50,   0,   100,  0,  RV|FL|CH,       2, false, 0, 0, 0, 12000, 40, 18, 2, 35, 30 },
      { "Trap Stutter 2",   15,  80,   0,   100,  0,  RV|DL|FL,       2, false, 0, 0, 0, 14000, 40, 15, 1, 30, 30 },
      { "Vocal Glitch",     12,  70,   0,   100, -1,  DS|FL,          3, false, 2, 0, 0, 11000, 35, 10, 3, 30, 20 },
      { "Robot Talk",       10,  90,  -2,   100, -1,  PF|FL|CH,       1, false, 0, 0, 0,  7000, 30, 10, 2, 25, 55 },
      { "Dembow Style",     14,  65,   0,    90,  0,  RV|FL,          2, false, 0, 0, 0, 15000, 30, 14, 2, 30, 20 },
      { "Slow Stutter",      5,  85,   0,   100,  0,  RV|DL,          0, false, 0, 0, 0, 12000, 30, 28, 1, 40, 20 },
      { "Fast Repeater",    12,  60,   0,   100,  0,  FL,             4, false, 0, 0, 0, 16000, 30, 10, 3, 25, 20 },
      { "Drill Vocal",       9,  60,  -3,   100,  0,  RV|DS|FL,       1, false, 0, 0, 0,  6500, 28, 20, 2, 30, 20 },
      { "Reggaeton Chops",  10,  55,   0,    85,  0,  RV|DL|CH,       2, false, 0, 0, 0, 12000, 30, 16, 1, 28, 35 },
      { "Reverse Vocal",     5,  95,   0,   100,  0,  RV|DL,          0, true,  0, 0, 0, 12000, 30, 30, 2, 35, 20 },
      { "Pitch Down",        8,  85,  -7,   100,  0,  RV|FL,          2, false, 0, 0, 0,  8000, 30, 18, 2, 30, 20 },
      { "Pitch Up",          8,  75,   7,   100,  0,  RV|CH,          2, false, 0, 0, 0, 12000, 30, 18, 2, 30, 40 },
      { "Telephone Voice",   8, 100,   0,   100,  0,  DS|FL,          2, false, 0, 0, 2,  3200, 22, 10, 2, 25, 20 },
      { "Digital Chaos",    16,  60,   0,   100, -3,  PF|DS|DL|FL|CH, 3, true,  3, 3, 0,  9000, 60, 20, 3, 55, 60 },
      { "Rhythmic Gate",    10,  45,   0,   100,  0,  0,              0, false, 0, 0, 0, 12000, 30, 10, 2, 30, 20 },
      { "Vocal Bounce",      9,  55,   0,    95,  0,  RV|DL,          1, false,-2, 0, 0, 12000, 30, 15, 2, 35, 20 },
      { "Extreme Stutter",  13,  75,   0,   100, -3,  PF|DS|FL|RV,    5, false, 1, 3, 0, 10000, 65, 15, 3, 40, 30 },
      { "Clean Repeater",    8, 100,   0,   100,  0,  0,              2, false, 0, 0, 0, 18000,  0,  0, 2, 30,  0 },
    };
}

juce::StringArray PresetManager::factoryNames()
{
    juce::StringArray names;
    for (const auto& f : factory) names.add (f.name);
    return names;
}

juce::File PresetManager::userFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
              .getChildFile ("AZA").getChildFile ("AzA-STUTTER").getChildFile ("Presets");
}

juce::StringArray PresetManager::allNames() const
{
    auto names = factoryNames();
    auto files = userFolder().findChildFiles (juce::File::findFiles, false, "*.azapreset");
    files.sort();
    for (const auto& f : files)
        names.addIfNotAlreadyThere (f.getFileNameWithoutExtension());
    return names;
}

juce::String PresetManager::currentName() const
{
    return apvts.state.getProperty ("presetName", "Trap Stutter 1").toString();
}

bool PresetManager::isUserPreset (const juce::String& name) const
{
    return ! factoryNames().contains (name) && userFolder().getChildFile (name + ".azapreset").existsAsFile();
}

void PresetManager::set (const juce::String& id, float value)
{
    if (auto* param = apvts.getParameter (id))
    {
        const float norm = param->convertTo0to1 (value);
        if (std::abs (norm - param->getValue()) < 1.0e-6f) return;
        param->beginChangeGesture();
        param->setValueNotifyingHost (norm);
        param->endChangeGesture();
    }
}

bool PresetManager::load (const juce::String& name)
{
    const int index = factoryNames().indexOf (name);
    if (index >= 0)
    {
        const auto& f = factory[index];
        set (ID::speed, (float) f.speed);       set (ID::gate, f.gate);
        set (ID::pitch, f.pitch);               set (ID::mix, f.mix);
        set (ID::output, f.out);                set (ID::stutterOn, 1.0f);
        set (ID::reverbOn,  (f.fx & RV) ? 1.0f : 0.0f);
        set (ID::delayOn,   (f.fx & DL) ? 1.0f : 0.0f);
        set (ID::pitchFxOn, (f.fx & PF) ? 1.0f : 0.0f);
        set (ID::distOn,    (f.fx & DS) ? 1.0f : 0.0f);
        set (ID::filterOn,  (f.fx & FL) ? 1.0f : 0.0f);
        set (ID::chorusOn,  (f.fx & CH) ? 1.0f : 0.0f);
        set (ID::repeats, (float) f.repeats);   set (ID::reverse, f.reverse ? 1.0f : 0.0f);
        set (ID::pitchStep, f.step);            set (ID::pitchFx, (float) f.fxMode);
        set (ID::filterType, (float) f.filterType); set (ID::cutoff, f.cutoff);
        set (ID::drive, f.drive);               set (ID::reverbAmt, f.reverb);
        set (ID::delayTime, (float) f.delayTime); set (ID::delayFb, f.delayFb);
        set (ID::chorusAmt, f.chorus);
        // "midi_mode" es una preferencia de uso: los presets no la cambian
    }
    else
    {
        auto xml = juce::XmlDocument::parse (userFolder().getChildFile (name + ".azapreset"));
        if (xml == nullptr || ! xml->hasTagName ("AzaPreset")) return false;
        for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
        {
            const auto id = e->getStringAttribute ("id");
            if (id != ID::midiMode)
                set (id, (float) e->getDoubleAttribute ("value"));
        }
    }
    apvts.state.setProperty ("presetName", name, nullptr);
    return true;
}

void PresetManager::step (int delta)
{
    const auto names = allNames();
    const int n = names.size();
    const int i = juce::jmax (0, names.indexOf (currentName()));
    load (names[((i + delta) % n + n) % n]);
}

bool PresetManager::saveUser (const juce::String& requested)
{
    const auto name = juce::File::createLegalFileName (requested).trim();
    if (name.isEmpty() || factoryNames().contains (name, true)) return false;

    juce::XmlElement xml ("AzaPreset");
    for (auto* p : apvts.processor.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            auto* e = xml.createNewChildElement ("PARAM");
            e->setAttribute ("id", r->getParameterID());
            e->setAttribute ("value", (double) r->convertFrom0to1 (r->getValue()));
        }

    if (userFolder().createDirectory().failed()) return false;
    if (! xml.writeTo (userFolder().getChildFile (name + ".azapreset"))) return false;
    apvts.state.setProperty ("presetName", name, nullptr);
    return true;
}

bool PresetManager::deleteUser (const juce::String& name)
{
    if (! isUserPreset (name)) return false;
    const bool ok = userFolder().getChildFile (name + ".azapreset").deleteFile();
    if (ok) load (factoryNames()[0]);
    return ok;
}
}
