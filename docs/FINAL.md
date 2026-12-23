# MALFUNCTION v1: završni izvještaj (faze 2–12)

Grana: `final-v1`. `main` nije diran.
Sav kod je u repozitorijumu. Lokalno (Linux, GCC 13 i Clang) su kompajlirani i testirani **samo DSP biblioteka, testovi i bench**.
**Windows x64 (VST3 + Standalone) je build-ovan na GitHub Actions** (MSVC 2022, `/W4 /WX`, bez upozorenja) i svi testovi su prošli: run 51401290456, artefakt `MALFUNCTION-Windows`. macOS i Linux plugin build se pokreću ručno (Actions → build → Run workflow).

## 1. Šta je urađeno

| Faza | Sadržaj | Fajlovi |
|---|---|---|
| 2 | **E1 Unstable Analog**: PolyBLEP oscilatori A/B + sub + noise, sync, ring, leak, drift, termalni šum, starenje komponenti, 4 filtera (Ladder / SVF / Diode / Resonator) sa 1×/2×/4× oversamplingom, filter env, saturacija, per-voice comb | `engines/AnalogVoice.*`, `filter/Filters.h`, `core/Primitives.h` |
| 3 | **E2 Granular**: 8 s interni stereo bafer, do 1024 zrna, Poisson / regularni scheduler, scatter, pitch random, reverse, freeze, capture, adaptivno ograničenje broja zrna | `engines/Granular.*` |
| 4 | **E3 Digital Corrupt**: 12 modula (bit/rate redukcija, fold, glitch, dropout, stutter, frequency shift (Hilbert), fazna disrupcija, spektralni freeze/smear/loss/collapse preko STFT-a), peak guard | `engines/Corrupt.*`, `core/Fft.h` |
| 5 | **E4 Feedback**: 2 modulisane linije do 2.2 s, boja, rezonanca, saturacija, loop-gain guard, plus **feedback matrica 4×4** između engine-a | `engines/Feedback.*` |
| 6 | **Bubnjevi**: 8 tipova × 3 modela (ANALOG / DIGITAL / BROKEN), 24 glasa, choke za hat, send bus | `rhythm/Drums.*` |
| 7 | **Sekvencer**: 8 × 64 koraka, PPQ-tačno na odbirak, swing, humanize, ratchet, vjerovatnoća, polimetrija, trigger GATE/LATCH/ONE SHOT; deterministički generator (9 stilova) i mutate | `rhythm/Sequencer.*`, `rhythm/PatternCodec.h` |
| 8 | **Modulacija**: 4 LFO, 4 RND, 2 drift, 2 prob gate, Lorenz chaos, 4 mod envelope po glasu, **matrica od 24 slota**, 6 makroa (MALFUNCTION/MUSICAL skala), **State Engine** (Normal → Unstable → Degrading → Collapse → Recovery, auto režim) | `modulation/*` |
| 9 | **FX rack** (8 slotova, SERIAL sa PAR grupama / PARALLEL / SEND-RTN, crossfade 5 ms bez klika) sa **originalnim CHESTITKA! v1.4.0 i PROSTOR? v1.1** (neizmijenjeni fajlovi, SHA-256 provjera u testu); **master FX**: komp, 3-pojasni EQ, TAPE/TUBE saturacija, sync delay, FDN-8 reverb, M/S width, brickwall limiter, TPDF dither | `fx/*`, `fx_shared/*` |
| 10 | **Preseti**: 1000 fabričkih u 10 kategorija (100/100/80/100/100/100/80/100/90/150), 500 korisničkih slotova kao fajlovi, favoriti, load / save / save as / rename / duplicate / delete / import / export, A/B | `presets/FactoryBank.*`, `app/PresetManager.*` |
| 11 | **Plugin integracija**: novi `PluginProcessor` (snimak svih 670 parametara po bloku, pattern i osciloskop preko lock-free triple buffera, host transport, MIDI learn, stanje projekta sa patternom i MIDI mapom), prošireni `PluginEditor` (sekvencer, akcije, preset lista, learn, scope, FB/GR metri, korak, stanje State Engine-a) i GUI dopune (kontekstni meni preseta, modal za ime, toast, pravi meteri) | `plugin/*`, `gui/js/*` |
| 12 | Engine testovi, bench, ASan/UBSan, Clang build, dokumentacija | `tests/unit/test_engine.cpp`, `bench/` |

Signalni tok (sve u `source/dsp/MalfunctionEngine.cpp`):

```
MIDI/MPE → VoiceAllocator → 32 × E1 ─┬─────────────────────────────┐
                                     ▼                             ▼
            E2 Granular (izvor E1/E3/E4/BUS) · E3 Corrupt · E4 Feedback  ⇄  feedback matrica 4×4
Sequencer → DrumKit ──────────────────────────────────────► ENGINE MIX → FX RACK (8) → MASTER FX → OUT
ModEngine (LFO/RND/ENV/Chaos, 24 slota, makroi, State Engine) → offseti svih parametara (svakih 32 odbirka)
```

## 2. Provjereno lokalno

Komande: `cmake -S . -B build -G Ninja -DMF_BUILD_PLUGIN=OFF -DMF_WARNINGS_AS_ERRORS=ON` + `ctest`.

