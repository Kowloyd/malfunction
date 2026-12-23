# MALFUNCTION · MF-7 — Arhitektonski dokument (Faza 0)

**Status:** PRIJEDLOG, čeka odobrenje (spec, poglavlje 20: *"Wait for approval of the architecture before beginning major implementation"*)
**Verzija:** 0.1 · 17. 12. 2026
**Odnosi se na:** MALFUNCTION Final Master Development Specification

Dokument pokriva 7 stavki koje spec traži prije pisanja koda:

1. Softverska arhitektura
2. DSP arhitektura svakog engine-a
3. Audio routing dijagram
4. Strategija upravljanja memorijom
5. Strategija CPU optimizacije
6. Faze razvoja
7. Tehnički rizici i rješenja

Na kraju je lista **odluka koje traže tvoju potvrdu** (poglavlje 8).

---

## 1. Softverska arhitektura

### 1.1 Osnovne tehnološke odluke

| Oblast | Odluka | Razlog |
|---|---|---|
| Framework | **JUCE 8.0.9** (git submodule, fiksiran tag) | Najnovija stabilna verzija; WebView GUI, AU/VST3/Standalone, CMake API |
| Jezik | **C++20** | `std::span`, `constexpr`, concepts; podržano u Xcode 15+, MSVC 2022, GCC 12+/Clang 15+ |
| Build | **CMake ≥ 3.22**, generatori Xcode / Visual Studio / Ninja | Spec: CMake; jedan izvor za sve platforme |
| Formati | VST3, AU (samo macOS), Standalone | Spec 2. |
| Testovi | **Catch2 v3** (FetchContent) + **pluginval** + `auval` | DSP testovi bez JUCE-a; validacija plugina u CI-ju |
| CI | GitHub Actions: `macos-14` (ARM64), `windows-latest`, `ubuntu-24.04` | Nezavisna verifikacija buildova za svaku platformu (spec: *Do not assume that a macOS build produces Windows/Linux binaries*) |
| GUI | Postojeći web GUI (`gui/`) u **JUCE `WebBrowserComponent`** | Već urađen dizajn; isti kod na svim platformama |

### 1.2 Slojevi (od najnezavisnijeg ka platformi)

```
┌──────────────────────────────────────────────────────────────┐
│ plugin/    PluginProcessor · PluginEditor · WebBridge        │  ← JUCE, host API
│            platform/ (putanje, WebView opcije po OS-u)       │  ← jedino mjesto za #if JUCE_MAC …
├──────────────────────────────────────────────────────────────┤
│ app/       SynthCore: povezuje engine-e, rutiranje, profile  │  ← bez JUCE GUI-ja
│            Presets · State serialization (ValueTree)         │  ← juce_core / juce_data_structures
├──────────────────────────────────────────────────────────────┤
│ mf_dsp     engines/ rhythm/ modulation/ fx/ core/            │  ← ČIST C++20, BEZ JUCE-a
│            (oscilatori, filteri, granular, corrupt, feedback,│
│             bubnjevi, sekvencer, mod matrix, state engine)   │
└──────────────────────────────────────────────────────────────┘
```

Pravilo zavisnosti je da donji sloj nikad ne zna za gornji. `mf_dsp` je zasebna statička biblioteka bez JUCE-a. Zato:
- se testira i benchmarkuje sama, na bilo kojoj platformi (uključujući ovo cloud okruženje);
- je platformski nezavisna, kako spec traži;
- jedini izuzeci su FFT i oversampling, iza tankog interfejsa (`dsp::Fft`, `dsp::Oversampler`). Implementaciju daje gornji sloj (JUCE `dsp::FFT`, na macOS-u preko Accelerate/vDSP), a testovi imaju referentnu implementaciju.

### 1.3 Struktura repozitorijuma

