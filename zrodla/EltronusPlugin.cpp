// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// NAPIERDALATOR (Eltronus) by Ron Cyanide / FEKALIA DIABŁA - wtyczka VST3 i osobny program (standalone).
// Wzmacniacz gitarowy (7 modeli) + kolumna z symulacja mikrofonow. Autor: Ron Cyanide / FEKALIA DIABLA.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "EltronusDSP.h"
#include "EltronusPresets.h"
#include "EltronusSkin.h"
#include "EltronusEQ.h"
#include "EltronusTuner.h"
#include "EltronusBass.h"
#include "EltronusGate.h"
#include "EltronusPedals.h"
#include "EltronusAudioFix.h"
#include "EltronusDrums.h"
#include "EltronusDrumUI.h"
#include "EltronusTab.h"
#include "EltronusMultiUI.h"
#include "EltronusHost.h"
#include "EltronusSplash.h"
#include "EltronusUpdate.h"
#include "EltronusNam.h"
#include "EltronusRoomUI.h"
#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif
using namespace juce;
#ifndef ELTRONUS_VERSION
 #define ELTRONUS_VERSION "3.0.2"
#endif

static StringArray namesOf (const char* const* arr, int n) { StringArray s; for (int i = 0; i < n; ++i) s.add (eltlang::tr (arr[i])); return s; }
static StringArray modelNames() { StringArray s; for (auto& m : elt::kAmpModels) s.add (eltlang::tr (m.name)); return s; }
static StringArray cabNames() { StringArray s; for (auto& c : elt::cabDefs()) s.add (eltlang::tr (c.name)); return s; }
static StringArray micNames() { StringArray s; for (auto& m : elt::micDefs()) s.add (eltlang::tr (m.name)); return s; }
static const char* kBoostNames[3] = { "Boost: jak w modelu", "Boost: wyłączony", "Boost: włączony (TS przed piecem)" };

static const char* kKnobIds[8] = { "gain", "bass", "mid", "treble", "presence", "level", "gate", "tight" };
static const char* kKnobNames[8] = { "Gain", "Bass", "Mid", "Treble", "Presence", "Poziom", "Bramka", "Tight" };
static const char* kLampId = "lampa";                                          // galka LAMPA (lampowy brud, knob[14]): duza galka obok lampy w podstawce
static const char* knobId (int i) { return i == 14 ? kLampId : i < 8 ? kKnobIds[i] : nullptr; }
static const char* kCabKnobIds[6] = { "micMix", "micPos", "micDist", "thump", "lowCut", "highCut" };
static const char* kCabKnobNames[6] = { "Miks mikr.", "Pozycja", "Odległość", "Rezonans", "Low cut", "High cut" };
// Tryb BAS: 8 galek na glowie + 2 w panelu paczki
static const char* kBassKnobIds[10] = { "bDrive", "bLow", "bLoMid", "bHiMid", "bTreble", "bLevel", "bGate", "bComp", "bBlend", "bMic" };
static const char* kBassKnobNames[10] = { "Bas: Przester", "Bas: Dół (90 Hz)", "Bas: Śr. niskie (280 Hz)", "Bas: Śr. wysokie (1,3 kHz)", "Bas: Góra (4 kHz)", "Bas: Poziom", "Bas: Bramka", "Bas: Kompresor", "Bas: Blend", "Bas: Mikrofon" };
static const char* kBassKnobLabels[10] = { "PRZESTER", "DÓŁ", "ŚR. NISKIE", "ŚR. WYSOKIE", "GÓRA", "POZIOM", "BRAMKA", "KOMPRESOR", "BLEND", "MIKROFON" };
static StringArray bassHeadNames() { return namesOf (eltbass::kHeadNames, 6); }
static StringArray bassCabNames() { StringArray s; for (auto& c : nb::kCabs) s.add (eltlang::tr (c.name)); return s; }
static const char* kCabKnobLabels[6] = { "MIKS MIKR.", "POZYCJA", "ODLEGŁOŚĆ", "REZONANS", "LOW CUT", "HIGH CUT" };

//==============================================================================
// Wlasne presety: plik <AppData>/NAPIERDALATOR Eltronus/presety.xml
struct UserPresets
{
    static File file() { auto d = eltlang::dataDir(); return d.getChildFile ("presety.xml"); }
    static std::unique_ptr<XmlElement> all() { auto x = parseXML (file()); if (x == nullptr || ! x->hasTagName ("PRESETY")) x.reset (new XmlElement ("PRESETY")); return x; }
    static StringArray names() { StringArray n; auto x = all(); for (auto* p : x->getChildIterator()) n.add (p->getStringAttribute ("pname")); return n; }
    static std::unique_ptr<XmlElement> get (const String& name) { auto x = all(); for (auto* p : x->getChildIterator()) if (p->getStringAttribute ("pname") == name && p->getNumChildElements() > 0) return std::make_unique<XmlElement> (*p->getChildElement (0)); return {}; }
    static void put (const String& name, const XmlElement& st)
    {
        auto x = all(); for (auto* p : x->getChildIterator()) if (p->getStringAttribute ("pname") == name) { x->removeChildElement (p, true); break; }
        auto* c = x->createNewChildElement ("P"); c->setAttribute ("pname", name); c->addChildElement (new XmlElement (st)); x->writeTo (file());
    }
    static void remove (const String& name)
    { auto x = all(); for (auto* p : x->getChildIterator()) if (p->getStringAttribute ("pname") == name) { x->removeChildElement (p, true); break; } x->writeTo (file()); }
};

//==============================================================================
class EltronusProcessor : public AudioProcessor, private Timer
{
public:
    AudioProcessorValueTreeState apvts; elt::Engine engine; eltdrums::Machine drums; elthost::Rack rack; elttab::Player tab; elttab::TabDoc tabDoc; std::atomic<bool> tabLink { true }; eltmulti::Multitrack multi; std::vector<float> mIL, mIR, mDL, mDR; int multiTick = 0; eltbass::Chain bass; eltnam::Host nam; eltroom::Room room; String irPath; int currentProgram = elt::kNumClassicPresets;

    EltronusProcessor()
        : AudioProcessor (BusesProperties().withInput ("In", AudioChannelSet::stereo(), true).withOutput ("Out", AudioChannelSet::stereo(), true)),
          apvts (*this, nullptr, "ELTRONUS", layout())
    {
        engine.extPre = [this] (float* x, int n) { rack.processPre (x, n); }; engine.namStage = [this] (const float* i, float* o, int n) { return nam.process (i, o, n); }; engine.namSerial = [this] { return nam.askedSerial(); }; engine.namCommit = [this] { return nam.commit(); }; engine.extPost = [this] (float* l, float* r, int n) { rack.processPost (l, r, n); room.process (l, r, n, isNonRealtime()); };      // ROOM: za kostkami i wtyczkami, przed korektorem i limiterem
        room.attach (apvts);
        rack.trust = [] (const String& p) { eltdrums::Trusted::add (p); };
        for (int i = 0; i < 8; ++i) knob[i] = apvts.getRawParameterValue (kKnobIds[i]);
        for (int i = 0; i < 6; ++i) cabKnob[i] = apvts.getRawParameterValue (kCabKnobIds[i]);
        model = apvts.getRawParameterValue ("model"); boost = apvts.getRawParameterValue ("boost"); cab = apvts.getRawParameterValue ("cab");
        mic1 = apvts.getRawParameterValue ("mic1"); mic2 = apvts.getRawParameterValue ("mic2");
        for (int i = 0; i < 10; ++i) bKnob[i] = apvts.getRawParameterValue (kBassKnobIds[i]);
        wahParam = apvts.getRawParameterValue ("wahPedal"); bassMode = apvts.getRawParameterValue ("bassMode"); genParam = apvts.getRawParameterValue ("modelGen"); lampParam = apvts.getRawParameterValue (kLampId); bHead = apvts.getRawParameterValue ("bHead"); bCab = apvts.getRawParameterValue ("bCab");
        if (wrapperType == wrapperType_Standalone)                                // osobny program: dziennik + tryb bezpieczny po awarii przy otwieraniu karty
        {
            eltlog::enabled() = true; eltlog::versionText() = ELTRONUS_VERSION; SystemStats::setApplicationCrashHandler (eltlog::crashHandler);
            eltlog::add (String ("==== START " ELTRONUS_VERSION) +
               #if JUCE_ASIO
                " [ASIO]"
               #else
                ""
               #endif
                + " | " + SystemStats::getOperatingSystemName() + " | " + SystemStats::getCpuModel());
            if (eltlog::marker().existsAsFile())
            {
                safeStart = true;
               #if JUCE_ASIO
                eltlog::noAsioFile().replaceWithText ("awaria przy otwieraniu karty - automat omija ASIO");
               #endif
                eltlog::add ("Poprzednie uruchomienie zamknelo sie w trakcie: " + eltlog::marker().loadFileAsString() + " -> TRYB BEZPIECZNY: kasuje zapamietana karte, start z domyslnym dzwiekiem Windows");
                PropertiesFile::Options o; o.applicationName = "NAPIERDALATOR"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support";
               #if JUCE_LINUX || JUCE_BSD
                o.folderName = "~/.config";
               #else
                o.folderName = "";
               #endif
                const File sf = o.getDefaultFile();
                if (auto x = parseXML (sf)) { for (auto* v : x->getChildIterator()) if (v->getStringAttribute ("name") == "audioSetup") { x->removeChildElement (v, true); break; } x->writeTo (sf); }
            }
            eltlog::arm ("start programu / otwieranie zapamietanej karty"); armTicks = 200;
        }
        startTimerHz (20);
    }
    bool isBass() const { return bassMode->load() > 0.5f; }
    ~EltronusProcessor() override { stopTimer(); multi.finishNow(); if (multi.dirty.load()) { String e; multi.saveProject (e); } if (wrapperType == wrapperType_Standalone) { eltlog::add ("koniec pracy (zamkniecie programu)"); eltlog::disarm(); } }

