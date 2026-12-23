> **Napomena:** `SynthCore` iz faze 1 je u v1 zamijenjen sa `MalfunctionEngine` (vidi [FINAL.md](FINAL.md)). Ovaj izvještaj je istorijski.

# Faza 1 — Osnova projekta

**Grana:** `phase-1-foundation` · **Status:** ✅ završena (preostaje samo tvoje slušanje u DAW-u, vidi "Verifikacija")

## Šta je urađeno

**Build i struktura**
- CMake projekat (≥ 3.22, C++20) sa opcijama `MF_BUILD_PLUGIN`, `MF_BUILD_TESTS`, `MF_WEB_GUI`, `MF_COPY_PLUGIN`, `MF_UNIVERSAL`, `MF_WARNINGS_AS_ERRORS` i `MF_SANITIZE` (vidi [BUILD.md](BUILD.md)).
- JUCE **8.0.9** kao git submodule (`external/JUCE`, fiksiran tag).
- Formati: macOS AU · VST3 · Standalone; Windows i Linux VST3 · Standalone.
- GitHub Actions CI za tri platforme: build, testovi, `auval` na macOS-u i artefakti plugina.

**`mf_dsp`: platformski nezavisna biblioteka bez JUCE-a**

| Modul | Fajl | Opis |
|---|---|---|
| Math | `core/Math.h` | nota→Hz, dB, provjera NaN/Inf |
| Rng | `core/Rng.h` | xoshiro128**: deterministički, isti na svim platformama |
| Smoother | `core/Smoother.h` | linearni i jednopolni, po odbirku |
| Denormals | `core/Denormals.h` | FTZ/DAZ na x86, FZ na ARM64 (M1) |
| Oscilator | `osc/PolyBlepOscillator.h` | saw, square, pulse (PolyBLEP), triangle (PolyBLAMP), sine; faza u `double` |
| ADSR | `env/Adsr.h` | linearni attack, eksponencijalni decay i release, retrigger bez skoka |
| VoiceAllocator | `voice/VoiceAllocator.*` | 32 glasa; POLY, MONO (last-note, legato), UNISON (do 8), sustain, krađa glasova |
| SynthCore | `synth/SynthCore.*` | MIDI → glasovi → master, sample-tačno, bez alokacije u `render()` |

**Parametri**
- `tools/export_gui_params.py` izvozi sve kontrole iz GUI-ja u `source/app/params.gui.json` (691 kontrola).
- `tools/gen_params.py` generiše `ParamTable.inc` i `ParamIds.h`: **670 parametara, od toga 506 automatizovanih** (APVTS) i 164 state.
  - 29 kontrola koje služe samo za prikaz (izbor stranice, preset lista…) se ne prenosi.
  - FX slotovi dobijaju fiksni skup `fx.N.p0..p11`.
- `StateParams`: neautomatizovani parametri sa lock-free čitanjem na audio niti, čuvaju se u stanju projekta.

**Plugin**
- `PluginProcessor`: APVTS i state, MIDI prevođenje bez alokacije, čuvanje i vraćanje stanja (uključujući veličinu prozora), mjerenje CPU-a i vrhova.
- `PluginEditor`: WebView GUI iz BinaryData, protokol `mf.toHost` / `mf.toUI`.
  - Parametri idu u oba smjera, uz gesture za automatizaciju i batch slanje promjena iz hosta na 30 Hz.
  - Metri, CPU i broj glasova se šalju u GUI.
  - Zoom 50–150 % u zaključanom 7U odnosu.
- Rezervni editor: `-DMF_WEB_GUI=OFF` daje generički JUCE editor (bez WebKit/WebView2).

## Šta zvuči u ovoj fazi

Samo **OSC A** (5 talasnih oblika, oktava, detune, PW, nivo) → **AMP ENV** → **MASTER**.
Rade i: POLY/MONO/UNISON, broj glasova, unison detune i spread, glide, legato, pitch bend, sustain i referentni ton (`cal.tune`).
**Sve ostale kontrole u GUI-ju postoje kao parametri, ali još nemaju DSP** (faze 2–10).

## Testovi (34 test slučaja, 384 078 provjera)