```
malfunction/
├─ CMakeLists.txt              glavni build; opcije MF_BUILD_TESTS, MF_BUILD_BENCH
├─ cmake/                      JuceSetup, CompilerWarnings, Sanitizers, Platform*.cmake
├─ external/JUCE/              git submodule @ 8.0.9
├─ source/
│  ├─ dsp/                     → statička biblioteka mf_dsp (bez JUCE-a)
│  │  ├─ core/                 Smoother, DcBlocker, Denormals, Rng (deterministički), Interp, FastMath, Simd
│  │  ├─ rt/                   SpscFifo, TripleBuffer, AtomicParamBlock (lock-free)
│  │  ├─ osc/ filter/ env/     PolyBLEP oscilatori, ladder/SVF/diode/resonator, ADSR
│  │  ├─ engines/              e1_analog/ e2_granular/ e3_corrupt/ e4_feedback/
│  │  ├─ rhythm/               drums/ (8 modela), Sequencer, PatternGenerator, NoteTrigger
│  │  ├─ modulation/           Lfo, RandomGen, Drift, Probability, ChaosGen, ModMatrix, MacroMap, StateEngine
│  │  ├─ fx/                   FxModule (interfejs), FxRack, interni efekti (comp, EQ, sat, delay, reverb)
│  │  └─ voice/                Voice, VoiceManager (32 glasa, poly/mono/unison, MPE)
│  ├─ app/                     SynthCore, ParamLayout, ParamIds, ResourceManager, PresetManager, StateCodec
│  ├─ fx_shared/               adapteri za CHESTITKA! i PROSTOR? (originalni kod ostaje u njihovim repozitorijumima)
│  └─ plugin/                  PluginProcessor, PluginEditor, WebBridge, platform/
├─ gui/                        postojeći web GUI (ugrađuje se kao BinaryData)
├─ presets/                    recepti za factory presete + alat za generisanje
├─ tests/                      unit/ (Catch2), render/ (offline audio testovi), golden/
├─ bench/                      benchmark CLI (SR × buffer × profil → CPU/RAM izvještaj)
├─ tools/                      malf_render (headless render), preset_gen
├─ demo-renderer/              postojeći C prototip (referenca, ne ulazi u build)
└─ docs/                       ARCHITECTURE.md, BUILD.md, DEPENDENCIES.md, PHASE-*.md
```

### 1.4 Niti (threading model)

| Nit | Radi | Zabranjeno |
|---|---|---|
| **Audio** (`processBlock`) | sav DSP, sekvencer, modulacija, state engine | alokacija, lock, I/O, logovanje, bacanje izuzetaka |
| **Message** (UI) | WebBridge, presets → priprema stanja, MIDI Learn mapiranje | dugotrajni poslovi |
| **Worker** (`juce::ThreadPool`, 1 nit) | učitavanje i parsiranje preseta, indeks pretrage, export/import | direktan pristup audio stanju |

Komunikacija:
- **Parametri:** `std::atomic<float>` iz APVTS-a. Audio nit ih čita jednom po bloku, u `ParamSnapshot`.
- **Strukturisani podaci** (sekvencer, mod matrix rute, macro mape): UI šalje komande kroz **SPSC FIFO** (fiksne veličine, bez alokacije), a audio nit ih primjenjuje na početku bloka.
- **Veliki skokovi stanja** (učitavanje preseta): worker pripremi kompletan `PatchState` u unaprijed alociranom slotu. Audio nit ga preuzme zamjenom atomskog pokazivača uz fade od 10 ms. Stari slot se vraća workeru, nikad se ne briše na audio niti.
- **Audio → UI** (metri, osciloskop, GR, playhead, CPU): **TripleBuffer**. UI timer (30 Hz) čita najsvježije i šalje u WebView.

### 1.5 Parametri

- `ParamIds` je jedan izvor istine. ID-jevi su **identični** onima u GUI-ju (`e1.flt.cut`, `mfx.comp.thr`, …). GUI pri startu šalje listu (`{type:'ready', params}`), pa CI test upoređuje oba skupa.
- **Automatizovani parametri** (APVTS): sve kontinualne kontrole i prekidači koje ima smisla automatizovati. Generator trenutno daje **506** (od 670 ukupno).
- **Neautomatizovano stanje** (ValueTree): podaci sekvencera (8 traka × 64 koraka × 7 polja), izbori ruta u mod matrici, macro mape, MIDI Learn mape, seed-ovi.
  Razlog: hiljade parametara usporavaju Logic i liste za automatizaciju (vidi rizik R4).
- Svaki parametar ima smoothing po tipu: frekvencija eksponencijalno, nivo u dB linearno, diskretni bez glađenja, a prekidači kratkim crossfade-om.

### 1.6 GUI integracija

- `PluginEditor` sadrži `juce::WebBrowserComponent` sa `withNativeIntegrationEnabled()` i `withResourceProvider()`, koji servira `gui/` iz BinaryData. Ne treba nikakav server ni mreža.
- Protokol je onaj koji već postoji u `gui/README.md`: eventi `mf.toHost` / `mf.toUI`. Poruke `gesture begin/end` idu na `beginChangeGesture()` / `endChangeGesture()`, zbog ispravne automatizacije u Logic-u.
- Promjena veličine: zaključan odnos **1.551 : 1** (7U), zoom 50–150 %. Bazna veličina je 1396 × 900. Ovo je svjesno odstupanje od spec-a (1200 × 850, 100–150 %) po tvom zahtjevu.
- Platforme: macOS koristi WKWebView, bez dodatnih zavisnosti. Windows koristi WebView2 (statički linkovan loader; runtime je dio Windows-a 10/11). Linux koristi WebKitGTK 4.1 kao sistemsku zavisnost.
- Rezervni plan (rizik R1): ako neki host ima problem sa WebView-om, pravimo minimalni nativni JUCE editor sa ključnim kontrolama. DSP i protokol ostaju isti.

