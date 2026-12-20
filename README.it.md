# FlyJSim Boeing 727-100 V3.31 — Pacchetto di compatibilità e prestazioni X-Plane 12

[English](README.md) | [简体中文](README.zh.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | [Español](README.es.md) | **Italiano** | [Português](README.pt.md) | [Русский](README.ru.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

> **Script comunitari non ufficiali di compatibilità, manuali di prestazioni testati in volo, schede cockpit e analisi tecnica per FlyJSim 727-100 V3.31 (`B721`) in X-Plane 12.**  
> **Solo per simulazione di volo. Non affiliato a FlyJSim né a Laminar Research.**  
> Questo repository non distribuisce file protetti da copyright (`.acf`, `.afl`, `.obj`, texture, audio o moduli SASL crittografati).

---

## Contenuto

| Percorso | Descrizione |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | Sincronizzazione del trim dello stabilizzatore con override SASL + valori predefiniti motore XP12 1100 (`acf_throtmax_FWD` per quota, TSFC JT8D-9 a 4 punti, minimo). |
| `scripts/FJS721_XP12_AP.lua` | 11 comandi assegnabili per l'autopilota SP-50 (`FJS721/AP/*`). |
| `scripts/FJS721_XP12_Gauges.lua` | Compensazione grafica del flusso carburante a basso regime (`< 1.350 lb/h`, solo lancetta). |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | Indicazione sperimentale della pressione dell’olio durante l’avviamento a terra. |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | Manuale di prestazioni A5 da 15 pagine (inglese, piè di pagina rosso: `FOR FLIGHT SIMULATION ONLY`). |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | Manuale di prestazioni A5 da 15 pagine (cinese). |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | Schede cockpit stampabili A5 (3 pagine: decollo/salita, crociera, atterraggio — inglese). |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | Schede cockpit stampabili A5 (3 pagine — cinese). |
| `docs/GAP_ANALYSIS_ZH.md` | Analisi tecnica dettagliata e differenze rispetto al vero 727-100 / JT8D-9 (in cinese). |
| `data/FJS727-100_XP12_Performance_Data.json` | Dataset completo Round 6 (`56` bassa quota, `290` alta quota, `23` `Mmax`, `72` decollo statico, `63` salita). |
| `data/csv/*.csv` | Tabelle di prestazioni esportate in formato CSV. |

---

## Installazione

1. Verifica di possedere una copia legale di **FlyJSim 727 Series Pro V3.31** (`_FJS_727_Series_Pro_100_V3.31/727-100.acf`) e **FlyWithLua** in X-Plane 12.
2. Copia i quattro script da `scripts/` in:
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. Tutti gli script controllano rigorosamente `PLANE_ICAO == "B721"` e la cartella `_fjs_727_series_pro_100_v3.31`, senza influenzare altri velivoli.

---

## Limitazioni note

- **Mach massimo in volo livellato**: `Mmax = 0.877–0.878` (`FL290–FL310 @ 100k lb`) anche con `Mcrit = 0.900`, a causa di `acf_fuse_cd = 0.065` imposto da SASL.
- **Oscillazione `ALT HOLD` SP-50 ad alta quota**: micro-oscillazione del trim di `~1,1 Hz` / `±0,030` nel SASL crittografato (`avgQ ≈ 0,17–0,20 °/s`, equilibratore `= 0`). Le patch esterne FlyWithLua sono state scartate dopo i test per ritardo di fase e *windup* integrale; `FJS721_XP12_Trim.lua` rimane pulito.
- **Nessun flat-rating > 15 °C** (limite del loader jet `1100` di XP12).
- **Manuali solo per simulazione** (senza calcolo V1 per lunghezza pista, crociera non-ISA o tabelle OEI).

---

## Licenza

Licenza MIT — valida esclusivamente per gli script, dati, documentazione e PDF originali di questo repository.
