# FlyJSim Boeing 727-100 V3.31 — X-Plane 12 Compatibility & Performance Package

**English** | [简体中文](README.zh.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

> **Unofficial community compatibility scripts, flight-tested performance manuals, cockpit bug cards, and engineering gap analysis for FlyJSim 727-100 V3.31 (`B721`) in X-Plane 12.**  
> **For flight simulation only. Not affiliated with FlyJSim or Laminar Research.**  
> No copyrighted `.acf`, `.afl`, `.obj`, textures, audio, or encrypted SASL modules are distributed in this repository.

---

## Contents

Optional [cabin shell and matte floor](optional/CabinShell/README.md). The local generator adds 68 window openings, glazing and two end walls while preserving the ACF. Keep your private backup for removal.

| Path | Description |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | Horizontal stabilizer trim sync under SASL override + XP12 1100-loader engine defaults (`acf_throtmax_FWD` altitude schedule, 4-point JT8D-9 TSFC, idle fuel flow). |
| [Ground start tests and limits](docs/GROUND_START.md) | Sequential ground starts, reset conditions, measured times and the single-engine discrepancy with manual page 2. |
| `scripts/FJS721_XP12_AP.lua` | 11 bindable SP-50 autopilot commands under `FJS721/AP/*`. |
| `scripts/FJS721_XP12_Gauges.lua` | Low-range (`< 1,350 lb/h`) fuel-flow needle compensation (display only; does not modify fuel tanks or engines). |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | Optional ground-start oil indication through stable idle. Live engine 1 start and abort results. |
| [B721 Weather](docs/WEATHER_RADAR.md) | Optional Win64 radar adapter. OpenWXR v0.2 can scan terrain and precipitation together. See the setup and rollback instructions. |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | 15-page A5 portrait pure-data Performance Manual (English, red footer: `FOR FLIGHT SIMULATION ONLY`). |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | 15-page A5 portrait pure-data Performance Manual (Chinese, red footer: `仅用于模拟飞行`). |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | 3-page A5 printable cockpit Bug Cards (`TAKEOFF & CLIMB`, `CRUISE`, `LANDING` — English). |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | 3-page A5 printable cockpit Bug Cards (Chinese). |
| `docs/GAP_ANALYSIS_ZH.md` | Detailed technical status, deltas vs. real 727-100 / JT8D-9, Round 6 `Mcrit=0.900` findings, and Round 7 SP-50 trim limit-cycle report (Chinese). |
| `data/FJS727-100_XP12_Performance_Data.json` | Complete Round 6 steady-state flight-test dataset (`56` low + `290` high + `23` `Mmax` + `72` static TO + `63` climb EPR). |
| `data/csv/*.csv` | Exported performance tables in CSV format. |

---

## Installation

1. Ensure you own a legal copy of **FlyJSim 727 Series Pro V3.31** (`_FJS_727_Series_Pro_100_V3.31/727-100.acf`) and have **FlyWithLua** installed in X-Plane 12.
2. Copy the four scripts from `scripts/` into:
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. All scripts strictly guard on `PLANE_ICAO == "B721"` and the `_fjs_727_series_pro_100_v3.31` directory, so other aircraft are unaffected.

---

## Known Limitations

- **Max steady level Mach**: `Mmax = 0.877–0.878` (`FL290–FL310 @ 100k lb`) even with airfoil `Mcrit = 0.900`. Protected SASL forces `acf_fuse_cd = 0.065` in clean flight.
- **High-altitude SP-50 `ALT HOLD` limit cycle**: Encrypted SASL SP-50 exhibits a `~1.1 Hz`, `±0.030` `elevator_trim` micro-oscillation at high altitude (`avgQ ≈ 0.17–0.20 °/s`, `elevator = 0`). External FlyWithLua LPF/deadband/rate-limiter patches were tested and rejected due to phase lag / integrator windup spikes; `FJS721_XP12_Trim.lua` remains clean and unmodified. See `docs/GAP_ANALYSIS_ZH.md`.
- **No hot-day flat-rating > 15°C** due to X-Plane 12 `1100` ACF jet loader limits.
- **Performance manuals** are for flight simulation reference only (no field-length/obstacle V1 computation, no non-ISA cruise, no OEI/driftdown tables).

---

## License

MIT License — applies strictly to the original scripts, data, documentation, and generated PDFs in this repository. All Boeing, FlyJSim, and Laminar Research trademarks and aircraft assets belong to their respective owners.