---

## 2. DSP arhitektura po engine-ima

Zajedničko za sve:
- Interna obrada je `float32`. Kritične akumulacije (faza, vrijeme sekvencera) su `double`.
- Kontrolna stopa je **sub-blok od 32 odbirka**: modulacija, state engine i parametri se računaju jednom po sub-bloku, a interpolacija unutar sub-bloka ide linearno.
- Na ulazu u `processBlock` se postavlja `ScopedNoDenormals` (FTZ/DAZ na x86, FZ na ARM64).

### 2.1 E1 — Unstable Analog (po glasu)

```
OSC A ─┐                                     ┌─ Drift (spori slučajni hod, ~0.1–2 Hz)
OSC B ─┼─ mix ─► [Saturacija kola] ─► FILTER ─► VCA ─► glas
SUB   ─┤          (2× OS)            (2×/4× OS)   ▲
NOISE ─┘                                          └─ AMP ENV / FILTER ENV
```

- **Oscilatori:** saw, square i pulse/PWM rade sa **PolyBLEP**, a tri sa **PolyBLAMP**. Sine je preko lookup tabele i interpolacije. Sub je oktava ispod, -1/-2. Sync je hard sync sa BLEP korekcijom na mjestu reseta, a X-mod je FM/ring.
- **Nelinearni model**, svaki parametar zasebno i ograničen:
  - *Instability*: brzi jitter faze i frekvencije (filtrirani šum 5–20 Hz).
  - *Voltage drift*: spori slučajni hod, deterministički seed po glasu.
  - *Aging*: statični offseti tolerancija po glasu (detune, PW, cutoff), seed-ovani iz `UNIT SEED`.
  - *Thermal noise*: šum vezan za nivo, dodaje se u filter.
  - *Leakage*: preslušavanje oscilatora ispod -40 dB.
  - *Saturation*: asimetrični `tanh` / diodni model.
- **Filteri:**
  - Ladder: Huovilainen/TPT, 4 pola, `tanh` po stepenu.
  - SVF: TPT (Zavalishin).
  - Diode: TB-303-inspirisani nelinearni ladder.
  - Resonator: bank od 2 SVF bandpass-a.
  - Self-osc i *filter instability* (modulacija `g` i `k` driftom).
  - Stabilnost: `k` je ograničen, a postoji detektor NaN/Inf koji resetuje stanje filtera. Ograničenja važe i pri ekstremnim podešavanjima.
- **Anti-aliasing:** oscilatori ne traže oversampling (BLEP). Nelinearni dio (saturacija + filter) radi na **2×** u ECO i NORMAL, a na **4×** u EXTREME (polyphase IIR half-band, nisko kašnjenje).

### 2.2 E2 — Granular (globalno, na synth bus-u)

Odluka: granularni engine je **jedan, globalan**, sa zajedničkim fondom zrna, a ne po glasu. Granular po glasu bi pri 32 glasa i 100+ zrna potrošio CPU bez zvučne koristi.

- **Bafer za snimanje:** stereo kružni bafer od 8 s, alociran u `prepareToPlay` za stvarni SR. Izvor je E1, E3, E4 ili BUS (spec 4: *bez sampleova*).
- **Scheduler:** zrna se pokreću po gustini (Poissonov ili sinhroni mod), sa sample-tačnim startom unutar bloka.
- **Zrno** ima poziciju, korak (pitch, a za reverse negativan), dužinu, prozor (Hann, Tukey ili trapez preko tabele), pan i nivo.
  - Čitanje je kubnom Hermite interpolacijom.
  - Freeze zaustavlja upis u bafer.
  - Fragment nasumično preskače i reže zrna (seed).
- **Fond zrna:** fiksni niz od **1024** slotova, ograničen profilom: ECO 64, NORMAL 256, EXTREME 1024. Adaptivni scheduler smanjuje gustinu kad `ResourceManager` javi preopterećenje (2.8).
- **Normalizacija nivoa** je `1/sqrt(aktivna zrna × overlap)`, tako da promjena gustine ne mijenja glasnoću.

### 2.3 E3 — Digital Corrupt (hibrid)

