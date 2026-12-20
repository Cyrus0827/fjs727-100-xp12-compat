# B721 ground start tests · XP12 12.4.4-r2

FlyJSim 727-100 v3.31, 1100 ACF, JET_2SPOOL. Simulator observations only. The 6 s setting is an empirical adjustment for this installation. No real JT8D-9 start time was used as a calibration target.

## What changed

The trim script arms on a single dry starter with the aircraft on the ground, groundspeed at most 1 m/s and all three throttle ratios at most 0.05. With fuel burning and raw N2 in the 8% to below 42% range, it changes `acf_spooltime_turbine` from 2 to 6 s. This scalar affects **all engines**. Start sequentially. The script leaves a different initial value alone.

The starter can disengage well before idle. The script waits for raw N1 ≥ 33.5% and raw N2 ≥ 70%, then restores the saved value. It also releases on fuel cutoff, loss of combustion, a second starter, throttle advance, movement above the limit, leaving the ground, replay, clock reset, script exit or a 35 s timeout. It yields to another writer if the value changes. Only the normal cycle, early cutoff and script reload were tested live.

The 0.020 starter torque guard remains active. The script no longer writes `fuel_intro_time_jet`. When upgrading a running session that used 15 or 30 s, reload the aircraft to return to its 5 s ACF setting. Jet spool time remains 7.5 s. The patch leaves the power schedule, idle flow, four SFC points, mixture, ignition, gauges and aircraft files alone.

## Ground measurements · 2026-12-20

XP12 REST v2, about 0.12 s per sample group. Parking brake set, APU bleed, idle throttles. Command fuel at raw N2 ≈ 20%. Times in seconds from the first raised lever sample to the first sample above each threshold. FF is per engine from ENGN_FF_ in kg/s × 3600 / 0.45359237. N1 and N2 refer to XP12 engine data, which can differ from cockpit needles.

| Engine | Fuel intro (s) | Jet (s) | Turbine (s) | N1 ≥ 30% | FF ≥ 950 lb/h | Restore at (s) |
| --- | ---: | ---: | --- | ---: | ---: | ---: |
| 2 | 30 | 7.5 | 2 | 5.40 | 6.61 | — |
| 1 | 15 | 7.5 | 2 | 5.34 | 6.45 | — |
| 3 | 15 | 22.5 | 2 | 5.24 | 6.42 | — |
| 2 | 15 | 7.5 | 2 → 6 manually | 16.08 | 19.78 | manual |
| 1 | 5 | 7.5 | 2 | 5.38 | 6.47 | — |
| 2 | 5 | 7.5 | 2 | 5.34 | 6.51 | — |
| 1 | 5 | 7.5 | 2 → 6 → 2 | 16.00 | 19.63 | 23.61 |
| 2 | 5 | 7.5 | 2 → 6 → 2 | 16.02 | 19.82 | 23.47 |
| 3 | 5 | 7.5 | 2 → 6 → 2 | 15.90 | 19.42 | 23.44 |

- Dry cranking took about 25.6 s to N2 20% on the patched starts. A separate 10 s turbine setting from the start of cranking produced only 9.54% N2 after 58 s. No fuel was introduced in that test.
- With ignition key 4 during cranking, mixture rose to ≥ 0.99 in about 0.25–0.43 s on the completed starts. Mixture override was on. Engine, fuel system and fuel flow overrides were off. These flags do not identify the writer. The initial FF step to about 293 lb/h persists. The later acceleration is slower.
- Runtime changes of the fuel introduction time had no material effect here. A load-only interpretation remains unverified. No ACF was edited. Without the optional oil script the low pressure warning cleared around raw N2 16.8%. See [the later oil indication tests](OIL_INDICATION.md) for stable-idle release.
- After an early cutoff on engine 3 and a FlyWithLua reload during light-off on engine 1, REST showed the turbine time back at 2 s within about 0.5 s and 0.1 s respectively.

## Performance manual scope

The idle FF averages over the last three seconds on engine 2 were 1054.6 lb/h (30 s baseline) and 1053.4 lb/h (patched). Fuel used during start depends on the time window.

In a separate parking-brake check at PA 250 ft and OAT 27.4 °C, **engine 1 alone** at throttle ratio 1.000 produced indicated N1 99.96% with both 30 and 5 s fuel introduction settings. Indicated EPR averaged 2.194 and 2.192 respectively. Turbine and jet times stayed at 2 and 7.5 s. The manual's page 2 gives approximately 96.5% and 2.10 here. Its original test used all three throttles together. The single-engine discrepancy remains open. Repeat the original configuration before revising any table. No climb or cruise sweep was repeated.
