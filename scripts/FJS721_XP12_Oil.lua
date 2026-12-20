-- Ground-start oil indication for the FlyJSim 727-100 V3.31 on XP12.
-- The original 1100 ACF can show 20+ psi by 2% N2. Limit only the
-- indication during a ground start. Do not change physical pressure,
-- engine limits, starter torque or any engine failure state.
if PLANE_ICAO ~= "B721" or (AIRCRAFT_FILENAME or ""):lower() ~= "727-100.acf" or
   not (AIRCRAFT_PATH or ""):lower():gsub("\\", "/"):gsub("/+$", ""):match("/_fjs_727_series_pro_100_v3%.31$") then return end
local home = AIRCRAFT_PATH
local n2 = dataref_table("sim/flightmodel/engine/ENGN_N2_")
local starter = dataref_table("sim/flightmodel2/engines/starter_is_running")
local pressure = dataref_table("sim/flightmodel/engine/ENGN_oil_press_psi")
local indicated = dataref_table("sim/cockpit2/engine/indicators/oil_pressure_psi")
local active = {}
local previous = -1

-- Empirical cap of 1 psi per raw N2 percentage point. Round the join
-- across a +/-4 psi band. The cap cannot raise a low pressure reading.
local function mapped(psi, rpm)
    local overlap = math.max(0, 4 - math.abs(psi - rpm))
    return math.max(0, math.min(psi, rpm) - overlap * overlap / 16)
end

function fjs721_v331_oil_start()
    if PLANE_ICAO ~= "B721" or AIRCRAFT_PATH ~= home then return end
    local now = get("sim/time/total_flight_time_sec")
    if get("sim/time/is_in_replay") ~= 0 or get("sim/flightmodel/failures/onground_any") ~= 1
       or get("sim/flightmodel/position/groundspeed") > 1 or now < previous then
        active[0], active[1], active[2] = nil, nil, nil
        previous = now
        return
    end
    previous = now
    if get("sim/time/paused") ~= 0 then return end
    for i = 0, 2 do
        local rpm = n2[i]
        if starter[i] == 1 and rpm < 30 then active[i] = true end
        if active[i] then
            local psi = pressure[i]
            if rpm >= 55 or (rpm < 0.1 and starter[i] == 0) then
                active[i] = nil
            elseif psi >= 0 and psi <= 55 and rpm >= 0 then
                local cap = mapped(psi, rpm)
                if indicated[i] > cap then indicated[i] = cap end
            end
        end
    end
end
do_every_frame("fjs721_v331_oil_start()")
logMsg("[FJS721 XP12] Ground-start oil pressure indication enabled.")