| Modul | Gdje | Algoritam |
|---|---|---|
| 1 Bit depth | po glasu | kvantizacija 1–24 bit + opcioni dither |
| 2 SR reduction | po glasu | sample & hold sa frakcionim fazorom |
| 3 Dropouts | globalno | gate sa seed-ovanim trajanjima, fade 1–2 ms (bez klikova) |
| 4 Buffer glitch | globalno | stutter/repeat iz kružnog bafera od 1 s, crossfade na granicama petlje |
| 5 Wavefold | po glasu | sinusni/trokutni folder, 2× OS |
| 6 Spectral freeze | globalno | STFT, zadržava magnitudu, nasumična faza |
| 7 Spectral smear | globalno | STFT, magnitudno usrednjavanje kroz vrijeme i frekvenciju |
| 8 Freq shift | globalno | Hilbert (IIR allpass par) × kompleksni oscilator |
| 9 Phase disruption | globalno | allpass lanac sa modulisanim koeficijentima |
| 10 Artifacts | globalno | kratki digitalni klikovi i paketi šuma, seed-ovani, ograničenog nivoa |
| 11 Data loss | globalno | brisanje frekvencijskih binova ili blokova (STFT) |
| 12 Spectral collapse | globalno | spektralno sažimanje ka nekoliko dominantnih binova |

- **STFT:** jedan zajednički za module 6, 7, 11 i 12, da se FFT ne računa četiri puta. Veličina je 1024 / 2048 / 4096 po profilu, sa hop-om 1/4 i Hann prozorom. Uz to ide kompenzacija kašnjenja: kašnjenje se prijavljuje hostu (`setLatencySamples`) **samo kad su spektralni moduli uključeni**, uz opciju *Zero-latency mode* koja ih isključuje. Vidi rizik R6.
- **Zaštita od vrhova:** na izlazu iz E3 je *peak guard*, tj. soft clip + limiter sa ceiling-om od -0.3 dBFS (spec: *Avoid uncontrolled output peaks*).
- Vremenski moduli (1, 2, 5) namjerno proizvode aliasing kao zvučni karakter. Iza njih je opcioni anti-alias LP.

### 2.4 E4 — Feedback (dva nivoa)

- **Po glasu:** kratka feedback petlja (0.1–50 ms) za rezonantne i "metalne" boje.
- **Globalno:** feedback matrica 4×4 između engine-a (GUI, ROUTING stranica), sa delay linijama do 2 s.
- **Svaka petlja** ima sljedeći lanac:
  ```
  ulaz ─► Σ ◄────────────────────────────────────────────┐
          │                                              │
          └► DELAY (modulisan, frakcioni, Lagrange 3.) ─► COLOR (tilt LP/HP) ─► SAT (tanh/asim.) ─► DC BLOCK ─► LOOP-GAIN GUARD ─┘
  ```
- **Garancija ograničenosti** (spec 6: *never produce uncontrolled signal growth*):
  1. Saturacija u petlji je ograničena funkcija: |y| ≤ 1.
  2. *Loop-gain guard*: envelope follower u petlji smanjuje pojačanje kad RMS pređe prag. Tako je i "sopstvena oscilacija" na fiksnom, sigurnom nivou.
  3. DC blocker u svakoj petlji.
  4. NaN/Inf detektor resetuje liniju i uključuje fade.
  5. Globalni izlazni safety limiter (−0.3 dBFS) plus PANIC prekidač.
- Pozitivan i negativan feedback se biraju polaritetom, a *Instability* moduliše kašnjenje i pojačanje.

### 2.5 Rhythm engine

- **Bubnjevi:** 8 modela (kick, snare, hi-hat, clap, tom, metal, industrial, glitch), proširenih iz C prototipa. Svaki ima 2–3 podmodela (GUI: MODEL). Svi su 100 % sintetizovani.
- **Fond glasova za bubnjeve:** 24, nezavisan od 32 glasa sintisajzera. *Choke* grupe (hat zatvoreni/otvoreni).
- **Sekvencer:** 8 traka, 16/32/64 koraka, polimetar (svaka traka ima svoju dužinu).
  - Svaki korak ima: on, velocity, probability, ratchet, pitch, mod i accent.
  - **Tajming bez drift-a:** pozicija koraka se svaki blok računa iz host PPQ pozicije (`AudioPlayHead::PositionInfo`, `double`), a ne akumulacijom. Događaji se raspoređuju sample-tačno unutar bloka. Swing i humanize se primjenjuju kao offset od izračunate pozicije.
  - Bez host transporta radi interni sat na istom principu.
- **Proceduralni generator:** deterministički (`xoshiro128**` sa seed-om). Isti seed i isti parametri uvijek daju isti obrazac, što je pokriveno testom. Stilovi su recepti: težinske matrice po koraku, Euclid, polimetrijski periodi i varijacije.
- **One-note trigger:** GATE, LATCH i ONE SHOT, sa mapiranjem nota na pattern, varijaciju, sekciju, bubanj ili sloj. MIDI Learn.
- **Izlazi kao mod izvori:** gate, accent, velocity i step po traci, za mod matricu i RHYTHM → MOD.

