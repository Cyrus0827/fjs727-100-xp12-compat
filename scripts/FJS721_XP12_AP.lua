-- FlyJSim 727-100 3.31. Keep the FJS pitch and roll channels in control.
-- Assign these commands in the X-Plane keyboard/joystick settings, under FJS721.
if PLANE_ICAO ~= "B721" or (AIRCRAFT_FILENAME or ""):lower() ~= "727-100.acf"
    or not (AIRCRAFT_PATH or ""):lower():gsub("\\","/"):gsub("/+$",""):match("/_fjs_727_series_pro_100_v3%.31$") then return end
local home = AIRCRAFT_PATH
local f = "FJS/727/autopilot/"
local ap = "sim/cockpit2/autopilot/"
local function ok()
    return PLANE_ICAO == "B721" and AIRCRAFT_PATH == home and get("sim/time/is_in_replay") == 0
end
local target, timeout
local function pitch_select(pos)
    target,timeout = pos, get("sim/time/total_flight_time_sec") + 1.4
end
function fjs721_xp12_step_mode()
    if target == nil then return end
    if not ok() or get("sim/time/total_flight_time_sec") > timeout or get(ap.."servos_on") ~= 1 then target=nil return end
    if get("sim/time/paused") ~= 0 then return end
    local pos = get(f.."PitchSelectKnobSet")
    if math.abs(target-pos)<0.25 then target=nil return end
    if math.abs(get(f.."PitchSelectKnob")-pos) > 0.15 then return end
    command_once(f..(target>pos and "PitchSelectRight" or "PitchSelectLeft"))
end
function fjs721_xp12_mode(which)
    if not ok() or get("sim/time/paused") ~= 0 then return end
    if which=="speed_sync" or which=="speed_up" or which=="speed_down" then
        -- In IAS the FJS system follows the simulator speed bug, even after re-engagement.
        -- Leave the pilot's Mach selection and glide slope alone.
        if get(ap.."airspeed_is_mach")~=0 or get(f.."glideslope_status")==2 then return end
        local v = get(ap.."airspeed_dial_kts_mach")
        if which=="speed_sync" then
            v = get("sim/cockpit2/gauges/indicators/airspeed_kts_pilot")
        else
            v = v + (which=="speed_up" and 5 or -5)
        end
        if v>=80 and v<=400 then set(ap.."airspeed_dial_kts_mach",math.floor(v+0.5)) end
        return
    end
    if which=="sync" then
        set(ap.."heading_dial_deg_mag_pilot",get("sim/flightmodel/position/mag_psi") % 360)
        return
    end
    if get(ap.."servos_on") ~= 1 then return end
    if which=="hdg" then
        if get(f.."NavSelectKnobSet")==0 and math.abs(get(f.."AnunHDG"))<0.05 and get(ap.."heading_mode")~=1 then
            command_once(f.."HeadingModeEngage")
        end
    elseif which=="auto_gs" then
        if get(f.."NavSelectKnobSet")==0 and get(f.."AnunHDG")>1.5 and get(f.."glideslope_status")==0 then
            command_once(f.."NavSelectRight")
        end
    elseif which=="arm" then
        if get(f.."AP_alt_hold_status")==0 and math.abs(get(f.."AnunAltSelect"))<0.05 and get(f.."glideslope_status")~=2 then
            command_once(f.."altitude_arm")
        end
    elseif type(which)=="number" and get(f.."glideslope_status")~=2 then
        pitch_select(which)
    end
end
do_every_frame("fjs721_xp12_step_mode()")
local function bind(name,desc,code)
    create_command("FJS721/AP/"..name, "727-100 | "..desc,"fjs721_xp12_mode("..code..")","","")
end
bind("sync","Sync captain heading bug to current magnetic heading","'sync'")
bind("hdg","Select HDG in MAN without toggling it off","'hdg'")
bind("auto_gs","Select AUTO G/S from MAN with HDG SEL engaged","'auto_gs'")
bind("arm","Arm FJS altitude capture once at the selected altitude","'arm'")
bind("pitch","Set pitch selector to PITCH","0")
bind("vs","Set pitch selector to V/S","1")
bind("ias","Set pitch selector to IAS","-1")
bind("mach","Set pitch selector to MACH","-2")
bind("speed_sync","Set IAS bug to current airspeed (knots only)","'speed_sync'")
bind("speed_up","Increase IAS bug by 5 kt (knots only)","'speed_up'")
bind("speed_down","Decrease IAS bug by 5 kt (knots only)","'speed_down'")
logMsg("[FJS721 XP12] FJS autopilot mode commands ready.")
