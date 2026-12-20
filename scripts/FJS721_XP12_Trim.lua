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

-- [2. XP12 engine compatibility] Schedule the power limit by pressure
-- altitude, guard starter torque every frame and apply the four-point
-- installed SFC and idle fuel settings once when loader defaults persist.
local LB_LBF_H_TO_KG_N_S = 1.0 / (3600.0 * 9.80665)
local power_applied = false
local sfc_applied = false
local starter_logged = false
local before_t = -1

function fjs721_xp12_engine_compat()
    if PLANE_ICAO ~= "B721" or AIRCRAFT_PATH ~= last_path or get("sim/time/is_in_replay") ~= 0 then return end
    local t = get("sim/time/total_flight_time_sec") or 0
    if t < before_t - 1 then
        power_applied = false
        sfc_applied = false
        starter_logged = false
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
    if st and math.abs(st - 0.020) > 0.001 then
        set(st_ref, 0.020)
        if not starter_logged then
            logMsg(string.format("[FJS721 XP12] Set acf_starter_torque_ratio=%.3f (was %.3f).", 0.020, st))
            starter_logged = true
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

-- [3. Ground starts] On this 1100 JET_2SPOOL, the live turbine time
-- controls both dry cranking and acceleration after light-off. It is
-- shared by all three engines. Claim it only for a single, fueled start.
-- Keep the ACF fuel introduction time and jet spool time untouched.
local turbine_ref = "sim/aircraft/engine/acf_spooltime_turbine"
local crank = dataref_table("sim/flightmodel2/engines/starter_is_running")
local burning = dataref_table("sim/flightmodel2/engines/engine_is_burning_fuel")
local mixture = dataref_table("sim/cockpit2/engine/actuators/mixture_ratio")
local throttle = dataref_table("sim/cockpit2/engine/actuators/throttle_ratio")
local n1 = dataref_table("sim/flightmodel/engine/ENGN_N1_")
local n2 = dataref_table("sim/flightmodel/engine/ENGN_N2_")
local start_spool = 6.0
local armed, active, started_at, saved_spool

function fjs721_v331_end_start()
    -- Do not overwrite a subsequent change made by another plugin.
    if active and get(turbine_ref) == start_spool then
        set(turbine_ref, saved_spool)
    end
    armed, active, started_at, saved_spool = nil, nil, nil, nil
end

function fjs721_v331_ground_start()
    if PLANE_ICAO ~= "B721" or AIRCRAFT_PATH ~= last_path then return end
    if get("sim/time/is_in_replay") ~= 0 or get("sim/flightmodel/failures/onground_any") ~= 1
       or get("sim/flightmodel/position/groundspeed") > 1.0 then
        return fjs721_v331_end_start()
    end
    local starter
    for i = 0, 2 do
        if throttle[i] > 0.05 then return fjs721_v331_end_start() end
        if crank[i] == 1 then
            if starter then return fjs721_v331_end_start() end
            starter = i
        end
    end

    local t = get("sim/time/total_flight_time_sec")
    if active then
        local i = active
        -- Normal starter cutout precedes idle by many seconds.
        if (starter and starter ~= i) or mixture[i] <= 0.01 or burning[i] ~= 1
           or (n1[i] >= 33.5 and n2[i] >= 70.0) or t < started_at or t - started_at >= 35
           or get(turbine_ref) ~= start_spool then
            fjs721_v331_end_start()
        end
    elseif not starter or n2[starter] >= 42 then
        armed = nil
    elseif mixture[starter] <= 0.01 then
        armed = starter
    elseif armed == starter and burning[starter] == 1 then
        armed = nil
        local base = get(turbine_ref)
        if n2[starter] >= 8 and base == 2.0 then
            active, started_at, saved_spool = starter, t, base
            set(turbine_ref, start_spool)
        end
    end
end
do_every_frame("fjs721_v331_ground_start()")
do_on_exit("fjs721_v331_end_start()")

-- Note: The Round 3 experimental "+0.66" takeoff trim macro (FJS721/Trim/test_20)
-- has been removed in Round 4. Restoring the original B727_Tail_root_LO/HI.afl
-- stabilizer airfoils and symmetric +/-8.5 deg travel restores full authority to
-- the native green-band takeoff trim clickspot across all tested weights and CGs.
logMsg("[FJS721 XP12] Loaded local 727-100 v3.31 Round 4 trim & engine compatibility.")
