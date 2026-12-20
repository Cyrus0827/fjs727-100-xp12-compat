-- FlyJSim 727-100 V3.31, XP12. Ground-start oil indication only.
-- Never write engine pressure, switch positions, failures or lamp states.
if PLANE_ICAO ~= "B721" or (AIRCRAFT_FILENAME or ""):lower() ~= "727-100.acf" or
   not (AIRCRAFT_PATH or ""):lower():gsub("\\", "/"):gsub("/+$", ""):match("/_fjs_727_series_pro_100_v3%.31$") then return end
local home = AIRCRAFT_PATH
local n1 = dataref_table("sim/flightmodel/engine/ENGN_N1_")
local n2 = dataref_table("sim/flightmodel/engine/ENGN_N2_")
local starter = dataref_table("sim/flightmodel2/engines/starter_is_running")
local burning = dataref_table("sim/flightmodel2/engines/engine_is_burning_fuel")
local mixture = dataref_table("sim/cockpit2/engine/actuators/mixture_ratio")
local pressure = dataref_table("sim/flightmodel/engine/ENGN_oil_press_psi")
local indicated = dataref_table("sim/cockpit2/engine/indicators/oil_pressure_psi")
local idle_n1, idle_n2, dwell = 33.5, 70.0, 1.0
local active, stable_since = {}, {}
local previous = -1

local function release(i)
    active[i], stable_since[i] = nil, nil
end

local function update_engine(i, now)
    local core, fan = n2[i], n1[i]
    if starter[i] == 1 and core < 30 then active[i] = true end
    if not active[i] then return end
    if starter[i] == 0 and core < 0.1 then return release(i) end

    -- Starter cutout alone is too early. Use the same raw idle speeds as
    -- the trim script and require sustained combustion after cutout.
    if starter[i] == 0 and burning[i] == 1 and mixture[i] > 0.01
       and fan >= idle_n1 and core >= idle_n2 then
        stable_since[i] = stable_since[i] or now
        if now - stable_since[i] >= dwell then return release(i) end
    else
        stable_since[i] = nil
    end

    -- Empirical scaling of instantaneous pressure, not of our own output.
    -- Normal pressure up to 55 psi gives at most 33 psi before idle.
    -- Preserve lower indications, and leave abnormal high pressure alone.
    local psi = pressure[i]
    if psi >= 0 and psi <= 55 and core >= 0 and fan >= 0 then
        local gain = math.min(core / 40, 0.50 + 0.10 * math.min(fan / idle_n1, 1))
        local cap = psi * gain
        if indicated[i] > cap then indicated[i] = cap end
    end
end

function fjs721_v331_oil_start()
    if PLANE_ICAO ~= "B721" or AIRCRAFT_PATH ~= home then return end
    local now = get("sim/time/total_flight_time_sec")
    if get("sim/time/is_in_replay") ~= 0 or get("sim/flightmodel/failures/onground_any") ~= 1
       or get("sim/flightmodel/position/groundspeed") > 1 or now < previous then
        for i = 0, 2 do release(i) end
        previous = now
        return
    end
    previous = now
    if get("sim/time/paused") ~= 0 then return end
    for i = 0, 2 do update_engine(i, now) end
end
do_every_frame("fjs721_v331_oil_start()")
logMsg("[FJS721 XP12] Ground-start oil indication until stable idle enabled.")
