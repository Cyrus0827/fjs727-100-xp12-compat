# Ground-start oil pressure and low-pressure light

For simulation only. This optional FlyWithLua script is specific to the FlyJSim 727-100 V3.31 on XP12. To opt out, move `FJS721_XP12_Oil.lua` outside the FlyWithLua Scripts folder and reload scripts.

## When the light goes out

Each engine arms independently with the starter engaged below 30% raw N2. The script limits the indicated pressure until **all four** conditions hold continuously for one second.

- The starter has disengaged.
- The engine is burning fuel with mixture above 0.01.
- Raw XP12 N1 is at least 33.5%.
- Raw XP12 N2 is at least 70%. The FJS N2 needle uses a different scale.

These are the same idle speeds used for spool recovery in the trim script. Losing a condition restarts the one-second check. There is no countdown from fuel introduction. The script releases the indication once idle is established. Native pressure and the original warning system then determine whether the light clears. No command turns the light off.

A ground start that stalls below idle stays under the limit. On an aborted start it stays active through rundown until the starter is off and raw N2 falls below 0.1%. It also releases on leaving the ground, ground speed above 1 m/s, replay or a clock reset. Keep the aircraft stationary until the start is complete. Reloading scripts mid-start clears local state.

## Indication and failure behavior

For valid physical pressure up to 55 psi, the cap is the measured pressure multiplied by the smaller of these factors, with speeds in percentage points.

- Raw N2 divided by 40
- 0.50 plus 0.10 times the fraction of 33.5% N1 reached, capped at 0.60

The cap is at most 33 psi, below the 35 psi red line. Lower source pressure gives a proportionally lower cap. The script can only reduce an indication. It never raises a low indication and does not intervene above 55 psi. This is a simulator preference for start timing. It has not been calibrated against a real JT8D-9 oil pressure trace.

The only write is to `sim/cockpit2/engine/indicators/oil_pressure_psi`. The physical pressure, limits, failures, lights, engine controls and oil quantity are untouched. Other consumers of the cockpit indication can see the reduced value. It may affect the symptoms of a partially failed pump, a stuck gauge or other faults until release. No live failures were injected.

## XP12 12.4.4-r2 validation · 2026-12-21

Live REST v2 data for a parked engine 1 start, measured from the first sample with the fuel lever raised. The table uses the first observed sample for each event. Times are approximate due to polling and needle damping.

| Event | Seconds | Raw N1 | Raw N2 | FJS needle | FJS lamp brightness |
| --- | ---: | ---: | ---: | ---: | ---: |
| Starter disengaged | 3.65 | 4.10% | 41.17% | 23.74 psi | 100% |
| N2 reached 70% | 14.58 | 28.51% | 70.05% | 30.69 psi | 100% |
| Both idle thresholds reached | 23.51 | 33.55% | 73.21% | 31.90 psi | 100% |
| Native low-pressure flag cleared | 24.60 | 33.89% | 73.42% | 33.49 psi | 100% |
| Lamp below 1% brightness | 25.00 | 33.96% | 73.46% | 41.66 psi | 0.2% |
| Settled idle | 34.88 | 34.15% | 73.57% | 50.94 psi | 0% |

A second live start was interrupted 16.46 s after the first fuel sample with N1 at 30.52% and N2 at 71.36%. The low-pressure light was still fully lit. No early release was seen at starter disengagement or when N2 alone exceeded 70%.

Offline Lua checks replayed 1,748 prior samples across all three engines, including an abort. Synthetic inputs covered low, zero and high pressure, loss of combustion, stalled acceleration, interrupted idle qualification and independence of other engines. Only engine 1 was started live with this version.
