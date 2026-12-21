/* B721 Weather -- original adapter for X-Plane 12.4.4 and standalone OpenWXR.
 * MIT license. The aircraft, X-Plane SDK and OpenWXR are not included.
 * Build for Win64. No writes to simulator controls, aircraft or weather.
 */
#include <windows.h>
#include <stdlib.h>
#include <GL/gl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <XPLMPlugin.h>
#include <XPLMDisplay.h>
#include <XPLMProcessing.h>
#include <XPLMGraphics.h>
#include <XPLMWeather.h>
#include <XPLMUtilities.h>
#include <XPLMPlanes.h>
#include <XPLMDataAccess.h>

#define RAD (0.017453292519943295)
#define NM 1852.0
/* One horizontal traverse takes six seconds in the B721 WX configuration.
 * Acquire range profiles in antenna order. Interpolate eight display
 * radials between profiles, keeping older returns until the beam revisits. */
#define SECTORS 48
#define GATES 32
#define SUB 8
#define RAYS (SECTORS*SUB)
#define SEC_PER_PASS 6.0
#define RADIUS (378.0 * .93)
#define ROWS 176
#define COLS 256
typedef struct {
    XPLMDataRef lat, lon, alt, hdg, pass, power, sys, range, tilt, mode, fail, paused, replay, gain, brt, pitch, roll;
} Inputs;
static Inputs dr;
static int registered, running, ready, active, dim, renders;
static XPLMPluginID radar;
static float warm, brightness;
static double nm, tilt, lat, lon, alt, heading;
static LARGE_INTEGER freq;
/* Each screen pixel belongs to exactly one azimuth. */
typedef struct { int next; float gate; } Pixel;
static Pixel pixels[ROWS*COLS];
static int first[RAYS];
static unsigned char bins[ROWS*COLS];
typedef struct {
    double phi, lambda, bearing, height, slope;
    float echo[GATES];
} Profile;
static Profile cache[4];
static int profile_no, gate_no, painted, pass_no;
static double elapsed_steps, pass_elapsed;
static void init_pixels(void) {
    for(int i=0;i<RAYS;i++) first[i]=-1;
    for(int i=0;i<ROWS*COLS;i++){
        double x=2*(i%COLS)-255, y=2*(i/COLS)+1;
        double r=hypot(x,y)/RADIUS;
        if(r>1) continue;
        int ray=(int)((atan2(x,y)/RAD+90.0)*RAYS/180.0);
        if(ray<0 || ray>=RAYS) continue;
        pixels[i].gate=(float)fmin(GATES-1.001,fmax(0,r*GATES-.5));
        pixels[i].next=first[ray]; first[ray]=i;
    }
}
static int is_b721(void) {
    char file[256]={0}, path[512]={0};
    XPLMGetNthAircraftModel(0,file,path);
    for(char *p=path; *p; ++p) if(*p=='\\') *p='/';
    return !_stricmp(file,"727-100.acf") && strstr(path,"/_FJS_727_Series_Pro_100_V3.31/")!=NULL;
}
static void sync_start(void);
static void sync_park(void);
static int locate(void) {
    radar=XPLMFindPluginBySignature("skiselkov.openwxr");
    if(!is_b721() || radar==XPLM_NO_PLUGIN_ID || !XPLMIsPluginEnabled(radar)) return 0;
#define FIND(field,name) if(!(dr.field=XPLMFindDataRef(name))) return 0
    FIND(lat,"sim/flightmodel/position/latitude");
    FIND(lon,"sim/flightmodel/position/longitude");
    FIND(alt,"sim/flightmodel/position/elevation");
    FIND(hdg,"sim/flightmodel/position/true_psi");
    FIND(pitch,"sim/flightmodel/position/theta");
    FIND(roll,"sim/flightmodel/position/phi");
    FIND(pass,"sim/graphics/view/panel_render_type");
    FIND(power,"FJS/727/Elec/pow");
    FIND(sys,"FJS/727/wx/WXSysSwitch");
    FIND(range,"FJS/727/wx/WX_MapRange");
    FIND(tilt,"FJS/727/wx/TiltKnob");
    FIND(mode,"FJS/727/wx/WX_or_MAP");
    FIND(gain,"FJS/727/wx/WXGainKnob");
    FIND(brt,"FJS/727/wx/BrtKnob");
    FIND(fail,"sim/operation/failures/rel_wxr_radar");
    FIND(paused,"sim/time/paused");
    FIND(replay,"sim/time/is_in_replay");
#undef FIND
    sync_start();
    XPLMDebugString("[B721Weather] Aircraft and OpenWXR controls ready.\n");
    return 1;
}
static float number(XPLMDataRef r) {
    return (XPLMGetDataRefTypes(r)&xplmType_Float) ? XPLMGetDataf(r):(float)XPLMGetDatai(r);
}
static int range_index(void) {
    int v=(int)floorf(number(dr.range)+0.5f);
    return v>=1 && v<=6?v:0;
}
static int shared_mode(void);
static int transmitting(void) {
    return XPLMIsPluginEnabled(radar) && number(dr.power)>0.5f && number(dr.sys)>0.5f &&
        (shared_mode() || number(dr.mode)<0.5f) && XPLMGetDatai(dr.fail)!=6 && !XPLMGetDatai(dr.replay);
}
static void reset(void) {
    sync_park();
    if(active) memset(bins,0,sizeof(bins));
    active=0;
    profile_no=gate_no=painted=pass_no=0;
    elapsed_steps=pass_elapsed=0;
}
static double wrap(double a) {return a - 360.0*floor((a+180.0)/360.0);}
static void read_gate(Profile *p,int gate) {
    double d=(gate+.5)*nm/GATES, m=d*NM;
    double z=p->height+m*p->slope+m*m/16990000.0;
    float rain=0;
    if(z>=0 && z<=19000){
        double arc=d*RAD/60;
        double s=sin(p->phi)*cos(arc)+cos(p->phi)*sin(arc)*cos(p->bearing);
        double q=asin(fmin(1,fmax(-1,s)));
        double l=p->lambda+atan2(sin(p->bearing)*sin(arc)*cos(p->phi),
                                 cos(arc)-sin(p->phi)*sin(q))/RAD;
        XPLMWeatherInfo_t obs={0};
        obs.structSize=sizeof(obs);
        /* The return code indicates METAR availability, not rain. */
        XPLMGetWeatherAtLocation(q/RAD,wrap(l),z,&obs);
        if(isfinite(obs.precip_rate_alt)) rain=fminf(1,fmaxf(0,obs.precip_rate_alt));
    }
    p->echo[gate]=rain;
}
static void sample_gate(void) {
    Profile *p=&cache[profile_no%4];
    if(!gate_no){
        int k=profile_no%(2*SECTORS);
        if(k>SECTORS) k=2*SECTORS-k;
        p->phi=lat*RAD; p->lambda=lon;
        p->bearing=(heading-90.0+180.0*k/SECTORS)*RAD;
        p->height=alt; p->slope=tan(tilt*RAD);
    }
    read_gate(p,gate_no++);
    if(gate_no==GATES){gate_no=0; profile_no++;}
}
static float echo(const Profile *p,float gate){
    int i=(int)gate;
    return p->echo[i]+(gate-i)*(p->echo[i+1]-p->echo[i]);
}
#include "SharedWX.h"
static int shared_mode(void) { return shared; }
static void paint_ray(int step,float gain){
    int a=step/SUB;
    float f=(step%SUB+.5f)/SUB;
    int ray=step%(2*RAYS);
    if(ray>=RAYS) ray=2*RAYS-1-ray;
    for(int j=first[ray];j!=-1;j=pixels[j].next){
        float g=pixels[j].gate;
        float left=echo(&cache[a%4],g), right=echo(&cache[(a+1)%4],g);
        float p=(left+(right-left)*f)*gain;
        bins[j]=p<.025f?0:p<.20f?1:p<.45f?2:p<.75f?3:p<1.15f?4:5;
    }
}
static void sweep(double dt) {
    float gain=number(dr.gain);
    gain=gain<=0?1:0.5f+fminf(1,gain);
    brightness=fminf(1,number(dr.brt)/0.85f);
    pass_elapsed+=dt;
    /* Sample up to two steps ahead on the main thread. Never display a
     * partial profile or expose unswept cells, even after a frame stall. */
    LARGE_INTEGER a,b;
    QueryPerformanceCounter(&a);
    int end=painted/SUB+3;
    while(profile_no<end){
        sample_gate();
        QueryPerformanceCounter(&b);
        if((b.QuadPart-a.QuadPart)*1000.0>2.5*freq.QuadPart) break;
    }
    if(profile_no<2) return;
    elapsed_steps=fmin(elapsed_steps+dt*RAYS/SEC_PER_PASS,painted+SUB);
    while(painted<(int)elapsed_steps && painted/SUB+1<profile_no){
        paint_ray(painted++,gain);
        if(painted%RAYS==0){
            if(pass_no<2) {
                int hits=0;
                for(int j=0;j<ROWS*COLS;j++) hits+=bins[j]!=0;
                char buf[200];
                snprintf(buf,sizeof(buf),"[B721Weather] %.0f NM tilt %.1f %s: %.3f s, %d wet pixels, %d lit passes.\n",
                        nm,tilt,pass_no?"R to L":"L to R",pass_elapsed,hits,renders);
                XPLMDebugString(buf);
            }
            pass_no++; pass_elapsed=0;
        }
    }
}
static int draw(XPLMDrawingPhase phase,int before,void *ctx) {
    if(!running || !ready || !active || XPLMGetDatai(dr.pass)!=2 ||
       brightness<=0 || range_index()!=dim || !transmitting()) return 1;
    ++renders;
    if(shared){
        if(unit && scanning==2 && map_only==(number(dr.mode)>=.5f))
            api->paint(unit,(Pair){266-RADIUS,577},(Pair){2*RADIUS,RADIUS});
        return 1;
    }
    const float rgb[][3]={{0,0,0},{.03f,.42f,.04f},{.20f,.80f,.08f},
                         {.97f,.82f,.01f},{.91f,.05f,.01f},{.83f,.08f,.56f}};
    /* Draw behind the original scan, markings and terrain. The WX
     * no-return color in OpenWXR.cfg must have a transparent alpha. */
    XPLMSetGraphicsState(0,0,0,0,0,0,0);
    glPushAttrib(GL_CURRENT_BIT|GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glBegin(GL_QUADS);
    for(int row=0;row<ROWS;row++){
        for(int col=0;col<COLS;){
            int i=col,level=bins[row*COLS+col++];
            while(col<COLS && bins[row*COLS+col]==level) col++;
            if(!level) continue;
            const float *c=rgb[level];
            glColor4f(c[0]*brightness,c[1]*brightness,c[2]*brightness,1);
            int l=10+2*i,r=10+2*col,b=577+2*row;
            glVertex2i(l,b);glVertex2i(l,b+2);glVertex2i(r,b+2);glVertex2i(r,b);
        }
    }
    glEnd(); glPopAttrib();
    return 1;
}
static float tick(float elapsed,float sim,int counter,void *ctx) {
    if(!running) return 0;
    if(ready && !XPLMIsPluginEnabled(radar)){ready=0;warm=0;reset();sync_close();}
    if(!ready && !(ready=locate())) return 2.0f;
    if(!registered && !(registered=XPLMRegisterDrawCallback(draw,xplm_Phase_Gauges,1,NULL))) return 2;
    if(number(dr.power)<=.5f || number(dr.sys)<=.5f) {
        warm=0;reset();return .25f;
    }
    if(XPLMGetDatai(dr.paused)) return -1.0f;
    warm+=fminf(elapsed,.5f);
    if(warm<10) return .2f;
    int r=range_index();
    if(!r || !transmitting()) {reset();return 0.35f;}
    const double scales[]={0,4,10,20,40,80,160};
    lat=XPLMGetDatad(dr.lat); lon=XPLMGetDatad(dr.lon);
    heading=XPLMGetDataf(dr.hdg); alt=XPLMGetDatad(dr.alt);
    double t=number(dr.tilt);
    if(!isfinite(lat+lon+heading+alt+t) || fabs(lat)>90 || fabs(t)>16){reset();return 0.5f;}
    double dt=fmin(.2,fmax(0,elapsed));
    if(!active || r!=dim || (shared && scanning && map_only!=(number(dr.mode)>=.5f))) {
        reset(); active=1; dim=r; nm=scales[r]; tilt=t;
        dt=0;
    }
    /* Slew the antenna. Only newly scanned returns see the new tilt. */
    tilt+=fmax(-5*dt,fmin(5*dt,t-tilt));
    if(shared) sync_tick(); else sweep(dt);
    return -1.0f;
}
PLUGIN_API int XPluginEnable(void) {
    if(running) return 1;
    int ver=0,sdk=0;XPLMHostApplicationID host;
    XPLMGetVersions(&ver,&sdk,&host);
    if(ver<12440 || !QueryPerformanceFrequency(&freq)) return 0;
    ready=renders=0;reset();init_pixels();
    warm=0;
    XPLMRegisterFlightLoopCallback(tick,0.25f,NULL);
    running=1;
    XPLMDebugString("[B721Weather] Enabled.\n");
    return 1;
}
PLUGIN_API void XPluginDisable(void) {
    if(!running) return;
    running=0;
    XPLMUnregisterFlightLoopCallback(tick,NULL);
    if(registered) XPLMUnregisterDrawCallback(draw,xplm_Phase_Gauges,1,NULL);
    registered=0;
    ready=0; reset(); sync_close();
    XPLMDebugString("[B721Weather] Disabled.\n");
}
PLUGIN_API int XPluginStart(char *name,char *signature,char *description) {
    strcpy(name,"B721 Weather");
    strcpy(signature,"org.fjs721.compat.weather");
    strcpy(description,"Show local X-Plane precipitation on the B721 standalone radar.");
    return 1;
}
PLUGIN_API void XPluginStop(void){ XPluginDisable(); }
PLUGIN_API void XPluginReceiveMessage(XPLMPluginID sender,int msg,void *param) {
    if(sender==XPLM_PLUGIN_XPLANE && msg==XPLM_MSG_PLANE_LOADED && param==NULL){
        ready=0;warm=0;reset();sync_close();
    }
}
