// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// Implementacja eltnamcore:: na NeuralAmpModelerCore (pobierany przy budowaniu, patrz CMakeLists.txt). C++20.
#include "EltronusNamCore.h"
#include "NAM/dsp.h"
#include "NAM/get_dsp.h"
#include "NAM/version.h"
#include <filesystem>
#include <vector>
#include <cstring>

namespace eltnamcore
{
struct Model
{
    std::unique_ptr<nam::DSP> dsp; std::vector<NAM_SAMPLE> in, out; int maxBlock = 0;
};

std::shared_ptr<Model> load (const std::string& utf8Path, Info& info, std::string& error)
{
    try
    {
        const std::u8string u8 (reinterpret_cast<const char8_t*> (utf8Path.c_str()));
        auto m = std::make_shared<Model>();
        m->dsp = nam::get_dsp (std::filesystem::path (u8));
        if (m->dsp == nullptr) { error = "nie udalo sie wczytac modelu"; return {}; }
        if (m->dsp->NumInputChannels() != 1 || m->dsp->NumOutputChannels() != 1) { error = "obslugiwane sa tylko modele mono (1 wejscie, 1 wyjscie)"; return {}; }
        info.sampleRate = m->dsp->GetExpectedSampleRate() > 0 ? m->dsp->GetExpectedSampleRate() : 48000.0;
        info.hasLoudness = m->dsp->HasLoudness(); info.loudnessDb = info.hasLoudness ? m->dsp->GetLoudness() : 0.0;
        return m;
    }
    catch (const std::exception& e) { error = e.what(); }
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