    static AudioProcessorValueTreeState::ParameterLayout layout()
    {
        eltlang::load();                                                         // jezyk i skorka (wspolne ustawienie uzytkownika)
        AudioProcessorValueTreeState::ParameterLayout l;
        const float def[8] = { 7.5f, 6.0f, 5.5f, 6.0f, 6.0f, 4.0f, 3.5f, 6.5f };
        for (int i = 0; i < 8; ++i) l.add (std::make_unique<AudioParameterFloat> (ParameterID { kKnobIds[i], 1 }, eltlang::tr (kKnobNames[i]), NormalisableRange<float> (0.0f, 10.0f, 0.1f), def[i]));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "model", 1 }, eltlang::tr ("Model"), modelNames(), 6));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "boost", 1 }, eltlang::tr ("Boost"), namesOf (kBoostNames, 3), 0));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "cab", 1 }, eltlang::tr ("Kolumna"), cabNames(), 8));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mic1", 1 }, eltlang::tr ("Mikrofon 1"), micNames(), 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "mic2", 1 }, eltlang::tr ("Mikrofon 2"), micNames(), 2));
        const float cdef[6] = { 3.5f, 4.0f, 1.0f, 7.0f, 2.5f, 7.5f };
        for (int i = 0; i < 6; ++i)
        {
            AudioParameterFloatAttributes at;
            if (i == 4) at = at.withStringFromValueFunction ([] (float v, int) { return String (roundToInt (elt::lowCutHz (v))) + " Hz"; });
            else if (i == 5) at = at.withStringFromValueFunction ([] (float v, int) { const double f = elt::highCutHz (v); return v >= 9.95f ? eltlang::tr ("wył.") : String (f / 1000.0, 1) + " kHz"; });
            else if (i == 0) at = at.withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 10.0f)) + "%"; });
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { kCabKnobIds[i], 1 }, eltlang::tr (kCabKnobNames[i]), NormalisableRange<float> (0.0f, 10.0f, 0.1f), cdef[i], at));
        }
        // --- tryb BAS (modul basowy, bez oktawera)
        l.add (std::make_unique<AudioParameterBool> (ParameterID { "bassMode", 1 }, eltlang::tr ("Tryb BAS (gitara basowa)"), false));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bHead", 1 }, eltlang::tr ("Bas: Głowa"), bassHeadNames(), 1));
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "bCab", 1 }, eltlang::tr ("Bas: Paczka"), bassCabNames(), 1));
        const float bdef[10] = { 3.0f, 2.0f, 0.0f, 0.0f, 1.0f, 0.0f, 2.0f, 4.5f, 2.5f, 5.0f };
        for (int i = 0; i < 10; ++i)
        {
            const bool eqDb = i >= 1 && i <= 4, lvl = i == 5; AudioParameterFloatAttributes at;
            if (eqDb || lvl) at = at.withStringFromValueFunction ([] (float v, int) { return (v > 0.04f ? "+" : "") + String (v, 1) + " dB"; });
            l.add (std::make_unique<AudioParameterFloat> (ParameterID { kBassKnobIds[i], 1 }, eltlang::tr (kBassKnobNames[i]),
                                                          eqDb ? NormalisableRange<float> (-12.0f, 12.0f, 0.1f) : lvl ? NormalisableRange<float> (-24.0f, 12.0f, 0.1f) : NormalisableRange<float> (0.0f, 10.0f, 0.1f), bdef[i], at));
        }
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { "wahPedal", 1 }, eltlang::tr ("Wah – pedał"), NormalisableRange<float> (0.0f, 10.0f, 0.01f), 5.0f));   // do sterowania pedalem ekspresji / automatyka (na koncu listy: stare projekty bez zmian)
        eltroom::addParams (l);                                                  // modul ROOM
        l.add (std::make_unique<AudioParameterChoice> (ParameterID { "modelGen", 1 }, eltlang::tr ("Modelowanie"), StringArray { eltlang::tr ("Klasyczne (do 2.4)"), eltlang::tr ("Nowe") }, 1));   // na koncu listy: stare projekty bez zmian
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { kLampId, 1 }, eltlang::tr ("Lampa"), NormalisableRange<float> (0.0f, 10.0f, 0.1f), 0.0f));   // 0 = dzwiek dokladnie jak bez galki
        return l;
    }

    const String getName() const override { return "NAPIERDALATOR"; }
    double getTailLengthSeconds() const override { return jmax (2.0, room.tailSeconds()); }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    // Program muzyczny pyta o to tuz przed otwarciem okna. Niektore programy przy zamykaniu tylko chowaja dawne okno i od razu prosza o nowe; JUCE odmawial,
    // dopoki dawne istnialo, i zamiast wtyczki pokazywalo sie systemowe okno z suwakami. Dawne okno przestaje wiec byc "tym jedynym" i nowe zawsze powstaje.
    bool hasEditor() const override
    {
        auto* mm = MessageManager::getInstanceWithoutCreating();
        if (wrapperType == wrapperType_VST3 && mm != nullptr && mm->currentThreadHasLockedMessageManager())
            if (auto* old = getActiveEditor()) const_cast<EltronusProcessor*> (this)->editorBeingDeleted (old);
        return true;
    }
    AudioProcessorEditor* createEditor() override;
    bool isBusesLayoutSupported (const BusesLayout& b) const override
    {
        const auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
        return (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo()) && (in == AudioChannelSet::mono() || in == AudioChannelSet::stereo());
    }

    int getNumPrograms() override { return elt::kNumPresets + eltbass::kNumPresets; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int i) override { applyPreset (i); }
    const String getProgramName (int i) override { return i >= elt::kNumPresets ? eltlang::tr (eltbass::kPresets[jlimit (0, eltbass::kNumPresets - 1, i - elt::kNumPresets)].name) : eltlang::tr (elt::kPresets[jlimit (0, elt::kNumPresets - 1, i)].name); }
    void changeProgramName (int, const String&) override {}

    void prepareToPlay (double sr, int maxBlock) override
    {
        // Karta dzwiekowa, ktorej nie udalo sie otworzyc, potrafi zglosic 0 Hz albo bzdurny rozmiar bufora - bierzemy wtedy bezpieczne wartosci zamiast sie wywalic.
        if (! (sr >= 8000.0 && sr <= 768000.0)) sr = 44100.0;
        maxBlock = jlimit (16, 32768, maxBlock);
        eltlog::add ("karta gotowa: " + String (sr) + " Hz, blok " + String (maxBlock) + ", wejsc " + String (getTotalNumInputChannels()) + ", wyjsc " + String (getTotalNumOutputChannels()));
        if (isNonRealtime() && MessageManager::existsAndIsCurrentThread()) loadPending();      // eksport zaraz po otwarciu projektu: wtyczki VST3 i magnetofon musza byc wczytane przed pierwsza probka
        const ScopedLock sl (prepLock); const SpinLock::ScopedLockType al (audioLock); prepared = false;
        try
        {
            engine.prepare (sr, maxBlock); lastLatencyReported = engine.latency() + engine.gateProLatency() + rack.latency(); setLatencySamples (lastLatencyReported); nam.prepare (sr); room.prepare (sr);
            engine.setCab (cabSettings()); bass.prepare (sr, engine.latency()); drums.prepare (sr, maxBlock); multi.prepare (sr, maxBlock); for (auto* v : { &mIL, &mIR, &mDL, &mDR }) v->assign ((size_t) maxBlock, 0.0f); tab.prepare (sr); rack.prepare (sr, maxBlock); drums.latencyCompensation (lastLatencyReported); monoR.setSize (1, jmax (16, maxBlock)); swCurve.assign ((size_t) jmax (16, maxBlock), 1.0f); for (auto& d : byDry) d.assign ((size_t) jmax (16, maxBlock), 0.0f); for (auto& d : byBuf) d.assign ((size_t) kByLen, 0.0f); byG = -1.0f; wasBass = false; modeFresh = true; prepared = true;
        }
        catch (...) { prepared = false; }                                         // np. brak pamieci: cisza zamiast awarii
    }
    std::atomic<float> outPeak { 0.0f };                                       // dla miernika w oknie
    void releaseResources() override {}
    using AudioProcessor::processBlock;
    void processBlock (AudioBuffer<float>& b, MidiBuffer&) override { block (b, false); }
    void processBlockBypassed (AudioBuffer<float>& b, MidiBuffer&) override { block (b, true); }
    // Obejscie z programu muzycznego: sygnal z wejscia opozniony o tyle, ile wtyczka zglasza (sciezka nie ucieka), przejscie 10 ms w obie strony, po powrocie bez dawnego echa.
    void block (AudioBuffer<float>& b, bool bypassed)
    {
        ScopedNoDenormals nd;
        const int n = b.getNumSamples(), outCh = b.getNumChannels(); if (n <= 0 || outCh < 1) return;
        if (isNonRealtime()) { refreshCab(); drums.waitForKit(); }                                        // eksport szybszy niz czas rzeczywisty: automatyka kolumny i mikrofonow od razu, bez czekania na zegar okna (przed zamkiem dzwieku, jak w prepareToPlay)
        const SpinLock::ScopedTryLockType al (audioLock);
        if (! prepared || ! al.isLocked()) { b.clear(); return; }                 // karta jeszcze nie gotowa albo wlasnie sie przelacza: cisza
        const float to = bypassed ? 0.0f : 1.0f; if (byG < 0.0f) byG = to;
        const int lat = jlimit (0, kByLen - 1, getLatencySamples()); float* l = b.getWritePointer (0); float* r = outCh > 1 ? b.getWritePointer (1) : nullptr; const float* in2 = r != nullptr && getTotalNumInputChannels() > 1 ? r : l;
        const int len = jmin ((int) kByLen, jmax (1024, nextPowerOfTwo (lat + 1))), mask = len - 1; byW &= mask;       // tylko tyle pamieci, ile trzeba: krotki bufor zostaje w pamieci podrecznej procesora
        if (byG == 1.0f && to == 1.0f)
        {
            for (int o = jmax (0, n - len); o < n; ) { const int m = jmin (n - o, len - byW); FloatVectorOperations::copy (byBuf[0].data() + byW, l + o, m); FloatVectorOperations::copy (byBuf[1].data() + byW, in2 + o, m); byW = (byW + m) & mask; o += m; }
            render (b); return;
        }
        if ((int) byDry[0].size() < n) for (auto& d : byDry) d.resize ((size_t) n);
        for (int i = 0; i < n; ++i) { byBuf[0][byW] = l[i]; byBuf[1][byW] = in2[i]; const int q = (byW - lat) & mask; byDry[0][(size_t) i] = byBuf[0][q]; byDry[1][(size_t) i] = byBuf[1][q]; byW = (byW + 1) & mask; }
        if (byG == 0.0f && to == 1.0f) { engine.clearState(); engine.startFade(); wasBass = false; }
        if (byG > 0.0f || to > 0.0f)
        {
            render (b); const float st = 1.0f / (0.010f * (float) jmax (8000.0, getSampleRate()));
            for (int i = 0; i < n; ++i) { byG = byG < to ? jmin (to, byG + st) : jmax (to, byG - st); l[i] = byDry[0][(size_t) i] + byG * (l[i] - byDry[0][(size_t) i]); if (r != nullptr) r[i] = byDry[1][(size_t) i] + byG * (r[i] - byDry[1][(size_t) i]); }
            if (byG == 0.0f) room.park();
        }
        else { FloatVectorOperations::copy (l, byDry[0].data(), n); if (r != nullptr) FloatVectorOperations::copy (r, byDry[1].data(), n); }
        for (int c = 2; c < outCh; ++c) b.clear (c, 0, n);
    }
    void render (AudioBuffer<float>& b)
    {
        const int n = b.getNumSamples(), inCh = getTotalNumInputChannels(), outCh = b.getNumChannels();
        auto& p = engine.p;
        p.gain = knob[0]->load(); p.bass = knob[1]->load(); p.mid = knob[2]->load(); p.treble = knob[3]->load(); p.presence = knob[4]->load();
        p.level = knob[5]->load(); p.gate = knob[6]->load(); p.tight = knob[7]->load(); p.lamp = lampParam->load(); p.lowCut = cabKnob[4]->load(); p.highCut = cabKnob[5]->load();
        p.model = (int) model->load(); p.boost = (int) boost->load(); 
        // GITARA / BAS i "Nowe modelowanie": najpierw stare brzmienie cichnie (6 ms), potem przelaczenie w ciszy i narastanie (12 ms) - bez trzasku
        { const bool wb = isBass(); const int wg = isNewGen() ? 1 : 0; if (modeFresh || swG <= 0.0f) { bassNow = wb; genNow = wg; } if (modeFresh) { swG = 1.0f; modeFresh = false; } swOut = wb != bassNow || wg != genNow; }
        engine.gen = genNow; engine.pedals.setGen (genNow);
        engine.duck = nullptr;
        if (swOut || swG < 1.0f)
        {
            if ((int) swCurve.size() < n) swCurve.resize ((size_t) n); const float fs = (float) jmax (8000.0, getSampleRate()), dn = 1.0f / (0.006f * fs), up = 1.0f / (0.012f * fs);
            const int wait = swOut ? jmax (0, n - (int) std::ceil (swG / dn)) : 0;                    // duzy bufor: sciszenie na samym koncu, zeby nie bylo dluzszej dziury
            for (int i = 0; i < n; ++i) { if (! swOut) swG = jmin (1.0f, swG + up); else if (i >= wait) swG = jmax (0.0f, swG - dn); swCurve[(size_t) i] = swG; }
            if (swOut && swG < 1.0e-3f) { swG = 0.0f; swCurve[(size_t) n - 1] = 0.0f; }               // reszta z zaokraglen nie moze przedluzyc ciszy o caly bufor
            engine.duck = swCurve.data();
        }
        float* l = b.getWritePointer (0); float* r = outCh > 1 ? b.getWritePointer (1) : nullptr;
        if (r != nullptr && inCh < 2) FloatVectorOperations::copy (r, l, n);           // wejscie mono -> oba kanaly
        eltdrums::Machine::HostPos hp;
        rack.transport (getPlayHead());
        if (wrapperType != wrapperType_Standalone) if (auto* ph = getPlayHead()) if (const auto pi = ph->getPosition())
        { hp.valid = true; hp.playing = pi->getIsPlaying(); if (const auto q = pi->getPpqPosition()) hp.ppq = *q; else hp.valid = false; if (const auto t = pi->getBpm()) hp.bpm = *t; }
        tab.process (l, r, n, hp);                                                 // tabulatura gra jak gitara wpieta do wejscia: przez kostki, wzmacniacz i kolumne
        { const int t = tab.consumeTransport(); if (tabLink.load() && drums.on.load()) { if (t == 1) drums.playing = true; if (t == 2) drums.playing = false; } }
        { const float w = wahParam->load(); if (wahSync.exchange (false)) lastWah = w; else if (std::abs (w - lastWah) > 1.0e-4f) { lastWah = w; engine.pedals.set (eltfx::pdWahPedal, 0, w); } }   // ruch pedalu ekspresji / automatyki -> galka Pedal kostki WAH
        if (bassNow)
        {
            // BAS: prawdziwa gitara basowa -> modul basowy bez oktawera -> ten sam korektor, analizator i stroik co dla gitary
            if (! wasBass) { bass.reset(); wasBass = true; engine.startFade(); }
            auto& q = bass.p; q.head = (int) bHead->load(); q.cab = (int) bCab->load(); q.drive = bKnob[0]->load(); q.low = bKnob[1]->load(); q.loMid = bKnob[2]->load(); q.hiMid = bKnob[3]->load();
            q.treble = bKnob[4]->load(); q.levelDb = bKnob[5]->load(); q.gate = 0.0f; q.comp = bKnob[7]->load(); q.blend = bKnob[8]->load(); q.mic = bKnob[9]->load();
            if (r == nullptr) { monoR.setSize (1, jmax (n, monoR.getNumSamples()), false, false, true); FloatVectorOperations::copy (monoR.getWritePointer (0), l, n); }
            float* r2 = r != nullptr ? r : monoR.getWritePointer (0);
            if (r != nullptr) for (int i = 0; i < n; ++i) { const float m = 0.5f * (l[i] + r[i]); l[i] = m; r[i] = m; }
            for (int i = 0; i < n; ++i) if (! (std::abs (l[i]) <= 8.0f)) { l[i] = 0.0f; r2[i] = 0.0f; }
            if (r == nullptr) FloatVectorOperations::copy (r2, l, n);
            engine.tapIn.push (l, n);                                                     // czysty bas dla stroika
            engine.gate.process (l, n, elt::GateSettings::knobToDb (bKnob[6]->load()), engine.gateSet, 2.0f);   // ta sama bramka co dla gitary, czasy 2x dluzsze (bas dlugo wybrzmiewa)
            engine.processGatePro (l, n);
            engine.board.processPre (l, n, engine.pedals); rack.processPre (l, n);        // kostki (i wtyczki VST3) przed wzmacniaczem dzialaja tez na bas
            FloatVectorOperations::copy (r2, l, n);
            bass.process (l, r2, n); engine.postStage (l, r, n);
        }
        else { if (wasBass) { wasBass = false; engine.clearState(); engine.startFade(); } engine.process (l, r, n); }
        if (engine.duck != nullptr) { FloatVectorOperations::multiply (l, swCurve.data(), n); if (r != nullptr) FloatVectorOperations::multiply (r, swCurve.data(), n); engine.duck = nullptr; }      // takze calosc: przy GITARA / BAS kostki zaczynaja od zera
        const bool mOn = (int) mIL.size() >= n && (multi.playing.load (std::memory_order_relaxed) || multi.recording.load (std::memory_order_relaxed) || multi.ending());
        if (mOn) { FloatVectorOperations::copy (mIL.data(), l, n); FloatVectorOperations::copy (mIR.data(), r != nullptr ? r : l, n); }     // wyjscie wzmacniacza (bez perkusji) - zrodlo nagrania gitary i basu
        if (drums.on.load (std::memory_order_relaxed) || drums.ending())                           // automat perkusyjny: dokladany za wzmacniaczem (bebny nie ida przez piec)
        {
            drums.process (l, r, n, hp);
            for (int i = 0; i < n; ++i) { l[i] = jlimit (-1.5f, 1.5f, l[i]); if (r != nullptr) r[i] = jlimit (-1.5f, 1.5f, r[i]); }
        }
        else drums.process (l, r, 0, hp);
        if (mOn)                                                                    // magnetofon wielosladowy: perkusja = to, co dodal automat; potem odtwarzanie sciezek
        {
            for (int i = 0; i < n; ++i) { mDL[(size_t) i] = l[i] - mIL[(size_t) i]; mDR[(size_t) i] = (r != nullptr ? r[i] : l[i]) - mIR[(size_t) i]; }
            multi.process (l, r, mIL.data(), r != nullptr ? mIR.data() : nullptr, mDL.data(), r != nullptr ? mDR.data() : nullptr, n);
        }
        {   // MUTE: jedno klikniecie wycisza cale wyjscie (plynnie, ok. 8 ms, bez trzaskow); stan nie jest zapisywany w projekcie
            const float tg = muted.load (std::memory_order_relaxed) ? 0.0f : 1.0f; const float step = 1.0f / (0.008f * (float) jmax (8000.0, getSampleRate()));
            if (muteG != tg || tg == 0.0f)
            {
                for (int i = 0; i < n; ++i) { if (muteG < tg) muteG = jmin (tg, muteG + step); else if (muteG > tg) muteG = jmax (tg, muteG - step); for (int c = 0; c < jmin (2, outCh); ++c) b.getWritePointer (c)[i] *= muteG; }
            }
        }
        for (int c = 0; c < jmin (2, outCh); ++c)                                  // zapora: NaN/nieskonczonosc na wyjsciu -> cisza (hosta i glosniki nie dostaja zepsutych probek)
        {
            auto* d = b.getWritePointer (c);
            for (int i = 0; i < n; ++i) if (! (std::abs (d[i]) < 64.0f)) d[i] = 0.0f;
        }
        { const float pk = b.getMagnitude (0, 0, n); if (pk > outPeak.load (std::memory_order_relaxed)) outPeak.store (pk, std::memory_order_relaxed); }
        for (int c = 2; c < outCh; ++c) b.clear (c, 0, n);
    }

    // Porownanie A/B: dwie migawki calego ustawienia; kliknieciem przelaczasz miedzy nimi (nie zapisywane w projekcie)
    std::unique_ptr<XmlElement> abSlot[2]; int abActive = 0; bool abInit = false;
    void abToggle()
    {
        if (! abInit) { abSlot[0] = stateXml(); abSlot[1] = stateXml(); abInit = true; abActive = 0; }
        abSlot[abActive] = stateXml(); abActive ^= 1; if (abSlot[abActive] != nullptr) setStateXml (*abSlot[abActive], false);
    }
    int lastLatencyReported = -1;                                                  // opoznienie zgloszone hostowi (oversampling + wyprzedzenie bramki PRO)
    std::atomic<bool> muted { false }; float muteG = 1.0f;                       // przycisk MUTE (wyciszenie wyjscia)
    std::atomic<int> micMask { 1 };                                              // ktore mikrofony stoja przy paczce (bity jak w elt::CabSettings::mics); zapis w stanie wtyczki
    // Mikrofony przesuniete reka (3.0): odchylki od galek dla 5 miejsc, drugi mikrofon z pary, strona membrany
    std::atomic<float> micDx[5] {}, micDd[5] {}, mic2Dx { 0.0f }, mic2Dd { 0.0f }; std::atomic<int> micLeft { 0 };
    void micsHome() { for (int i = 0; i < 5; ++i) { micDx[i] = 0.0f; micDd[i] = 0.0f; } mic2Dx = 0.0f; mic2Dd = 0.0f; micLeft = 0; }
    String micsToString() const { String s; for (int i = 0; i < 5; ++i) s << String (micDx[i].load(), 2) << "," << String (micDd[i].load(), 2) << ","; s << String (mic2Dx.load(), 2) << "," << String (mic2Dd.load(), 2) << "," << micLeft.load(); return s; }
    void micsFromString (const String& t)
    {
        micsHome(); if (t.length() > 400) return; const auto p = StringArray::fromTokens (eltfx::cleanSettingsText (t), ",", ""); if (p.size() < 13) return; auto val = [&p] (int i) { const float v = p[i].getFloatValue(); return std::isfinite (v) ? jlimit (-10.0f, 10.0f, v) : 0.0f; };
        for (int i = 0; i < 5; ++i) { micDx[i] = val (2 * i); micDd[i] = val (2 * i + 1); } mic2Dx = val (10); mic2Dd = val (11); micLeft = jlimit (0, 31, p[12].getIntValue());
    }
    elt::CabSettings cabSettings() const
    {
        elt::CabSettings s; s.cab = (int) cab->load(); s.mic1 = (int) mic1->load(); s.mic2 = (int) mic2->load();
        s.mix = cabKnob[0]->load(); s.pos = cabKnob[1]->load(); s.dist = cabKnob[2]->load(); s.thump = cabKnob[3]->load(); s.mics = elt::micsValid (micMask.load(), s.cab); s.gen = genParam->load() > 0.5f ? 1 : 0;
        for (int i = 0; i < 5; ++i) { s.dx[i] = micDx[i].load(); s.dd[i] = micDd[i].load(); } s.dx2 = mic2Dx.load(); s.dd2 = mic2Dd.load(); s.left = micLeft.load(); return s;
    }
    // Przeliczenie kolumny po zmianie ustawien (watek wiadomosci; w testach wolane recznie)
    void refreshCab() { const ScopedLock sl (prepLock); const auto s = cabSettings(); if (prepared && (s != engine.cabNow || forceCab)) { forceCab = false; engine.setCab (s); } }

    // Modelowanie wzmacniacza, kolumn i przesterow: 1 = nowe, 0 = klasyczne (dokladnie jak do 2.4.0). Wybor z menu obowiazuje tez dla kolejnych gotowych brzmien.
    int prefGen = 1; bool isNewGen() const { return genParam->load() > 0.5f; }
    void chooseGen (int g) { prefGen = g != 0 ? 1 : 0; setParam ("modelGen", (float) prefGen); refreshCab(); }
    void setParam (const char* id, float v) { if (auto* pr = apvts.getParameter (id)) pr->setValueNotifyingHost (pr->convertTo0to1 (v)); }
    void applyPreset (int i)
    {
        micMask = 1; micsHome();                                                 // gotowe brzmienia sa ustawione na jeden mikrofon
        setParam ("modelGen", (float) prefGen);                                  // po starym projekcie (klasyczne) gotowe brzmienie wraca do modelowania wybranego w menu
        engine.namMode = eltnam::off;                                            // gotowe brzmienie = wzmacniacz Eltronus (model .nam zostaje wczytany, tylko wylaczony)
        if (i >= elt::kNumPresets)                                               // brzmienia basowe
        {
            const auto& b = eltbass::kPresets[jlimit (0, eltbass::kNumPresets - 1, i - elt::kNumPresets)]; currentProgram = i;
            const float v[10] = { b.drive, b.low, b.loMid, b.hiMid, b.treble, b.levelDb, b.gate, b.comp, b.blend, b.mic };
            for (int k = 0; k < 10; ++k) setParam (kBassKnobIds[k], v[k]);
            setParam ("bHead", (float) b.head); setParam ("bCab", (float) b.cab); setParam ("bassMode", 1.0f); return;
        }
        setParam ("bassMode", 0.0f);
        const auto& p = elt::kPresets[jlimit (0, elt::kNumPresets - 1, i)]; currentProgram = i;
        const float v[8] = { p.gain, p.bass, p.mid, p.treble, p.presence, elt::presetLevel (currentProgram, prefGen), p.gate, p.tight };
        for (int k = 0; k < 8; ++k) setParam (kKnobIds[k], v[k]);
        const float c[6] = { p.mix, p.pos, p.dist, p.thump, p.lowCut, p.highCut };
        for (int k = 0; k < 6; ++k) setParam (kCabKnobIds[k], c[k]);
        setParam ("model", (float) p.model); setParam ("boost", (float) p.boost); setParam ("cab", (float) p.cab); setParam ("mic1", (float) p.mic1); setParam ("mic2", (float) p.mic2);
    }
    bool loadIR (const File& f)
    {
        if (! engine.loadUserIR (f)) return false;
        irPath = f.getFullPathName(); forceCab = true; setParam ("cab", (float) elt::kCabIR); refreshCab(); return true;
    }

    void getStateInformation (MemoryBlock& d) override
    {
        auto st = apvts.copyState(); std::unique_ptr<XmlElement> x (st.createXml());
        x->setAttribute ("ir", irPath); saveIrLevel (*x); x->setAttribute ("program", currentProgram); x->setAttribute ("programs", elt::kNumPresets); x->setAttribute ("micMove", micsToString()); saveNam (*x); x->setAttribute ("eq", engine.eq.toString()); x->setAttribute ("gate", engine.gateSet.toString()); x->setAttribute ("gatePro", engine.gateProToString()); x->setAttribute ("pedals", engine.pedals.toString()); x->setAttribute ("mics", micMask.load()); x->setAttribute ("multiProj", multi.nameForState()); drums.save (*x); rack.save (*x); tabDoc.save (*x); saveTabSettings (*x); copyXmlToBinary (*x, d);
    }
    void setStateInformation (const void* data, int size) override
    {
        // Zapis moze pochodzic z projektu z innego komputera albo uszkodzonego: przyjmujemy tylko rozsadny rozmiar i poprawny tekst (UTF-8).
        if (data == nullptr || size <= 8 || size > 4 * 1024 * 1024) return;
        if (! CharPointer_UTF8::isValidString ((const char*) data + 8, size - 8)) return;
        if (auto x = getXmlFromBinary (data, size)) { setStateXml (*x); if (isNonRealtime() && MessageManager::existsAndIsCurrentThread()) loadPending(); }
    }
    // project = false: preset albo A/B, czyli samo brzmienie. Perkusja, tabulatura, magnetofon i wtyczki VST3 zostaja wtedy nietkniete.
    void setStateXml (const XmlElement& x, bool project = true)
    {
        if (! x.hasTagName (apvts.state.getType())) return;
        { auto t = ValueTree::fromXml (x); t.removeAllProperties (nullptr); apvts.replaceState (t); }   // same parametry: reszta (perkusja, tabulatura, wtyczki) ma swoje miejsce i nie moze wracac z dawnego zapisu
        {   // brzmienia basowe stoja za gitarowymi: numer z projektu, w ktorym gitarowych bylo mniej, trzeba przesunac
            const int had = x.getIntAttribute ("programs", elt::kNumPresets26); int pg = x.getIntAttribute ("program", project ? 0 : currentProgram);
            if (x.hasAttribute ("program") && had > 0 && had < elt::kNumPresets && pg >= had) pg += elt::kNumPresets - had;
            currentProgram = jlimit (0, jmax (0, getNumPrograms() - 1), pg);
        }
        irPath = x.getStringAttribute ("ir"); if (! CharPointer_UTF8::isValidString (irPath.toRawUTF8(), (int) std::strlen (irPath.toRawUTF8()))) irPath.clear(); engine.eq.fromString (x.getStringAttribute ("eq")); engine.gateSet.fromString (x.getStringAttribute ("gate")); engine.gateProFromString (x.getStringAttribute ("gatePro")); engine.pedals.fromString (x.getStringAttribute ("pedals")); micMask = jlimit (1, elt::kMicAll, x.getIntAttribute ("mics", 1)); micsFromString (x.getStringAttribute ("micMove")); if (project && x.hasAttribute ("multiProj")) { multi.stateName = x.getStringAttribute ("multiProj"); multi.statePending = true; } if (project) { drums.load (x); rack.load (x); tabDoc.load (x); loadTabSettings (x); }
        if (! elt::Engine::irPathAllowed (irPath)) irPath.clear();                                // obca sciezka z projektu: tylko lokalny plik dzwiekowy, nigdy adres sieciowy
        else if (! engine.loadUserIR (File (irPath))) { /* pliku nie ma na tym komputerze - zostaje sama nazwa, kolumna gra bez IR */ }
        engine.irLegacyLevel = irPath.isNotEmpty() && x.getIntAttribute ("irLevel", 0) < 1;
        for (auto* ap : getParameters()) if (! std::isfinite (ap->getValue())) ap->setValueNotifyingHost (ap->getDefaultValue());      // zepsuta liczba w projekcie = wartosc domyslna
        bool hasBass = false; for (auto* c : x.getChildIterator()) if (c->getStringAttribute ("id") == "bassMode") hasBass = true;
        bool hasGen = false; for (auto* c : x.getChildIterator()) if (c->getStringAttribute ("id") == "modelGen") hasGen = true;
        bool hasLamp = false; for (auto* c : x.getChildIterator()) if (c->getStringAttribute ("id") == kLampId) hasLamp = true;
        if (! hasLamp) setParam (kLampId, 0.0f);                                 // zapis sprzed galki LAMPA = bez niej
        if (! hasGen) setParam ("modelGen", 0.0f);                               // zapis sprzed nowego modelowania brzmi dokladnie jak dawniej
        bool hasRoom = false; for (auto* c : x.getChildIterator()) if (c->getStringAttribute ("id") == "roomOn") hasRoom = true;
        if (! hasRoom) setParam ("roomOn", 0.0f);                                // zapis sprzed 2.1.0 (bez modulu ROOM) brzmi jak dawniej
        if (! hasBass) setParam ("bassMode", 0.0f);                              // stan zapisany starsza wersja (bez trybu BAS) = gitara
        loadNam (x);
        wahSync = true; forceCab = true; refreshCab();
    }
    void saveIrLevel (XmlElement& x) const { if (irPath.isNotEmpty()) x.setAttribute ("irLevel", engine.irLegacyLevel.load() ? 0 : 1); }   // 1 = wlasna IR wyrownana do kolumn wbudowanych
    void saveNam (XmlElement& x) const { x.setAttribute ("namMode", engine.namMode.load()); nam.save (x); }
    void loadNam (const XmlElement& x)
    {   // zapis bez modelu .nam (starsza wersja, stary preset) = model wylaczony, ale wczytany plik zostaje w pamieci
        if (! x.hasAttribute ("namMode")) { engine.namMode = eltnam::off; return; }
        nam.restore (x); engine.namMode = jlimit (0, 2, x.getIntAttribute ("namMode", 0));
    }
    void saveTabSettings (XmlElement& x) const
    { x.setAttribute ("tabLoop", tab.loop.load() ? 1 : 0); x.setAttribute ("tabSync", tab.sync.load() ? 1 : 0); x.setAttribute ("tabBpm", (double) tab.bpm.load()); x.setAttribute ("tabVol", (double) tab.vol.load()); x.setAttribute ("tabLink", tabLink.load() ? 1 : 0); }
    void loadTabSettings (const XmlElement& x)
    {
        tab.playing = false; tab.loop = x.getIntAttribute ("tabLoop", 1) != 0; tab.sync = x.getIntAttribute ("tabSync", 1) != 0; tabLink = x.getIntAttribute ("tabLink", 1) != 0;
        const double b = x.getDoubleAttribute ("tabBpm", 120.0), v = x.getDoubleAttribute ("tabVol", 0.8);
        tab.bpm = (float) (std::isfinite (b) ? jlimit (30.0, 400.0, b) : 120.0); tab.vol = (float) (std::isfinite (v) ? jlimit (0.0, 1.5, v) : 0.8);
        tab.startBeat = 0.0; tab.setUiData (tabDoc.playData());
    }
    std::unique_ptr<XmlElement> stateXml() { std::unique_ptr<XmlElement> x (apvts.copyState().createXml()); x->setAttribute ("ir", irPath); saveIrLevel (*x); x->setAttribute ("program", currentProgram); x->setAttribute ("programs", elt::kNumPresets); x->setAttribute ("micMove", micsToString()); x->setAttribute ("eq", engine.eq.toString()); x->setAttribute ("gate", engine.gateSet.toString()); x->setAttribute ("gatePro", engine.gateProToString()); x->setAttribute ("pedals", engine.pedals.toString()); x->setAttribute ("mics", micMask.load()); saveNam (*x); return x; }