### 2.6 Modulacija: Chaos Matrix, makroi, State Engine

- **Izvori:**
  - 4 LFO-a (8 oblika talasa, sync, retrig/free, phase, smooth).
  - 4 random generatora, 2 drift, 2 probability.
  - 4 ENV.
  - Velocity, aftertouch, MPE X/Y/Z, mod wheel, key tracking.
  - Chaos generator (Lorenz, RK4 integracija, normalizovani izlaz).
  - Izlazi rhythm engine-a.

  Izvori koji zavise od glasa (ENV, velocity, MPE, key) računaju se po glasu, a globalni jednom.
- **Matrica:** 24 slota (izvor, odredište, iznos, BI/UNI). Modulacija se sabira u **normalizovanom prostoru** odredišta (0..1), pa se mapira u stvarne jedinice. Tako je iznos uvijek smislen bez obzira na opseg. Više izvora može ići na jedno odredište, a jedan izvor na više odredišta.
- **Makroi:** 6 makroa. Svaki ima *macro map* do 16 odredišta, sa krivom (lin/exp/S) i opsegom. Primjeri:
  - INSTABILITY: drift, jitter, filter instability i FB instability.
  - DESTRUCTION: bits, SR, fold i saturacija.

  Mape su uredive i čuvaju se u presetu. MUSICAL i MALFUNCTION mod su dvije ugrađene skale mapa nad **istom** arhitekturom (spec 1).
- **State Engine:** konačni automat NORMAL → UNSTABLE → DEGRADING → COLLAPSE → RECOVERY.
  - Svako stanje je vektor ciljnih offseta po engine-u (E1–E4, rhythm i mod matrica).
  - Prelaz je glatka interpolacija vektora tokom *transition time*, S-krivom, bez skokova.
  - Okidači: ručni, MIDI (nota ili CC), mod izvor (prag) i automatski (seed-ovani tajmer sa vjerovatnoćama).
  - *Recovery* vraća ka NORMAL brzinom *recovery*.

### 2.7 Master Effects Rack

- **Interfejs** `dsp::FxModule`: `prepare(sr, maxBlock)`, `reset()`, `process(StereoBlock)`, `getParams()` (ID, ime, opseg, default), `getState()`/`setState()`, `latency()`, `tail()`.
- **8 slotova:** serijski, paralelni i send/return (A/B). Bypass je crossfade od 5 ms, a smoothing po parametru. Parametri slotova su unaprijed rezervisani u APVTS-u (`fx.N.p0..p11`), pa promjena efekta u slotu ne mijenja skup parametara hosta (rizik R4).
- **Interni efekti sa MAIN stranice** (comp, EQ, sat, delay, reverb) su stalna master sekcija **iza** rack-a. To su *originalni* MALFUNCTION moduli, ne preuzeti iz drugih projekata.
- **CHESTITKA! i PROSTOR?:** adapteri u `fx_shared/`, koji uključuju njihov **stvarni** DSP kod (git submodule ili kopija sa navedenim commit-om). Originalni projekti se ne mijenjaju. Dok njihov izvorni kod ne stigne, slotovi prijavljuju status *"čeka DSP izvor"* i u njima nema izmišljenog algoritma (spec: *Never invent or claim successful integration*).

### 2.8 Glasovi i resursi

- **VoiceManager:** 32 glasa, POLY/MONO/UNISON (do 8), legato, portamento, sustain, pitch bend, MPE (lower/upper zone, per-note bend, pressure i timbre). Krađa glasova ide po starosti i nivou.
- **ResourceManager:**
  - Profil ECO/NORMAL/EXTREME postavlja gornje granice: glasovi, zrna, OS faktor, FFT veličina, broj spektralnih modula i kvalitet reverba.
  - Adaptivni dio mjeri vrijeme obrade bloka (`std::chrono::steady_clock`, bez sistemskih poziva koji blokiraju). Kad pređe 70 % budžeta bloka, postepeno smanjuje gustinu zrna. Kvalitet se ne mijenja naglo, da ne bude klikova.
  - Neaktivni engine-i i glasovi u tišini se preskaču (detekcija tišine, *tail* praćenje).

---

## 3. Audio routing dijagram

