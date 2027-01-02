// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// Modele .nam: sieci neuronowe nauczone brzmienia prawdziwego wzmacniacza, kostki albo calego zestawu (piec + paczka + mikrofon).
// Silnik: NeuralAmpModelerCore (Steven Atkinson, licencja MIT) przez nam/EltronusNamCore.h. Liczy procesor, na zywo, bez internetu.
// Pliki .nam sa darmowe w internecie (np. serwis ToneHunt); wtyczka ich nie dolacza - uzytkownik wczytuje wlasne.
// Model gra w torze zamiast przedwzmacniacza Eltronusa (elt::Engine::namStage): bramka, kostki, korektor, limiter i (w trybie 1) paczka Eltronusa zostaja.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <atomic>
#include <vector>
#include "EltronusLang.h"
#include "nam/EltronusNamCore.h"

namespace eltnam
{
using namespace juce;
enum Mode { off = 0, ampOnly = 1, fullRig = 2 };

class Host
{
public:
    // Wolane z watku audio przez elt::Engine; false = brak modelu -> gra zwykly przedwzmacniacz. Gra "live"; nowy model wchodzi dopiero przez commit(),
    // ktore silnik wola w chwili ciszy. Odczyty z okna i zapis projektu uzywaja innego zamka, wiec nie wyrzucaja modelu z toru.
    bool process (const float* in, float* out, int n)
    {
        const SpinLock::ScopedTryLockType tl (run);
        if (! tl.isLocked() || live == nullptr) return false;
        const float gi = Decibels::decibelsToGain (inDb.load (std::memory_order_relaxed));
        float go = Decibels::decibelsToGain (outDb.load (std::memory_order_relaxed));
        if (normalize.load (std::memory_order_relaxed) && liveHasLoud) go *= Decibels::decibelsToGain ((float) (-18.0 - liveLoud));   // wyrownanie do -18 dB jak w NAM
        if (gainSnap) { giSm = rise ? 0.0f : gi; goSm = go; gainSnap = rise = false; }
        for (int p = 0; p < n; p += kBlock)
        {
            const int k = jmin (kBlock, n - p);
            for (int i = 0; i < k; ++i) { glide (giSm, gi); tmp[(size_t) i] = in[p + i] * giSm; }
            eltnamcore::process (*live, tmp.data(), out + p, k);
            for (int i = 0; i < k; ++i) { glide (goSm, go); const float y = out[p + i] * goSm; out[p + i] = std::isfinite (y) ? jlimit (-4.0f, 4.0f, y) : 0.0f; }
        }
        return true;
    }
    int askedSerial() const { return serial.load (std::memory_order_acquire); }                  // rosnie przy kazdym wczytaniu i usunieciu modelu
    // Watek audio, w ciszy: wczytany model zaczyna grac. false = zamek zajety, sprobuj w nastepnym bloku
    bool commit()
    {
        const SpinLock::ScopedTryLockType a (lock); if (! a.isLocked()) return false;
        const SpinLock::ScopedTryLockType b (run); if (! b.isLocked()) return false;
        swapIn(); return true;
    }
    void prepare (double sr)
    {
        std::shared_ptr<eltnamcore::Model> old;
        const SpinLock::ScopedLockType sl (lock); const SpinLock::ScopedLockType rl (run);
        hostSr = sr; glideK = 1.0f - (float) std::exp (-1.0 / (0.012 * jmax (8000.0, sr))); old = std::move (trash); swapIn(); gainSnap = true; rise = false;
        if (live != nullptr) eltnamcore::reset (*live, hostSr, kBlock);
    }
    // Wczytanie poza watkiem audio; false + err przy bledzie
    bool load (const File& f, String& err)
    {
        if (! f.existsAsFile() || ! f.hasFileExtension ("nam") || f.getSize() > 64 * 1024 * 1024) { err = eltlang::tr ("to nie jest plik modelu .nam"); return false; }
        eltnamcore::Info inf; std::string e; auto m = eltnamcore::load (f.getFullPathName().toStdString(), inf, e);
        if (m == nullptr) { err = describeError (String::fromUTF8 (e.c_str())); return false; }
        double sr; { const SpinLock::ScopedLockType sl (lock); sr = hostSr; }
        eltnamcore::reset (*m, sr, kBlock);
        std::shared_ptr<eltnamcore::Model> old, old2;
        { const SpinLock::ScopedLockType sl (lock); old = std::move (model); old2 = std::move (trash); model = m; info = inf; file = f; ++serial; }
        return true;                                                                           // stary model zwalniany tutaj, nie w watku audio
    }
    // Surowy tekst bledu biblioteki -> zrozumialy komunikat (szczegol zostaje w nawiasie)
    static String describeError (const String& e)
    {
        if (e.startsWith ("NEWER_FORMAT:")) return eltlang::tr ("ten model jest w nowszym formacie, którego ta wersja nie obsługuje") + " (" + e.fromFirstOccurrenceOf (":", false, false).trim() + ")";
        if (e.containsIgnoreCase ("parse") || e.containsIgnoreCase ("json")) return eltlang::tr ("plik jest uszkodzony albo to nie jest model .nam");
        return e;
    }
    void clear() { std::shared_ptr<eltnamcore::Model> old, old2; const SpinLock::ScopedLockType sl (lock); old = std::move (model); old2 = std::move (trash); file = File(); ++serial; }
    void sweep() { std::shared_ptr<eltnamcore::Model> old; const SpinLock::ScopedLockType sl (lock); old = std::move (trash); }      // zwalnia model, ktory przestal grac (watek okna, nigdy audio)
    bool hasModel() const { const SpinLock::ScopedLockType sl (lock); return model != nullptr; }
    File modelFile() const { const SpinLock::ScopedLockType sl (lock); return file; }
    eltnamcore::Info modelInfo() const { const SpinLock::ScopedLockType sl (lock); return info; }
    double sampleRate() const { const SpinLock::ScopedLockType sl (lock); return hostSr; }

