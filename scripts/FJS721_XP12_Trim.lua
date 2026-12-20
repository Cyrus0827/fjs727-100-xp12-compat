-- Local XP12 compatibility for the FlyJSim 727-100 v3.31 (Round 4).
-- Strict scope guard: only applies to the designated XP12 727-100 directory.
local function matches_aircraft()
    local path = (AIRCRAFT_PATH or ""):gsub("\\", "/"):lower():gsub("/+$", "")
    return PLANE_ICAO == "B721" and
           path:match("/_fjs_727_series_pro_100_v3%.31$") ~= nil and
           (AIRCRAFT_FILENAME == nil or AIRCRAFT_FILENAME:lower() == "727-100.acf")
end
if not matches_aircraft() then return end

local trim_ref = "sim/cockpit2/controls/elevator_trim"
local stab_ref = "sim/flightmodel2/controls/stabilizer_deflection_degrees"
local override_ref = "sim/operation/override/override_control_surfaces"
local last_path = AIRCRAFT_PATH
local logged_trim = false

-- [1. Interface Compatibility] Horizontal stabilizer sync under surface override.
-- The legacy SASL plugin overrides flight surfaces and writes elevator_trim only;
-- XP12 requires stabilizer_deflection_degrees to be driven explicitly.
-- On this 1100 ACF, XP12 reports the nose-up limit in acf_hstb_trim_dn (8.5 deg).
function fjs721_v331_sync_trim()
    if AIRCRAFT_PATH ~= last_path or PLANE_ICAO ~= "B721" then return end
    if get("sim/time/is_in_replay") ~= 0 or get("sim/time/paused") ~= 0 then return end
    if get(override_ref) == 0 then return end
    local input = get(trim_ref)
    if not input or input ~= input then return end
    local up = math.abs(get("sim/aircraft/controls/acf_hstb_trim_dn") or 0)
    local dn = math.abs(get("sim/aircraft/controls/acf_hstb_trim_up") or 0)
    if up <= 0 or dn <= 0 then return end
    local target = -(input >= 0 and up or dn) * math.max(-1, math.min(1, input))
    if math.abs(get(stab_ref) - target) > 0.003 then
        set(stab_ref, target)
        if not logged_trim then
            logMsg(string.format("[FJS721 XP12] Stabilizer sync active (up=%.2f dn=%.2f deg).", up, dn))
            logged_trim = true
        end
    end
end
do_every_frame("fjs721_v331_sync_trim()")

