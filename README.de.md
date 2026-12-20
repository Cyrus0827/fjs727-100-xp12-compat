# FlyJSim Boeing 727-100 V3.31 — X-Plane 12 Kompatibilitäts- & Performance-Paket

[English](README.md) | [简体中文](README.zh.md) | **Deutsch** | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

> **Inoffizielle Community-Kompatibilitätsskripte, im Flug vermessene Performance-Handbücher, druckbare Cockpit-Bug-Cards und technische Analyse für die FlyJSim 727-100 V3.31 (`B721`) in X-Plane 12.**  
> **Nur für die Flugsimulation. Nicht verbunden mit FlyJSim oder Laminar Research.**  
> Dieses Repository verteilt keine urheberrechtlich geschützten `.acf`-, `.afl`-, `.obj`-, Textur-, Audio- oder verschlüsselten SASL-Dateien.

---

## Inhalt

| Pfad | Beschreibung |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | Synchronisation der Höhenflossentrimmung unter SASL-Override sowie Korrektur der XP12-1100-Triebwerksvorgaben (höhenabhängiges `acf_throtmax_FWD`, 4-Punkt-JT8D-9-TSFC, Leerlauf-Treibstofffluss). |
| `scripts/FJS721_XP12_AP.lua` | 11 belegbare SP-50-Autopilot-Befehle unter `FJS721/AP/*`. |
| `scripts/FJS721_XP12_Gauges.lua` | Anzeige-Kompensation für den unteren Treibstoffflussbereich (`< 1.350 lb/h`, nur Zeiger). |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | Experimentelle Öldruckanzeige beim Triebwerksstart am Boden. |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | 15-seitiges A5-Performance-Handbuch (Englisch, roter Hinweis: `FOR FLIGHT SIMULATION ONLY`). |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | 15-seitiges A5-Performance-Handbuch (Chinesisch). |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | 3-seitige druckbare A5-Cockpit-Bug-Cards (Start/Steigflug, Reiseflug, Landung — Englisch). |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | 3-seitige druckbare A5-Cockpit-Bug-Cards (Chinesisch). |
| `docs/GAP_ANALYSIS_ZH.md` | Detaillierter technischer Status und Abweichungen zur realen 727-100 / JT8D-9 (auf Chinesisch). |
| `data/FJS727-100_XP12_Performance_Data.json` | Vollständiger Round-6-Flugtest-Datensatz (`56` Tiefflug, `290` Reiseflug, `23` `Mmax`, `72` Start statisch, `63` Steigflug). |
| `data/csv/*.csv` | Exportierte Leistungstabellen im CSV-Format. |

---

## Installation

1. Eine legal erworbene Kopie von **FlyJSim 727 Series Pro V3.31** (`_FJS_727_Series_Pro_100_V3.31/727-100.acf`) sowie **FlyWithLua** in X-Plane 12 werden vorausgesetzt.
2. Kopiere die vier Skripte aus `scripts/` nach:
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. Alle Skripte prüfen strikt auf `PLANE_ICAO == "B721"` und das Verzeichnis `_fjs_727_series_pro_100_v3.31`, sodass andere Flugzeuge unberührt bleiben.

---

## Bekannte Einschränkungen

- **Maximale stationäre Reiseflug-Machzahl**: `Mmax = 0.877–0.878` (`FL290–FL310 @ 100k lb`) selbst bei `Mcrit = 0.900`, da das geschützte SASL im Reiseflug `acf_fuse_cd = 0.065` erzwingt.
- **SP-50 `ALT HOLD`-Schwingung in großer Höhe**: Das verschlüsselte SASL-SP-50 erzeugt bei `~1,1 Hz` / `±0,030` eine Trimm-Grenzzyklusschwingung (`avgQ ≈ 0,17–0,20 °/s`, Höhenruder `= 0`). Externe FlyWithLua-Filter wurden wegen Phasenverzug / Integrator-Windup verworfen; `FJS721_XP12_Trim.lua` bleibt unverändert.
- **Kein Flat-Rating > 15 °C** (Einschränkung des XP12-`1100`-ACF-Jet-Loaders).
- **Handbücher nur für die Simulation** (keine bahnlängenbasierte V1-Berechnung, kein Non-ISA-Reiseflug, keine OEI-Tabellen).

---

## Lizenz

MIT-Lizenz — gilt ausschließlich für die eigenen Skripte, Daten, Dokumentationen und erzeugten PDFs dieses Repositories.
