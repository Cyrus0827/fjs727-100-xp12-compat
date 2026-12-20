# FlyJSim Boeing 727-100 V3.31 — Paquete de compatibilidad y rendimiento para X-Plane 12

[English](README.md) | [简体中文](README.zh.md) | [Deutsch](README.de.md) | [Français](README.fr.md) | **Español** | [Italiano](README.it.md) | [Português](README.pt.md) | [Русский](README.ru.md) | [日本語](README.ja.md) | [한국어](README.ko.md)

> **Scripts comunitarios no oficiales de compatibilidad, manuales de rendimiento probados en vuelo, tarjetas de cabina y análisis técnico para el FlyJSim 727-100 V3.31 (`B721`) en X-Plane 12.**  
> **Solo para simulación de vuelo. No afiliado a FlyJSim ni a Laminar Research.**  
> Este repositorio no distribuye archivos protegidos por derechos de autor (`.acf`, `.afl`, `.obj`, texturas, audio ni módulos SASL cifrados).

---

## Contenido

| Ruta | Descripción |
| :--- | :--- |
| `scripts/FJS721_XP12_Trim.lua` | Sincronización del compensador del estabilizador bajo override de SASL + corrección de parámetros motor XP12 1100 (`acf_throtmax_FWD` por altitud, TSFC JT8D-9 de 4 puntos, ralentí). |
| `scripts/FJS721_XP12_AP.lua` | 11 comandos asignables para el piloto automático SP-50 (`FJS721/AP/*`). |
| `scripts/FJS721_XP12_Gauges.lua` | Compensación visual de flujo de combustible en bajo régimen (`< 1,350 lb/h`, solo aguja). |
| [`scripts/FJS721_XP12_Oil.lua`](docs/OIL_INDICATION.md) | Indicación experimental de presión de aceite durante el arranque en tierra. |
| `docs/FJS727-100_XP12_Performance_Manual_EN.pdf` | Manual de rendimiento A5 de 15 páginas (inglés, pie rojo: `FOR FLIGHT SIMULATION ONLY`). |
| `docs/FJS727-100_XP12_Performance_Manual_ZH.pdf` | Manual de rendimiento A5 de 15 páginas (chino). |
| `docs/FJS727-100_XP12_Bug_Cards_EN.pdf` | Tarjetas imprimibles de cabina A5 (3 páginas: despegue/ascenso, crucero, aterrizaje — inglés). |
| `docs/FJS727-100_XP12_Bug_Cards_ZH.pdf` | Tarjetas imprimibles de cabina A5 (3 páginas — chino). |
| `docs/GAP_ANALYSIS_ZH.md` | Estado técnico detallado y diferencias frente al 727-100 / JT8D-9 real (en chino). |
| `data/FJS727-100_XP12_Performance_Data.json` | Conjunto completo de datos Round 6 (`56` baja alt., `290` alta alt., `23` `Mmax`, `72` despegue estático, `63` ascenso). |
| `data/csv/*.csv` | Tablas de rendimiento exportadas en formato CSV. |

---

## Instalación

1. Asegúrate de poseer una copia legal de **FlyJSim 727 Series Pro V3.31** (`_FJS_727_Series_Pro_100_V3.31/727-100.acf`) y **FlyWithLua** en X-Plane 12.
2. Copia los cuatro scripts de `scripts/` en:
   ```text
   <X-Plane 12>/Resources/plugins/FlyWithLua/Scripts/
   ```
3. Todos los scripts comprueban estrictamente `PLANE_ICAO == "B721"` y la carpeta `_fjs_727_series_pro_100_v3.31`, sin afectar a otras aeronaves.

---

## Limitaciones conocidas

- **Mach máximo en vuelo nivelado**: `Mmax = 0.877–0.878` (`FL290–FL310 @ 100k lb`) incluso con `Mcrit = 0.900`, debido al valor `acf_fuse_cd = 0.065` forzado por SASL.
- **Oscilación de `ALT HOLD` del SP-50 en gran altitud**: micro-oscilación de trim de `~1,1 Hz` / `±0,030` dentro del SASL cifrado (`avgQ ≈ 0,17–0,20 °/s`, timón de profundidad `= 0`). Los parches externos en FlyWithLua fueron descartados tras las pruebas por retardo de fase y *windup* de integración; `FJS721_XP12_Trim.lua` se mantiene limpio.
- **Sin flat-rating > 15 °C** (limitación del cargador jet `1100` de XP12).
- **Manuales solo para simulación** (sin cálculo V1 por longitud de pista, ni crucero no-ISA ni tablas OEI).

---

## Licencia

Licencia MIT — aplicable únicamente a los scripts, datos, documentación y PDFs originales de este repositorio.
