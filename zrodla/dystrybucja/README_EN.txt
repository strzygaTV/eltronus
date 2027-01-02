NAPIERDALATOR – Eltronus
guitar and bass amp for death metal: VST3 plugin + standalone program (Windows 10/11, 64-bit)
VERSION 3.0 – stable version (security audit: see AUDYT.txt). Free, open source (GNU GPL 3).

WHO IS WHO
  Idea, concept, tones, names, testing:  Ron Cyanide / FEKALIA DIABŁA (Poland)
  The code was generated with the help of AI (Claude) following the author's instructions and feedback.
  The name is Polish slang, roughly "the thing that hits hard". Eltronus was a Polish solid-state amp from the 1970s.

LIKE IT?
  Follow FEKALIA DIABŁA on Facebook – that is the best thank-you:
  https://www.facebook.com/share/1BoDjJRAUF/
  Report bugs and ideas there too.
  The program is free and will stay free. If you like, you can buy the author a coffee ("Buy me a coffee" button):
  https://buycoffee.to/strzygatv

LANGUAGE AND SKIN
  On a non-Polish Windows the plugin starts in English. To change it, click "Language / skin" in the top right corner:
  Polski / English, and the skin: "Eltronus" (looks like the real amp) or "modern" (flat, dark).
  The skin changes at once. The language changes after you reopen the plugin window (standalone: after a restart).