private:
public:
    void loadProjectPending() { if (multi.statePending && ! multi.isRecording()) { multi.statePending = false; if (multi.stateName.isNotEmpty() && eltmulti::Multitrack::projectNames().contains (eltmulti::Multitrack::cleanName (multi.stateName))) { String e; multi.loadProject (multi.stateName, e); } } }
    void loadPending() { loadProjectPending(); if (drums.savedPluginPending) drums.loadSavedPlugin(); if (rack.pending) rack.loadSaved(); }      // watek wiadomosci
    void multiTimer()
    {
        multi.service();
        loadProjectPending();
        if (++multiTick >= 100) { multiTick = 0; if (multi.dirty.load() && ! multi.isRecording()) { String e; multi.saveProject (e); } }      // samoczynny zapis co ok. 5 s
    }
private:
    void timerCallback() override { multiTimer(); refreshCab(); { const int want = engine.latency() + engine.gateProLatency() + rack.latency(); if (want != lastLatencyReported) { lastLatencyReported = want; drums.latencyCompensation (want); setLatencySamples (want); } } room.service(); if (drums.savedPluginPending) drums.loadSavedPlugin(); if (rack.pending) rack.loadSaved(); if (armTicks > 0 && --armTicks == 0) eltlog::disarm(); }
public:
    bool safeStart = false; int armTicks = 0;                                  // tryb bezpieczny po awarii; znacznik "ryzykowna operacja" znika po 10 s spokojnej pracy
    void armRisk (const String& why, int ticks = 200) { eltlog::arm (why); armTicks = ticks; }
