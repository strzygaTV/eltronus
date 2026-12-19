// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus. Copyright (C) 2026 Ron Cyanide / FEKALIA DIABLA. https://www.facebook.com/share/1BoDjJRAUF/
// Wolne oprogramowanie na licencji GNU GPL v3 z warunkami dodatkowymi (autorstwo, oznaczanie zmian, nazwa) - pliki LICENSE i LICENCJA_WARUNKI_DODATKOWE.txt.
// Cienka warstwa nad NeuralAmpModelerCore (Steven Atkinson, licencja MIT) - modele .nam (sieci neuronowe nagrane z prawdziwych
// wzmacniaczy, kostek i zestawow). Ten naglowek nie zalezy od NAM ani Eigen (kompiluje sie w C++17); implementacja w EltronusNamCore.cpp (C++20).
#pragma once
#include <memory>
#include <string>

namespace eltnamcore
{
struct Model;
struct Info { double sampleRate = 48000.0; bool hasLoudness = false; double loudnessDb = 0.0; std::string version; };
std::shared_ptr<Model> load (const std::string& utf8Path, Info& info, std::string& error);       // nullptr przy bledzie (error = opis)
void reset (Model& m, double sampleRate, int maxBlock);                                             // poza watkiem audio
void process (Model& m, const float* in, float* out, int n);                                       // mono, n <= maxBlock
const char* coreVersion();
}