```mermaid
flowchart LR
  MIDI[MIDI / MPE / Host transport] --> VM[VoiceManager · 32 glasa]
  MIDI --> SEQ[Sequencer · Generator · One-note trigger]

  subgraph VOICE["Po glasu (×32)"]
    E1[E1 Unstable Analog<br/>OSC → SAT → FILTER → VCA]
    E3v[E3 time-domain<br/>bits · SR · fold]
    E4v[E4 voice feedback]
    E1 --> E3v --> E4v
  end
  VM --> VOICE

  VOICE --> SB((SYNTH BUS))
  SB -->|izvor| E2[E2 Granular<br/>globalni bafer + fond zrna]
  E2 --> SB2((ENGINE MIX))
  SB --> SB2
  SB2 --> E3g[E3 global<br/>dropout · glitch · STFT moduli · shift]
  E3g --> E4g[E4 global feedback matrica 4×4]
  E4g -.feedback.-> E1
  E4g -.feedback.-> E2
  E4g --> MIX((MIX))

  SEQ --> DR[Drum voices ×24<br/>8 modela]
  DR --> MIX
  DR -.opcionalno.-> E2

  MIX --> RACK[FX RACK · 8 slotova<br/>serial / parallel / send-return]
  RACK --> MFX[MASTER FX<br/>COMP → EQ → SAT → DELAY → REVERB]
  MFX --> OUT[OUTPUT<br/>width · DC · safety limiter −0.3 dBFS]

  MOD[Chaos Mod Matrix · Makroi] -.mod.-> E1 & E2 & E3g & E4g & DR & RACK & MFX
  ST[STATE ENGINE] -.state vektor.-> MOD
  SEQ -.mod izvori.-> MOD
```

Napomene:
- Ruta *E1 → GRAN*, *RHY → GRAN* i *BUS → E3* su prekidači na ROUTING stranici (GUI već postoji).
- Feedback ka E1 ide na **ulaz filtera** svih aktivnih glasova (sumirani signal), a ne pojedinačno po glasu.

---

## 4. Strategija upravljanja memorijom

**Princip:** sve što audio nit koristi alocira se u `prepareToPlay()` za stvarni SR i maksimalni blok. Zatim se u `processBlock` **nikad ne alocira i ne oslobađa**.

| Resurs | Veličina (najgori slučaj 192 kHz) | Napomena |
|---|---|---|
| Glasovi (32 × E1 + OS baferi) | ~2 MB | fiksni niz `std::array<Voice, 32>` |
| Granular bafer (8 s stereo) | 192 000 × 8 × 2 × 4 B ≈ **12.3 MB** | na 48 kHz ≈ 3 MB |
| Fond zrna (1024) | < 0.1 MB | samo stanje zrna |
| E3 stutter bafer (1 s) + STFT (4096, 4 frejma) | ~1.6 MB | |
| E4 delay linije (4×4 matrica, 2 s, stereo) | 16 × 2 × 192 000 × 4 B ≈ **24.6 MB** | ograničićemo na 4 globalne linije + matrica pojačanja → ~6 MB |
| Bubnjevi (24 glasa, comb/resonatori) | ~1 MB | |
| Master FX (delay 2 s, reverb FDN) | ~6 MB | |
| FX rack (8 slotova) | zavisi od CHESTITKA!/PROSTOR? | mjeri se nakon integracije |
| Preset indeks (1500 preseta, metapodaci) | ~2 MB | na message niti |
| **DSP ukupno** | **≈ 35–60 MB** | |
| WebView proces (GUI) | ~80–200 MB | zaseban proces na macOS-u i Windows-u, mjeri se odvojeno |

Ukupno je ispod cilja od 200–500 MB, ali brojevi su **procjena**. Stvarni RAM se mjeri u fazi 12, kako spec traži.

Dodatna pravila:
- Nema `std::vector::push_back`, `std::string` ni `new` na audio niti. Imamo lint pravilo i test sa `RealtimeSanitizer`-om (Clang 20 `-fsanitize=realtime`) u CI-ju na Linux-u, koji hvata alokacije i lock-ove u `processBlock`.
- Promjena SR-a ili veličine bloka ide kroz ponovni `prepareToPlay`. Realokacija je tada dozvoljena.
- Presets se čitaju na workeru. Audio nit prima gotov objekat (1.4).

---

## 5. Strategija CPU optimizacije