private:
    std::atomic<float>* knob[8] {}; std::atomic<float>* cabKnob[6] {}; std::atomic<float>* model {}, * boost {}, * cab {}, * mic1 {}, * mic2 {};
    std::atomic<float>* bKnob[10] {}; std::atomic<float>* wahParam {}; float lastWah = 5.0f; std::atomic<bool> wahSync { false }; std::atomic<float>* genParam {}; std::atomic<float>* lampParam {}; std::atomic<float>* bassMode {}, * bHead {}, * bCab {}; AudioBuffer<float> monoR; bool wasBass = false; bool modeFresh = true, bassNow = false, swOut = false; int genNow = 1; float swG = 1.0f; std::vector<float> swCurve, byDry[2], byBuf[2]; static constexpr int kByLen = 65536; int byW = 0; float byG = -1.0f;      // obejscie (bypass)
    
    CriticalSection prepLock; SpinLock audioLock; std::atomic<bool> prepared { false }; bool forceCab = false;
};

//==============================================================================
struct FnCb : ModalComponentManager::Callback { std::function<void (int)> fn; explicit FnCb (std::function<void (int)> f) : fn (std::move (f)) {} void modalStateFinished (int r) override { if (fn) fn (r); } };

class EltronusUI : public Component, private Timer
{
public:
    explicit EltronusUI (EltronusProcessor& p) : proc (p)
    {
        eltlang::loadedRef() = false; eltlang::load(); chosenLang = eltlang::lang();        // jezyk wybrany w menu obowiazuje od otwarcia okna
        setLookAndFeel (&laf);
        auto setupCombo = [this] (ComboBox& c, const StringArray& items, const char* id, std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment>& att)
        { c.addItemList (items, 1); addAndMakeVisible (c); att = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, c); };
        setupCombo (modelBox, modelNames(), "model", aModel); setupCombo (boostBox, namesOf (kBoostNames, 3), "boost", aBoost);
        setupCombo (cabBox, cabNames(), "cab", aCab); setupCombo (mic1Box, micNames(), "mic1", aMic1); setupCombo (mic2Box, micNames(), "mic2", aMic2);
        for (int i = 0; i < 15; ++i)
        {
            const char* id = knobId (i) != nullptr ? knobId (i) : kCabKnobIds[i - 8];
            auto& k = knob[i]; k.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
            k.setTextBoxStyle (Slider::TextBoxBelow, false, i < 8 || i == 14 ? 56 : 62, 16);
            k.setColour (Slider::textBoxTextColourId, Colour (0xfff2efe6)); k.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
            k.setColour (Slider::textBoxBackgroundColourId, Colours::black.withAlpha (0.35f));
            addAndMakeVisible (k);
            att[i] = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k);
            k.setDoubleClickReturnValue (true, (double) proc.apvts.getParameter (id)->getDefaultValue() * 10.0);
        }
        setupCombo (bHeadBox, bassHeadNames(), "bHead", aBHead); setupCombo (bCabBox, bassCabNames(), "bCab", aBCab);
        for (int i = 0; i < 10; ++i)
        {
            auto& k = bk[i]; k.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); k.setTextBoxStyle (Slider::TextBoxBelow, false, 62, 16);
            k.setColour (Slider::textBoxTextColourId, Colour (0xfff2efe6)); k.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
            k.setColour (Slider::textBoxBackgroundColourId, Colours::black.withAlpha (0.35f)); addAndMakeVisible (k);
            bAtt[i] = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, kBassKnobIds[i], k);
            auto* prm = proc.apvts.getParameter (kBassKnobIds[i]); k.setDoubleClickReturnValue (true, (double) prm->convertFrom0to1 (prm->getDefaultValue()));
        }
        bk[0].setTooltip (eltlang::tr ("Ilość przesteru głowy basowej (przy głowie DI nie działa)"));
        bk[5].setTooltip (eltlang::tr ("Głośność na wyjściu"));
        bk[6].setTooltip (eltlang::tr ("Bramka szumów - wyżej = ciszej między dźwiękami, 0 = wyłączona"));
        bk[7].setTooltip (eltlang::tr ("Kompresor - wyrównuje głośność uderzeń, wyżej = mocniej ściska"));
        bk[8].setTooltip (eltlang::tr ("Blend: 0 = sam czysty bas, 10 = sam przester. Pośrodku czysty dół zostaje pod przesterem"));
        bk[9].setTooltip (eltlang::tr ("Mikrofon przy paczce: niżej = ciemniej, wyżej = jaśniej"));
        bassBtn.setClickingTogglesState (true); bassBtn.setColour (TextButton::buttonOnColourId, Colour (0xff14306e));
        bassBtn.setTooltip (eltlang::tr ("Przełącz wzmacniacz: gitara albo gitara basowa (dla prawdziwego basu)"));
        aBass = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "bassMode", bassBtn); addAndMakeVisible (bassBtn);
        knob[0].setTooltip (eltlang::tr ("Ilość przesteru")); knob[6].setTooltip (eltlang::tr ("Bramka szumów - wyżej = ciszej między riffami"));
        knob[14].onValueChange = [this] { repaint (headRect()); };               // lampa swieci jasniej razem z galka
        knob[14].setTooltip (eltlang::tr ("Lampa - rozgrzany piec lampowy: brud, chropowatość i mniej szkła w górze. 0 = wyłączone, 3-5 = wyraźny charakter, 10 = zajechany piec"));
        knob[7].setTooltip (eltlang::tr ("Tight - obcina dół PRZED przesterem: wyżej = ciaśniejszy, szybszy dół"));
        knob[8].setTooltip (eltlang::tr ("Ile mikrofonu 2 w miksie (0% = tylko mikrofon 1)"));
        knob[9].setTooltip (eltlang::tr ("Pozycja mikrofonu: 0 = środek membrany (jasno, agresywnie), 10 = brzeg (ciemno)"));
        knob[10].setTooltip (eltlang::tr ("Odległość od kolumny: 0 = przy samej siatce (najwięcej dołu), 10 = dalej (powietrze, mniej dołu)"));
        knob[11].setTooltip (eltlang::tr ("Rezonans kolumny (\"thump\" przy palm mute)"));
        knob[12].setTooltip (eltlang::tr ("Low cut po kolumnie - sprząta dół pod perkusję i bas"));
        knob[13].setTooltip (eltlang::tr ("High cut po kolumnie - zabiera syczenie"));

        presetBox.setTextWhenNothingSelected (eltlang::tr ("Presety…")); presetBox.onChange = [this] { choosePreset(); }; addAndMakeVisible (presetBox);
        prevBtn.setButtonText ("<"); nextBtn.setButtonText (">");
        prevBtn.onClick = [this] { step (-1); }; nextBtn.onClick = [this] { step (1); };
        saveBtn.setButtonText (eltlang::tr ("Zapisz")); delBtn.setButtonText (eltlang::tr ("Usuń")); irBtn.setButtonText (eltlang::tr ("Wczytaj IR…"));
        saveBtn.onClick = [this] { askName(); };
        delBtn.onClick = [this] { const int id = presetBox.getSelectedId(); if (id >= 1000 && id - 1000 < users.size()) { UserPresets::remove (users[id - 1000]); refreshPresets(); } };
        irBtn.onClick = [this]
        {
            chooser = std::make_unique<FileChooser> (eltlang::tr ("Wybierz plik odpowiedzi impulsowej (WAV)"), File(), "*.wav;*.aif;*.aiff;*.flac");
            chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& fc)
            { auto f = fc.getResult(); if (f.existsAsFile() && ! proc.loadIR (f)) eltlang::alertBox (MessageBoxIconType::WarningIcon, "NAPIERDALATOR", eltlang::tr ("Nie udało się wczytać pliku IR.")); });
        };
        fbBtn.setButtonText (eltlang::tr ("Zaobserwuj na Facebooku")); fbBtn.onClick = [] { URL (eltskin::kFacebookUrl).launchInDefaultBrowser(); };
        fbBtn.setTooltip (eltlang::tr ("Podoba się? Zaobserwuj FEKALIA DIABŁA na Facebooku – to najlepsze podziękowanie!"));
        fbBtn.setColour (TextButton::buttonColourId, Colour (0xff10224a)); fbBtn.setColour (TextButton::textColourOffId, Colours::white);
        aboutBtn.setButtonText (eltlang::tr ("O wtyczce / prawa"));
        aboutBtn.onClick = [this] { eltsplash::AboutPanel::show (String::fromUTF8 ("NAPIERDALATOR Eltronus™ (" ELTRONUS_VERSION ")"), eltlang::tr ("Wersja ") + ELTRONUS_VERSION + eltlang::tr (" – wersja stabilna.\n\n") + eltlang::tr (eltskin::kRightsFull) +
            "\n\n" + eltlang::tr (eltskin::kThanks) + "\n\n" + eltlang::tr (eltskin::kDedication) + "\n" + eltlang::tr (eltskin::kGreetings), eltlang::tr ("RON CYANIDE\nautor programu"), this); };
        coffeeBtn.setButtonText (eltlang::tr ("Postaw kawę autorowi")); coffeeBtn.setTooltip (eltlang::tr ("Program jest i zostanie darmowy. Jeśli Ci się przydał, możesz postawić autorowi kawę – otworzy się strona buycoffee.to w przeglądarce."));
        coffeeBtn.setColour (TextButton::buttonColourId, Colour (0xff1c58c8)); coffeeBtn.setColour (TextButton::textColourOffId, Colours::white);
        coffeeBtn.onClick = [] { URL (eltskin::kCoffeeUrl).launchInDefaultBrowser(); };
        // Rozwijane menu u gory: prawa, jezyk i wyglad, (osobny program) dzwiek, wsparcie. Stare przyciski zostaja niewidoczne - menu wola ich akcje.
        menuBtn.setButtonText (eltlang::tr ("Opcje") + String::fromUTF8 (" \xe2\x96\xbe")); menuBtn.setTooltip (eltlang::tr ("O wtyczce i prawa, język i wygląd, wsparcie autora"));
        menuBtn.onClick = [this]
        {
            PopupMenu m; m.addItem (1, aboutBtn.getButtonText()); m.addItem (2, optBtn.getButtonText() + String::fromUTF8 ("…")); if (standalone) m.addItem (3, audioBtn.getButtonText());
            m.addItem (6, eltlang::tr ("Model .nam (sieć neuronowa)…"), true, proc.engine.namMode.load() != eltnam::off);
            m.addItem (7, eltlang::tr ("Nowe modelowanie wzmacniacza i kolumn"), true, proc.isNewGen());
            m.addSeparator(); m.addItem (4, coffeeBtn.getButtonText()); m.addItem (5, fbBtn.getButtonText());
            Component::SafePointer<EltronusUI> safe (this);
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (&menuBtn), [safe] (int r)
            {
                if (safe == nullptr || r == 0) return;
                if (r == 6) { safe->openNam(); return; }
                if (r == 7) { safe->proc.chooseGen (safe->proc.isNewGen() ? 0 : 1); return; }
                auto* b = r == 1 ? &safe->aboutBtn : r == 2 ? &safe->optBtn : r == 3 ? &safe->audioBtn : r == 4 ? &safe->coffeeBtn : &safe->fbBtn;
                if (b->onClick) b->onClick();
            });
        };
        addChildComponent (aboutBtn);
        for (auto* c : std::initializer_list<Component*> { &prevBtn, &nextBtn, &saveBtn, &delBtn, &irBtn, &fbBtn, &menuBtn, &coffeeBtn }) addAndMakeVisible (c);
        cassetteBtn = std::make_unique<eltmultiui::CassetteButton> (proc.multi); cassetteBtn->setTooltip (eltlang::tr ("Magnetofon (dodatek): nagrywaj pomysły i riffy – gitara, bas, perkusja na osobnych ścieżkach, przycinaj, normalizuj, zapisz miks do pliku"));
        cassetteBtn->onClick = [this]
        {
            if (multiWin == nullptr) { multiWin = std::make_unique<eltmultiui::MultiWindow> (proc.multi, &laf); multiWin->centreAroundComponent (this, multiWin->getWidth(), multiWin->getHeight()); }
            multiWin->setVisible (true); multiWin->toFront (true);
        };
        addAndMakeVisible (*cassetteBtn);
        refreshPresets(); presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
                eqBtn.setButtonText (eltlang::tr ("Korektor"));
        eqBtn.setTooltip (eltlang::tr ("Osobne okno: żywe widmo dźwięku i korektor z punktami przesuwanymi myszką"));
        eqBtn.setColour (TextButton::buttonColourId, Colour (0xff14306e));
        eqBtn.onClick = [this]
        {
            if (eqWin == nullptr) { eqWin = std::make_unique<elteq::EqWindow> (proc.engine.eq, proc.engine.tapPre, proc.engine.tapPost, &laf); eqWin->centreAroundComponent (this, eqWin->getWidth(), eqWin->getHeight()); }
            eqWin->setVisible (true); eqWin->toFront (true);
        };
        addAndMakeVisible (eqBtn);
        tunerBtn.setButtonText (eltlang::tr ("Stroik")); tunerBtn.setTooltip (eltlang::tr ("Stroik gitarowy pod niskie stroje (H, A, dropy, 7 strun)"));
        tunerBtn.setColour (TextButton::buttonColourId, Colour (0xff14306e));
        tunerBtn.onClick = [this]
        {
            if (tunerWin == nullptr) { tunerWin = std::make_unique<elttuner::TunerWindow> (proc.engine.tapIn, proc.engine.tunerMute, &laf); tunerWin->centreAroundComponent (this, tunerWin->getWidth(), tunerWin->getHeight()); }
            tunerWin->setVisible (true); tunerWin->toFront (true);
        };
        addAndMakeVisible (tunerBtn);
        muteBtn.setButtonText ("MUTE"); muteBtn.setTooltip (eltlang::tr ("Wycisza całe wyjście jednym kliknięciem (ponowne kliknięcie włącza dźwięk)"));
        muteBtn.setClickingTogglesState (true); muteBtn.setColour (TextButton::buttonColourId, Colour (0xff14306e)); muteBtn.setColour (TextButton::buttonOnColourId, Colour (0xff3d8bff)); muteBtn.setColour (TextButton::textColourOnId, Colours::white);
        muteBtn.setToggleState (proc.muted.load(), dontSendNotification); muteBtn.onClick = [this] { proc.muted = muteBtn.getToggleState(); };
        addAndMakeVisible (muteBtn);
        abBtn.setButtonText ("A/B"); abBtn.setColour (TextButton::buttonColourId, Colour (0xff14306e)); abBtn.setColour (TextButton::textColourOffId, Colours::white);
        abBtn.setTooltip (eltlang::tr ("Porównanie A/B: pierwsze kliknięcie zapamiętuje obecne ustawienia jako A i B. Zmieniaj ustawienia i klikaj, żeby przeskakiwać między A i B (litera na przycisku pokazuje, które jest teraz)."));
        abBtn.onClick = [this] { proc.abToggle(); abBtn.setButtonText (proc.abActive == 0 ? "A" : "B"); }; addAndMakeVisible (abBtn);
        gateBtn.setButtonText (eltlang::tr ("Bramka")); gateBtn.setTooltip (eltlang::tr ("Bramka szumów z pełnymi ustawieniami: próg, redukcja, atak, podtrzymanie, zanikanie, filtr przydźwięku 50 Hz, odszumianie, nauka szumu"));
        gateBtn.setColour (TextButton::buttonColourId, Colour (0xff14306e));
        gateBtn.onClick = [this]
        {
            if (gateWin == nullptr)
            {
                gateWin = std::make_unique<eltgate::GateWindow> (proc.engine.gateSet,
                    [this] { return elt::GateSettings::knobToDb (proc.apvts.getRawParameterValue (proc.isBass() ? "bGate" : "gate")->load()); },
                    [this] (float db) { proc.setParam (proc.isBass() ? "bGate" : "gate", elt::GateSettings::dbToKnob (db)); }, &laf,
                    [this] { if (gateProWin == nullptr) { gateProWin = std::make_unique<eltgate::GateProWindow> (proc.engine, &laf); gateProWin->centreAroundComponent (this, gateProWin->getWidth(), gateProWin->getHeight()); } gateProWin->setVisible (true); gateProWin->toFront (true); });
                gateWin->centreAroundComponent (this, gateWin->getWidth(), gateWin->getHeight());
            }
            gateWin->setVisible (true); gateWin->toFront (true);
        };
        addAndMakeVisible (gateBtn);
        pedalBtn.setButtonText ("Pedalboard"); pedalBtn.setTooltip (eltlang::tr ("Kostki przed i za wzmacniaczem: kompresor, overdrive, szwedzka piła, chorus, delay, pogłos i limiter"));
        pedalBtn.setColour (TextButton::buttonColourId, Colour (0xff14306e));
        pedalBtn.onClick = [this]
        {
            if (pedalWin == nullptr)
            {
                pedalWin = std::make_unique<eltpedal::PedalWindow> (proc.engine.pedals, [this] { gateBtn.triggerClick(); }, [this] { eqBtn.triggerClick(); }, &laf, &proc.rack);
                pedalWin->centreAroundComponent (this, pedalWin->getWidth(), pedalWin->getHeight());
            }
            pedalWin->setVisible (true); pedalWin->toFront (true);
        };
        addAndMakeVisible (pedalBtn);
        drumBtn.setButtonText (eltlang::tr ("Perkusja")); drumBtn.setTooltip (eltlang::tr ("Automat perkusyjny: programowanie rytmu, plik MIDI, wbudowane bębny albo własna wtyczka VST3"));
        drumBtn.setColour (TextButton::buttonColourId, Colour (0xff1a3f8a));
        drumBtn.onClick = [this]
        {
            if (drumWin == nullptr) { drumWin = std::make_unique<eltdrumui::DrumWindow> (proc.drums, proc.wrapperType == AudioProcessor::wrapperType_Standalone, &laf); drumWin->centreAroundComponent (this, drumWin->getWidth(), drumWin->getHeight()); }
            drumWin->setVisible (true); drumWin->toFront (true);
        };
        addAndMakeVisible (drumBtn);
        tabBtn.setButtonText (eltlang::tr ("Tabulatura")); tabBtn.setTooltip (eltlang::tr ("Wczytaj tabulaturę gitarową (tekst albo Guitar Pro) i zagraj ją przez wzmacniacz; perkusja z pliku może grać w automacie"));
        tabBtn.setColour (TextButton::buttonColourId, Colour (0xff1a3f8a));
        tabBtn.onClick = [this]
        {
            if (tabWin == nullptr) { tabWin = std::make_unique<elttab::TabWindow> (proc.tab, proc.tabDoc, proc.drums, proc.tabLink, proc.wrapperType == AudioProcessor::wrapperType_Standalone, &laf); tabWin->centreAroundComponent (this, tabWin->getWidth(), tabWin->getHeight()); }
            tabWin->setVisible (true); tabWin->toFront (true);
        };
        addAndMakeVisible (tabBtn);
        roomBtn = std::make_unique<eltroomui::RoomButton> (proc.room); roomBtn->setTooltip (eltlang::tr ("ROOM: ustaw piec w pomieszczeniu – wymiary, materiały, głośniki i mikrofony"));
        roomBtn->onClick = [this]
        {
            if (roomWin == nullptr) { roomWin = std::make_unique<eltroomui::RoomWindow> (proc.room, [this] { return roomSpeakers(); }, &laf); roomWin->centreAroundComponent (this, roomWin->getWidth(), roomWin->getHeight()); }
            roomWin->setVisible (true); roomWin->toFront (true);
        };
        addAndMakeVisible (*roomBtn);
        optBtn.setButtonText (eltlang::tr ("Język / wygląd")); optBtn.setTooltip (eltlang::tr ("Wybór języka i wyglądu wtyczki"));
        optBtn.onClick = [this]
        {
            PopupMenu m; m.setLookAndFeel (&laf);
            m.addItem (1, String::fromUTF8 ("Polski"), true, chosenLang == eltlang::langPl); m.addItem (2, "English", true, chosenLang == eltlang::langEn); m.addItem (8, "Magyar", true, chosenLang == eltlang::langHu); m.addItem (9, String::fromUTF8 ("Русский"), true, chosenLang == eltlang::langRu); m.addSeparator();
            m.addItem (3, eltlang::tr ("Wygląd: Eltronus (jak prawdziwy)"), true, eltlang::skin() == eltlang::skinEltronus); m.addItem (4, eltlang::tr ("Wygląd: nowoczesny"), true, eltlang::skin() == eltlang::skinModern);
            m.addSeparator(); m.addItem (5, eltlang::tr ("Sprawdzaj przy starcie, czy jest nowa wersja (internet)"), true, eltupd::consent() >= 1); m.addItem (7, eltlang::tr ("Instaluj nowe wersje automatycznie"), true, eltupd::consent() == 2); m.addItem (6, eltlang::tr ("Sprawdź teraz, czy jest nowa wersja"));
            Component::SafePointer<EltronusUI> safe (this);
            m.showMenuAsync (PopupMenu::Options().withTargetComponent (&optBtn), [safe] (int r)
            {
                if (safe == nullptr || r == 0) return;
                if (r == 5) { eltupd::setConsent (eltupd::consent() >= 1 ? 0 : 1); return; }
                if (r == 7) { eltupd::setConsent (eltupd::consent() == 2 ? 1 : 2); return; }
                if (r == 6) { safe->checkUpdate (true); return; }
                if (r == 3 || r == 4) { eltlang::skinRef() = r == 4 ? eltlang::skinModern : eltlang::skinEltronus; eltlang::save(); safe->repaint(); return; }
                const int nl = r == 2 ? eltlang::langEn : r == 8 ? eltlang::langHu : r == 9 ? eltlang::langRu : eltlang::langPl; if (nl == safe->chosenLang) return;
                safe->chosenLang = nl; { XmlElement x ("USTAWIENIA"); x.setAttribute ("lang", nl); x.setAttribute ("skin", eltlang::skin()); x.setAttribute ("pedskin", eltlang::pedSkinRef()); x.writeTo (eltlang::settingsFile()); }      // obowiazuje od nastepnego otwarcia
                eltlang::alertBox (MessageBoxIconType::InfoIcon, "NAPIERDALATOR",
                    String::fromUTF8 ("Język zmieni się po ponownym otwarciu okna wtyczki (w osobnym programie: po ponownym uruchomieniu).\n\nThe language will change after you reopen the plugin window (in the standalone program: after restarting it).\n\nA nyelv a bővítmény ablakának újranyitása után változik meg (önálló programban: újraindítás után).\n\nЯзык сменится после повторного открытия окна плагина (в отдельной программе: после перезапуска)."));
            });
        };
        addChildComponent (optBtn);
