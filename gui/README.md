# MALFUNCTION · MF-7 — GUI

Samostalan, univerzalan GUI kod za sintetizator MALFUNCTION.
Čist HTML + CSS + JavaScript, **bez ikakvih biblioteka, frameworka i eksternih fontova**. Radi offline.

Vizuelni jezik je izveden iz fotografije TESLA BM 344 RC generatora i HAMEG HM504 osciloskopa:
plavo-petrolej hammertone kućište, brušeni aluminijum, bjelokosne skale, bakelit dugmad,
CRT sa zelenim fosforom, bež HAMEG tasteri, crvena kontrolna lampica i banana utičnice.

## Pokretanje

- Otvori `index.html` u bilo kom browseru, ili
- `python3 tools/bundle.py` → `dist/malfunction-gui.html` (jedan fajl, za pregled ili JUCE BinaryData).

## Geometrija: 7U rack

| | |
|---|---|
| 19" panel | 482.6 mm |
| 7U visina | 7 × 44.45 = 311.15 mm |
| Odnos | 1.551 : 1 |
| Bazna veličina (100 %) | **1396 × 900 px** |
| Zoom | **50 % – 150 %** (korak 5 %) + FIT |

Rack uši (46 px), slotovi za šrafove, ručke i šrafovi ploče su dio okvira.
Spec je predlagala 1200 × 850 i zoom 100–150 %; ovdje je prema tvom zahtjevu 7U i 50–150 %.

Zoom: tasteri u footeru, klizač, `Ctrl/⌘ +`, `Ctrl/⌘ −`, `Ctrl/⌘ 0`. Tasteri `1`–`7` biraju stranicu.
Pri svakoj promjeni zooma UI šalje hostu `{type:'resize', zoom, width, height}`, pa C++ editor može da promijeni veličinu prozora.

## Struktura

```
index.html            ulaz, redoslijed skripti
css/theme.css         SVE boje, dimenzije i fontovi (re-skin samo ovdje)
css/components.css    izgled komponenti i teksture (brušeno, hammertone, CRT)
js/core.js            Params registry · Bridge prema hostu · DOM helper · seeded RNG
js/components.js      Knob, Macro, Toggle, Push, Seg, Select, Fader, Meter, Module, Crt
js/data.js            preset lista (placeholder) · FX registry · model sekvencera + generator
js/scope.js           CRT prikazi: osciloskop, granule, LFO, ENV, Lorenz
js/routing.js         SVG patch-bay sa kablovima koji se crtaju iz parametara
js/pages.js           7 stranica: MAIN ENGINES RHYTHM MODULATION ROUTING EFFECTS ADVANCED
js/app.js             rack okvir, navigacija, zoom, animacija, preview simulacija
tools/bundle.py       spajanje u jedan HTML fajl
```

## Kako se širi kod

**Novi parametar = jedna linija.** Kontrola sama registruje parametar:

```js
K('e1.flt.cut', { label: 'CUTOFF', size: 36, red: true,
                  param: { min: 20, max: 20000, def: 2400, unit: 'Hz', skew: 'log' } })
```

ID (`e1.flt.cut`) treba da bude isti kao u C++ `AudioProcessorValueTreeState`. Tako se dobija mapiranje 1:1.
Pri startu UI šalje hostu `{type:'ready', params:[…]}` sa listom svih ID-jeva i opsega.
Iz te liste možeš generisati ili provjeriti C++ parameter layout.

Komponente: `C.Knob`, `C.Macro`, `C.Toggle`, `C.Push`, `C.Seg`, `C.Select`, `C.Fader`, `C.Led`, `C.Meter`, `C.Crt`, `C.Module`.
Nova stranica: dodaj `Pages.IME = () => …` u `pages.js` i ime u niz `PAGES` u `app.js`.

## Protokol UI ↔ host

| Smjer | Poruka |
|---|---|
| UI → host | `{type:'param', id, value}` · `{type:'gesture', id, begin}` (za automation) |
| UI → host | `{type:'seq', lane, steps}` · `{type:'action', name, …}` · `{type:'resize', …}` · `{type:'ready', params}` |
| host → UI | `{type:'param', id, value}` · `{type:'state', values}` |
| host → UI | `{type:'meter', l, r, fb}` · `{type:'scope', data:[-1..1]}` · `{type:'transport', step}` · `{type:'cpu', cpu, voices, ram}` |
| host → UI | `{type:'presetList', items}` · `{type:'fxRegistry', items}` |

Bridge sam prepoznaje okruženje: **JUCE 8 WebView** (`window.__JUCE__`), **WKWebView** (macOS),
**WebView2** (Windows), u suprotnom PREVIEW (lokalna simulacija). Globalni ulaz za
`evaluateJavascript` je `MF_fromHost(msg)`.

### JUCE 8 skica (nije kompajlirano ni testirano, samo orijentir)

```cpp
juce::WebBrowserComponent web {
  juce::WebBrowserComponent::Options{}
    .withNativeIntegrationEnabled()
    .withResourceProvider ([] (const auto& url) { return loadFromBinaryData (url); })
    .withEventListener ("mf.toHost", [this] (const juce::var& m) { handleUiMessage (m); })
};
// host → UI:
web.emitEventIfBrowserIsVisible ("mf.toUI", messageVar);
```

`gesture begin/end` mapiraj na `beginChangeGesture()` / `endChangeGesture()`, da automation u Logic-u radi ispravno.

## v2: MAIN stranica

- Preset meni je kompaktan (232 px, 11 redova, kategorije u padajućem meniju).
- Osciloskop je mali (180 × 72), u OUTPUT sekciji sa VU, MASTER, WIDTH i LIMIT.
- SINTISAJZER: OSCILLATORS, FILTER (tip, slope 24 dB, self-osc, env, key, velocity, HP), ENVELOPES (AMP + FILTER ADSR, curve, loop, legato), ENGINE MIX · VOICE.
- MASTER FX: COMP (sa GR LED trakom), EQ 3-band, SAT (tape/tube), DELAY (sync, ping-pong), REVERB (freeze).
- Prekidači sekcija su u zaglavlju modula (`Module({ head: [...] })`).
- Ispravka: CSS varijable (`--s`) se sada stvarno postavljaju, pa knobovi imaju zadate veličine.

## Šta je namjerno placeholder

- **1000 factory preseta**: imena su generisana. Raspodjela po kategorijama odgovara specifikaciji, a host šalje pravu listu (`presetList`).
- **CHESTITKA! / PROSTOR?**: imena parametara su `PARAM 1…5`. Prava imena dolaze iz njihovog izvornog koda (`fxRegistry`). DSP ovdje nije izmišljen.
- **Osciloskop, VU, CPU i sekvencer playhead** rade simulaciju u PREVIEW modu. Sa hostom koriste prave podatke.
- Imena metoda u JUCE skici treba provjeriti protiv JUCE verzije koju koristiš.