1. **Ne računaj ono što se ne čuje:** detekcija tišine po glasu i engine-u, a isključeni moduli se potpuno preskaču (`if`, ne `mix = 0`).
2. **Kontrolna stopa:** modulacija i state engine idu jednom po 32 odbirka, a ne po odbirku.
3. **Selektivni oversampling:** samo nelinearni dijelovi (saturacija, filter, fold, feedback saturacija), ne cijeli lanac. Faktor zavisi od profila.
4. **Jedan STFT** za sve spektralne module, a FFT veličina zavisi od profila. Na macOS-u ide vDSP preko JUCE `dsp::FFT`.
5. **SIMD:** glasovi se obrađuju u grupama od 4 (`float32x4`, NEON na M1, SSE2/AVX na x86) preko tankog `dsp::simd` sloja. To ide gdje profilisanje pokaže korist (oscilatori, filteri, granular zbir), a ne svuda unaprijed.
6. **Tabele:** sinus, prozori zrna, `tanh` aproksimacija (Padé, provjerena greška < 1e-4) i `exp2` za pitch.
7. **Adaptivni granular scheduler** (2.2) i budžet koji drži `ResourceManager`.
8. **Profili:**

   | Profil | Glasovi | Zrna | OS nelinearnog | FFT | Spektralni moduli |
   |---|---|---|---|---|---|
   | ECO | 16 | 64 | 1× (bez) | 1024 | max 1 |
   | NORMAL | 32 | 256 | 2× | 2048 | max 2 |
   | EXTREME | 32 | 1024 | 4× | 4096 | svi |

9. **Mjerenje prije optimizacije:** `bench/` alat renderuje fiksne scenarije pri 44.1/48/96/192 kHz i bloku od 64–1024 odbiraka. Kao izvještaj daje CSV i markdown sa % realnog vremena po profilu. Brojke ne obećavamo bez mjerenja (spec 12).

---

## 6. Faze razvoja

Svaka faza završava kako spec traži: build, testovi, ispravke, dokumentacija (`docs/PHASE-N.md`), lista ograničenja i radni build. Svaka faza je zaseban PR na GitHub-u.

| Faza | Sadržaj | Gotovo kad |
|---|---|---|
| **0** | Ovaj dokument | ti ga odobriš |
| **1** | CMake + JUCE submodule, struktura, `mf_dsp` biblioteka, `ParamIds`/APVTS iz liste GUI ID-jeva, VoiceManager, osnovni PolyBLEP oscilator, Catch2, CI za 3 platforme, `BUILD.md`/`DEPENDENCIES.md` | plugin se gradi na macOS/Windows/Linux CI-ju; sinusni ton u Standalone-u; prolaze testovi oscilatora i alokatora glasova |
| **2** | E1 Unstable Analog (osc, nelinearni model, 4 filtera, OS) | testovi aliasinga (spektralni prag), stabilnosti filtera pri max rezonanci, determinizma drift-a |
| **3** | E2 Granular | testovi bafera, granica zrna i normalizacije nivoa |
| **4** | E3 Digital Corrupt (12 modula + STFT) | testovi peak guard-a i latencije, uključujući prijavljenu latenciju |
| **5** | E4 Feedback | test ograničenosti: 60 s pri max feedback-u, |y| ≤ ceiling, bez NaN |
| **6** | Rhythm engine + 8 modela bubnjeva | testovi nivoa i dužine repa po modelu |
| **7** | Sekvencer, generator, one-note trigger | sample-tačnost na 4 SR, determinizam seed-a, sync sa host transportom |
| **8** | Mod matrix, makroi, State Engine | testovi glatkoće prelaza (bez skokova > prag) |
| **9** | FX rack + interni master FX + **CHESTITKA!/PROSTOR?** (kad stigne izvor) | bypass bez klika, serijalizacija stanja |
| **10** | Preset sistem, alat za 1000 factory preseta, 500 user slotova | round-trip test: sačuvaj, učitaj, pa identično stanje |
| **11** | WebView GUI integracija, vezivanje svih parametara, zoom, metri i scope | GUI se otvara u Logic-u, Reaper-u i Standalone-u; svi ID-jevi povezani (CI test) |
| **12** | Integracija, profilisanje, benchmark izvještaj, pluginval/auval, Logic test sa više instanci | izvještaji o CPU/RAM; AU prolazi `auval` |

**Šta se gdje verifikuje** (spec: *Do not claim… unless verified*):

| Provjera | Cloud (ovdje) | GitHub CI | Tvoj Mac M1 |
|---|---|---|---|
| `mf_dsp` build + unit testovi + offline render | ✅ | ✅ | ✅ |
| Linux VST3/Standalone build | ⚠️ treba WebKitGTK/GTK/ALSA; ovdje nisu instalirani i ne mogu se instalirati | ✅ | — |
| Windows VST3/Standalone build | ❌ | ✅ | — |
| macOS AU/VST3/Standalone build, `auval` | ❌ | ✅ (build + auval) | ✅ |
| Slušanje, Logic Pro, više instanci, MIDI kontroleri | ❌ | ❌ | ✅ **samo ti** |

---

## 7. Tehnički rizici i rješenja