#if JucePlugin_Build_Standalone
        if (auto* holder = StandalonePluginHolder::getInstance())                 // osobny program: przycisk ustawien dzwieku + gitara slyszalna od razu
        {
            audioBtn.setButtonText (eltlang::tr ("Ustawienia dźwięku…"));
            audioBtn.setTooltip (eltlang::tr ("Wybierz kartę dźwiękową / interfejs audio, wejście gitary i wyjście na słuchawki lub głośniki"));
            audioBtn.setColour (TextButton::buttonColourId, Colour (0xff14306e));
            audioBtn.onClick = [this]
            {
                PopupMenu m; m.addItem (1, eltlang::tr ("Ustaw kartę automatycznie (najmniejsze opóźnienie)")); m.addItem (2, eltlang::tr ("Ustawienia dźwięku ręcznie…")); m.addSeparator(); m.addItem (3, eltlang::tr ("Pokaż dziennik błędów (plik)")); m.addItem (4, eltlang::tr ("Zgłoś błąd autorowi…"));
                Component::SafePointer<EltronusUI> safe (this);
                m.showMenuAsync (PopupMenu::Options().withTargetComponent (&audioBtn), [safe] (int r)
                {
                    auto* h = StandalonePluginHolder::getInstance(); if (h == nullptr || safe == nullptr) return;
                    if (r == 2) { eltlog::add ("uzytkownik otwiera okno ustawien dzwieku"); safe->proc.armRisk ("okno ustawien dzwieku", 3600); h->showAudioSettingsDialog(); }
                    if (r == 1) { eltlog::add ("uzytkownik: ustaw karte automatycznie"); safe->proc.armRisk ("automatyczne ustawianie karty"); const auto o = eltaudio::openInterfaceFirst (h->deviceManager);
                                  eltlang::alertBox (o.ok ? MessageBoxIconType::InfoIcon : MessageBoxIconType::WarningIcon, eltlang::tr ("Karta dźwiękowa"), eltaudio::describe (o, o.tries > 0)); }
                    if (r == 3) eltlog::file().revealToUser();
                    if (r == 4) showReport (eltlog::makeReport ("zgloszenie reczne", eltlog::logTail()), eltlang::tr ("Zgłoszenie błędu"), safe.getComponent());
                });
            };
            if (proc.safeStart)
            {
                proc.safeStart = false;
                MessageManager::callAsync ([] { eltlang::alertBox (MessageBoxIconType::WarningIcon, eltlang::tr ("Karta dźwiękowa"),
                    eltlang::tr ("Poprzednim razem program zamknął się podczas otwierania karty dźwiękowej.\n\nUruchomiłem go teraz w trybie bezpiecznym: ze zwykłym dźwiękiem Windows zamiast zapamiętanej karty.\nKliknij „Ustawienia dźwięku”, żeby wybrać kartę. Jeśli znowu się zamknie, wyślij autorowi plik dziennika (Ustawienia dźwięku > Pokaż dziennik błędów).")); });
            }
            else if (holder->deviceManager.getCurrentAudioDevice() == nullptr)            // karta nie otworzyla sie przy starcie: sprobuj sam innych ustawien (najpierw bezpieczne tryby)
                MessageManager::callAsync ([] { if (auto* h = StandalonePluginHolder::getInstance()) if (h->deviceManager.getCurrentAudioDevice() == nullptr) eltaudio::openInterfaceFirst (h->deviceManager); });
            if (eltlog::crashFile().existsAsFile())                                   // poprzednim razem program zamknal sie z bledem: zaproponuj zgloszenie (nic nie idzie bez klikniecia)
            {
                const String det = eltlog::crashFile().loadFileAsString(); eltlog::crashFile().deleteFile();
                const auto rp = eltlog::makeReport ("awaria programu", det); Component::SafePointer<EltronusUI> safe (this);
                MessageManager::callAsync ([safe, rp] { if (safe != nullptr) showReport (rp, eltlang::tr ("Poprzednim razem program zamknął się z błędem"), safe.getComponent()); });
            }
            addAndMakeVisible (audioBtn); standalone = true;
            if (holder->settings != nullptr && ! holder->settings->getBoolValue ("eltronusInputOn", false))
            { holder->settings->setValue ("eltronusInputOn", true); holder->getMuteInputValue().setValue (false); holder->saveAudioDeviceState();
              if (auto* pf = dynamic_cast<PropertiesFile*> (holder->settings.get())) pf->saveIfNeeded(); }           // zapis od razu - takze gdy program zostanie zamkniety awaryjnie
        }
