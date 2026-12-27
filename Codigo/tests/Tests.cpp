// Pruebas del motor: se ejecutan sin DAW.  AzaTests [carpeta_para_capturas]
#include "PluginProcessor.h"
#include "ui/PluginEditor.h"
#include <cstdio>
#include <new>

static std::atomic<long> allocations { 0 };
static std::atomic<bool> counting { false };
void* operator new (std::size_t n)
{
    if (counting) ++allocations;
    if (auto* p = std::malloc (n ? n : 1)) return p;
    throw std::bad_alloc();
}
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }

static int failures = 0;
static void check (bool ok, const char* text, const juce::String& extra = {})
{
    const auto what = juce::String::fromUTF8 (text) + extra;
    std::printf ("[%s] %s\n", ok ? "OK" : "FALLO", what.toRawUTF8());
    if (! ok) ++failures;
}

struct Head : juce::AudioPlayHead
{
    double ppq = 0, bpm = 120;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (true); return p;
    }
};

struct Rig
{
    AzaStutterProcessor proc;
    Head head;
    double sr;
    int block;
    long long pos = 0;
    Rig (double rate = 48000, int blockSize = 512) : sr (rate), block (blockSize)
    {
        proc.setPlayHead (&head);
        proc.setRateAndBufferSizeDetails (sr, block);
        proc.prepareToPlay (sr, block);
    }
    void set (const char* id, float v)
    {
        auto* p = proc.apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
    }
    void dryOnly()
    {
        for (auto* id : { "reverb_on", "delay_on", "pitchfx_on", "dist_on", "filter_on", "chorus_on" })
            set (id, 0);
    }
    // entrada: funcion del indice de muestra
    std::vector<float> run (int n, std::function<float (long long)> in, juce::MidiBuffer* midi = nullptr)
    {
        std::vector<float> out;
        out.reserve ((size_t) n);
        juce::AudioBuffer<float> b (2, block);
        juce::MidiBuffer empty;
        while ((int) out.size() < n)
        {
            const int m = juce::jmin (block, n - (int) out.size());
            b.setSize (2, m, false, false, true);
            for (int i = 0; i < m; ++i)
                for (int c = 0; c < 2; ++c) b.setSample (c, i, in (pos + i));
            head.ppq = (double) pos * head.bpm / (60.0 * sr);
            proc.processBlock (b, midi != nullptr ? *midi : empty);
            if (midi != nullptr) midi->clear();
            for (int i = 0; i < m; ++i) out.push_back (b.getSample (0, i));
            pos += m;
        }
        return out;
    }
};

static float peak (const std::vector<float>& v, int a, int b)
{
    float m = 0; for (int i = a; i < b; ++i) m = juce::jmax (m, std::abs (v[(size_t) i])); return m;
}
static float maxJump (const std::vector<float>& v)
{
    float m = 0; for (size_t i = 1; i < v.size(); ++i) m = juce::jmax (m, std::abs (v[i] - v[i - 1])); return m;
}
static double frequency (const std::vector<float>& v, int a, int b, double sr)
{
    int crossings = 0; for (int i = a + 1; i < b; ++i) crossings += (v[(size_t) i - 1] <= 0 && v[(size_t) i] > 0) ? 1 : 0;
    return crossings * sr / (b - a);
}

