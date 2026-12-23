# LXR-X: Digital Drum Lab

Digitalni drum sintisajzer (C++17 / JUCE) po arhitekturi opisanoj u LXR-02 uputstvu i tvojoj specifikaciji.
Kod, grafika, transijenti i kitovi su originalni. Firmware, ROM uzorci i fabrički kitovi hardvera nisu korišćeni, pa zvuk nije identična kopija uređaja.

## 1. Kako do plugina

**A) Bez instaliranja alata (GitHub):** napravi privatni repozitorijum, otpremi u njega sadržaj ovog foldera (i skriveni folder `.github`), pa otvori karticu *Actions → build*. Kad se build završi, preuzmi `LXR-X-Windows`, `LXR-X-macOS` ili `LXR-X-Linux`.

**B) Na svom računaru:**
- **Windows:** instaliraj Visual Studio 2022 (opcija *Desktop development with C++*, sadrži i CMake) i Git, otvori *x64 Native Tools Command Prompt* i pokreni `build_windows.bat`.
- **macOS:** instaliraj Xcode i CMake, pokreni `./build_mac_linux.sh`. Dobijaš VST3, AU i Standalone.
- **Linux:** `sudo apt install build-essential cmake git libasound2-dev libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev`, zatim `./build_mac_linux.sh`.

JUCE se preuzima sam pri prvom buildu.

**Gdje se kopira `LXR-X.vst3`:**

| Sistem | Folder |
|---|---|
| Windows | `C:\Program Files\Common Files\VST3` |
| macOS | `~/Library/Audio/Plug-Ins/VST3` (AU: `~/Library/Audio/Plug-Ins/Components`) |
| Linux | `~/.vst3` |

Na macOS-u plugin nije potpisan. Ako ga sistem blokira: `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/LXR-X.vst3`

## 2. Ekran

Na glavnom ekranu (1800 × 1150, skalira se 50–150% ili vučenjem ugla) sve je vidljivo odjednom:

- **Lijevo:** svih 6 glasova sa TUNE, DECAY, CUTOFF, DRIVE, PAN, fader, Mute i Solo, bez biranja glasa. Ispod je MORPH.
- **Sredina:** kompletan izabrani glas (oscilatori, FM, šum, transient, 3 envelope, filter, efekti, izlaz), prikaz krivih i PERFORM.
- **Desno:** 6 LFO-ova, matrica sa 12 slotova, 5 FX jedinica i master.
- **Dolje:** 7 traka × 64 koraka, osobine koraka, 64 paterna i song.

`MOD VIEW` i `SEQ VIEW` su samo uvećani prikazi. Na njima nema ničega što već nije na glavnom ekranu.

### Miš

| Radnja | Rezultat |
|---|---|
| Vuci gore/dolje | mijenja knob (Shift = fino) |
| Dupli klik | početna vrijednost |
| Točkić | mali pomak / sljedeći izbor |
| Desni klik na knob | MIDI learn, modulacija sa LFO, lock na korak |
| Klik na korak | uključi/isključi (vuci za crtanje) |
| Desni klik ili Shift+klik na korak | samo izaberi |
| Točkić na koraku | velocity |
| Alt+klik na korak | zadnji korak trake |
| Klik na ime trake | odsviraj zvuk |

Crvena/narandžasta = tvoja vrijednost. Plava tačka na knobu = trenutna vrijednost poslije modulacije.

## 3. Sekvencer

- Svaka traka ima svoju dužinu (1–64) i brzinu (1/8x–4x), pa se poliritam dobija sam.
- Osobine koraka: velocity, vjerovatnoća, nota, micro-pomak (±7/8 koraka), ratchet (x1–x8), flam (ms), uslov (npr. 2:4, First, Fill), preskakanje.
- **PARAM LOCK MOD:** uključi, izaberi korak i okreći bilo koji knob. Vrijednost važi samo za taj korak, do sljedećeg udarca na toj traci. Najviše 4 locka po koraku.
- **REC:** snima MIDI note, padove i okretanje knobova (kao lockove na korake koji sviraju).
- **EUCLID**, **RANDOM** i **VARY** mijenjaju patern. **RELOAD** vraća kit i patern na posljednje učitano.
- **Song:** u redu SONG klikni na slot i izaberi patern, END ili LOOP, pa uključi SONG gore.