| # | Rizik | Uticaj | Rješenje |
|---|---|---|---|
| R1 | **WebView u plugin-u**: neki hostovi imaju probleme sa fokusom tastature, skaliranjem ili memorijom; na Linux-u treba WebKitGTK | GUI | JUCE 8 ima zvaničnu podršku. Rano testiranje u Logic-u u fazi 1 (prazan GUI); rezervni nativni editor (1.6) |
| R2 | **Aliasing** nelinearnih dijelova | kvalitet | BLEP + selektivni OS; automatski spektralni testovi praga aliasinga |
| R3 | **Feedback eksplozija** | sigurnost sluha i opreme | višeslojna ograničenja (2.4) + test od 60 s pri max podešavanjima + globalni limiter |
| R4 | **Previše parametara** usporava Logic i liste za automatizaciju | upotrebljivost | 506 automatizovanih, ostalo kao stanje (1.5); fiksni skup ID-jeva za FX slotove |
| R5 | **CPU pri 32 glasa + EXTREME granular + STFT** na M1 | stabilnost | profili, adaptivni scheduler, mjerenje od faze 2 nadalje |
| R6 | **Latencija STFT-a** (do 4096 odbiraka) mijenja se kad se moduli uključuju; hostovi ne vole promjenu latencije u toku rada | sync | latencija se prijavljuje po profilu (fiksna dok je profil isti) + *zero-latency mode* |
| R7 | **CHESTITKA! i PROSTOR? izvorni kod** nije dostupan u ovom repozitorijumu | faza 9 | treba mi pristup repozitorijumima (ili zip); dok ne stigne, slotovi ostaju označeni kao nedostupni |
| R8 | **Kontradikcija u spec-u**: poglavlje 11 navodi RADIJATOR, a poglavlje o integraciji kaže *Do not integrate RADIATOR* | obim | prijedlog: **ne integrišemo RADIJATOR**, jer je kasnije pravilo eksplicitnije. Traži potvrdu |
| R9 | **1000 kvalitetnih factory preseta** ne može se napraviti bez slušanja | kvalitet | alat generiše kandidate iz recepata po kategoriji i automatski odbacuje loše (tišina, klipovanje, DC, preglasno). **Konačni izbor i imena moraju biti tvoji, uz slušanje.** Realno: preseti se dorađuju tokom faza 10–12 |
| R10 | **AU validacija i potpisivanje** na macOS-u | distribucija | `auval` u CI-ju; za distribuciju trebaju Apple Developer ID i notarizacija (tvoj nalog) |
| R11 | **Determinizam** random izvora kroz SR i veličine bloka | prepoznatljivost preseta | RNG napreduje po kontrolnom koraku vezanom za vrijeme, ne za blok; testovi na 4 SR × 5 blokova |
| R12 | **MPE + unison + mono** kombinacije | ponašanje | jasna pravila: MPE isključuje unison > 1; testovi alokacije |

---

## 8. Odluke koje traže tvoju potvrdu

1. **WebView GUI** (postojeći `gui/` kod u JUCE `WebBrowserComponent`) umjesto ručno crtanog JUCE GUI-ja. *Preporuka: DA.*
2. **7U, 1396 × 900, zoom 50–150 %** umjesto spec-ovih 1200 × 850 i 100–150 %. *Preporuka: DA* (već si tako tražio).
3. **E2 Granular globalan** (jedan fond zrna), a ne po glasu. *Preporuka: DA.*
4. **E3 hibrid:** jednostavni moduli po glasu, spektralni i bafer moduli globalni. *Preporuka: DA.*
5. **~500 automatizovanih parametara** (trenutno 506); sekvencer, rute i mape kao neautomatizovano stanje. *Preporuka: DA.*
6. **RADIJATOR se ne integriše** (R8). *Preporuka: DA.*
7. **Interni master FX** (comp, EQ, sat, delay, reverb sa MAIN stranice) su originalni MALFUNCTION moduli, odvojeni od rack-a sa CHESTITKA! i PROSTOR?. *Preporuka: DA.*
8. **C++20 + JUCE 8.0.9 + Catch2 + GitHub Actions CI.** *Preporuka: DA.*
9. **Rad kroz PR-ove** na `Kowloyd/malfunction`: svaka faza zaseban branch i PR koji ti pregledaš i spojiš. *Preporuka: DA.*

Kad potvrdiš (ili izmijeniš) ove tačke, počinje **faza 1**.


## Dodatak: implementacija v1

Stvarna implementacija (grana `final-v1`) prati ovaj dokument uz odstupanja nabrojana u [FINAL.md §4](FINAL.md#4-odstupanja-od-architecturemd-svjesne-odluke). Najvažnija: E3 je globalan sloj, a umjesto `app/SynthCore` vrh DSP-a je `source/dsp/MalfunctionEngine` (bez JUCE-a). Preseti su u `app/PresetManager` + `dsp/presets/FactoryBank`.
