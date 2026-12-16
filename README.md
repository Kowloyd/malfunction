# MALFUNCTION · MF-7

Hybrid nonlinear experimental synthesizer.

| Folder | Sadržaj |
|---|---|
| [`gui/`](gui/) | Univerzalni GUI: HTML + CSS + JS bez zavisnosti, 7U rack format, zoom 50–150 %. Radi u browseru, JUCE 8 WebView, WKWebView i WebView2. |
| [`demo-renderer/`](demo-renderer/) | Offline C prototip DSP-a koji renderuje 6 demo preseta u WAV. |

## Brzi start

```sh
# GUI — otvori u browseru
open gui/index.html
# ili spoji u jedan fajl
python3 gui/tools/bundle.py          # → gui/dist/malfunction-gui.html

# Demo audio
gcc -O3 -march=native -ffast-math demo-renderer/malf_demo.c -o malf_demo -lm
./malf_demo 4 broken_relay.wav       # preset 1–6
```

Detalji su u README-ju svakog foldera.