| Provjera | Rezultat |
|---|---|
| GCC 13, `-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror` | bez upozorenja |
| Clang, iste opcije | bez upozorenja |
| 42 test slučaja / ~326 000 asercija | svi prolaze (GCC, Clang, ASan+UBSan) |
| `param_table_up_to_date` (tabela == GUI) | prolazi |
| `vendored_fx_unmodified` (sha256 CHESTITKA!/PROSTOR?) | prolazi |
| Plugin izvori (`PluginProcessor`, `PluginEditor`, `PresetManager`) | `-fsyntax-only` protiv JUCE 8.0.9 headera, bez grešaka |
| GUI u headless Chrome-u (sve stranice, meni, toast) | bez JS grešaka |

Testovi engine-a pokrivaju:
- tišinu bez nota;
- početak note tačan na odbirak;
- release do tišine;
- **identičan izlaz za blokove 32/64/100/256/512**;
- 60 s feedbacka na maksimumu (sve na 1) bez NaN i bez prelaska 0 dBFS;
- 6 nasumičnih ekstremnih podešavanja svih 670 parametara bez NaN i klipa;
- determinizam sekvencera i generatora;
- tajming koraka na ±1 odbirak;
- encode/decode patterna;
- sve vrijednosti fabričkih preseta unutar opsega;
- 10 preseta iz svih kategorija koji zvuče bez klipa;
- adaptere CHESTITKA!/PROSTOR? (konačan izlaz).

Bench (`build/mf_bench`, Linux VM, 1 jezgro, 48 kHz, blok 256):

| Scenarij | CPU jednog jezgra |
|---|---|
| INIT, 1 nota | ~4 % |
| INIT, 8 nota | ~10 % |
| 16 nota, EXTREME (4× OS) | ~14 % |
| fabrički preseti, 8 nota | 8–12 % |
| sekvencer + bubnjevi | ~10 % |

Ovo je orijentacija iz virtuelne mašine, ne mjerenje u DAW-u.

## 3. Šta NIJE provjereno (iskreno)

- Plugin je kompajliran samo za Windows; **nije pokrenut ni u jednom hostu** i nije prošao pluginval. macOS (AU, `auval`) sa v1 kodom još nije build-ovan.
- Web GUI ↔ C++ protokol (preset lista, sekvencer, learn, scope) nije testiran u pravom WebView-u. Testiran je samo GUI u browseru.
- **Fabrički preseti su generisani receptima, ne preslušani.** Testovi garantuju da nisu tišina, da nema NaN i da ne klipuju. Muzički kvalitet traži slušanje i doradu (spec R9).
- MIDI learn, A/B, import/export i file chooser rade samo kroz JUCE; nisu pokretani.
- MPE je implementiran (zona, per-channel bend/pressure), ali nije testiran sa MPE kontrolerom.

## 4. Odstupanja od ARCHITECTURE.md (svjesne odluke)

1. **E3 je globalan** (paralelni sloj), nije hibridni per-voice. Razlog: CPU i spektralni dio (STFT po glasu ×32 je preskup).
2. Engine-i su **paralelni slojevi** sa nivoima `mix.e1…e4` (dB). `e2.mix` i `e3.mix` su wet nivoi unutar sloja.
3. Spektralni dio E3 ima internu latenciju veličine FFT-a. Ona se **ne prijavljuje hostu**, jer je to efekat, a ne korekcija.
4. FX rack i master FX čitaju parametre na kontrolnoj stopi (32 odbirka). Rack se obrađuje po segmentima poravnatim na apsolutni brojač, pa je izlaz nezavisan od veličine bloka. Originalni engine-i CHESTITKA!/PROSTOR? se pozivaju u komadima od 32 odbirka (njihov kod nije mijenjan).
5. Nota sa `trig.note` (default C1) se **ne svira**. Ona upravlja sekvencerom (GATE/LATCH/ONE SHOT).
6. Kad je izvor per-voice (velocity, mod env…), a odredište globalno, koristi se poslednji pokrenuti glas.
7. `dsp.simd` nema efekta (kod je skalaran, kompajler vektorizuje).
8. Mape makroa su fiksne u kodu (`ModEngine.cpp`). Desni klik „EDIT MACRO MAP“ i „SAVE DRUM“ u GUI-ju javljaju „nije dostupno u v1“.
9. Generator patterna na hostu koristi C++ RNG (xoshiro). GUI dugme GENERATE koristi svoj JS generator i šalje gotov pattern hostu, pa je ono što se čuje uvijek ono što se vidi.
10. Preset ne mijenja globalna podešavanja instrumenta: `power`, `perf.*`, `dsp.*`, `midi.*`, `cal.tune`, `out.dither`, `trig.note`.
11. Podrazumijevani MIX FX slotova je spušten sa 100 % na 35 %. Sa 100 % je prazan projekat prvih ~0.5 s bio tih, jer je CHESTITKA! u slotu 1 čisto wet.
12. Dodati `fx.in` / `fx.out` / `fx.dry` su sada stvarno povezani u DSP (ranije su bili samo u GUI-ju).

## 5. Sljedeći koraci

1. Build plugina na macOS-u (lokalno ili ručno pokrenut CI job `macos-arm64-native`) i provjera `auval -strict` i pluginval.
2. Preslušavanje fabričkih preseta po kategorijama: dorada recepata u `FactoryBank.cpp`, ili zamjena izabranih preseta ručno snimljenim user presetima.
3. Mjerenje CPU-a u DAW-u (32 glasa, EXTREME profil) i podešavanje grain/OS limita profila.
4. v1.1: editor mape makroa, SAVE DRUM, prijavljivanje latencije spektralnog moda.
