# MALFUNCTION — demo renderer (prototip)

Jedan C fajl bez zavisnosti. Renderuje 6 demo preseta offline.

    gcc -O3 -march=native -ffast-math malf_demo.c -o malf_demo -lm
    ./malf_demo 4 broken_relay.wav        # preset 1–6 → WAV float32, 48 kHz

| # | Preset | Kategorija | Šta demonstrira |
|---|---|---|---|
| 1 | TESLA DRONE | Analog Unstable | detunovani saw, jak drift, ladder sweep, feedback, reverb |
| 2 | FERRIC BASS | Industrial Bass | 16-step bas, glide, saturacija, 10-bit / 24 kHz crush, kick+hat+industrial |
| 3 | GLASS ORBIT | Granular Textures | granular iz internog bafera (bez sampleova), pitch/reverse/scatter, FREEZE 13–18 s |
| 4 | BROKEN RELAY | Digital Corruption | STATE ENGINE: NORMAL 0 s → UNSTABLE 5 → DEGRADING 10 → COLLAPSE 15 → RECOVERY 19 |
| 5 | FOUNDRY 7U | Drums & Rhythms | 9 sintetizovanih bubnjeva, ratchet, probability, polimetar 14/13 koraka |
| 6 | FEEDBACK MACHINE | Feedback Machines | ograničena cross-feedback petlja (tanh + DC blok), modulisan delay |

Ovo je skica DSP ideja iz specifikacije, ne finalni JUCE engine: nema oversamplinga,
spektralnih modula ni polyphony managera. Algoritmi su napisani tako da se lako prenesu u C++ klase.
Master: RMS normalizacija + lookahead limiter (−1 dBFS); MP3 verzije su izjednačene na −14 LUFS.