    void save (XmlElement& x) const
    {
        x.setAttribute ("nam", modelFile().getFullPathName()); x.setAttribute ("namIn", (double) inDb.load()); x.setAttribute ("namOut", (double) outDb.load());
        x.setAttribute ("namNorm", normalize.load() ? 1 : 0);
    }
    void restore (const XmlElement& x)
    {
        const double i = x.getDoubleAttribute ("namIn", 0.0), o = x.getDoubleAttribute ("namOut", 0.0);
        inDb = (float) (std::isfinite (i) ? jlimit (-24.0, 24.0, i) : 0.0); outDb = (float) (std::isfinite (o) ? jlimit (-40.0, 12.0, o) : 0.0);
        normalize = x.getIntAttribute ("namNorm", 1) != 0;
        const String path = x.getStringAttribute ("nam");
        if (path.isEmpty() || ! File::isAbsolutePath (path) || path.startsWith ("\\\\") || path.startsWith ("//")) { clear(); return; }   // tylko lokalny plik, nigdy adres sieciowy
        const File f (path); String err;
        if (f == modelFile() && hasModel()) return;
        if (! (f.existsAsFile() && load (f, err))) { clear(); const SpinLock::ScopedLockType sl (lock); file = f; }   // brak pliku na tym komputerze: nazwa zostaje, okno pokaze ostrzezenie
    }
    std::atomic<float> inDb { 0.0f }, outDb { 0.0f }; std::atomic<bool> normalize { true };
private:
    static constexpr int kBlock = 512;
    void swapIn()                                                                              // pod oboma zamkami; stary model czeka w "trash", zeby nie zwalniac pamieci w watku audio
    {
        if (live == model) return;
        trash = std::move (live); live = model; liveHasLoud = info.hasLoudness; liveLoud = info.loudnessDb; gainSnap = true; rise = true;      // wejscie modelu narasta od zera: siec nie zaczyna od skoku w pol nuty
    }
    void glide (float& v, float to) const { if (v != to) { v += (to - v) * glideK; if (std::abs (v - to) < 1.0e-5f * to) v = to; } }
    std::shared_ptr<eltnamcore::Model> live, trash; SpinLock run; std::atomic<int> serial { 0 }; bool liveHasLoud = false, gainSnap = true, rise = false; double liveLoud = 0.0; float giSm = 1.0f, goSm = 1.0f, glideK = 0.0017f;
    mutable SpinLock lock; std::shared_ptr<eltnamcore::Model> model; eltnamcore::Info info; File file; double hostSr = 48000.0;
    std::vector<float> tmp = std::vector<float> ((size_t) kBlock, 0.0f);
};

// Okno "Model .nam": wczytanie pliku, tryb, wejscie/wyjscie, wyrownanie glosnosci
class Panel : public Component, private Timer
{
public:
    Panel (Host& h, std::atomic<int>& modeRef) : host (h), mode (modeRef)
    {
        const Colour txt (0xffe6e9f0), dim (0xff9aa6bf);
        title.setText (eltlang::tr ("Model .nam (sieć neuronowa)"), dontSendNotification); title.setFont (Font (FontOptions (19.0f, Font::bold)));
        for (auto* l : { &title, &fileLbl, &warn, &modeLbl, &inLbl, &outLbl }) { l->setColour (Label::textColourId, txt); addAndMakeVisible (l); }
        warn.setColour (Label::textColourId, dim); warn.setJustificationType (Justification::topLeft);
        modeLbl.setText (eltlang::tr ("Tryb"), dontSendNotification); inLbl.setText (eltlang::tr ("Wejście (dB)"), dontSendNotification); outLbl.setText (eltlang::tr ("Wyjście (dB)"), dontSendNotification);
        modeBox.addItem (eltlang::tr ("Wyłączony (gra wzmacniacz Eltronus)"), 1);
        modeBox.addItem (eltlang::tr ("Model zamiast wzmacniacza, paczka Eltronusa zostaje"), 2);
        modeBox.addItem (eltlang::tr ("Cały zestaw z modelu (bez paczki Eltronusa)"), 3);
        modeBox.setSelectedId (mode.load() + 1, dontSendNotification);
        modeBox.onChange = [this] { mode = jlimit (0, 2, modeBox.getSelectedId() - 1); refresh(); };
        loadBtn.setButtonText (eltlang::tr ("Wczytaj model .nam…")); loadBtn.onClick = [this] { pick(); };
        clearBtn.setButtonText (eltlang::tr ("Usuń model")); clearBtn.onClick = [this] { host.clear(); refresh(); };
        webBtn.setButtonText (eltlang::tr ("Darmowe modele w internecie (ToneHunt)…")); webBtn.onClick = [] { URL ("https://tonehunt.org").launchInDefaultBrowser(); };
        for (auto* b : { &loadBtn, &clearBtn, &webBtn }) b->setColour (TextButton::buttonColourId, Colour (0xff14306e));
        inS.setRange (-24.0, 24.0, 0.1); outS.setRange (-40.0, 12.0, 0.1);
        inS.setValue (host.inDb.load(), dontSendNotification); outS.setValue (host.outDb.load(), dontSendNotification);
        inS.onValueChange = [this] { host.inDb = (float) inS.getValue(); }; outS.onValueChange = [this] { host.outDb = (float) outS.getValue(); };
        for (auto* s : { &inS, &outS }) { s->setSliderStyle (Slider::LinearHorizontal); s->setTextBoxStyle (Slider::TextBoxRight, false, 70, 22); s->setDoubleClickReturnValue (true, 0.0); addAndMakeVisible (s); }
        normBtn.setButtonText (eltlang::tr ("Wyrównaj głośność modelu (-18 dB)")); normBtn.setToggleState (host.normalize.load(), dontSendNotification);
        normBtn.onClick = [this] { host.normalize = normBtn.getToggleState(); };
        help.setMultiLine (true); help.setReadOnly (true); help.setColour (TextEditor::backgroundColourId, Colour (0xff0b1220)); help.setColour (TextEditor::textColourId, txt);
        help.setText (eltlang::tr ("Model .nam to sieć neuronowa nauczona brzmienia prawdziwego wzmacniacza, kostki albo całego zestawu (piec + paczka + mikrofon). Tysiące darmowych modeli jest w internecie. Liczy procesor, na żywo, bez internetu.\n"
                                   "• Model samej głowy (\"amp\", \"head\"): wybierz \"Model zamiast wzmacniacza\" – zagra przez paczkę Eltronusa (mikrofony, IR).\n"
                                   "• Model całego zestawu (\"full rig\", z paczką): wybierz \"Cały zestaw z modelu\".\n"
                                   "Bramka, kostki, korektor, efekty i limiter Eltronusa działają tak samo. Gałki wzmacniacza (gain, barwa) nie zmieniają modelu – brzmienie ustawia się wejściem i wyborem modelu."), false);
        for (auto* c : std::initializer_list<Component*> { &modeBox, &loadBtn, &clearBtn, &webBtn, &normBtn, &help }) addAndMakeVisible (c);
        setSize (740, 500); refresh(); startTimerHz (2);
    }
    void paint (Graphics& g) override { g.fillAll (Colour (0xff10182a)); }
    void resized() override
    {
        auto b = getLocalBounds().reduced (14);
        title.setBounds (b.removeFromTop (28));
        auto r = b.removeFromTop (30); loadBtn.setBounds (r.removeFromLeft (210)); r.removeFromLeft (8); clearBtn.setBounds (r.removeFromLeft (130)); r.removeFromLeft (8); webBtn.setBounds (r);
        b.removeFromTop (6); fileLbl.setBounds (b.removeFromTop (24)); warn.setBounds (b.removeFromTop (40));
        auto r0 = b.removeFromTop (30); modeLbl.setBounds (r0.removeFromLeft (110)); modeBox.setBounds (r0.reduced (0, 2)); b.removeFromTop (4);
        auto r1 = b.removeFromTop (28); inLbl.setBounds (r1.removeFromLeft (110)); inS.setBounds (r1);
        auto r2 = b.removeFromTop (28); outLbl.setBounds (r2.removeFromLeft (110)); outS.setBounds (r2);
        normBtn.setBounds (b.removeFromTop (26)); b.removeFromTop (8); help.setBounds (b);
    }
private:
    void timerCallback() override { host.sweep(); refresh(); }
    void refresh()
    {
        if (modeBox.getSelectedId() != mode.load() + 1) modeBox.setSelectedId (mode.load() + 1, dontSendNotification);
        const auto inf = host.modelInfo(); const File f = host.modelFile(); const bool has = host.hasModel();
        fileLbl.setText (has ? eltlang::tr ("Model: ") + f.getFileNameWithoutExtension() + "   (" + String (inf.sampleRate / 1000.0, 1) + " kHz" + (inf.hasLoudness ? ", " + String (inf.loudnessDb, 1) + " dB" : String()) + ")"
                             : (f != File() ? eltlang::tr ("Brak pliku modelu: ") + f.getFullPathName() : eltlang::tr ("Model: nie wczytano")), dontSendNotification);
        String w;
        if (has && mode.load() == off) w = eltlang::tr ("Model jest wczytany, ale wyłączony – wybierz tryb powyżej.");
        else if (! has && mode.load() != off) w = eltlang::tr ("Brak modelu – gra zwykły wzmacniacz Eltronus.");
        else if (has && std::abs (inf.sampleRate - host.sampleRate()) > 1.0)
            w = eltlang::tr ("Uwaga: model nagrany przy ") + String (inf.sampleRate / 1000.0, 1) + eltlang::tr (" kHz, a karta dźwiękowa pracuje przy ") + String (host.sampleRate() / 1000.0, 1) + eltlang::tr (" kHz – brzmienie będzie trochę inne.");
        warn.setText (w, dontSendNotification);
    }
    void pick()
    {
        chooser = std::make_unique<FileChooser> (eltlang::tr ("Wczytaj model .nam…"), File(), "*.nam");
        Component::SafePointer<Panel> sp (this);
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [sp] (const FileChooser& fc)
        {
            if (sp == nullptr) return; const File f = fc.getResult(); if (f == File()) return;
            String err;
            if (! sp->host.load (f, err)) eltlang::alertBox (MessageBoxIconType::WarningIcon, "NAPIERDALATOR", eltlang::tr ("Nie udało się wczytać modelu: ") + err);
            else if (sp->mode.load() == off) sp->mode = ampOnly;                                // wczytanie modelu od razu go wlacza
            sp->refresh();
        });
    }
    Host& host; std::atomic<int>& mode;
    Label title, fileLbl, warn, modeLbl, inLbl, outLbl; ComboBox modeBox; TextButton loadBtn, clearBtn, webBtn; Slider inS, outS; ToggleButton normBtn; TextEditor help;
    std::unique_ptr<FileChooser> chooser;
};

class Window : public DocumentWindow
{
public:
    Window (Host& h, std::atomic<int>& modeRef, LookAndFeel* lf)
        : DocumentWindow (eltlang::tr ("NAPIERDALATOR – Model .nam"), Colour (0xff121214), DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true); auto* p = new Panel (h, modeRef); if (lf != nullptr) p->setLookAndFeel (lf);
        eltlang::eltfit::setContent (*this, p, true); setResizable (false, false);
    }
    ~Window() override { if (auto* c = getContentComponent()) c->setLookAndFeel (nullptr); }
    void closeButtonPressed() override { setVisible (false); }
};
} // namespace eltnam
