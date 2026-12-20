-- 727-100 XP12: add an angular error term to the legacy needles.
-- No writes to simulator or SASL values. If this file is absent the original
-- needle animations remain in place, with zero correction.
if PLANE_ICAO ~= "B721" or (AIRCRAFT_FILENAME or ""):lower() ~= "727-100.acf" or
    not (AIRCRAFT_PATH or ""):lower():gsub("\\","/"):gsub("/+$",""):match("/_fjs_727_series_pro_100_v3%.31$") then return end
local home=AIRCRAFT_PATH
local name="FJS721/xp12/"
local ffdelta,ffread={},{}
for i=1,3 do
    ffdelta[i]=create_dataref_table(name.."ff_angle_"..i,"Float")
    ffread[i]=create_dataref_table(name.."ff_pph_"..i,"Float")
end
local fuel=dataref_table("sim/flightmodel/engine/ENGN_FF_")
local running=dataref_table("sim/flightmodel2/engines/engine_is_burning_fuel")
local function angle(x)
    if x<=500 then return -.022*x end
    if x<=1000 then return -11-.048*(x-500) end
    if x<=6000 then return -35-.047*(x-1000) end
    return -270-56*(x-6000)/6000
end
local avg={}
function fjs721_xp12_gauges()
    if AIRCRAFT_PATH~=home or PLANE_ICAO~="B721" then return end
    local active=get("sim/time/is_in_replay")==0
    if get("sim/time/paused")~=0 and active then return end
    local dt=math.max(0,math.min(.25,get("sim/operation/misc/frame_rate_period") or .02))
    for i=1,3 do
        local old=get("FJS/727/Eng/FF"..i.."Needle")
        local v=fuel[i-1]*3600/0.45359237
        local out=old
        if active and old>10 and running[i-1]==1 and v>0 and v<20000 then
            local k=1-math.exp(-dt/.20)
            avg[i]=(avg[i] or v)*(1-k)+v*k
            -- Only the low range of the original gauge has a non-linear bias.
            local w=math.max(0,math.min(1,(1350-avg[i])/350))
            out=old+(avg[i]-old)*w
        else
            avg[i]=nil
        end
        ffdelta[i][0]=angle(out)-angle(old)
        ffread[i][0]=out
    end
end
do_every_frame("fjs721_xp12_gauges()")
logMsg("[FJS721 XP12] Low-range fuel indication enabled.")

