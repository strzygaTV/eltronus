// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR - Eltronus: wtyczki VST3 na pedalboardzie. Autor: Ron Cyanide / FEKALIA DIABLA.
// Cztery miejsca: dwa przed wzmacniaczem (sygnal mono, po kostkach) i dwa za wzmacniaczem (stereo, po kostkach, przed korektorem i limiterem).
// Zasady bezpieczenstwa jak w automacie perkusyjnym: sciezka z projektu wczytuje sie sama tylko wtedy, gdy uzytkownik sam wybral
// wczesniej ten plik na tym komputerze (lista zaufanych); tylko VST3, tylko pliki lokalne.
#pragma once
#include "EltronusDrums.h"
#include "EltronusPedals.h"

namespace elthost
{
using namespace juce;
static const int kSlots = 4, kPreSlots = 2;

class Rack : public eltpedal::HostRackUI
{
public:
    Rack() { fm.addFormat (new VST3PluginFormat()); }
    ~Rack() override { for (int i = 0; i < kSlots; ++i) closeEditor (i); }
    // ---- dzwiek
    void prepare (double sr, int maxBlock)
    {
        fs = sr; blockCap = jmax (16, maxBlock);
        for (auto& s : slot) { const SpinLock::ScopedLockType l (s.lock); if (s.plugin != nullptr) { s.plugin->releaseResources(); setup (s, *s.plugin); } }
    }
    void processPre (float* x, int n) { for (int i = 0; i < kPreSlots; ++i) run (slot[i], x, nullptr, n); }
    void processPost (float* l, float* r, int n) { for (int i = kPreSlots; i < kSlots; ++i) run (slot[i], l, r, n); }
    // ---- interfejs dla pedalboardu (watek wiadomosci)
    int numSlots() const override { return kSlots; }
    bool isPre (int i) const override { return i < kPreSlots; }
    bool loaded (int i) const override { return ok (i) && slot[i].plugin != nullptr; }
    String name (int i) const override { return ok (i) ? slot[i].name : String(); }
    String error (int i) const override { return ok (i) ? slot[i].error : String(); }
    bool isOn (int i) const override { return ok (i) && slot[i].on.load(); }
    void setOn (int i, bool b) override { if (ok (i)) { slot[i].on = b; ++ver; } }
    int version() const override { return ver.load(); }
    bool load (int i, const String& path, const MemoryBlock* state = nullptr) override
    {
        if (! ok (i)) return false; auto& s = slot[i]; s.error.clear();
        if (! eltdrums::Trusted::pathLooksOk (path) || ! File (path).exists()) { s.error = "Nie znaleziono pliku wtyczki VST3."; ++ver; return false; }
        if (File (path).getFileName().containsIgnoreCase ("NAPIERDALATOR")) { s.error = String::fromUTF8 ("Tej wtyczki nie da się włożyć samej w siebie."); ++ver; return false; }
        OwnedArray<PluginDescription> found; for (auto* f : fm.getFormats()) if (f->fileMightContainThisPluginType (path)) f->findAllTypesForFile (found, path);
        if (found.isEmpty()) { s.error = String::fromUTF8 ("Ten plik nie jest wtyczką VST3, którą da się wczytać."); ++ver; return false; }
        const PluginDescription* d = nullptr; for (auto* x : found) if (! x->isInstrument) { d = x; break; }
        if (d == nullptr) { s.error = String::fromUTF8 ("To jest instrument, a nie efekt. Na pedalboard pasują tylko efekty."); ++ver; return false; }
        String e2; auto inst = fm.createPluginInstance (*d, fs, blockCap, e2);
        if (inst == nullptr) { s.error = String::fromUTF8 ("Wtyczka nie dała się uruchomić."); ++ver; return false; }
        if (inst->getTotalNumInputChannels() < 1 || inst->getTotalNumOutputChannels() < 1) { s.error = String::fromUTF8 ("Ta wtyczka nie ma wejścia albo wyjścia dźwięku."); ++ver; return false; }
        setup (s, *inst); if (state != nullptr && state->getSize() > 0) inst->setStateInformation (state->getData(), (int) state->getSize());
        closeEditor (i);
        std::unique_ptr<AudioPluginInstance> old; { const SpinLock::ScopedLockType l (s.lock); old = std::move (s.plugin); s.plugin = std::move (inst); }
        old.reset(); s.path = path; s.name = d->name.substring (0, 60); s.on = true; ++ver; return true;
    }
    void unload (int i) override { if (ok (i)) { release (i); slot[i].savedPath.clear(); slot[i].savedState.reset(); } }      // uzytkownik zdjal wtyczke: znika tez z zapisu
    void release (int i)
    {
        if (! ok (i)) return; auto& s = slot[i]; closeEditor (i);
        std::unique_ptr<AudioPluginInstance> old; { const SpinLock::ScopedLockType l (s.lock); old = std::move (s.plugin); } old.reset(); s.path.clear(); s.name.clear(); s.error.clear(); ++ver;
    }
    void showEditor (int i, Component* near) override
    {
        if (! loaded (i)) return; auto& s = slot[i];
        if (s.win == nullptr)
        {
            auto* ed = s.plugin->hasEditor() ? s.plugin->createEditorIfNeeded() : nullptr; if (ed == nullptr) { s.error = String::fromUTF8 ("Ta wtyczka nie ma własnego okna."); ++ver; return; }
            struct W : DocumentWindow { W (const String& t) : DocumentWindow (t, Colour (0xff0a0e1a), DocumentWindow::closeButton) {} void closeButtonPressed() override { setVisible (false); } };
            s.win = std::make_unique<W> (s.name); s.win->setUsingNativeTitleBar (true); s.win->setContentNonOwned (ed, true); s.win->setResizable (ed->isResizable(), false); s.win->setAlwaysOnTop (true);
            if (near != nullptr) s.win->centreAroundComponent (near, s.win->getWidth(), s.win->getHeight());
        }
        s.win->setVisible (true); s.win->toFront (true);
    }
    void closeEditor (int i)
    {
        if (! ok (i)) return; auto& s = slot[i];
        if (s.win != nullptr) { s.win->clearContentComponent(); s.win.reset(); } if (s.plugin != nullptr) if (auto* ed = s.plugin->getActiveEditor()) delete ed;
    }
    // ---- zapis / odczyt z projektem
    void save (XmlElement& x) const
    {
        x.setAttribute ("vstSlots", kSlots);
        for (int i = 0; i < kSlots; ++i)
        {
            const auto& s = slot[i]; const String k = "vst" + String (i);
            if (pending || s.plugin == nullptr || s.path.isEmpty())                     // wtyczka jeszcze nie wczytana albo jej nie ma na tym komputerze: wpis z projektu zostaje w calosci
            {
                if (s.savedPath.isNotEmpty()) { x.setAttribute (k, s.savedPath); x.setAttribute (k + "On", s.savedOn ? 1 : 0); if (s.savedState.getSize() > 0) x.setAttribute (k + "State", s.savedState.toBase64Encoding()); }
                continue;
            }
            x.setAttribute (k, s.path); x.setAttribute (k + "On", s.on.load() ? 1 : 0);
            MemoryBlock mb; s.plugin->getStateInformation (mb); if (mb.getSize() > 0 && mb.getSize() < 3 * 1024 * 1024) x.setAttribute (k + "State", mb.toBase64Encoding());
        }
    }
    void load (const XmlElement& x)
    {
        if (! x.hasAttribute ("vstSlots")) return;                                      // stary projekt albo zapisane brzmienie: miejsc na wtyczki nie ruszamy
        for (int i = 0; i < kSlots; ++i)
        {
            auto& s = slot[i]; const String k = "vst" + String (i); s.savedPath = x.getStringAttribute (k); s.savedOn = x.getIntAttribute (k + "On", 1) != 0; s.savedState.reset();
            if (! CharPointer_UTF8::isValidString (s.savedPath.toRawUTF8(), (int) std::strlen (s.savedPath.toRawUTF8())) || ! eltdrums::Trusted::pathLooksOk (s.savedPath)) s.savedPath.clear();
            if (s.savedPath.isNotEmpty()) { const String b64 = x.getStringAttribute (k + "State"); if (b64.length() < 5 * 1024 * 1024) s.savedState.fromBase64Encoding (b64); }
        }
        pending = true;
    }
    void loadSaved()                                                                    // watek wiadomosci (z zegara procesora)
    {
        if (! pending) return; pending = false;
        for (int i = 0; i < kSlots; ++i)
        {
            auto& s = slot[i];
            if (s.savedPath.isEmpty()) { if (s.plugin != nullptr) release (i); continue; }
            if (s.savedPath == s.path && s.plugin != nullptr) { if (s.savedState.getSize() > 0) s.plugin->setStateInformation (s.savedState.getData(), (int) s.savedState.getSize()); s.on = s.savedOn; continue; }
            if (! eltdrums::Trusted::has (s.savedPath)) { release (i); s.error = String::fromUTF8 ("Projekt prosi o wtyczkę, której jeszcze nie wybierałeś na tym komputerze. Kliknij i wybierz ją sam."); continue; }
            if (load (i, s.savedPath, &s.savedState)) s.on = s.savedOn; else if (s.plugin != nullptr) { const String e = s.error; release (i); s.error = e; }
        }
        ++ver;
    }
    bool pending = false;
private:
    struct Slot
    {
        std::unique_ptr<AudioPluginInstance> plugin; SpinLock lock; AudioBuffer<float> buf; std::atomic<bool> on { true };
        String path, name, error, savedPath; MemoryBlock savedState; bool savedOn = true; std::unique_ptr<DocumentWindow> win;
    };
    bool ok (int i) const { return i >= 0 && i < kSlots; }
    void setup (Slot& s, AudioPluginInstance& p)
    {
        p.enableAllBuses(); p.setRateAndBufferSizeDetails (fs, blockCap); p.prepareToPlay (fs, blockCap);
        s.buf.setSize (jlimit (2, 64, jmax (p.getTotalNumInputChannels(), p.getTotalNumOutputChannels())), blockCap); s.buf.clear();
    }
    void run (Slot& s, float* l, float* r, int n)
    {
        if (! s.on.load (std::memory_order_relaxed)) return;
        const SpinLock::ScopedTryLockType lk (s.lock); if (! lk.isLocked() || s.plugin == nullptr) return;
        const int cap = s.buf.getNumSamples(), nch = s.buf.getNumChannels(); if (cap < 1 || nch < 1) return;
        for (int o = 0; o < n; o += cap)
        {
            const int m = jmin (cap, n - o); s.buf.clear(); FloatVectorOperations::copy (s.buf.getWritePointer (0), l + o, m); if (nch > 1) FloatVectorOperations::copy (s.buf.getWritePointer (1), (r != nullptr ? r : l) + o, m);
            AudioBuffer<float> view (s.buf.getArrayOfWritePointers(), nch, m); midi.clear(); s.plugin->processBlock (view, midi);
            const int outs = jmin (s.plugin->getTotalNumOutputChannels(), nch); if (outs < 1) continue; const float* a = view.getReadPointer (0); const float* b = outs > 1 ? view.getReadPointer (1) : a;
            for (int i = 0; i < m; ++i)
            {
                float xl = a[i], xr = b[i]; if (! std::isfinite (xl)) xl = 0.0f; if (! std::isfinite (xr)) xr = 0.0f; xl = jlimit (-8.0f, 8.0f, xl); xr = jlimit (-8.0f, 8.0f, xr);
                if (r != nullptr) { l[o + i] = xl; r[o + i] = xr; } else l[o + i] = 0.5f * (xl + xr);
            }
        }
    }
    AudioPluginFormatManager fm; Slot slot[kSlots]; MidiBuffer midi; double fs = 48000.0; int blockCap = 512; std::atomic<int> ver { 1 };
};
}