NEW IN 3.0.2: fixes after a review, no new features. In some music programs the second opening showed a plain system window with sliders instead of the plugin; the plugin window now opens every time. The tablature string synth played slightly flat, more so higher on the neck, and is now in tune. No more clicks while playing from the PRO gate, the hum filter, .nam models, BASS and ROOM knobs, drum and tablature volume, tuner mute and the tape recorder. Tape recorder: takes above 0 dB are saved without clipped peaks, projects with more than 40 minutes of audio open again, one take can last up to 15 minutes (less with many tracks at once), and mix export warns when it is too loud and never destroys the old file when the disk is full. Your own VST3 effects on the pedalboard switch, swap and unload without clicks, report their delay and follow the song tempo. Exporting right after opening a project now includes the drums, VST3 effects and tape recorder from the first second, and cabinet and microphone automation works in fast export too. Loading a project, preset, A/B or your first own IR while playing no longer clicks or jumps in level. Bypass is smooth and stays in time with the song. Tablature looped in sync with your music program no longer loses its first note. With fixed settings, guitar and bass sound the same as in 3.0.1. Checked by measurements, not by ear.
NEW IN 3.0.1: fixes after a review, no new features. No more clicks while playing when you change the amp, the cabinet (also "no cabinet" and your own IR), the bass cabinet, the pedal type or the pedal order, when you turn pedal knobs, or when HIGH CUT jumps. A pedal switched on again in silence no longer plays back its old echo or thumps. Changing the amp, cabinet or pedal type is now a short smooth dip (about 20 ms). Apart from that the sound is the same as in 3.0. Checked by measurements, not by ear.
NEW IN 3.0: new photorealistic analogue skin (own 3D render: speakers with real-looking cones, metal knobs with a lit scale, power meter, PEAK lamp, microphones and pedal housings). Drag the microphones in front of the cabinet with the mouse: sideways, closer or farther, each one separately; right-click puts them back. New JUICY rig: a British-style head with thick mids, a heavy 4x12 cabinet and a ready-made tone "JUICY RIG". Two new pedals: METAL DISTORTION 2 (dense distortion with tunable mids, classic and tight mode) and NEBULA (boutique stereo phaser with 4, 6 or 8 stages). Fixes: the recorder no longer loses a take after a failed project save, switching BASS mode and the modelling is click-free, safer tab loading, no more cut-off labels in Hungarian and Russian. Old projects sound as before. Note: if your music software automates the amp or cabinet choice, check those lanes, the lists are longer now. Tuned by measurement, not by ear.
NEW IN 2.6.1: a large set of fixes after a full review, no new features. Sound: the LIMITER now turns the level down instead of clipping and its Release knob works; the HARMONIZER is in tune, chords included; ROOM hardly changes the loudness when switched on, and its gate, spring and decay times match the settings; the EQ sounds the same at 48, 96 and 192 kHz; your own IR is as loud as the built-in cabinets; GATE PRO also works in BASS mode. No more clicks when switching the EQ or turning LOW CUT, HIGH CUT, TREBLE and the Time knobs of DELAY and TAPE ECHO. Drums: changing the kit while playing is safe. Recorder: takes are no longer lost or swapped when a project is saved again, and projects opened at another sample rate keep their timing. A/B and your own presets no longer switch the drums off or erase the tab. ROOM and the drum reverb use almost no CPU in silence. Note: old projects using the LIMITER, HARMONIZER or ROOM will sound different (ROOM usually quieter), and the EQ at 96 and 192 kHz now sounds as it does at 48. Old projects with your own IR keep their loudness until you load the file again. Checked by measurement, not by ear.
NEW IN 2.6.0: new TUBE knob: the dirt of a hot tube amp (grit that stays in the decay, less glass on top) at almost the same loudness. The window shows a tube in its socket behind a metal grille; the higher the knob, the brighter it glows. At zero the sound is exactly as before, and old projects open at zero. Not used in BASS mode or with a .nam model. Checked by measurement, not by ear.
NEW IN 2.5.0: new modelling of the amp, cabinets and drive pedals, tuned against measurements of real gear: lows trimmed before the distortion and given back after the power stage, valves with their own bias point, a power supply that sags under hard playing, cabinets with box resonance, cone break-up and a steep top-end roll-off; OVERDRIVE, DISTORTION and SWEDISH SAW pedals refined. Preset loudness is almost unchanged. Old projects and your own presets sound exactly as before; to choose: Options > "New amp and cabinet modelling". Tuned by measurement, not by ear.
NEW IN 2.4.0: ten ready-made pedal sets (stoner, death metal, Swedish saw, doom, metal, clean solo, blues, ambient, psychedelia, rock crunch) in the "Pedal chains..." list of the pedalboard window, section "Ready-made sets".
NEW IN 2.3.1: window scaling - the main plugin window fits your screen (e.g. Windows 150% scaling) and can be resized with the mouse (bottom-right corner, fixed proportions); the smaller windows (gate, Room, tuner, .nam model, tab, drums) also fit the screen.
NEW IN 2.3.0: A/B button in the header (compare two settings with one click) and saved pedal sets in the pedalboard ("Pedal chains..." list: save and load your own chains).
NEW IN 2.2.0: GATE PRO - a second, advanced noise gate (button "Gate PRO..." in the Gate window): 0-10 ms look-ahead (does not clip the attack), expander mode, detector filters, detector monitor, threshold learning from noise, 11 presets. Off by default.
NEW IN 2.1.1: reliability fix - safer selection of drum kit, room and cabinet (avoids a Windows compiler bug), guard against invalid audio samples on the output, message boxes no longer block the program.
NEW IN 2.1.0: ROOM module – your amp in a real room. The "ROOM" tile next to the curve in the main window opens a large window: a 3D room with the cabinet, its speakers and a pair of mics (drag the cabinet and mics with the mouse), three views (3D, inside, top), response graph and decay times. Six modules with faders: room (dimensions, wall, floor and ceiling materials), placement, reverb, tone, gate, output. 22 presets from a vocal booth and a garage to a cathedral, plus plate and spring reverb. OFF by default: existing sounds and projects play as before. All settings are saved in the project and in your presets.
NEW IN 2.0.2: new program icon – the cabinet plate now reads "eltronus". Sound and everything else unchanged.
NEW IN 2.0.1: fix – .nam models in the SlimmableContainer format (and LSTM, ConvNet, Linear, Sequential) failed to load ("No config parser registered"). All model types load now; an unknown format or a damaged file shows a clear message.
NEW IN 2.0.0 (major update): artificial intelligence (AI) in the sound, OFF by default – everyone decides whether to turn it on. .nam models (neural networks captured from real amps, pedals and full rigs): Options → ".nam model (neural network)…". Load a free .nam file (e.g. from ToneHunt) and the model plays instead of the Eltronus amp – through the Eltronus cabinet, or as a full rig with the cabinet from the model. Gate, pedals, EQ, effects and limiter keep working. Runs on the CPU, live, offline. The model is saved in the project and in user presets. It works wherever the guitar amp plays, including tab playback (not in BASS mode). No models are bundled – you load your own files.
PRIVACY: the AI runs entirely on your computer and sends nothing; the only internet connection is the update check (GitHub then sees your IP address), which can be turned off under Options → "Language / skin".
NEW IN 1.7.8: MUTE button in the top bar (plugin and standalone): one click silences the whole output, click again to unmute; smooth, no clicks.
NEW IN 1.7.7: echo, chorus and flanger closer to physics: delay lines are read with cubic instead of linear interpolation (highs no longer dull on every repeat; 8 kHz: -0.23 dB instead of -1.25 dB per pass). Measured, not yet listened to.
NEW IN 1.7.6: a second, boutique look for all pedals on the pedalboard (button "Pedals: normal / boutique"): brushed metal, hammered paint, cream vintage, tweed, carbon, sunburst, dots, stripes; brass screws and gold trim.
NEW IN 1.7.5: 6 new STONER sounds (thick fuzzy roller, 70s tube, doom wall, psychedelic fuzz, riff, lead): warm, loose, lots of low end; levels matched by measurement. Not yet listened to.
NEW IN 1.7.5: room reverb closer to physics – high frequencies decayed too fast (delay-line interpolation dulled them); fixed and measured. Not yet listened to.
NEW IN 1.7.4: naming cleanup – the program is an amp & cabinet simulator with pedalboard; the tape deck is just a bonus add-on (like a looper in a multi-effects unit).
NEW IN 1.7.3: DISTORTION PLUS pedal retuned for meatier death metal: more low-mid body, a clearer upper-mid growl, a smoother top end, level matched to the other distortion pedals.
NEW IN 1.7.2: the About window now opens with the author's thanks to his family.
NEW IN 1.7.1: the tape deck now has an analog skin like the rest of the program: reel-to-reel deck with spinning reels
and tape, two moving-needle VU meters, brushed-metal keys, rotary volume and pan knobs, wooden strip. The modern skin keeps the flat look.

