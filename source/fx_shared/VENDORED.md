# Ugrađeni (vendored) DSP moduli

Ovi fajlovi su **neizmijenjene kopije** originalnih DSP engine-a iz zasebnih projekata.
MALFUNCTION ih koristi kroz adaptere u `source/dsp/fx/FxModules.cpp` i ne mijenja ih.
Ažuriranje: kopiraj nove verzije fajlova i upiši novi commit u tabelu.

| Modul | Izvor | Commit | Fajlovi | SHA-256 |
|---|---|---|---|---|
| CHESTITKA! — granular delay / pitch | https://github.com/Kowloyd/chestitka | `5b715ed` (v1.4.0) | `chestitka/GranularEngine.h` | `b0a34aee…d5526ae` → vidi niže |
| | | | `chestitka/WetFilters.h` | |
| PROSTOR? — reverb / delay | https://github.com/Kowloyd/prostor | `296e227` (v1.1) | `prostor/ProstorEngine.h` | |
| | | | `prostor/WetFilters.h` | |

```
b0a34aeeddbb9bafdbb36eefec34e54cec17efd08fc4cade1f62598f87ab32f6  chestitka/GranularEngine.h
8dbca8faee78074745b4623794a78f8a0ba9a7ec79f737df0fc34a3fd5d526ae  chestitka/WetFilters.h
d5c4f27e9843db28c29e68c289d4e6ee44a2db598a6cf0c440bc6d80c4a5516d  prostor/ProstorEngine.h
e44ac08d10d53fc85f8b68ed4cef7f9d7f8838248643980e45e3dd927625d136  prostor/WetFilters.h
```

Test `vendored_fx_unmodified` provjerava da se ovi heševi nisu promijenili.

Napomene:
- Oba engine-a su čist C++17 bez JUCE-a, pa se kompajliraju u `mf_dsp`.
- Uključuju se kao SYSTEM headeri, da strožija upozorenja MALFUNCTION-a (`-Wconversion`, `-Werror`) ne važe za tuđi kod.
- Repozitorijumi nemaju LICENSE fajl. Oba su projekti istog autora (fifty**ONE**³ / Kowloyd), pa je ugradnja u MALFUNCTION njegova odluka.
- RADIJATOR se **ne** integriše (ARCHITECTURE.md, R8).
