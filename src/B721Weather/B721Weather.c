/* B721 Weather -- original adapter for X-Plane 12.4.4 and standalone OpenWXR.
 * MIT license. The aircraft, X-Plane SDK and OpenWXR are not included.
 * Build for Win64. No writes to simulator controls, aircraft or weather.
 */
#include <windows.h>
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
#define W 44
#define H 30
#define N (W*H)
#define RADIUS (378.0 * .93)
#define HALF_WIDTH (256.0/RADIUS)

typedef struct {
    XPLMDataRef lat, lon, alt, hdg, pass, power, sys, range, tilt, mode, fail, paused, replay, gain, brt;
} Inputs;
static Inputs dr;
static int registered;
static XPLMPluginID radar;
static double scan_ms;
static float warm;
static int running, ready, active, next_sample, dim, sweeps, renders;
static double nm, tilt, lat, lon, alt, heading, anchor_lat, anchor_lon, anchor_hdg, anchor_alt;
static double dx,dy,ca,sa;
static float samples[N];
static LARGE_INTEGER freq;
static int is_b721(void) {
    char file[256]={0}, path[512]={0};
    XPLMGetNthAircraftModel(0,file,path);
    for(char *p=path; *p; ++p) if(*p=='\\') *p='/';
    return !_stricmp(file,"727-100.acf") && strstr(path,"/_FJS_727_Series_Pro_100_V3.31/")!=NULL;
}
static int locate(void) {
    radar=XPLMFindPluginBySignature("skiselkov.openwxr");
    if(!is_b721() || radar==XPLM_NO_PLUGIN_ID || !XPLMIsPluginEnabled(radar)) return 0;
#define FIND(field,name) if(!(dr.field=XPLMFindDataRef(name))) return 0
    FIND(lat,"sim/flightmodel/position/latitude");
    FIND(lon,"sim/flightmodel/position/longitude");
    FIND(alt,"sim/flightmodel/position/elevation");
    FIND(hdg,"sim/flightmodel/position/true_psi");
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
static int transmitting(void) {
    return XPLMIsPluginEnabled(radar) && number(dr.power)>0.5f && number(dr.sys)>0.5f &&
        number(dr.mode)<0.5f && XPLMGetDatai(dr.fail)!=6 && !XPLMGetDatai(dr.replay);
}
static void reset(void) {
    active=0; next_sample=0; sweeps=0; scan_ms=0;
    memset(samples,0,sizeof(samples));
}
static double wrap(double a) {return a - 360.0*floor((a+180.0)/360.0);}
static void transform(void) {
    double east=wrap(lon-anchor_lon)*60.0*cos(anchor_lat*RAD);
    double north=(lat-anchor_lat)*60.0;
    double a=anchor_hdg*RAD;
    dx=(east*cos(a)-north*sin(a))/nm;
    dy=(east*sin(a)+north*cos(a))/nm;
    ca=cos((heading-anchor_hdg)*RAD);
    sa=sin((heading-anchor_hdg)*RAD);
}
/* Cache in a heading-aligned local grid. Translate/rotate it beneath
 * the airplane between scans. Screen origin is at bottom center. */
static void sample_cell(int cell) {
    double x=((cell%W+0.5)/W-0.5)*(2.0*HALF_WIDTH);
    double y=(cell/W+0.5)/H;
    double dist=hypot(x,y)*nm;
    double bearing=anchor_hdg*RAD+atan2(x,y);
    double p=anchor_lat*RAD, arc=dist*RAD/60;
    double q=asin(sin(p)*cos(arc)+cos(p)*sin(arc)*cos(bearing));
    double l=anchor_lon+atan2(sin(bearing)*sin(arc)*cos(p),cos(arc)-sin(p)*sin(q))/RAD;
    double slant=hypot(x-dx,y-dy)*nm*NM;
    /* Central ray with an effective Earth radius of 4/3 R. */
    double z=alt+slant*tan(tilt*RAD)+slant*slant/16990000.0;
    if(hypot(x,y)>1.04 || z<0 || z>19000) { samples[cell]=0; return; }
    XPLMWeatherInfo_t obs={0};
    obs.structSize=sizeof(obs);
    /* The return code indicates availability of local METAR detail.
     * Both return codes provide simulated conditions. */
    XPLMGetWeatherAtLocation(q/RAD,wrap(l),z,&obs);
    float pcp=obs.precip_rate_alt;
    samples[cell]=(pcp>0 && isfinite(pcp))?fminf(1,pcp):0;
}
static float lookup(double x,double y){
    double a=((x*ca+y*sa+dx)*0.5/HALF_WIDTH+0.5)*W-0.5;
    double b=(y*ca-x*sa+dy)*H-0.5;
    if(a<-.5 || b<-.5 || a>W-.5 || b>H-.5) return 0;
    a=fmin(W-1.001,fmax(0,a)); b=fmin(H-1.001,fmax(0,b));
    int i=(int)a+W*(int)b;
    float u=(float)(a-(int)a),v=(float)(b-(int)b);
    return (1-v)*((1-u)*samples[i]+u*samples[i+1])+v*((1-u)*samples[i+W]+u*samples[i+W+1]);
}
static void reproject(void) {
    float shifted[N];
    for(int j=0;j<N;j++)
        shifted[j]=lookup(((j%W+0.5)/W-0.5)*2*HALF_WIDTH,(j/W+0.5)/H);
    memcpy(samples,shifted,sizeof(samples));
}
/* Quantize local precipitation for display only. No dBZ calibration. */
static unsigned char bins[176][256];
static float brightness;
static void rasterize(void) {
    float gain=number(dr.gain);
    gain=gain<=0?1:0.5f+fminf(1,gain);
    brightness=fminf(1,number(dr.brt)/0.85f);
    for(int row=0;row<176;row++){
        double y=(2*row+1)/RADIUS;
        for(int col=0;col<256;col++){
            double x=(2*col-255)/RADIUS;
            float p=x*x+y*y>1?0:lookup(x,y)*gain;
            bins[row][col]=p<.025f?0:p<.20f?1:p<.45f?2:p<.75f?3:p<1.15f?4:5;
        }
    }
}
static int draw(XPLMDrawingPhase phase,int before,void *ctx) {
    if(!running || !ready || !active || XPLMGetDatai(dr.pass)!=2 ||
       brightness<=0 || range_index()!=dim || !transmitting()) return 1;
    ++renders;
    const float rgb[][3]={{0,0,0},{.03f,.42f,.04f},{.20f,.80f,.08f},
                         {.97f,.82f,.01f},{.91f,.05f,.01f},{.83f,.08f,.56f}};
    /* Draw behind the original scan, markings and terrain. The WX
     * no-return color in OpenWXR.cfg must have a transparent alpha. */
    XPLMSetGraphicsState(0,0,0,0,0,0,0);
    glPushAttrib(GL_CURRENT_BIT|GL_ENABLE_BIT);
    glDisable(GL_CULL_FACE);
    glBegin(GL_QUADS);
    for(int row=0;row<176;row++){
        for(int col=0;col<256;){
            int i=col,level=bins[row][col++];
            while(col<256 && bins[row][col]==level) col++;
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
    if(ready && !XPLMIsPluginEnabled(radar)){ready=0;warm=0;reset();}
    if(!ready && !(ready=locate())) return 2.0f;
    if(!registered && !(registered=XPLMRegisterDrawCallback(draw,xplm_Phase_Gauges,1,NULL))) return 2;
    if(number(dr.power)<=.5f || number(dr.sys)<=.5f) {
        warm=0;reset();return .25f;
    }
    if(XPLMGetDatai(dr.paused)) return .25f;
    warm+=fminf(elapsed,.5f);
    if(warm<10) return .2f;
    int r=range_index();
    if(!r || !transmitting()) {reset();return 0.35f;}
    const double scales[]={0,4,10,20,40,80,160};
    lat=XPLMGetDatad(dr.lat); lon=XPLMGetDatad(dr.lon);
    heading=XPLMGetDataf(dr.hdg); alt=XPLMGetDatad(dr.alt);
    double t=number(dr.tilt);
    if(!isfinite(lat+lon+heading+alt+t) || fabs(lat)>90 || fabs(t)>16){reset();return 0.5f;}
    if(active) transform();
    int clear=!active || r!=dim || fabs(t-tilt)>.35 || fabs(alt-anchor_alt)>550 ||
              hypot(dx,dy)>.45 || ca<.5;
    if(clear || hypot(dx,dy)>.09 || ca<.985) {
        if(clear) reset(); else reproject();
        active=1; dim=r; nm=scales[r]; tilt=t;
        anchor_lat=lat; anchor_lon=lon; anchor_hdg=heading; anchor_alt=alt;
        transform();
    }
    LARGE_INTEGER a,b; QueryPerformanceCounter(&a);
    for(int i=0;i<18;i++){
        /* Co-prime stride distributes the first samples over the sector. */
        sample_cell((next_sample*173)%N);
        if(++next_sample==N){
            next_sample=0; sweeps++;
            if(sweeps==1) {
                int hits=0; float peak=0;
                for(int j=0;j<N;j++){if(samples[j]>0.01f) hits++;peak=fmaxf(peak,samples[j]);}
                char buf[192];
                snprintf(buf,sizeof(buf),"[B721Weather] Range %.0f NM tilt %.1f: %d/%d wet samples, peak %.3f, lit passes %d, prior sampling batches %.1f ms.\n",nm,tilt,hits,N,peak,renders,scan_ms);
                XPLMDebugString(buf);
            }
        }
        QueryPerformanceCounter(&b);
        if((b.QuadPart-a.QuadPart)*1000.0>2.0*freq.QuadPart) break;
    }
    if(!sweeps) scan_ms+=(b.QuadPart-a.QuadPart)*1000.0/freq.QuadPart;
    rasterize();
    return .065f;
}
PLUGIN_API int XPluginEnable(void) {
    if(running) return 1;
    int ver=0,sdk=0;XPLMHostApplicationID host;
    XPLMGetVersions(&ver,&sdk,&host);
    if(ver<12440 || !QueryPerformanceFrequency(&freq)) return 0;
    ready=renders=0;reset();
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
    ready=0; reset();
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
        ready=0;warm=0;reset();
    }
}