NEW IN 1.7.0: TAPE DECK (BONUS). A big "MAGNETOFON" button (top bar) opens a simple small tape deck: tracks for guitar,
bass, drums and "any" (whole mix). Arm a track (R), press record and the plugin's sound is recorded - guitar and bass after the
amp, drums from the drum machine. Then trim, split, cut out a part, turn a clip down or up, fade in/out, normalize, mute/solo,
set volume and pan, undo/redo, load an audio file, export the mix to WAV. Projects are saved automatically. The top-left menu
is now called "Options" (in Polish "Opcje"; also translated to Hungarian and Russian).

NEW IN 1.6.15: sound polish and fixes. Drive pedals (overdrive, saw, metal distortion, distortion, fuzz, distortion plus)
are computed at 4x the sample rate: much less digital grit on top, same tone at 44.1, 48, 96 and 192 kHz. BASS mode no
longer loses low end at 96/192 kHz. A damaged .txt tab file can no longer crash the program.

NEW IN 1.6.14: tabs. The new "Tab" window loads and plays guitar tabs (text .txt or Guitar Pro .gp3/.gp4/.gp5/.gpx/.gp)
through the amp and pedals; drums from the file play in the drum machine. The drum machine also loads drum tabs
(.txt or pasted from the clipboard). New foot WAH pedal, also driven by an expression pedal. New splash screen.

NEW IN 1.6.13: two new languages, Hungarian (Magyar) and Russian (Русский). Choose them under Menu > Language / skin.
On first start the program picks the Windows language by itself.

NEW IN 1.6.12: the updater downloads the package from the GitHub release page, and "Open page" goes straight to the
latest release. The program works the same as 1.6.11.

NEW IN 1.6.11: the new-version window has an "Install now" button: the program downloads the new version, checks the
checksum and replaces the file, also when you chose "Only notify". "Open page" shows the download page as before.

NEW IN 1.6.10: wording fixes in the Polish text files (CZYTAJ, AUDYT). The program works the same as 1.6.9.

