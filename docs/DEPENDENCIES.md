# Zavisnosti

| Zavisnost | Verzija | Kako se dobija | Licenca | Koristi se za |
|---|---|---|---|---|
| JUCE | 8.0.9 | git submodule `external/JUCE` | AGPLv3 / komercijalna | plugin formati, WebView, host API |
| Catch2 | 3.7.1 | CMake FetchContent (samo testovi) | BSL-1.0 | unit testovi |
| CMake | ≥ 3.22 | sistem | — | build |
| WebView2 SDK | 1.0.1901.177 | NuGet (samo Windows, kad je `MF_WEB_GUI=ON`) | Microsoft | GUI na Windows-u |
| WebKitGTK 4.1, GTK 3 | sistemski paketi | apt (samo Linux) | LGPL | GUI na Linux-u |
| Python 3 | ≥ 3.8 | sistem (opciono) | — | `tools/gen_params.py`, provjera tabele u testovima |
| Playwright | bilo koja | pip (opciono) | Apache-2.0 | samo `tools/export_gui_params.py` |

`mf_dsp` biblioteka nema nikakvih zavisnosti osim standardne C++20 biblioteke.

## Važno: JUCE licenca

JUCE 8 je dvostruko licenciran (AGPLv3 ili komercijalna licenca). Za **zatvoreni komercijalni**
proizvod treba JUCE komercijalna licenca (Starter/Indie/Pro). Odluka je tvoja prije distribucije.

## Nedostajuće (spec poglavlje 11 i integracija CHESTITKA!/PROSTOR?)

| Šta | Status | Potrebno za |
|---|---|---|
| Izvorni kod CHESTITKA! | **nedostaje** | fazu 9 |
| Izvorni kod PROSTOR? | **nedostaje** | fazu 9 |
| Apple Developer ID (potpisivanje, notarizacija) | nije postavljeno | distribuciju na macOS-u |
