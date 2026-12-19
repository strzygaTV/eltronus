// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// Implementacja eltnamcore:: na NeuralAmpModelerCore (pobierany przy budowaniu, patrz CMakeLists.txt). C++20.
#include "EltronusNamCore.h"
#include "NAM/dsp.h"
#include "NAM/get_dsp.h"
#include "NAM/version.h"
#include "NAM/model_config.h"
#include "NAM/container.h"
#include "NAM/sequential.h"
#include "NAM/convnet.h"
#include "NAM/lstm.h"
#include "NAM/linear.h"
#include "NAM/wavenet/model.h"
#include <filesystem>
#include <vector>
#include <cstring>

namespace eltnamcore
{
struct Model
{
    std::unique_ptr<nam::DSP> dsp; std::vector<NAM_SAMPLE> in, out; int maxBlock = 0;
};

// Architektury NAM rejestruja sie obiektami statycznymi w swoich plikach .cpp. Gdy kod trafia do programu przez biblioteke
// (tak buduje JUCE wtyczke: SharedCode.lib), linker Windows wyrzuca pliki, do ktorych nikt sie nie odwoluje - i model
// "SlimmableContainer" itp. nie dawal sie wczytac. Jawne odwolanie tutaj wciaga je zawsze; brakujace dopisujemy sami.
static void ensureArchitectures()
{
    static const bool done = []
    {
        auto& r = nam::ConfigParserRegistry::instance();
        auto add = [&r] (const char* n, nam::ConfigParserFunction f) { if (! r.has (n)) r.registerParser (n, std::move (f)); };
        add ("WaveNet", nam::wavenet::create_config); add ("LSTM", nam::lstm::create_config); add ("ConvNet", nam::convnet::create_config);
        add ("Linear", nam::linear::create_config); add ("Sequential", nam::sequential::create_config); add ("SlimmableContainer", nam::container::create_config);
        return true;
    }();
    (void) done;
}
static std::string friendlyError (const std::string& e)
{
    if (e.find ("No config parser registered for architecture") != std::string::npos)
        return "NEWER_FORMAT:" + e.substr (e.find_last_of (':') + 1);
    return e;
}

std::shared_ptr<Model> load (const std::string& utf8Path, Info& info, std::string& error)
{
    try
    {
        ensureArchitectures();
        const std::u8string u8 (reinterpret_cast<const char8_t*> (utf8Path.c_str()));
        auto m = std::make_shared<Model>();
        m->dsp = nam::get_dsp (std::filesystem::path (u8));
        if (m->dsp == nullptr) { error = "nie udalo sie wczytac modelu"; return {}; }
        if (m->dsp->NumInputChannels() != 1 || m->dsp->NumOutputChannels() != 1) { error = "obslugiwane sa tylko modele mono (1 wejscie, 1 wyjscie)"; return {}; }
        info.sampleRate = m->dsp->GetExpectedSampleRate() > 0 ? m->dsp->GetExpectedSampleRate() : 48000.0;
        info.hasLoudness = m->dsp->HasLoudness(); info.loudnessDb = info.hasLoudness ? m->dsp->GetLoudness() : 0.0;
        return m;
    }
    catch (const std::exception& e) { error = friendlyError (e.what()); }
    catch (...) { error = "nieznany blad"; }
    return {};
}
void reset (Model& m, double sampleRate, int maxBlock)
{
    m.maxBlock = maxBlock; m.in.assign ((size_t) maxBlock, 0); m.out.assign ((size_t) maxBlock, 0);
    m.dsp->Reset (sampleRate, maxBlock);
}
void process (Model& m, const float* in, float* out, int n)
{
    if (n > m.maxBlock) n = m.maxBlock;
    for (int i = 0; i < n; ++i) m.in[(size_t) i] = (NAM_SAMPLE) in[i];
    NAM_SAMPLE* ip = m.in.data(); NAM_SAMPLE* op = m.out.data();
    m.dsp->process (&ip, &op, n);
    for (int i = 0; i < n; ++i) out[i] = (float) m.out[(size_t) i];
}
const char* coreVersion() { static std::string v = std::to_string (NEURAL_AMP_MODELER_DSP_VERSION_MAJOR) + "." + std::to_string (NEURAL_AMP_MODELER_DSP_VERSION_MINOR) + "." + std::to_string (NEURAL_AMP_MODELER_DSP_VERSION_PATCH); return v.c_str(); }
}