NEW IN 1.6.9: THIRD-PARTY VST3 PLUGINS ON THE PEDALBOARD: the "+ VST3 plugin" tile loads another maker's effect (a .vst3
file or folder): two slots before the amp and two after it. On the tile: "Open window", footswitch = on/off, x = remove.
Settings are saved with the project. VST3 effects only (no instruments, no VST2). A plugin stored in someone else's
project is not loaded until you choose it yourself on your computer. The hosted plugin's own latency is not compensated.

NEW IN 1.6.8: CAB MICROPHONES: click a speaker on the cab picture to put a microphone on it (up to 4), click the centre
between the speakers for a centre microphone. Every combination is computed separately (speakers differ slightly, the
bottom ones are closer to the floor, the centre mic hears the whole cab off-axis and later). Loudness is matched, the
tone changes. Measurements of all combinations: POMIARY_MIKROFONOW.txt. TIDIER WINDOW: the top is split into two blocks,
"About / rights", language and skin and audio settings moved to a drop-down "Menu", big "Buy the author a coffee" and
"Follow on Facebook" buttons at the bottom. TWO NEW PEDALS styled after black 90s stompboxes:
DISTORTION PLUS (total, dirty distortion) and FLANGER 90 (dark flanger with resonance). NEW SPLASH SCREEN in a Roman Empire
mood: marble, columns, a laurel wreath.

NEW IN 1.6.7: SIMULATION POLISH: a preset now has the same tone at 44.1/48, 88.2/96 and 176.4/192 kHz (before, the top
end came out 2-3 dB brighter at 96 and 192 kHz, and up to 10 dB above 12 kHz). Power supply sag reacts in the same time
at every sample rate. At 44.1 and 48 kHz the sounds are unchanged.

NEW IN 1.6.6: new welcome screen: gothic lettering, a moon over the stage, fog, darker mood. Sounds and everything
else unchanged.

NEW IN 1.6.5: "Buy me a coffee" button (opens buycoffee.to/strzygatv in your browser). Voluntary; the program
is free and will stay free. Sounds and everything else unchanged.

NEW IN 1.6.4: NEW PRESET NAMES: descriptive, without band, album or gear brand names (e.g. "Gear: British valve crunch",
"STYLE: the tank"). The sounds themselves and their order are unchanged.

NEW IN 1.6.3: TUNER: choice of reference pitch (A = 440 Hz, 432 Hz and others: 415, 430, 435, 438, 442, 444, 446).
The choice is remembered. All tunings re-checked note by note.

NEW IN 1.6.2: note "The only official source" added (see RIGHTS AND LICENCE).
New splash screen: the photo sheet is burnt as if pulled out of a fire, ash, a concert in the background. Sounds unchanged.

NEW IN 1.6.1: SOUND POLISH: all guitar presets are level-matched (no volume jumps when switching), the noise gate
now silences the pauses in three presets (British crunch, British 100 W valve amp, Unitros), no preset clips the output.

NEW IN 1.6.0: NEW NAME: NAPIERDALATOR(TM) - Eltronus. Your settings and presets move over automatically.

NEW IN 1.5.3: AUTO-UPDATE (only with your consent). On first start choose "Yes, update", "Only notify me" or "No".
With "Yes" the program downloads a new version from its GitHub page, verifies its checksum and replaces its own
file; the new version runs after a restart. A plugin in the protected Windows plugin folder needs administrator
permission, so the program shows an "Install" button. Change it under "Language / skin".

NEW IN 1.5.1: the splash screen stays for a full 5 seconds; the author's portrait is also shown in the
"About / rights" window. UPDATE CHECK: on first start the program asks whether it may check on the internet
for a new version. If you agree, it downloads one small file with the version number from the program's GitHub
page (GitHub sees your IP address, like any website). It sends nothing about you and installs nothing by
itself: it only shows a notice with a "Download" button. Switch it off under "Language / skin".

