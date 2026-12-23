# Build — MALFUNCTION

Svi buildovi koriste isti izvorni kod i CMake. Builda se zasebno na svakoj platformi:
macOS build ne proizvodi Windows ni Linux binarne fajlove.

## 0. Preuzimanje

```sh
git clone https://github.com/Kowloyd/malfunction
cd malfunction
git submodule update --init --depth 1      # JUCE 8.0.9 → external/JUCE
```

## 1. macOS (Apple Silicon, Mac mini M1) — AU · VST3 · Standalone

Treba: Xcode 15+ (ili Command Line Tools) i CMake ≥ 3.22 (`brew install cmake ninja`).

```sh
# Xcode projekat (preporučeno za razvoj i debug)
cmake -S . -B build-xcode -G Xcode
open build-xcode/MALFUNCTION.xcodeproj

# ili komandna linija
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DMF_COPY_PLUGIN=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Uz `-DMF_COPY_PLUGIN=ON` plugin se kopira u `~/Library/Audio/Plug-Ins/Components` (AU) i `~/Library/Audio/Plug-Ins/VST3`.
Provjera AU verzije za Logic Pro:

```sh
killall -9 AudioComponentRegistrar
auval -strict -v aumu Mlfn Kwld
```

Universal binary (arm64 + x86_64): dodaj `-DMF_UNIVERSAL=ON`.

## 2. Windows x64 — VST3 · Standalone

Treba: Visual Studio 2022 (C++ workload), CMake ≥ 3.22 i WebView2 SDK za GUI:

```powershell
nuget install Microsoft.Web.WebView2 -Version 1.0.1901.177 -OutputDirectory C:\nuget
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DJUCE_WEBVIEW2_PACKAGE_LOCATION=C:\nuget
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Plugin je u `build\source\plugin\Malfunction_artefacts\Release\VST3\MALFUNCTION.vst3`.

## 3. Linux x64 — VST3 · Standalone

```sh
sudo apt install build-essential cmake ninja-build libasound2-dev libjack-jackd2-dev libcurl4-openssl-dev \
  libfreetype-dev libfontconfig1-dev libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev \
  libxrandr-dev libxrender-dev libwebkit2gtk-4.1-dev libgtk-3-dev libglu1-mesa-dev mesa-common-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## 4. Samo DSP biblioteka i testovi (bez JUCE-a, bilo koja platforma)

```sh
cmake -S . -B build-dsp -DMF_BUILD_PLUGIN=OFF
cmake --build build-dsp && ctest --test-dir build-dsp --output-on-failure
./build-dsp/mf_bench 10 256     # CPU cijena po scenarijima (10 s audio, blok 256)
```

## CMake opcije

| Opcija | Default | Značenje |
|---|---|---|
| `MF_BUILD_PLUGIN` | ON | JUCE plugin (VST3/AU/Standalone) |
| `MF_BUILD_TESTS` | ON | Catch2 testovi (`mf_dsp_tests`), provjera tabele parametara i SHA-256 ugrađenih FX-ova |
| `MF_WEB_GUI` | ON | WebView GUI; OFF = generički JUCE editor (bez WebKit/WebView2) |
| `MF_BUILD_BENCH` | ON | `mf_bench` (bench/bench.cpp) |
| `MF_COPY_PLUGIN` | OFF | kopiranje plugina u sistemske foldere nakon builda |
| `MF_UNIVERSAL` | OFF | macOS: arm64 + x86_64 |
| `MF_WARNINGS_AS_ERRORS` | OFF | upozorenja u MALFUNCTION kodu kao greške (CI: ON) |
| `MF_SANITIZE` | — | npr. `address,undefined` (Linux/macOS) |

## Kad promijeniš GUI kontrole

```sh
pip install playwright && playwright install chromium
python3 tools/export_gui_params.py   # GUI → source/app/params.gui.json
python3 tools/gen_params.py          # → ParamTable.inc + ParamIds.h
```

Test `param_table_up_to_date` u CI-ju pada ako generisani fajlovi nisu ažurni.
