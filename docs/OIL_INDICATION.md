# Ground-start oil indication · experimental

For simulation only. The optional FlyWithLua script `FJS721_XP12_Oil.lua` is restricted to B721, the designated v3.31 directory and the 727-100 ACF. To opt out, move just this script outside the FlyWithLua Scripts folder and reload scripts.

## What it changes

On this installation, XP12 reported about 20.7 psi at just 2% raw N2. The 35 psi low-pressure threshold was passed during cranking. This script caps the **cockpit reading** of each starting engine using its own raw N2. The display cap is approximately one psi per N2 percentage point. It rounds the transition to the native curve over a ±4 psi band. This is an empirical choice for the simulator. It has not been calibrated against a measured JT8D-9 oil curve.

- Arms for a running starter below 30% N2 while on the ground at 1 m/s or less. Releases at 55% N2, after the rotor stops following an abort, on movement above that limit, in flight, in replay or after a clock reset.
- Only lowers a higher indication. A lower reading stays low. High pressure above 55 psi is left alone. It never writes oil pressure in the flight model, warning bits, lights, failure flags, limits or engine controls.
- Writes `sim/cockpit2/engine/indicators/oil_pressure_psi`. Consumers of that indicator, including the low pressure annunciation, can see the reduced value. The physical dataref `sim/flightmodel/engine/ENGN_oil_press_psi` remains native. FJS needles and lights have their own response times.

## Evidence and limits · XP12 12.4.4-r2

- Live gauge sweep with engine 1 stopped. The raw pressure remained zero. The FJS needle followed the indicator and the FJS low-pressure lamp channel (SysAnnunLIT_46) faded out above 35 psi and came back on when the indication fell.
- Offline execution against 1,748 recorded samples from three sequential starts and one abort. The calculated cap passed 35 psi at +2.49 to +2.59 s after fuel introduction for the complete starts. The abort stayed below that threshold.
- Live instrument bench replay using a recorded engine 1 start as input, with the actual engine stopped. At replayed N2 20.06% the earlier raw reading was 36.80 psi. The cap was 20.06 psi and the live FJS needle read 18.48 psi. The lamp was on. Its brightness first dropped below half at +3.51 s. Real engine pressure in this bench test was zero, so instrument lag and the exact switching time can differ during a new start.
- After the check the stopped engine read 0 psi and engines 2 and 3 at idle continued to indicate 50.94 psi. No new powered start has been verified with the script yet. The bench harness is not part of the package.