NEW IN 1.5.0: DRUM MACHINE ("Drums" button)
  - "Drum machine on" + START: plays a looped beat along with your guitar. In the plugin you can enable
    "Tempo from the host program": the drums then start, stop and keep tempo with the host.
  - BEAT "Grid": program it yourself. Click a cell = hit, further clicks = accent, soft, off. 1, 2 or 4 bars.
    "Starter beats" give you a starting point (rock, thrash, d-beat, double kick, blast beat, doom).
  - BEAT "MIDI file": "Load MIDI…" and the file plays in a loop (General MIDI drum notes). "MIDI → grid" copies
    the start of the file into the grid. "Save as MIDI…" saves your beat.
  - SOUND "Built-in drums": 7 kits. SOUND "Your own VST3 plugin": point to your VST3 drum plugin
    (e.g. MT Power Drum Kit, Steven Slate Drums) and the machine plays its sound.
    A plugin saved in someone else's project is never loaded until you choose it yourself on your computer.
  - BUG REPORTS (standalone): after a crash the program shows an ERROR CODE on the next start and asks whether you
    want to report it. Nothing is ever sent automatically. "Open the report" opens the program's GitHub page with
    the text filled in (public, needs a GitHub account); "Copy" copies it. The report holds only the error code,
    program version, Windows version and a technical trace - no folder names, recordings or personal data.

NEW IN 1.0.0: STABLE VERSION AFTER A SECURITY AUDIT
  - Fixed a memory bug when loading a damaged project. An IR file path coming from someone else's project can no
    longer point to a network address; an over-long IR file is trimmed; broken numbers in a project fall back to
    defaults. Built with the Windows protections CFG, ASLR and DEP. The tones are unchanged.