#endif
        setSize (800, 836); bassShown = ! proc.isBass(); timerCallback(); startTimerHz (30);
        if (! eltsplash::Splash::shownOnce())                                      // ekran powitalny: raz po uruchomieniu, 5 sekund albo do klikniecia
        { eltsplash::Splash::shownOnce() = true; splash = std::make_unique<eltsplash::Splash> ("v " ELTRONUS_VERSION); addAndMakeVisible (*splash); splash->setBounds (getLocalBounds()); splash->toFront (false); }
        { Component::SafePointer<EltronusUI> safe (this); Timer::callAfterDelay (7000, [safe] { if (safe != nullptr) safe->startupUpdate(); }); }
    }
    // Nowa wersja: tylko informacja i przycisk otwierajacy strone pobierania. Program sam niczego nie pobiera ani nie instaluje.
    void checkUpdate (bool manual)
    {
        Component::SafePointer<EltronusUI> safe (this);
        updater.start ([safe, manual] (String v)
        {
            if (safe == nullptr) return;
            if (v.isEmpty()) { if (manual) eltlang::alertBox (MessageBoxIconType::WarningIcon, "NAPIERDALATOR", eltlang::tr ("Nie udało się połączyć ze stroną programu. Sprawdź internet i spróbuj później.")); return; }
            if (! eltupd::isNewer (v, ELTRONUS_VERSION)) { if (manual) eltlang::alertBox (MessageBoxIconType::InfoIcon, "NAPIERDALATOR", eltlang::tr ("Masz najnowszą wersję: ") + ELTRONUS_VERSION); return; }
            if (eltupd::consent() == 2) safe->installUpdate (v); else safe->offerUpdate (v);
        });
    }
    void offerUpdate (const String& v)
    {
        Component::SafePointer<EltronusUI> safe (this);                       // (MSVC: SafePointer jako zmienna przed lambda, nie w init-capture)
        AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::InfoIcon).withTitle ("NAPIERDALATOR")
                                    .withMessage (eltlang::tr ("Jest nowa wersja: ") + v + eltlang::tr (". Masz: ") + ELTRONUS_VERSION + eltlang::tr (".\n\n„Zainstaluj teraz” pobierze ją ze strony programu, sprawdzi sumę kontrolną i podmieni plik. „Otwórz stronę” pokaże stronę pobierania w przeglądarce."))
                                    .withButton (eltlang::tr ("Zainstaluj teraz")).withButton (eltlang::tr ("Otwórz stronę")).withButton (eltlang::tr ("Później")).withAssociatedComponent (this),
                                [safe, v] (int r) { if (r == 1 && safe != nullptr) safe->installUpdate (v); else if (r == 2) URL (eltupd::downloadUrl()).launchInDefaultBrowser(); });
    }
    // Samodzielna instalacja (zgoda poziomu 2): pobranie paczki ze strony programu, sprawdzenie sumy SHA-256, podmiana pliku. Kazdy blad = zwykla informacja.
    void installUpdate (const String& v)
    {
        if (installer.busy()) return; Component::SafePointer<EltronusUI> safe (this);
        installer.start (v, File::getSpecialLocation (File::currentExecutableFile), [safe, v] (eltupd::Installer::Result r, File dir)
        {
            if (safe == nullptr) return;
            if (r == eltupd::Installer::installed) { eltlang::alertBox (MessageBoxIconType::InfoIcon, "NAPIERDALATOR", eltlang::tr ("Zainstalowano nową wersję: ") + v + eltlang::tr (".\n\nZacznie działać po ponownym uruchomieniu programu (wtyczka: po ponownym uruchomieniu programu muzycznego).")); return; }
            if (r == eltupd::Installer::needAdmin)
            {
                const File bat = dir.getChildFile (eltupd::kTop()).getChildFile ("ZAINSTALUJ_WTYCZKE.bat");
                AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::InfoIcon).withTitle ("NAPIERDALATOR")
                                            .withMessage (eltlang::tr ("Nowa wersja wtyczki jest pobrana: ") + v + eltlang::tr (".\n\nFolder wtyczek Windows jest chroniony, więc przy instalacji Windows zapyta o zgodę administratora. Nowa wersja zacznie działać po ponownym uruchomieniu programu muzycznego."))
                                            .withButton (eltlang::tr ("Zainstaluj")).withButton (eltlang::tr ("Później")).withAssociatedComponent (safe.getComponent()),
                                        [bat] (int k) { if (k == 1 && bat.existsAsFile()) bat.startAsProcess(); });
                return;
            }
            safe->offerUpdate (v);
        });
    }
    void startupUpdate()
    {
        if (eltupd::startupDone()) return; eltupd::startupDone() = true;
        eltupd::cleanOld (File::getSpecialLocation (File::currentExecutableFile));         // sprzatanie po poprzedniej aktualizacji
        const int c = eltupd::consent(); if (c >= 1) { checkUpdate (false); return; } if (c == 0) return;
        Component::SafePointer<EltronusUI> safe (this);
        AlertWindow::showAsync (MessageBoxOptions().withIconType (MessageBoxIconType::QuestionIcon).withTitle (eltlang::tr ("Nowe wersje"))
                                    .withMessage (eltlang::tr ("Czy program może sam pobierać i instalować nowe wersje?\n\nPrzy uruchomieniu sprawdza wtedy na stronie programu na GitHubie, czy jest nowa wersja, pobiera ją stamtąd i instaluje. Niczego o Tobie nie wysyła. GitHub, jak każda strona w internecie, widzi przy tym adres IP komputera.\n\n„Tylko powiadamiaj” = program tylko powie, że jest nowa wersja. „Nie” = program w ogóle nie łączy się z internetem.\n\nMożna to zmienić w każdej chwili pod przyciskiem „Język / wygląd”."))
                                    .withButton (eltlang::tr ("Tak, aktualizuj")).withButton (eltlang::tr ("Tylko powiadamiaj")).withButton (eltlang::tr ("Nie")).withAssociatedComponent (this),
                                [safe] (int r) { const int lvl = r == 1 ? 2 : (r == 2 ? 1 : 0); eltupd::setConsent (lvl); if (lvl > 0 && safe != nullptr) safe->checkUpdate (false); });
    }
    // Okno zgloszenia bledu: pokazuje kod i dokladnie to, co zostanie wyslane. Wysylka tylko po kliknieciu uzytkownika.
    static void showReport (const eltlog::Report& rp, const String& title, Component* parent)
    {
        const String msg = eltlang::tr ("Kod błędu: ") + rp.code + "\n\n"
            + eltlang::tr ("Możesz wysłać zgłoszenie autorowi, żeby mógł to naprawić. Zgłoszenie zawiera tylko: kod błędu, wersję programu, wersję Windows i techniczny ślad błędu (poniżej). Nie zawiera nagrań, plików ani danych osobowych.\n\nNic nie zostanie wysłane bez Twojego kliknięcia. „Otwórz zgłoszenie” otwiera w przeglądarce stronę programu na GitHubie z gotowym tekstem (potrzebne konto GitHub; zgłoszenie będzie publiczne). „Kopiuj” kopiuje tekst, żeby wkleić go autorowi np. na Facebooku.")
            + "\n\n" + rp.text.substring (0, 900);
        auto* aw = new AlertWindow (title, msg, MessageBoxIconType::NoIcon, parent);
        auto* por = new eltsplash::Portrait(); por->setSize (124, 160); aw->addCustomComponent (por);
        aw->addButton (eltlang::tr ("Otwórz zgłoszenie"), 1); aw->addButton (eltlang::tr ("Kopiuj"), 2); aw->addButton (eltlang::tr ("Nie teraz"), 0, KeyPress (KeyPress::escapeKey));
        aw->enterModalState (true, ModalCallbackFunction::create ([rp, aw, por] (int r)
            { if (r == 1) URL (eltlog::issueUrl (rp)).launchInDefaultBrowser(); else if (r == 2) SystemClipboard::copyTextToClipboard (rp.text); aw->removeCustomComponent (0); delete por; }), true);
    }
    ~EltronusUI() override { stopTimer(); updater.cancel(); installer.cancel(); eqWin.reset(); tunerWin.reset(); gateWin.reset(); gateProWin.reset(); pedalWin.reset(); drumWin.reset(); tabWin.reset(); multiWin.reset(); namWin.reset(); roomWin.reset(); roomBtn.reset(); cassetteBtn.reset(); splash.reset(); setLookAndFeel (nullptr); }

    void paint (Graphics& g) override
    {
        eltskin::paintBackground (g, getLocalBounds());
        for (auto rc : { juce::Rectangle<float> (10.0f, 4.0f, 780.0f, 36.0f), juce::Rectangle<float> (10.0f, 44.0f, 780.0f, 36.0f) })    // dwa bloki u gory: brzmienie i wzmacniacz
        { g.setColour (Colour (0x66000000)); g.fillRoundedRectangle (rc, 6.0f); g.setColour (Colour (0x30ffffff)); g.drawRoundedRectangle (rc.reduced (0.5f), 6.0f, 1.0f); }
        const bool bm = proc.isBass();
        const auto s = proc.cabSettings(); const int ct = s.cab; const bool real = ct != elt::kCabNone && ct != elt::kCabIR;
        const int spk = real ? jmax (1, elt::cabDefs()[(size_t) ct].speakers) : 1;
        if (bm) { const int bc = jlimit (0, nb::kNumCabs - 1, (int) proc.apvts.getRawParameterValue ("bCab")->load()); const int n = eltbass::kCabSpeakers[bc];
                  const auto gr = eltskin::grilleRect (cabRect()); eltskin::drawSpeakers (g, gr, jmax (1, n)); eltskin::drawMics (g, gr, jmax (1, n), micsNow(), 0, dragMic);
                  if (n > 0) micHint (g, gr, eltlang::tr ("przeciągnij mikrofon w bok: środek = jaśniej, brzeg = ciemniej")); }
        else
        {
            const auto gr = eltskin::grilleRect (cabRect()); eltskin::drawSpeakers (g, gr, spk); const int slots = jlimit (1, 4, spk), all = ((1 << slots) - 1) | (slots >= 2 ? 16 : 0);
            eltskin::drawMics (g, gr, spk, micsNow(), real ? all & ~s.mics : 0, dragMic);
            if (real) { micHint (g, gr, eltlang::tr ("przeciągnij mikrofon: w bok, w górę = bliżej, w dół = dalej\nkliknięcie w głośnik albo środek = mikrofon wł./wył.")); }
        }
        eltskin::drawHeadDividers (g, headRect(), ! bm); if (! bm) eltskin::drawLamp (g, headRect(), (float) knob[14].getValue() * 0.1f);
        eltskin::drawVuNeedle (g, headRect(), vuShown);
        if (peakTicks > 0 && eltlang::skin() != eltlang::skinModern)                                              // lampka PIK: wyjscie doszlo do granicy przesterowania
        { const auto pk = peakRect().toFloat().reduced (9.0f); elt3::glow (g, pk.getCentreX(), pk.getCentreY(), 26.0f, 1.0f); g.setGradientFill (ColourGradient (Colour (0xffe9f4ff), pk.getCentreX(), pk.getCentreY(), Colour (0xff2f86ff), pk.getX(), pk.getY(), true)); g.fillRoundedRectangle (pk, 2.5f); }
        auto label = [&g] (const String& t, juce::Rectangle<int> r, Justification j) { g.setColour (Colours::black.withAlpha (0.7f)); g.drawFittedText (t, r.translated (0, 1), j, 1, 0.7f); g.setColour (Colour (0xfff2efe6)); g.drawFittedText (t, r, j, 1, 0.7f); };
        g.setFont (Font (FontOptions (13.0f, Font::bold)));
        const auto pr = panelRect();
        if (bm)
        {
            g.setFont (Font (FontOptions (12.0f, Font::bold)));
            for (int i = 0; i < 8; ++i) label (eltlang::tr (kBassKnobLabels[i]), { bk[i].getX() - 6, bk[i].getY() - 16, bk[i].getWidth() + 12, 16 }, Justification::centred);
            g.setFont (Font (FontOptions (11.0f, Font::bold))); label (eltlang::tr ("PACZKA"), { bCabBox.getX(), bCabBox.getY() - 15, 150, 14 }, Justification::centredLeft);
            g.setFont (Font (FontOptions (11.5f, Font::bold)));
            for (int i = 8; i < 10; ++i) label (eltlang::tr (kBassKnobLabels[i]), { bk[i].getX() - 6, bk[i].getY() - 14, bk[i].getWidth() + 12, 14 }, Justification::centred);
            g.setColour (Colour (0xffb8b4a8)); g.setFont (Font (FontOptions (12.0f)));
            g.drawFittedText (eltlang::tr ("Tryb BAS: wepnij gitarę basową tak jak gitarę. Bez oktawera – gra to, co grasz. Korektor, analizator i stroik (ma stroje basowe) działają tak samo."),
                              bk[9].getRight() + 14, bk[8].getY() - 6, pr.getRight() - bk[9].getRight() - 28, 92, Justification::centredLeft, 5);
        }
        else {
        g.setFont (Font (FontOptions (12.0f, Font::bold)));
        for (int i : { 0, 1, 2, 3, 4, 5, 6, 7, 14 }) label (eltlang::upper (eltlang::tr (i == 14 ? "Lampa" : kKnobNames[i])), { knob[i].getX() - 1, knob[i].getY() - 16, knob[i].getWidth() + 2, 16 }, Justification::centred);
        g.setFont (Font (FontOptions (11.0f, Font::bold)));
        label (eltlang::tr ("KOLUMNA"), { cabBox.getX(), cabBox.getY() - 15, 150, 14 }, Justification::centredLeft);
        label (eltlang::tr ("MIKROFON 1"), { mic1Box.getX(), mic1Box.getY() - 15, 150, 14 }, Justification::centredLeft);
        label (eltlang::tr ("MIKROFON 2"), { mic2Box.getX(), mic2Box.getY() - 15, 150, 14 }, Justification::centredLeft);
        g.setFont (Font (FontOptions (11.5f, Font::bold)));
        for (int i = 8; i < 14; ++i) label (eltlang::tr (kCabKnobLabels[i - 8]), { knob[i].getX() - 6, knob[i].getY() - 14, knob[i].getWidth() + 12, 14 }, Justification::centred);
        }
        paintCurve (g, curveRect());
        // dolna tabliczka: wsparcie (przyciski) + wersja i prawa. Dedykacja jest w oknie "O wtyczce / prawa" i na ekranie powitalnym.
        const bool modern = eltlang::skin() == eltlang::skinModern;
        g.setColour (Colour (0xffe8ecf6)); g.setFont (Font (FontOptions (15.0f, Font::bold)));
        g.drawText (eltlang::tr ("WERSJA ") + ELTRONUS_VERSION, 470, 772, 296, 20, Justification::centredRight);
        g.setColour (modern ? Colour (0xff9a9ca6) : Colour (0xffa9b8d8)); g.setFont (Font (FontOptions (10.5f, Font::bold)));
        g.drawFittedText (eltlang::tr (eltskin::kRightsShort) + eltlang::tr ("  •  freeware"), 470, 794, 296, 24, Justification::centredRight, 2, 0.9f);
    }
    // ---- Mikrofony przy paczce: przeciaganie (w bok = pozycja na membranie, w gore i w dol = odleglosc), klikniecie w glosnik albo srodek = mikrofon wl./wyl. (zawsze zostaje co najmniej jeden),
    // prawy przycisk = wszystkie wracaja tam, gdzie wskazuja galki, kolko myszy = odleglosc.
    std::vector<eltskin::MicDraw> micsNow() const
    {
        std::vector<eltskin::MicDraw> v; const auto gr = eltskin::grilleRect (cabRect()); float cx, cy, r;
        if (proc.isBass())
        {
            const int n = eltbass::kCabSpeakers[jlimit (0, nb::kNumCabs - 1, (int) proc.apvts.getRawParameterValue ("bCab")->load())]; if (n <= 0) return v;
            eltskin::speakerCentre (gr, n, 0, cx, cy, r); eltskin::MicDraw m; m.type = 2; m.r = jmax (38.0f, jmin (r, 62.0f)); m.at = elt3::micPlace (cx, cy, r, 10.0f - proc.apvts.getRawParameterValue ("bMic")->load(), 1.0f, false, false); v.push_back (m); return v;
        }
        const auto s = proc.cabSettings(); if (s.cab == elt::kCabNone || s.cab == elt::kCabIR) return v; const int n = jmax (1, elt::cabDefs()[(size_t) s.cab].speakers); const bool pair = s.mix > 0.0f && s.mix < 10.0f;
        for (int k = 0; k < 5; ++k)
        {
            if (((s.mics >> k) & 1) == 0) continue; eltskin::slotCentre (gr, n, k, cx, cy, r); const bool left = ((s.left >> k) & 1) != 0;
            for (int q = pair ? 1 : 0; q >= 0; --q)                                                              // drugi z pary rysowany pod pierwszym
            {
                const auto c = s.at (k, q == 1); eltskin::MicDraw m; m.slot = k; m.second = q == 1; m.type = q == 1 || s.mix >= 10.0f ? s.mic2 : s.mic1; m.r = jmin (r, 66.0f);
                m.at = elt3::micPlace (cx, cy, r, c.pos, c.dist, left, k == 4); if (q == 1) { m.at.x += 11.0f; m.at.y += 2.0f; } v.push_back (m);
            }
        }
        return v;
    }
    int micUnder (juce::Point<float> p) const                                                                   // ktory mikrofon jest pod myszka: najpierw glowica, potem korpus
    {
        const auto v = micsNow(); int best = -1; float bd = 15.0f; for (size_t i = 0; i < v.size(); ++i) { const float d = p.getDistanceFrom ({ v[i].at.x, v[i].at.y }); if (d < bd) { bd = d; best = (int) i; } }
        if (best < 0) for (size_t i = 0; i < v.size(); ++i) { const float s = v[i].at.scale * v[i].r, dy = (p.y - v[i].at.y) / s, x = v[i].at.x + (v[i].second ? 0.30f * dy * s : 0.0f); if (dy > -0.2f && dy < 1.25f && std::abs (p.x - x) < 0.24f * s) best = (int) i; }
        return best;
    }
    void micHint (Graphics& g, juce::Rectangle<float> gr, String t) const
    {
        if (dragMic >= 0 && dragText.isNotEmpty()) t = dragText; const auto r = gr.withTop (gr.getBottom() - 23.0f).translated (0.0f, 2.0f).reduced (6.0f, 0.0f);
        g.setColour (Colours::black.withAlpha (0.62f)); g.fillRoundedRectangle (r, 4.0f); g.setColour (dragMic >= 0 ? Colour (0xffd7e8ff) : Colour (0xb8dfe8f8)); g.setFont (Font (FontOptions (dragMic >= 0 ? 10.5f : 9.0f, Font::bold))); g.drawFittedText (t, r.toNearestInt().reduced (4, 0), Justification::centred, 2, 0.75f);
    }
    void setMicAt (const eltskin::MicDraw& m, juce::Point<float> p)
    {
        const auto gr = eltskin::grilleRect (cabRect()); float cx, cy, r; auto put = [this] (const char* id, float v) { if (auto* q = proc.apvts.getParameter (id)) { const float n = q->convertTo0to1 (v); if (std::abs (n - q->getValue()) > 1.0e-5f) q->setValueNotifyingHost (n); } };
        if (proc.isBass())
        {
            const int n = jmax (1, eltbass::kCabSpeakers[jlimit (0, nb::kNumCabs - 1, (int) proc.apvts.getRawParameterValue ("bCab")->load())]); eltskin::speakerCentre (gr, n, 0, cx, cy, r);
            const float v = jlimit (0.0f, 10.0f, (p.x - cx) / (r * 0.086f)); put ("bMic", 10.0f - v); dragText = eltlang::tr ("Od środka membrany: %1 cm").replace ("%1", String (v * 1.25f, 1)); return;
        }
        const auto s = proc.cabSettings(); const int n = jmax (1, elt::cabDefs()[(size_t) s.cab].speakers), k = m.slot; eltskin::slotCentre (gr, n, k, cx, cy, r); if (m.second) { p.x -= 11.0f; p.y -= 2.0f; }
        const bool centre = k == 4, one = elt::micsCount (s.mics) == 1; const float sx = (p.x - cx) / (r * 0.086f); float dist = jlimit (0.0f, 10.0f, (p.y - cy) / (r * 0.062f)); dist = std::round (dist * 10.0f) * 0.1f;
        bool left = ((s.left >> k) & 1) != 0; if (! m.second && ! centre && std::abs (sx) > 0.15f) { left = sx < 0.0f; proc.micLeft = left ? (s.left | (1 << k)) : (s.left & ~(1 << k)); }
        const float pos = std::round (jlimit (0.0f, 10.0f, left ? -sx : sx) * 10.0f) * 0.1f;
        if (m.second) { if (! centre) proc.mic2Dx = pos - s.at (k).pos; proc.mic2Dd = dist - s.at (k).dist; }
        else
        {   // drugi mikrofon z pary zostaje tam, gdzie stal, jezeli byl juz osobno przesuniety; inaczej idzie razem z pierwszym
            if (one) { proc.micDx[k] = 0.0f; proc.micDd[k] = 0.0f; if (! centre) put ("micPos", pos); put ("micDist", dist); }
            else { if (! centre) proc.micDx[k] = pos - s.pos; proc.micDd[k] = dist - s.dist; }
        }
        dragText = eltlang::tr ("Od membrany: %1 cm").replace ("%1", String (3.0f + 3.0f * dist, 1)) + (centre ? String() : "   |   " + eltlang::tr ("Od środka membrany: %1 cm").replace ("%1", String (pos * 1.25f, 1)));
        proc.refreshCab();
    }
    void micGesture (bool begin) { for (auto* id : { "micPos", "micDist", "bMic" }) if (auto* q = proc.apvts.getParameter (id)) { if ((String (id) == "bMic") != proc.isBass()) continue; if (begin) q->beginChangeGesture(); else q->endChangeGesture(); } }
    void mouseDown (const MouseEvent& e) override
    {
        dragMic = -1; dragMoved = false; dragText.clear(); if (! eltskin::grilleRect (cabRect()).expanded (4.0f).contains (e.position)) return;
        if (e.mods.isPopupMenu()) { if (! proc.isBass()) { proc.micsHome(); proc.refreshCab(); repaint(); } return; }
        const int i = micUnder (e.position); if (i < 0) return; dragFrom = micsNow()[(size_t) i]; dragMic = i; dragOff = e.position - juce::Point<float> (dragFrom.at.x, dragFrom.at.y);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (dragMic < 0) return; if (! dragMoved) { if (e.getDistanceFromDragStart() < 3) return; dragMoved = true; micGesture (true); }
        setMicAt (dragFrom, e.position - dragOff); repaint (cabRect());
    }
    void mouseUp (const MouseEvent& e) override
    {
        const bool moved = dragMoved; const int was = dragMic; dragMic = -1; dragMoved = false; dragText.clear(); if (moved) { micGesture (false); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); repaint (cabRect()); return; }
        if (e.mods.isPopupMenu() || proc.isBass()) return; const auto s = proc.cabSettings(); if (s.cab == elt::kCabNone || s.cab == elt::kCabIR || ! eltskin::grilleRect (cabRect()).contains (e.position)) return;
        const int slot = was >= 0 ? dragFrom.slot : eltskin::micSlotAt (eltskin::grilleRect (cabRect()), jmax (1, elt::cabDefs()[(size_t) s.cab].speakers), e.position); if (slot < 0) return;
        const int nm = elt::micsValid (s.mics ^ (1 << slot), s.cab); if ((s.mics ^ (1 << slot)) == 0 || nm == s.mics) return;
        proc.micMask = nm; proc.refreshCab(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); repaint();
    }
    void mouseMove (const MouseEvent& e) override { setMouseCursor (eltskin::grilleRect (cabRect()).contains (e.position) && micUnder (e.position) >= 0 ? MouseCursor::DraggingHandCursor : MouseCursor::NormalCursor); }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w) override
    {
        const int i = proc.isBass() ? -1 : micUnder (e.position); if (i < 0 || std::abs (w.deltaY) < 1.0e-4f) return; auto m = micsNow()[(size_t) i]; const auto gr = eltskin::grilleRect (cabRect()); const auto s = proc.cabSettings(); float cx, cy, r; eltskin::slotCentre (gr, jmax (1, elt::cabDefs()[(size_t) s.cab].speakers), m.slot, cx, cy, r);
        setMicAt (m, { m.at.x, m.at.y + (w.deltaY > 0 ? -1.0f : 1.0f) * r * 0.062f * 0.5f }); dragText.clear(); repaint (cabRect());
    }
    void resized() override
    {
        // gora w dwoch blokach: 1) brzmienie (lista, zapis, IR, menu), 2) wzmacniacz (tryb, model, boost, w osobnym programie dzwiek)
        menuBtn.setBounds (18, 9, 76, 26); if (cassetteBtn != nullptr) cassetteBtn->setBounds (98, 7, 150, 30);
        presetBox.setBounds (254, 9, 212, 26); prevBtn.setBounds (470, 9, 28, 26); nextBtn.setBounds (500, 9, 28, 26);
        saveBtn.setBounds (534, 9, 60, 26); delBtn.setBounds (598, 9, 54, 26); irBtn.setBounds (656, 9, 126, 26);
        if (standalone) { bassBtn.setBounds (18, 49, 96, 26); modelBox.setBounds (118, 49, 200, 26); boostBox.setBounds (322, 49, 152, 26); audioBtn.setBounds (478, 49, 170, 26); }
        else { bassBtn.setBounds (18, 49, 96, 26); modelBox.setBounds (118, 49, 290, 26); boostBox.setBounds (412, 49, 232, 26); }
        muteBtn.setBounds (696, 49, 86, 26); abBtn.setBounds (standalone ? 652 : 648, 49, 44, 26);
        bHeadBox.setBounds (modelBox.getBounds().withRight (boostBox.getRight())); aboutBtn.setBounds (menuBtn.getBounds()); optBtn.setBounds (menuBtn.getBounds());
        coffeeBtn.setBounds (36, 773, 206, 44); fbBtn.setBounds (252, 773, 206, 44);
        for (int i = 0; i < 8; ++i) knob[i].setBounds (eltskin::headSlot (headRect(), i, true).reduced (1, 0)); knob[14].setBounds (eltskin::lampKnob (headRect()));
        const auto pr = panelRect();
        eqBtn.setBounds (pr.getRight() - 82, pr.getY() + 9, 66, 24); tunerBtn.setBounds (pr.getRight() - 134, pr.getY() + 9, 50, 24); gateBtn.setBounds (pr.getRight() - 192, pr.getY() + 9, 56, 24); pedalBtn.setBounds (pr.getRight() - 276, pr.getY() + 9, 82, 24); drumBtn.setBounds (pr.getRight() - 348, pr.getY() + 9, 70, 24); tabBtn.setBounds (jmax (pr.getX() + 6, pr.getRight() - 432), pr.getY() + 9, 80, 24);
        cabBox.setBounds (pr.getX() + 14, pr.getY() + 52, pr.getWidth() - 28, 24);
        mic1Box.setBounds (pr.getX() + 14, pr.getY() + 96, (pr.getWidth() - 36) / 2, 24);
        mic2Box.setBounds (pr.getX() + 22 + (pr.getWidth() - 36) / 2, pr.getY() + 96, (pr.getWidth() - 36) / 2, 24);
        const int kw = (pr.getWidth() - 20) / 6;
        for (int i = 0; i < 6; ++i) knob[8 + i].setBounds (pr.getX() + 10 + i * kw, pr.getY() + 146, kw, 92);
        if (roomBtn != nullptr) roomBtn->setBounds (roomRect());
        for (int i = 0; i < 8; ++i) bk[i].setBounds (eltskin::headSlot (headRect(), i, false).reduced (2, 0));
        bCabBox.setBounds (cabBox.getBounds()); bk[8].setBounds (pr.getX() + 14, pr.getY() + 122, 84, 110); bk[9].setBounds (pr.getX() + 104, pr.getY() + 122, 84, 110);
    }
