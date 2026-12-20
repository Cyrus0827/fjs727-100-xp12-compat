# FlyJSim Boeing 727-100 V3.31 — Pack de compatibilité et performances X-Plane 12

[English](README.md) | [简体中文](README.zh.md) | [Deutsch](README.de.md) | **Français** | [Español](README.es.md) | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

> **Scripts communautaires non officiels de compatibilité, manuels de performances testés en vol, cartes de cockpit et analyse technique pour le FlyJSim 727-100 V3.31 (`B721`) sous X-Plane 12.**  
> **Réservé à la simulation de vol uniquement. Non affilié à FlyJSim ni à Laminar Research.**  
> Aucun fichier protégé par le droit d'auteur (`.acf`, `.afl`, `.obj`, textures, audio ou modules SASL chiffrés) n'est distribué dans ce dépôt.

---

## Contenu

| Chemin | Description |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | Synchronisation du trim de stabilisateur sous override SASL + correction des valeurs par défaut moteur XP12 1100 (`acf_throtmax_FWD` selon l'altitude, TSFC JT8D-9 en 4 points, débit ralenti). |
| `scripts/FJS721_XP12_AP.lua` | 11 commandes configurables pour le pilote automatique SP-50 (`FJS721/AP/*`). |
| `scripts/FJS721_XP12_Gauges.lua` | Compensation d'affichage du débit carburant à bas régime (`< 1 350 lb/h`, affichage uniquement). |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | Indication expérimentale de pression d’huile au démarrage au sol. |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | Manuel de performances A5 de 15 pages en anglais (pied de page rouge : `FOR FLIGHT SIMULATION ONLY`). |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | Manuel de performances A5 de 15 pages en chinois. |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | Cartes de cockpit imprimables A5 (3 pages : décollage/montée, croisière, atterrissage — anglais). |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | Cartes de cockpit imprimables A5 (3 pages — chinois). |
| `docs/GAP_ANALYSIS_ZH.md` | Analyse technique détaillée et écarts par rapport au vrai 727-100 / JT8D-9 (en chinois). |
| `data/FJS727-100_XP12_Performance_Data.json` | Jeu complet de données d'essais en vol Round 6 (`56` basse alt., `290` haute alt., `23` `Mmax`, `72` décollage statique, `63` montée). |
| `data/csv/*.csv` | Tableaux de performances exportés au format CSV. |

---

## Installation

1. Assurez-vous de posséder une licence légitime de **FlyJSim 727 Series Pro V3.31** (`_FJS_727_Series_Pro_100_V3.31/727-100.acf`) ainsi que **FlyWithLua** sous X-Plane 12.
2. Copiez les quatre scripts de `scripts/` dans :
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. Les scripts vérifient strictement `PLANE_ICAO == "B721"` et le répertoire `_fjs_727_series_pro_100_v3.31`, sans affecter les autres appareils.

---

## Limitations connues

- **Mach max stabilisé en palier** : `Mmax = 0.877–0.878` (`FL290–FL310 @ 100k lb`) même avec `Mcrit = 0.900`, en raison de `acf_fuse_cd = 0.065` imposé par SASL.
- **Oscillation `ALT HOLD` du SP-50 en haute altitude** : micro-oscillation de trim d'environ `1,1 Hz` / `±0,030` dans le SASL chiffré (`avgQ ≈ 0,17–0,20 °/s`, profondeur `= 0`). Les correctifs FlyWithLua externes (LPF / zone morte + limite de vitesse) ont été rejetés après essais (retard de phase / windup). `FJS721_XP12_Trim.lua` reste donc d'origine.
- **Pas de flat-rating > 15 °C** (limite du chargeur jet XP12 `1100`).
- **Manuels réservés à la simulation** (pas de calcul V1 de longueur de piste, pas de croisière hors ISA ni de tables OEI).

---

## Licence

Licence MIT — applicable uniquement aux scripts, données, documents et PDF originaux de ce dépôt.