NEW IN 0.9.15: ASIO + OPEN SOURCE
  - The standalone program now supports ASIO (the card's own driver, lowest latency). The automatic setup tries it
    first, then ASIO4ALL / FlexASIO, then the normal Windows modes.
  - The program is now licensed under the GNU GPL 3 (see RIGHTS AND LICENCE). New icon.

NEW IN 0.9.14: SAFE MODE (standalone)
  If the program closes while opening the sound card, next time it starts with plain Windows audio and tells you so.
  An error log is kept in a file: Audio settings > "Show the error log" (send it to the author if something fails).

NEW IN 0.9.13: AUTOMATIC SOUND CARD SETUP (standalone)
  "Audio settings" now offers "Set up the sound card automatically". The program tries the Windows driver types and
  buffer sizes one by one until the card opens, and shows the driver's own error text if it cannot.

NEW IN 0.9.12: 16 MORE PEDALS
  Before the amp: Metal distortion, Distortion, 7-band EQ, Noise suppressor, Octaver, Blues Drive, Fuzz, Auto-wah,
  Slow attack, Harmonizer (8 intervals). After the amp: Flanger, Phaser, Tremolo, Super Chorus, Vibrato, Tape echo
  (1-3 heads + spring reverb). Click "+" on the board to add a pedal, "×" to take it off, arrows to reorder.
  The pedals have their own names; the sound is "in the style of" well-known stompboxes, not a copy of any circuit.

NEW IN 0.9.11: PEDALBOARD, LIMITER, "STAY BRUTAL"
  The "Pedalboard" button opens a board of stompboxes. Before the amp: compressor, overdrive, Swedish saw.
  After the amp: chorus, delay, reverb. Click the footswitch to turn a pedal on, arrows change the order.
  Reverb types: recording studio, 70s plate, spring, large hall, cathedral, rehearsal room.
  Echo types: digital, 70s tape, slapback. The limiter sits last in the chain and keeps the peaks under the ceiling.
  All pedals start switched off, so the existing tones sound the same as before.
  New preset and new cabinet "STAY BRUTAL" (the thickest one) at the top of the preset list.

HOW TO INSTALL
  VST3 plugin (for Reaper, Cubase, FL Studio, Ableton, Studio One etc.):
    1. Copy the whole "NAPIERDALATOR.vst3" folder from "Wtyczka VST3" to:
         C:\Program Files\Common Files\VST3
       (Windows will ask for administrator permission.) Or run ZAINSTALUJ_WTYCZKE.bat.
    2. Rescan plugins in your music software (Reaper, Cubase, FL Studio…). Look for NAPIERDALATOR (vendor: Ron Cyanide - FEKALIA DIABLA).
  Standalone program (nothing else needed):
    1. Run "NAPIERDALATOR Eltronus.exe" from the "Osobny program" folder. Nothing to install.
    2. Click the red "Audio settings…" button at the top and choose your audio interface
       (guitar input, output for headphones or speakers). Smaller buffer = lower latency.
    3. The guitar is live at once. Use headphones or monitors, not laptop speakers next to a microphone.
  Windows may show a blue "Windows protected your PC" window because the program has no paid code signature.
  Click "More info", then "Run anyway".

IF "AUDIO SETTINGS" SHOWS AN ERROR OR THE DEVICE WILL NOT OPEN
  1. Windows 11 blocks the microphone: Settings > Privacy & security > Microphone > turn on
     "Let desktop apps access your microphone".
  2. Input and output must use the same sample rate, e.g. 48000 Hz for both (Sound settings > device properties > Advanced).
  3. Choose the "Windows Audio" type. If it fails, try "DirectSound" (works almost always, more latency).
  4. Close other programs that hold the sound card.

WHAT IS INSIDE
  - 7 amp models, including Eltronus, Buzzsaw (Swedish chainsaw), Brutal Death and NOKAUT.
  - Knobs: Gain, Bass, Mid, Treble, Presence, Level, Gate, Tight. Boost in front of the amp.
  - Cabinet and mics: 12 cabinets, 2 microphones with a mix, mic position and distance, cabinet resonance,
    low cut, high cut, live response curve. You can load your own IR file (WAV).
  - 58 factory tones: 14 "STYLES" (meaty death metal), 6 "STONER", "STAY BRUTAL", "JUICY RIG", 8 "NOKAUT", 9 "BASS"
    and 19 classics. Your own presets: Save / Delete.
  - BASS mode: the "Mode: GUITAR" button switches to a bass amp. Plug in a real bass, no octaver.
    6 bass heads, 8 bass cabinets, drive, blend, compressor, EQ, gate.
  - Noise gate with full controls ("Gate" button), made for bad, noisy gear: threshold, reduction, attack, hold,
    release, hysteresis, 50/60 Hz mains hum filter, high-end denoiser, "Learn the noise", 6 gate presets.
  - EQ and spectrum analyser in a separate window: 8 points you drag with the mouse.
  - Tuner for low tunings (E to A, drops, 7 strings, 4 and 5 string bass).
  - All knobs can be automated in the host program.

QUICK START FOR DEATH METAL
  - Start with "NOKAUT – Death 4x12, two mics (start here)". Adjust GAIN and GATE to your guitar.
  - Boomy in a low tuning: turn up TIGHT or LOW CUT.
  - Too harsh, fizzy: move the mic POSITION towards the edge or lower HIGH CUT.
  - Noisy gear: "Gate" button, choose "Bad gear – strong", mute the strings and click "Learn the noise".

RIGHTS AND LICENCE
  © Ron Cyanide / FEKALIA DIABŁA. Free and open source under the GNU GPL version 3.
  You may use, copy, modify and share it under that licence. The author's terms that apply to everyone:
    1. The author (Ron Cyanide / FEKALIA DIABŁA) and the link to his page must stay in the code, the description
       and the "About / rights" window.
    2. A modified version must be clearly marked as modified: by whom and when.
    3. NAPIERDALATOR Eltronus™ is a trade mark of the author (Ron Cyanide / FEKALIA DIABŁA) and remains his property, on its own and in every product name, including "NAPIERDALATOR Eltronus™". The name and the mark are not covered by the licence. A modified version must be released
       under a different name.
  THE ONLY OFFICIAL SOURCE of this program is https://github.com/strzygaTV/eltronus
  A file from anywhere else may have been altered and the author is not responsible for it.
  Compare its SHA-256 checksum with the one on that page; if it differs, it is not the original.
  Full text: LICENSE.txt and LICENCJA_WARUNKI_DODATKOWE.txt in this package. Source: https://github.com/strzygaTV/eltronus
  .nam models: NeuralAmpModelerCore (Copyright (c) 2023 Steven Atkinson, MIT licence), Eigen (MPL 2.0, source: https://gitlab.com/libeigen/eigen),
  nlohmann/json (Copyright (c) 2013-2025 Niels Lohmann, MIT licence). MIT licence text (applies to both MIT libraries):
    Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
    The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
  No warranty. Built with JUCE (AGPL 3). ASIO is a trademark and software of Steinberg Media Technologies GmbH.
  VST is a registered trademark of Steinberg Media Technologies GmbH.
  Tone descriptions ("British", "American", "Swedish") only describe a style; the program is not affiliated
  with any gear maker.
