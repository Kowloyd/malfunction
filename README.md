# MALFUNCTION · MF-7

Hybrid nonlinear experimental synthesizer.

**Status (grana `final-v1`):** kompletan DSP (E1–E4, modulacija, State Engine, sekvencer, bubnjevi, FX rack sa CHESTITKA!/PROSTOR?, master FX, 1000 fabričkih preseta) i plugin integracija. DSP je testiran (GCC, Clang, MSVC); Windows VST3/Standalone se build-uje na CI-ju. Detalji: [docs/FINAL.md](docs/FINAL.md).

| Folder | Sadržaj |
|---|---|
| [`source/dsp/`](source/dsp/) | `mf_dsp`: platformski nezavisna DSP biblioteka (C++20, bez JUCE-a) |
| [`source/app/`](source/app/) | tabela parametara (generisana iz GUI-ja), APVTS i stanje |
| [`source/plugin/`](source/plugin/) | JUCE plugin: VST3 · AU · Standalone, WebView editor |
| [`tests/`](tests/) | Catch2 testovi |
| [`bench/`](bench/) | `mf_bench`: CPU cijena engine-a po scenarijima |
| [`docs/`](docs/) | [FINAL](docs/FINAL.md) · [ARCHITECTURE](docs/ARCHITECTURE.md) · [BUILD](docs/BUILD.md) · [DEPENDENCIES](docs/DEPENDENCIES.md) · izvještaji faza |
| [`gui/`](gui/) | Univerzalni GUI: HTML + CSS + JS bez zavisnosti, 7U rack format, zoom 50–150 %. Radi u browseru, JUCE 8 WebView, WKWebView i WebView2. |
| [`demo-renderer/`](demo-renderer/) | Offline C prototip DSP-a koji renderuje 14 demo preseta u WAV (nezavisan od plugina). |

## Build

Vidi [docs/BUILD.md](docs/BUILD.md). Ukratko (macOS):

```sh
git submodule update --init --depth 1
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMF_COPY_PLUGIN=ON
cmake --build build && ctest --test-dir build
```

## Brzi start (GUI i demo)

```sh
# GUI — otvori u browseru
open gui/index.html
# ili spoji u jedan fajl
python3 gui/tools/bundle.py          # → gui/dist/malfunction-gui.html

# Demo audio
gcc -O3 -march=native -ffast-math demo-renderer/malf_demo.c -o malf_demo -lm
./malf_demo 4 broken_relay.wav       # preset 1–14
```

Detalji su u README-ju svakog foldera.