static std::function<float (long long)> sine (double f, double sr, float amp = 0.5f)
{
    return [=] (long long i) { return amp * (float) std::sin (juce::MathConstants<double>::twoPi * f * (double) i / sr); };
}
// ruido determinista: cada muestra es distinta, para comprobar que se repite el fragmento exacto
static float noise (long long i)
{
    auto x = (juce::uint64) i * 0x9E3779B97F4A7C15ull; x ^= x >> 31; x *= 0xBF58476D1CE4E5B9ull; x ^= x >> 29;
    return (float) ((double) (x & 0xffffff) / 0x800000 - 1.0) * 0.4f;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int beat = 24000, eighth = 12000;   // 120 BPM a 48 kHz

    {   // el stutter repite exactamente el fragmento capturado
        Rig r; r.dryOnly(); r.set ("gate", 100); r.set ("filter_on", 0);
        auto out = r.run (eighth * 8, noise);
        float err = 0;
        for (int rep = 1; rep < 4; ++rep)
            for (int i = 400; i < eighth - 400; ++i)
                err = juce::jmax (err, std::abs (out[(size_t) (rep * eighth + i)] - noise (i)));
        check (err < 1.0e-4f, "1/8 a 120 BPM: las repeticiones 2-4 son copia del primer corte (error ", juce::String (juce::String (err)) + ")");
        err = 0;
        for (int i = 400; i < eighth - 400; ++i) err = juce::jmax (err, std::abs (out[(size_t) (4 * eighth + i)] - noise (4 * eighth + i)));
        check (err < 1.0e-4f, "nuevo ciclo: vuelve a capturar en directo");
    }
    {   // tempo distinto
        Rig r; r.head.bpm = 150; r.dryOnly(); r.set ("gate", 100);
        const int e = 9600; auto out = r.run (e * 4, noise);
        float err = 0; for (int i = 400; i < e - 400; ++i) err = juce::jmax (err, std::abs (out[(size_t) (e + i)] - noise (i)));
        check (err < 1.0e-4f, "sigue el BPM del host (150 BPM)");
    }
    {   // reverse
        Rig r; r.dryOnly(); r.set ("gate", 100); r.set ("reverse", 1);
        auto out = r.run (eighth * 2, noise);
        float err = 0; for (int i = 400; i < eighth - 400; ++i) err = juce::jmax (err, std::abs (out[(size_t) (eighth + i)] - noise (eighth - 1 - i)));
        check (err < 1.0e-4f, "Reverse invierte el fragmento");
    }
    {   // gate
        Rig r; r.dryOnly(); r.set ("gate", 50);
        auto out = r.run (eighth * 4, sine (220, 48000));
        check (peak (out, eighth + 7000, eighth + 11800) < 1.0e-4f && peak (out, eighth + 1000, eighth + 5000) > 0.4f,
               "Gate 50%: suena la primera mitad y calla la segunda");
    }
    {   // sin clicks
        Rig r; r.dryOnly();
        float worst = 0;
        for (int speed = 0; speed < 17; ++speed)
        {
            r.set ("speed", (float) speed); r.set ("gate", speed % 2 ? 100.0f : 60.0f);
            worst = juce::jmax (worst, maxJump (r.run (48000, sine (220, 48000))));
        }
        check (worst < 0.05f, "17 velocidades sin saltos bruscos (salto max ", juce::String (juce::String (worst)) + ")");
    }
    {   // activar y desactivar efectos
        Rig r; float worst = 0;
        r.run (48000, sine (220, 48000, 0.3f));
        for (auto* id : { "reverb_on", "delay_on", "pitchfx_on", "dist_on", "filter_on", "chorus_on", "stutter_on" })
            for (int k = 0; k < 4; ++k)
            {
                auto* p = r.proc.apvts.getParameter (id);
                p->setValueNotifyingHost (p->getValue() > 0.5f ? 0.0f : 1.0f);
                worst = juce::jmax (worst, maxJump (r.run (4096, sine (220, 48000, 0.3f))));
            }
        check (worst < 0.2f, "conmutar efectos no produce clicks (salto max ", juce::String (juce::String (worst)) + ")");
    }
    {   // pitch
        for (float st : { 12.0f, -12.0f })
        {
            Rig r; r.dryOnly(); r.set ("stutter_on", 0); r.set ("pitch", st);
            auto out = r.run (96000, sine (440, 48000));
            const double f = frequency (out, 24000, 96000, 48000), want = st > 0 ? 880 : 220;
            check (std::abs (f - want) < want * 0.06, "pitch ", juce::String (juce::String (st) + " st: " + juce::String (f, 1)) + " Hz");
        }
    }
    {   // mix 0 y stutter off = transparente
        Rig r; r.set ("mix", 0); auto out = r.run (48000, noise);
        float err = 0; for (int i = 2000; i < 48000; ++i) err = juce::jmax (err, std::abs (out[(size_t) i] - noise (i)));
        check (err < 1.0e-6f, "Mix 0%: señal original intacta");
        Rig r2; r2.dryOnly(); r2.set ("stutter_on", 0); out = r2.run (48000, noise);
        err = 0; for (int i = 0; i < 48000; ++i) err = juce::jmax (err, std::abs (out[(size_t) i] - noise (i)));
        check (err < 1.0e-6f, "Stutter OFF sin efectos: transparente");
    }
    {   // clipping
        Rig r; r.set ("output", 24); r.set ("dist_on", 1);
        auto out = r.run (96000, sine (100, 48000, 1.5f));
        check (peak (out, 0, 96000) <= 0.99f, "protección: pico ", juce::String (peak (out, 0, 96000)));
    }
    {   // MIDI
        Rig r; r.dryOnly(); r.set ("gate", 100); r.set ("midi_mode", 1);
        auto out = r.run (eighth * 2, noise);
        float err = 0; for (int i = 400; i < eighth - 400; ++i) err = juce::jmax (err, std::abs (out[(size_t) (eighth + i)] - noise (eighth + i)));
        check (err < 1.0e-4f, "modo MIDI sin nota: no repite");
        juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
        const auto start = r.pos;
        out = r.run (eighth * 6, noise, &m);
        float diff = 0; for (int i = 0; i < eighth * 6; ++i) diff = juce::jmax (diff, std::abs (out[(size_t) i] - noise (start + i)));
        check (diff > 0.1f, "modo MIDI con nota: repite");
    }
    {   // presets
        Rig r; int bad = 0; float worst = 0;
        for (const auto& name : aza::PresetManager::factoryNames())
        {
            if (! r.proc.presets.load (name)) ++bad;
            auto out = r.run (96000, sine (180, 48000, 0.5f));
            for (float v : out) if (! std::isfinite (v)) ++bad;
            const float p = peak (out, 0, 96000); worst = juce::jmax (worst, p);
            if (p < 0.02f) ++bad;
        }
        check (aza::PresetManager::factoryNames().size() == 18 && bad == 0 && worst <= 0.99f, "18 presets de fábrica suenan y no saturan");

        // cada preset da una salida distinta
        std::vector<std::vector<float>> outs;
        for (const auto& name : aza::PresetManager::factoryNames())
        {
            Rig q; q.proc.presets.load (name); outs.push_back (q.run (96000, noise));
        }
        int same = 0;
        for (size_t a = 0; a < outs.size(); ++a)
            for (size_t b = a + 1; b < outs.size(); ++b) same += outs[a] == outs[b] ? 1 : 0;
        check (same == 0, "los 18 presets producen audio diferente");

        r.set ("gate", 33); r.set ("pitch", 5);
        const bool saved = r.proc.presets.saveUser ("Prueba AZA");
        r.proc.presets.load ("Trap Stutter 1");
        r.proc.presets.load ("Prueba AZA");
        check (saved && std::abs (r.proc.apvts.getRawParameterValue ("gate")->load() - 33) < 0.5f
                     && std::abs (r.proc.apvts.getRawParameterValue ("pitch")->load() - 5) < 0.05f, "guardar y cargar preset propio");
        check (r.proc.presets.deleteUser ("Prueba AZA"), "eliminar preset propio");

        juce::MemoryBlock state; r.set ("gate", 77); r.proc.getStateInformation (state);
        Rig r2; r2.proc.setStateInformation (state.getData(), (int) state.getSize());
        check (std::abs (r2.proc.apvts.getRawParameterValue ("gate")->load() - 77) < 0.5f, "el proyecto del DAW guarda y recupera el estado");
    }
    {   // frecuencias, tamanos de bloque, mono
        bool ok = true;
        for (double sr : { 44100.0, 96000.0, 192000.0 })
            for (int bs : { 1, 32, 480, 4096 })
            {
                Rig r (sr, bs); r.set ("delay_on", 1); r.set ("pitch", -5);
                for (float v : r.run ((int) sr / 4, sine (200, sr))) ok = ok && std::isfinite (v) && std::abs (v) <= 0.99f;
            }
        check (ok, "44.1 a 192 kHz y bloques de 1 a 4096 muestras");
    }
    {   // memoria y CPU
        Rig r; for (auto* id : { "reverb_on", "delay_on", "pitchfx_on", "dist_on", "filter_on", "chorus_on" }) r.set (id, 1);
        r.set ("pitch", 3);
        juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m;
        for (int i = 0; i < 512; ++i) { b.setSample (0, i, noise (i)); b.setSample (1, i, noise (i + 7)); }
        allocations = 0; counting = true;
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 2000; ++i) { r.head.ppq = i * 512.0 / beat; r.proc.processBlock (b, m); }
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        counting = false;
        check (allocations == 0, "sin reservas de memoria en el callback (", juce::String (juce::String (allocations.load())) + ")");
        std::printf ("CPU con todos los efectos: %.2f%% de un nucleo (48 kHz)\n", ms / (2000 * 512 / 48.0) * 100.0);
    }

    if (argc > 1)
    {   // capturas de la interfaz
        const juce::File dir (juce::String::fromUTF8 (argv[1]));
        Rig r; r.proc.presets.load ("Trap Stutter 1");
        std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());
        auto shot = [&] (int w, const char* name)
        {
            ed->setSize (w, juce::roundToInt (w * 909.0 / 1481.0));
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.0f);
            auto f = dir.getChildFile (name); f.deleteFile();
            juce::FileOutputStream s (f); juce::PNGImageFormat().writeImageToStream (img, s);
        };
        shot (1481, "ui_grande.png");
        shot (770, "ui_compacta.png");
        dynamic_cast<AzaStutterEditor*> (ed.get())->getCanvas().toggleSettings();
        shot (1481, "ui_config.png");
        dynamic_cast<AzaStutterEditor*> (ed.get())->getCanvas().toggleSettings();
        r.set ("stutter_on", 0); r.proc.presets.load ("Digital Chaos"); r.set ("stutter_on", 0);
        std::unique_ptr<juce::AudioProcessorEditor> ed2;
        ed.reset(); ed.reset (r.proc.createEditor());
        shot (1481, "ui_off.png");
    }
    std::printf ("\n%d fallos\n", failures);
    return failures == 0 ? 0 : 1;
}