| Oblast | Šta se provjerava |
|---|---|
| RNG | determinizam, opseg, raspodjela |
| Oscilator | tačnost frekvencije ±0.1 Hz pri 44.1/48/96/192 kHz; amplituda i DC; aliasing (F7, 48 kHz) |
| ADSR | trajanje attack-a ±1 odbirak, sustain, monoton release do tišine, retrigger bez skoka |
| Alokator | 32 glasa, krađa (prvo glasovi u release-u), limit glasova, sustain, unison 4 i 8, mono last-note i legato |
| SynthCore | tišina, **sample-tačan početak note**, 32 glasa bez NaN, oslobađanje glasa, **identičan izlaz za blokove 1/37/64/128/512/1024** na 44.1/48/96 kHz, pitch bend ±12 st |
| Parametri | jedinstveni ID-jevi, validni opsezi, parametri faze 1 postoje, generisani fajlovi ažurni |

Izmjereni aliasing (odnos alias/signal, niže je bolje):

| Talas | Naivni | PolyBLEP/BLAMP | Poboljšanje |
|---|---|---|---|
| Saw | −11.1 dB | −26.7 dB | 15.5 dB |
| Square | −12.8 dB | −27.3 dB | 14.5 dB |
| Triangle | −35.1 dB | −46.2 dB | 11.2 dB |

## Verifikacija

| Provjera | Gdje | Rezultat |
|---|---|---|
| `mf_dsp` + testovi, GCC 13, `-Werror` | cloud | ✅ |
| `mf_dsp` + testovi, Clang 18, `-Werror` | cloud | ✅ |
| `mf_dsp` + testovi, AddressSanitizer + UBSan | cloud | ✅ |
| Protokol GUI ↔ plugin (simulirani `window.__JUCE__`, Chromium) | cloud | ✅ |
| **Linux x64**: VST3 + Standalone build + testovi | GitHub CI | ✅ |
| **Windows x64**: VST3 + Standalone build (MSVC 2022, WebView2) + testovi | GitHub CI | ✅ |
| **macOS Universal (arm64 + x86_64)**: AU + VST3 + Standalone + testovi + **`auval -strict` → AU VALIDATION SUCCEEDED** | GitHub CI | ✅ |
| Sva tri formata sadrže **arm64** (provjera `lipo -archs`: `x86_64 arm64`) | GitHub CI | ✅ |
| Izvršavanje na Apple Silicon-u (testovi + `auval` nativno) | GitHub CI, ručni job | ⏳ GitHub 3 puta nije dodijelio ARM64 runner; job je sada ručni (Actions → Run workflow) |
| Plugin u DAW-u (Logic, Reaper), slušanje, MIDI kontroler | tvoj Mac | ❌ **nije provjereno** |

## Poznata ograničenja

1. **ARM64 kod je kompajliran i linkovan, ali nije izvršen na Apple Silicon-u.** Universal build sadrži arm64 i prolazi `auval -strict` (x86_64 dio, na Intel runneru). Pokretanje na M1 potvrđuje ručni CI job ili tvoj Mac.
   AU nije potpisan (`code object is not signed`), što je u redu za lokalni razvoj, a za distribuciju treba Developer ID.
2. Aliasing saw i square talasa na visokim notama (−27 dB na F7) je prihvatljiv za fazu 1, ali nije cilj. Faza 2 dodaje bolji BLEP i oversampling nelinearnog dijela.
3. Nema master safety limitera. Dodaje se u fazi 2, uz saturaciju i filtere. Glasovi su skalirani sa headroom-om (0.25 po glasu).
4. Sinusni oscilator koristi `std::sin` po odbirku, a frekvencija se računa po odbirku. Ovo je namjerno jednostavno, a optimizacija dolazi uz profilisanje (faza 12).
5. GUI poruke `action` (preseti) i `seq` (sekvencer) plugin još ignoriše (faze 7 i 10).
6. MPE i MIDI Learn nisu implementirani (faze 8 i 11), ali su predviđeni u strukturi događaja.

## Kako da probaš na Mac-u

```sh
git fetch && git checkout phase-1-foundation
git submodule update --init --depth 1
cmake -S . -B build -G Xcode            # ili: -G Ninja -DCMAKE_BUILD_TYPE=Release -DMF_COPY_PLUGIN=ON
cmake --build build --config Release
ctest --test-dir build -C Release
```

Standalone aplikacija je u `build/source/plugin/Malfunction_artefacts/Release/Standalone/`.
Uz `-DMF_COPY_PLUGIN=ON` AU i VST3 se kopiraju u `~/Library/Audio/Plug-Ins`. Provjera AU-a:
`auval -strict -v aumu Mlfn Kwld`.

## Sljedeće: Faza 2 — E1 Unstable Analog

Nelinearni model (instability, drift, aging, thermal, leakage, saturation), OSC B, sub i noise, sync i X-mod,
4 filtera (ladder, SVF, diode, resonator) sa self-oscilacijom, filter envelope, oversampling i master safety limiter.