public:
    int roomSpeakers() const                                                     // ile glosnikow ma wybrana paczka (rysunek w oknie ROOM)
    {
        if (proc.isBass()) { const int n = eltbass::kCabSpeakers[jlimit (0, nb::kNumCabs - 1, (int) proc.apvts.getRawParameterValue ("bCab")->load())]; return n > 0 ? n : 1; }
        const auto s = proc.cabSettings(); return s.cab == elt::kCabNone || s.cab == elt::kCabIR ? 4 : jmax (1, elt::cabDefs()[(size_t) s.cab].speakers);
    }
private:
    void openNam()
    {
        if (namWin == nullptr) { namWin = std::make_unique<eltnam::Window> (proc.nam, proc.engine.namMode, &laf); namWin->centreAroundComponent (this, namWin->getWidth(), namWin->getHeight()); }
        namWin->setVisible (true); namWin->toFront (true);
    }
    juce::Rectangle<int> peakRect() const { return { headRect().getX() + 701, headRect().getY() + 15, 40, 50 }; }
    juce::Rectangle<int> headRect() const { return { 20, 104, 760, 228 }; }
    juce::Rectangle<int> cabRect() const { return { 20, 352, 300, 400 }; }
    juce::Rectangle<int> panelRect() const { return { 336, 352, 444, 400 }; }
    juce::Rectangle<int> curveRect() const { auto pr = panelRect(); return { pr.getX() + 14, pr.getY() + 250, pr.getWidth() - 28 - 138, pr.getHeight() - 264 }; }
    juce::Rectangle<int> roomRect() const { const auto c = curveRect(); return { c.getRight() + 6, c.getY(), 132, c.getHeight() }; }

    void paintCurve (Graphics& g, juce::Rectangle<int> rc)
    {
        const auto r = rc.toFloat();
        auto xOf = [&] (double f) { return r.getX() + 4.0f + (float) (std::log10 (f / 20.0) / 3.0) * (r.getWidth() - 8.0f); };
        auto yOf = [&] (double db) { return r.getCentreY() - (float) (db / 24.0) * (r.getHeight() * 0.5f - 6.0f); };
        g.setFont (Font (FontOptions (10.0f)));
        for (double f : { 50.0, 100.0, 200.0, 500.0, 1000.0, 2000.0, 5000.0, 10000.0 })
        { g.setColour (Colours::white.withAlpha (0.07f)); g.drawVerticalLine ((int) xOf (f), r.getY() + 2, r.getBottom() - 2);
          g.setColour (Colour (0xff6a6a70)); g.drawText (f >= 1000.0 ? String ((int) (f / 1000)) + "k" : String ((int) f), (int) xOf (f) - 14, (int) r.getBottom() - 13, 28, 11, Justification::centred); }
        for (double db : { -12.0, 0.0, 12.0 }) { g.setColour (Colours::white.withAlpha (db == 0.0 ? 0.15f : 0.06f)); g.drawHorizontalLine ((int) yOf (db), r.getX() + 2, r.getRight() - 2); }
        if (curve.isEmpty()) { g.setColour (Colour (0xff8c8c92)); g.drawText (curveNote, rc, Justification::centred); return; }
        Path p; for (int i = 0; i < curve.size(); ++i) { const float x = r.getX() + 4.0f + (float) i / (float) (curve.size() - 1) * (r.getWidth() - 8.0f), y = jlimit (r.getY() + 2, r.getBottom() - 2, yOf (curve[i]));
                                                         if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y); }
        g.setColour (Colour (0x402f7cf0)); { Path fill (p); fill.lineTo (r.getRight() - 4, r.getBottom() - 2); fill.lineTo (r.getX() + 4, r.getBottom() - 2); fill.closeSubPath(); g.fillPath (fill); }
        g.setColour (Colour (0xff4f9bff)); g.strokePath (p, PathStrokeType (2.0f));
        g.setColour (Colour (0xffb8b4a8)); g.drawText (bassShown ? eltlang::tr ("charakterystyka paczki basowej") : eltlang::tr ("charakterystyka kolumny + mikrofonów"), rc.reduced (8, 4), Justification::topLeft);
    }
    void timerCallback() override
    {
        {   // miernik: szybki atak, wolne opadanie
            const float pk = proc.outPeak.exchange (0.0f), tgt = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (pk, -60.0f) + 36.0f) / 36.0f);
            const float nv = tgt > vuShown ? vuShown + (tgt - vuShown) * 0.6f : vuShown + (tgt - vuShown) * 0.12f;
            if (std::abs (nv - vuShown) > 0.002f) { vuShown = nv; repaint (eltskin::vuRect (headRect())); }
            const int was = peakTicks; if (pk >= 0.966f) peakTicks = 12; else if (peakTicks > 0) --peakTicks; if ((was > 0) != (peakTicks > 0)) repaint (peakRect());
        }
        const bool bm = proc.isBass();
        if (bm != bassShown)
        {
            bassShown = bm; curveValid = false; bassBtn.setButtonText (eltlang::tr (bm ? "Tryb: BAS" : "Tryb: GITARA"));
            for (auto& k : knob) k.setVisible (! bm); for (auto& k : bk) k.setVisible (bm);
            for (auto* c : std::initializer_list<Component*> { &modelBox, &boostBox, &cabBox, &mic1Box, &mic2Box }) c->setVisible (! bm);
            bHeadBox.setVisible (bm); bCabBox.setVisible (bm); irBtn.setEnabled (! bm); repaint();
        }
        if (presetBox.getSelectedId() > 0 && presetBox.getSelectedId() < 1000 && presetBox.getSelectedId() - 1 != proc.getCurrentProgram()) presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
        if (bm)
        {
            const int bc = (int) proc.apvts.getRawParameterValue ("bCab")->load(); const float mc = proc.apvts.getRawParameterValue ("bMic")->load();
            if (bc == shownBCab && mc == shownBMic && curveValid) return;
            shownBCab = bc; shownBMic = mc; curveValid = true; curve.clear();
            std::vector<double> fr; for (int i = 0; i < 160; ++i) fr.push_back (20.0 * std::pow (1000.0, i / 159.0));
            for (float v : eltbass::cabCurveDb (bc, mc * 0.1f, fr, 48000.0)) curve.add (v);
            repaint(); return;
        }
        const auto s = proc.cabSettings(); const float lc = proc.apvts.getRawParameterValue ("lowCut")->load(), hc = proc.apvts.getRawParameterValue ("highCut")->load();
        if (shown == s && lc == shownLc && hc == shownHc && curveValid) return;
        shown = s; shownLc = lc; shownHc = hc; curveValid = true; curve.clear();
        if (s.cab == elt::kCabNone) curveNote = eltlang::tr ("Bez kolumny - sygnał prosto z głowy");
        else if (s.cab == elt::kCabIR) curveNote = proc.irPath.isEmpty() ? eltlang::tr ("Własna IR - kliknij „Wczytaj IR…”") : eltlang::tr ("Własna IR: ") + File (proc.irPath).getFileName();
        else
        {
            const double sr = 48000.0; elt::Biquad lcF, hcF; lcF.highPass (sr, elt::lowCutHz (lc)); hcF.lowPass (sr, jmin (20000.0, elt::highCutHz (hc)));
            const bool useLc = elt::lowCutHz (lc) > 20.5, useHc = elt::highCutHz (hc) < 19500.0;
            std::vector<double> fr; for (int i = 0; i < 160; ++i) fr.push_back (20.0 * std::pow (1000.0, i / 159.0));
            const auto db = elt::cabCurveDb (s, fr, sr);
            for (int i = 0; i < 160; ++i)
            {
                const double w = 2.0 * MathConstants<double>::pi * fr[(size_t) i] / sr; double m = Decibels::decibelsToGain (db[(size_t) i], -120.0);
                if (useLc) m *= std::pow (lcF.magnitude (w), 2.0); if (useHc) m *= std::pow (hcF.magnitude (w), 2.0);
                curve.add ((float) Decibels::gainToDecibels (m, -60.0));
            }
        }
        if (presetBox.getSelectedId() > 0 && presetBox.getSelectedId() < 1000 && presetBox.getSelectedId() - 1 != proc.getCurrentProgram()) presetBox.setSelectedId (proc.getCurrentProgram() + 1, dontSendNotification);
        repaint();
    }
    void refreshPresets()
    {
        users = UserPresets::names(); presetBox.clear (dontSendNotification);
        presetBox.addSectionHeading ("STAY BRUTAL"); presetBox.addItem (eltlang::tr (elt::kPresets[elt::kStayBrutal].name), elt::kStayBrutal + 1);
        presetBox.addSectionHeading (eltlang::tr ("SOCZYSTY – cały zestaw")); presetBox.addItem (eltlang::tr (elt::kPresets[elt::kJuicy].name), elt::kJuicy + 1);
        presetBox.addSectionHeading (eltlang::tr ("NOKAUT"));
        for (int i = elt::kNumClassicPresets; i < elt::kNumClassicPresets + 8; ++i) presetBox.addItem (eltlang::tr (elt::kPresets[i].name), i + 1);
        presetBox.addSectionHeading (eltlang::tr ("STYLE – mięsisty death metal"));
        for (int i = elt::kNumClassicPresets + 8; i < elt::kStayBrutal; ++i) presetBox.addItem (eltlang::tr (elt::kPresets[i].name), i + 1);
        presetBox.addSectionHeading (eltlang::tr ("BAS – prawdziwa gitara basowa"));
        for (int i = 0; i < eltbass::kNumPresets; ++i) presetBox.addItem (eltlang::tr (eltbass::kPresets[i].name), elt::kNumPresets + i + 1);
        presetBox.addSectionHeading (eltlang::tr ("Klasyczne"));
        for (int i = 0; i < elt::kNumClassicPresets; ++i) presetBox.addItem (eltlang::tr (elt::kPresets[i].name), i + 1);
        if (users.size() > 0) { presetBox.addSectionHeading (eltlang::tr ("Własne")); for (int i = 0; i < users.size(); ++i) presetBox.addItem (users[i], 1000 + i); }
    }
    void choosePreset()
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1000) { if (id - 1000 < users.size()) if (auto x = UserPresets::get (users[id - 1000])) proc.setStateXml (*x, false); }
        else if (id >= 1) proc.applyPreset (id - 1);
    }
    void step (int d)
    {
        // kolejnosc jak na liscie: najpierw NOKAUT, potem klasyczne
        Array<int> order; order.add (elt::kStayBrutal); order.add (elt::kJuicy); for (int i = elt::kNumClassicPresets; i < elt::kNumPresets + eltbass::kNumPresets; ++i) if (i != elt::kStayBrutal && i != elt::kJuicy) order.add (i); for (int i = 0; i < elt::kNumClassicPresets; ++i) order.add (i);
        int pos = order.indexOf (proc.getCurrentProgram()); pos = (pos + d + order.size()) % order.size();
        presetBox.setSelectedId (order[pos] + 1, sendNotificationSync);
    }
    void askName()
    {
        auto* aw = new AlertWindow (eltlang::tr ("Zapisz preset"), eltlang::tr ("Nazwa presetu (istniejąca nazwa zostanie nadpisana):"), MessageBoxIconType::NoIcon, this);
        aw->addTextEditor ("n", ""); aw->addButton (eltlang::tr ("Zapisz"), 1, KeyPress (KeyPress::returnKey)); aw->addButton (eltlang::tr ("Anuluj"), 0, KeyPress (KeyPress::escapeKey));
        Component::SafePointer<EltronusUI> safe (this);
        aw->enterModalState (true, new FnCb ([safe, aw] (int r)
        {
            if (r != 1 || safe == nullptr) return;
            const auto nm = aw->getTextEditorContents ("n").trim(); if (nm.isEmpty()) return;
            UserPresets::put (nm, *safe->proc.stateXml()); safe->refreshPresets();
            const int idx = safe->users.indexOf (nm); if (idx >= 0) safe->presetBox.setSelectedId (1000 + idx, dontSendNotification);
        }), true);
    }

    EltronusProcessor& proc; SharedResourcePointer<elt3::Assets> skinImages; eltskin::KnobLAF laf; int dragMic = -1, peakTicks = 0; bool dragMoved = false; String dragText; eltskin::MicDraw dragFrom; juce::Point<float> dragOff;
    ComboBox modelBox, boostBox, cabBox, mic1Box, mic2Box, presetBox; TextButton abBtn, muteBtn, prevBtn, nextBtn, saveBtn, delBtn, irBtn, aboutBtn, coffeeBtn, fbBtn, menuBtn, audioBtn, eqBtn, tunerBtn, bassBtn, gateBtn, optBtn; int chosenLang = eltlang::lang(); std::unique_ptr<eltgate::GateWindow> gateWin; std::unique_ptr<eltgate::GateProWindow> gateProWin; std::unique_ptr<eltsplash::Splash> splash; eltupd::Checker updater; eltupd::Installer installer; TextButton pedalBtn, drumBtn, tabBtn; std::unique_ptr<eltdrumui::DrumWindow> drumWin; std::unique_ptr<elttab::TabWindow> tabWin; std::unique_ptr<eltmultiui::MultiWindow> multiWin; std::unique_ptr<eltmultiui::CassetteButton> cassetteBtn; std::unique_ptr<eltpedal::PedalWindow> pedalWin; ComboBox bHeadBox, bCabBox; Slider bk[10];
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> bAtt[10]; std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> aBHead, aBCab; std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> aBass;
    bool bassShown = false; int shownBCab = -1; float shownBMic = -1; std::unique_ptr<elteq::EqWindow> eqWin; std::unique_ptr<elttuner::TunerWindow> tunerWin; std::unique_ptr<eltnam::Window> namWin; std::unique_ptr<eltroomui::RoomWindow> roomWin; std::unique_ptr<eltroomui::RoomButton> roomBtn; bool standalone = false; float vuShown = 0.0f;
    Slider knob[15]; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att[15];
    std::unique_ptr<AudioProcessorValueTreeState::ComboBoxAttachment> aModel, aBoost, aCab, aMic1, aMic2;
    std::unique_ptr<FileChooser> chooser; StringArray users;
    elt::CabSettings shown; float shownLc = -1, shownHc = -1; bool curveValid = false; Array<float> curve; String curveNote;
};

