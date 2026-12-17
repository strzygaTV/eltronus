// SPDX-License-Identifier: GPL-3.0-only
// NAPIERDALATOR(TM) - Eltronus: narzedzie testowe - wczytuje tabulatury (txt / Guitar Pro) i wypisuje podsumowanie.
#include <juce_audio_utils/juce_audio_utils.h>
#include <map>
#include "EltronusTab.h"
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI g; int bad = 0;
    if (argc > 2 && juce::String (argv[1]) == "--fuzz")
    {
        juce::MemoryBlock src; juce::File (juce::String::fromUTF8 (argv[2])).loadFileAsData (src); juce::Random rnd (7);
        const auto ext = juce::File (argv[2]).getFileExtension().substring (1);
        for (int k = 0; k < 5000; ++k) { juce::MemoryBlock b (src); for (int z = 0; z < 1 + k % 6; ++z) static_cast<juce::uint8*> (b.getData())[rnd.nextInt ((int) b.getSize())] = (juce::uint8) rnd.nextInt (256);
            b.setSize ((size_t) juce::jmax (32, (int) b.getSize() - rnd.nextInt (400)), false); juce::String err; fprintf (stderr, "%d\n", k); if (elttab::gp::isGuitarProExt (ext.toLowerCase())) (void) elttab::gp::read (b, ext, err); else (void) elttab::parseAsciiTab (elttext::fromBlock (b), err); }
        return 0;
    }
    for (int i = 1; i < argc; ++i)
    {
        juce::File f (juce::String::fromUTF8 (argv[i])); juce::MemoryBlock mb; f.loadFileAsData (mb); juce::String err; std::shared_ptr<elttab::Song> s;
        const auto ext = f.getFileExtension().toLowerCase().trimCharactersAtStart (".");
        if (elttab::gp::isGuitarProExt (ext)) s = elttab::gp::read (mb, ext, err); else s = elttab::parseAsciiTab (elttext::fromBlock (mb), err);
        if (s == nullptr) { ++bad; printf ("BLAD %s: %s\n", f.getFileName().toRawUTF8(), err.toRawUTF8()); continue; }
        printf ("OK %s | %s | bpm %.0f | takty %d | dl %.1f |", f.getFileName().toRawUTF8(), s->title.toRawUTF8(), s->bpm, (int) s->bars.size(), s->lenBeats);
        for (auto& t : s->tracks) { printf (" [%s %s %d", t.name.toRawUTF8(), t.drums ? "perk" : "git", t.drums ? (int) t.drumEv.size() : (int) t.notes.size());
                                    if (! t.drums) { printf (" str"); for (int o : t.open) printf (" %d", o); } else { std::map<int,int> h; for (auto& e : t.drumEv) h[e.note]++; printf (" nuty"); for (auto& kv : h) printf (" %d:%d", kv.first, kv.second); } printf ("]"); }
        printf ("\n");
    }
    return bad;
}