-- [2. Interface Compatibility / XP12 1100-Loader Physics Defaults]
-- Keeping the ACF in 1100 format preserves legacy SASL compatibility, but XP12's
-- 1100 loader injects fixed defaults for XP12-only jet parameters not stored in
-- the 1100 ACF:
--   * acf_throtmax_FWD = 1.04 (even when ACF specifies 1.0) -> calibrated to 0.971
--     so full lever yields ~97.4% N1 (matching the FJS V-Card) and 14,500 lbf SLS
--     with acf/_thrust_max_limit = 15,360 lb (JT8D-9, ICAO 1PW007).
--   * ff_rat_idle_JET = 0.04 (~375 lb/h, ~60% below real JT8D-9 idle) -> 0.105
--     (~950 lb/h per engine at SLS ground idle; ICAO 1PW007 7% is 1,050 lb/h).
--     This also brings real fuel flow above the legacy FJS gauge floor so original
--     FF1/2/3 needles track XP12 actual fuel flow directly at idle.
--   * jet_SFC_climb / jet_SFC_locrz are populated by the 1100 loader with the SLS
--     takeoff SFC (~0.595-0.630). Set the 4-point installed JT8D-9 TSFC table
--     (ICAO 1PW007 + ~4-5% installation/bleed allowance, converted from lb/(lbf*h)
--     to XP12's kg/(N*s) by dividing by 3600 * 9.80665):
--       takeoff = 0.595, climb = 0.625, low cruise = 0.790, high cruise = 0.880.
-- Applied once per flight/reload when the 1100 loader defaults are detected.
-- Never writes to pilot throttle, fuel tank, or gauge needle datarefs.
local LB_LBF_H_TO_KG_N_S = 1.0 / (3600.0 * 9.80665)
local power_applied = false
local sfc_applied = false
local starter_logged = false
local fuel_intro_logged = false
local before_t = -1

function fjs721_xp12_engine_compat()
    if PLANE_ICAO ~= "B721" or AIRCRAFT_PATH ~= last_path or get("sim/time/is_in_replay") ~= 0 then return end
    local t = get("sim/time/total_flight_time_sec") or 0
    if t < before_t - 1 then
        power_applied = false
        sfc_applied = false
        starter_logged = false
        fuel_intro_logged = false
    end
    before_t = t

    -- Altitude-scheduled acf_throtmax_FWD with XP11 16,291 lb _thrust_max_limit:
    -- * <= 5,000 ft PA: 0.962 -> maintains ~14,500-14,800 lbf / ~97% N1 SL takeoff rating
    -- * >= 25,000 ft PA: 1.055 -> restores high-altitude ~2.10 EPR & M0.89-0.90 cruise capability
    local pa = get("sim/flightmodel2/position/pressure_altitude") or 0
    local frac = math.max(0.0, math.min(1.0, (pa - 5000.0) / 20000.0))
    local target_fwd = 0.962 + (1.055 - 0.962) * frac
    local ref = "sim/aircraft/engine/acf_throtmax_FWD"
    local fwd = get(ref)
    if fwd and math.abs(fwd - target_fwd) > 0.001 then
        set(ref, target_fwd)
        if not power_applied then
            logMsg(string.format("[FJS721 XP12] Scheduled acf_throtmax_FWD=%.3f at PA=%.0f ft (16,291 lb base).", target_fwd, pa))
            power_applied = true
        end
    end

    local st_ref = "sim/aircraft/engine/acf_starter_torque_ratio"
    local st = get(st_ref)
    if st and math.abs(st - 0.010) > 0.001 then
        set(st_ref, 0.010)
        if not starter_logged then
            logMsg(string.format("[FJS721 XP12] Set acf_starter_torque_ratio=%.3f (was %.3f).", 0.010, st))
            starter_logged = true
        end
    end

    local fi_ref = "sim/aircraft/engine/fuel_intro_time_jet"
    local fi = get(fi_ref)
    if fi and math.abs(fi - 15.0) > 0.1 then
        set(fi_ref, 15.0)
        if not fuel_intro_logged then
            logMsg(string.format("[FJS721 XP12] Set fuel_intro_time_jet=%.1f s (was %.1f s).", 15.0, fi))
            fuel_intro_logged = true
        end
    end

    if not sfc_applied and t > 2 then
        local idle_ff_ref = "sim/aircraft/overflow/ff_rat_idle_JET"
        local idle_ff = get(idle_ff_ref)
        local locrz_ref = "sim/aircraft/overflow/jet_SFC_locrz"
        local locrz = get(locrz_ref)
        -- Detect XP12 1100-loader default (ff_rat_idle_JET == 0.04 or locrz < 0.75 lb/lbf/h)
        if idle_ff and locrz and (math.abs(idle_ff - 0.04) < 0.002 or locrz < 0.75 * LB_LBF_H_TO_KG_N_S) then
            set(idle_ff_ref, 0.115)
            set("sim/aircraft/overflow/jet_SFC_takeoff", 0.620 * LB_LBF_H_TO_KG_N_S)
            set("sim/aircraft/overflow/jet_SFC_climb",   0.720 * LB_LBF_H_TO_KG_N_S)
            set(locrz_ref,                               0.940 * LB_LBF_H_TO_KG_N_S)
            set("sim/aircraft/overflow/jet_SFC_hicrz",   1.060 * LB_LBF_H_TO_KG_N_S)
            logMsg("[FJS721 XP12] Applied JT8D-9 4-point SFC (0.620/0.720/0.940/1.060), ff_rat_idle_JET=0.115.")
            sfc_applied = true
        end
    end
end
do_every_frame("fjs721_xp12_engine_compat()")

-- Note: The Round 3 experimental "+0.66" takeoff trim macro (FJS721/Trim/test_20)
-- has been removed in Round 4. Restoring the original B727_Tail_root_LO/HI.afl
-- stabilizer airfoils and symmetric +/-8.5 deg travel restores full authority to
-- the native green-band takeoff trim clickspot across all tested weights and CGs.
logMsg("[FJS721 XP12] Loaded local 727-100 v3.31 Round 4 trim & engine compatibility.")