// Okno wtyczki: zawartosc (EltronusUI) ma staly uklad 800x836; okno tylko ja skaluje. Dzieki temu mozna je zmieniac myszka (rog okna, stale proporcje),
// a przy duzym powiekszeniu ekranu (np. Windows 150%) okno od razu miesci sie na ekranie, zamiast wychodzic poza niego.
class EltronusEditor : public AudioProcessorEditor
{
public:
    explicit EltronusEditor (EltronusProcessor& p) : AudioProcessorEditor (p), ui (p)
    {
        addAndMakeVisible (ui); bw = ui.getWidth(); bh = ui.getHeight();
        const float s0 = eltlang::eltfit::scaleFor (bw, bh, 40);
        setResizable (true, true); setResizeLimits (jmax (320, bw / 2), jmax (330, bh / 2), bw * 2, bh * 2); if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) bw / (double) bh);
        setSize (roundToInt ((float) bw * s0), roundToInt ((float) bh * s0));
    }
    void resized() override
    {
        const float s = jmin ((float) getWidth() / (float) bw, (float) getHeight() / (float) bh);
        ui.setTransform (AffineTransform::scale (s)); ui.setBounds (0, 0, bw, bh);
    }
private:
    EltronusUI ui; int bw = 800, bh = 836;
};
AudioProcessorEditor* EltronusProcessor::createEditor() { return new EltronusEditor (*this); }

#ifndef ELTRONUS_NO_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EltronusProcessor(); }
#endif