**CLOCK:** *Host* prati transport DAW-a (Play dugme radi kad DAW stoji), *Internal* koristi TEMPO i Play, *MIDI clk* prati spoljni MIDI sat.
Ako želiš da plugin svira **samo note iz DAW-a**, stavi CLOCK na *Internal* i ne pokreći Play, ili koristi prazan patern.

## 4. MIDI

| Trake | Nota |
|---|---|
| D1, D2, D3 | C2 (36), F2 (41), A2 (45) |
| SNARE, CLAP | D2 (38), D#2 (39) |
| CL HAT, OP HAT | F#2 (42), A#2 (46) |

Note se mijenjaju knobom na desnom kraju zaglavlja trake. Na MIDI kanalima **2–7** glasovi 1–6 se sviraju **tonalno** (nota 60 je osnovna visina). Zbog toga bubnjeve šalji na kanalu 1 ili 8–16.
Neki DAW-ovi notu 36 zovu C1 umjesto C2. Mjerodavan je broj.

## 5. Izlazi

`OUT` za svaki glas: **Main**, **FX bus** (Drive → Ring → Crusher → Compressor → Delay) ili **Direct**. Direct koristi zaseban stereo izlaz koji prvo uključiš u DAW-u. Dok nije uključen, zvuk ide na Main.

## 6. Preseti

16 originalnih kitova i 16 paterna. Tvoji se čuvaju u `Dokumenti/LXR-X/Kits`, `Patterns` i `Projects` kao XML. Projekat obuhvata sve: kit, kit B, 64 paterna, song i MIDI mape. Isto to pamti i DAW u svom projektu.

## 7. Razlike u odnosu na specifikaciju

- 64-bitni audio je podržan prema hostu, ali DSP interno računa u 32-bitnom floatu.
- Morph se bira po glasu i za FX (dugmad D1…FX), ne po pojedinačnom parametru.
- Host automatizacija se čita jednom po audio bloku i zatim izglađuje. Note i sekvencer su tačni u sample.
- Lockovi važe za parametre kita (glas, LFO, matrica, FX), ne za tempo i master.
- Patern ne mijenja kit automatski.
- Fabrički transijenti su sintetizovani, ne uzorci sa hardvera.

## 8. Struktura koda

| Fajl | Sadržaj |
|---|---|
| `Source/Params.*` | jedina tabela svih parametara |
| `Source/dsp/Modules.h` | oscilator, šum, filter, envelopa, LFO, transient, decimator |
| `Source/dsp/Voices.h` | engine-i: DrumVoice, SnareVoice, MetalVoice, HatVoice |
| `Source/dsp/MasterFx.h` | FX bus |
| `Source/Sequencer.h` | koraci, paterni, song |
| `Source/Engine.*` | motor bez JUCE zavisnosti |
| `Source/Factory.*` | kitovi i paterni kao kratki tekst, lako se dodaju novi |
| `Source/Processor.*`, `Library.*` | plugin sloj, stanje, preset fajlovi |
| `Source/Widgets.*`, `SeqView.*`, `Editor.*` | GUI |
| `Tests/` | testovi (`cmake -DLXRX_TESTS=ON`; `gui_test` je za Linux) |

Novi parametar: dodaj ga u `enum VP`, red u `voiceRows`, a u `Editor.cpp` u spisak sekcija. Host, preseti, morph, LFO i lock ga dobijaju automatski.

JUCE ima svoju licencu (besplatna za ličnu upotrebu uz uslove AGPLv3 ili JUCE Personal). Ako budeš dijelio plugin, provjeri uslove na juce.com.
