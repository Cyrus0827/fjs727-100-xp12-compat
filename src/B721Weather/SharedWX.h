/* B721 Weather, MIT. Optional OpenWXR v0.2 single-scan adapter.
 * ABI for Windows x64 only. The dispatch indices and field layouts refer to
 * skiselkov/OpenWXR 1a446e8 api/openwxr/{xplane_api,wxr_intf}.h and
 * src/atmo.h. No plugin internals are patched. We own only our WX instance.
 */
#include <stdint.h>
#include <stddef.h>

typedef struct { double x,y; } Pair;
typedef struct { double x,y,z; } Triple;
typedef struct {
    size_t count;
    double meters[32];
    unsigned lines, samples;
    Pair beam;
    int display;
    double seconds, degrees, vertical, park;
    Pair smear;
} Geometry;
typedef struct {double low,high; uint32_t rgba;} Level;
typedef struct {
    Triple position;
    int vertical;
    double az;
    Pair direction, beam;
    double power, range, limit;
    int count;
    double *intensity, *doppler;
} Ray;
typedef struct { void (*range)(double); void (*sample)(Ray *); } Atmosphere;
typedef struct {
    void *(*create)(const Geometry *,const Atmosphere *);
    void (*destroy)(void *);
    void (*pose)(void *,Triple,Triple);
    void (*scale)(void *,unsigned);
    void *reserved4[2];
    double (*azimuth)(const void *);
    void (*tilt)(void *,double);
    void *reserved8;
    void (*gain)(void *,double);
    void *reserved10[5];
    void (*standby)(void *,int);
    void *reserved16;
    void (*paint)(void *,Pair,Pair);
    void (*clear)(void *);
    void *reserved19[2];
    void (*palette)(void *,const Level *,size_t);
    void *reserved22;
    void (*brightness)(void *,double);
} RadarAPI;
_Static_assert(offsetof(RadarAPI,paint)==136 && offsetof(Ray,intensity)==104
    && offsetof(Geometry,seconds)==296,"Unexpected OpenWXR ABI");

static Geometry geometry={
    .count=7, .meters={4*NM,4*NM,10*NM,20*NM,40*NM,80*NM,160*NM},
    .lines=128, .samples=128, .beam={6,6}, .seconds=6, .degrees=180,
    .smear={1,0}
};
static const Level levels[]={
    {.84,2,0xff9d38df},{.63,.84,0xff1820f4},{.42,.63,0xff0ad9fe},
    {.315,.42,0xff35bf42},{0,.315,0}
};
static const RadarAPI *api;
static void *unit;
static int shared, scanning, direction, index_pending, next_gate, map_only;
static XPLMPluginID terrain;
static double last_az, clock_s, change_time;
typedef struct {
    Profile data;
    double time;
} Slice;
static Slice bank[SECTORS+1];
static Profile pending;
static SRWLOCK weather_lock=SRWLOCK_INIT;
static struct {
    double range, gain, az, age, max_error;
    int rays, ready, wet, last, step, gaps, reversals, checks;
} info;

/* This callback runs on OpenWXR's worker thread, immediately before its
 * terrain probe for this very same azimuth. No XPLM, file or GL calls.
 * Copy two completed profiles under a short lock. No partially written
 * weather data may reach a ray. */
static void atmosphere_sample(Ray *ray) {
    if(!ray || !ray->intensity || !ray->doppler || ray->count!=128) return;
    memset(ray->intensity,0,128*sizeof(double));
    memset(ray->doppler,0,128*sizeof(double));
    if(ray->vertical || !isfinite(ray->az) || map_only) return;
    double col=fmin(SECTORS-.00001,fmax(0,(ray->az+90)*SECTORS/180));
    int k=(int)col;
    double fraction=col-k;
    AcquireSRWLockShared(&weather_lock);
    Slice l=bank[k],r=bank[k+1];
    double range=info.range,gain=info.gain,time=info.age;
    ReleaseSRWLockShared(&weather_lock);
    if(range<=0 || fabs(ray->range-range)>1 || gain<.1) return;
    int left=l.time>0 && time-l.time<2, right=r.time>0 && time-r.time<2;
    int wet=0;
    if(left || right){
        if(!left) fraction=1;
        if(!right) fraction=0;
        for(int j=0;j<128;j++){
            float g=(float)fmin(GATES-1.001,fmax(0,(j+.5)*GATES/128-.5));
            double a=echo(&l.data,g),b=echo(&r.data,g);
            double precip=(a+fraction*(b-a))*gain;
            if(precip<.025) continue;
            /* Match the four weather bands to OpenWXR's normalized energy
             * scale. The radar combines this with ground return, applies
             * gain and writes one texture row for both. Not calibrated dBZ. */
            double strength=precip<.30?.36:precip<.55?.50:precip<.90?.70:.90;
            ray->intensity[j]=strength*.04*(range/128000.0)/gain;
            wet=1;
        }
    }
    /* v0.2's getter returns the position of this worker's antenna. Read
     * it within the probe, never compare samples from two separate frames.
     * Roll can project the beam azimuth away from the mechanical angle. */
    double mechanical=api->azimuth(unit);
    AcquireSRWLockExclusive(&weather_lock);
    if(info.range==range){
        int n=(int)lround((mechanical/180+.5)*128);
        info.max_error=fmax(info.max_error,fabs(mechanical-ray->az));
        info.checks++;
        int d=n-info.last;
        if(info.rays>1 && abs(d)==1 && info.step && d!=info.step) info.reversals++;
        if(info.rays && abs(d)>1) info.gaps++;
        if(info.rays && d) info.step=d;
        info.last=n;
        info.az=ray->az;
        info.rays++; info.ready+=left||right; info.wet+=wet;
    }
    ReleaseSRWLockExclusive(&weather_lock);
}
static void ignore_range(double meters) { (void)meters; }
static const Atmosphere wx_atmo={ignore_range,atmosphere_sample};

/* Explicit opt-in for the matched v0.2 installation. Other installations
 * keep the independent overlay. Never guess the ABI of an unknown radar. */
static int sync_enabled(void) {
    char filename[256]={0},path[1024]={0};
    XPLMGetNthAircraftModel(0,filename,path);
    for(char *p=path;*p;p++) if(*p=='\\') *p='/';
    char *slash=strrchr(path,'/');
    if(!slash || slash-path>900) return 0;
    strcpy(slash+1,"plugins/OpenWXR/win_x64/OpenWXR.xpl");
    WIN32_FILE_ATTRIBUTE_DATA attrs;
    if(!GetFileAttributesExA(path,GetFileExInfoStandard,&attrs) ||
       attrs.nFileSizeHigh || attrs.nFileSizeLow!=10434733) return 0;
    strcpy(slash+1,"plugins/OpenWXR/OpenWXR.cfg");
    FILE *file=fopen(path,"rb");
    if(!file) return 0;
    char line[256];int opt=0,mask=0;
    while(fgets(line,sizeof(line),file)){
        int mode,slot;unsigned color;
        if(strstr(line,"# B721Weather shared WX-MAP 1a446e8")) opt=1;
        if(sscanf(line,"mode/%d/colors/%d/rgba = %x",&mode,&slot,&color)==3 &&
           mode>=0 && mode<=1 && slot>=0 && slot<=4 && color==0)
            mask|=1<<(mode*5+slot);
    }
    fclose(file);
    return opt && mask==1023;
}
static void sync_park(void) {
    if(unit && scanning) api->standby(unit,1);
    scanning=0;
}
static void sync_close(void) {
    if(unit){
        sync_park();
        api->destroy(unit);
        unit=NULL;
    }
    api=NULL; shared=0;
}
static void sync_start(void) {
    if(!sync_enabled()) return;
    terrain=XPLMFindPluginBySignature("skiselkov.opengpws");
    if(terrain==XPLM_NO_PLUGIN_ID || !XPLMIsPluginEnabled(terrain)) return;
    XPLMSendMessageToPlugin(radar,0x20001,(void *)&api);
    if(!api || !api->create || !api->azimuth || !api->paint || !api->palette) return;
    shared=1;
    XPLMDebugString("[B721Weather] Shared WX configured for OpenWXR v0.2.\n");
}

/* Follow the actual antenna, keeping a few samples ahead so a missed
 * frame does not stall the worker. Only the simulator thread queries XP. */
static int wanted_profile(double col) {
    int base=(int)floor(col);
    /* A parked antenna can depart in either direction, including after
     * range changes. Prime both sides before releasing standby. */
    if(scanning==1) {
        int mid=SECTORS/2;
        for(int i=0;i<=4;i++){
            if(bank[mid+i].time==0) return mid+i;
            if(bank[mid-i].time==0) return mid-i;
        }
        return -1;
    }
    int nearest=direction>0?base:base+1;
    for(int n=0;n<6;n++){
        int i=nearest+n*direction;
        if(i<0) i=-i;
        if(i>SECTORS) i=2*SECTORS-i;
        if(bank[i].time<=0 || clock_s-bank[i].time>.95) return i;
    }
    return -1;
}
static void prefetch(double az) {
    double col=fmin(SECTORS-.00001,fmax(0,(az+90)*SECTORS/180));
    LARGE_INTEGER a,b;
    QueryPerformanceCounter(&a);
    for(int n=0;n<32;n++){
        if(!next_gate){
            index_pending=wanted_profile(col);
            if(index_pending<0) break;
            pending.phi=lat*RAD; pending.lambda=lon;
            pending.height=alt; pending.slope=tan(tilt*RAD);
            pending.bearing=(heading-90.0+180.0*index_pending/SECTORS)*RAD;
        }
        read_gate(&pending,next_gate);
        if(++next_gate==GATES){
            AcquireSRWLockExclusive(&weather_lock);
            bank[index_pending].data=pending;
            bank[index_pending].time=clock_s;
            ReleaseSRWLockExclusive(&weather_lock);
            next_gate=0;
        }
        QueryPerformanceCounter(&b);
        if((b.QuadPart-a.QuadPart)*1000.0>2.5*freq.QuadPart) break;
    }
}
static void sync_tick(void) {
    static int reported;
    if(!XPLMIsPluginEnabled(terrain)){sync_park();return;}
    if(!unit){
        memset(&info,0,sizeof(info));
        unit=api->create(&geometry,&wx_atmo);
        if(!unit) return;
        api->standby(unit,1);
        api->palette(unit,levels,sizeof(levels)/sizeof(*levels));
    }
    double pitch=XPLMGetDataf(dr.pitch), roll=XPLMGetDataf(dr.roll);
    if(!isfinite(pitch+roll) || fabs(lat)>78.9 || fabs(lon)>180){sync_park();return;}
    api->pose(unit,(Triple){lat,lon,alt},(Triple){pitch,heading,roll});
    api->tilt(unit,tilt);
    float g=number(dr.gain);
    double gain=g<=0?1:.5+fmin(1,g);
    api->gain(unit,gain);
    brightness=number(dr.brt);
    api->brightness(unit,brightness/.75);
    LARGE_INTEGER now; QueryPerformanceCounter(&now);
    clock_s=now.QuadPart/(double)freq.QuadPart;
    if(!scanning){
        /* Park joins the worker before a mode change. MAP uses the
         * 30-degree vertical beam from the B721 config, with zero rain. */
        map_only=number(dr.mode)>=.5f;
        geometry.beam.y=map_only?30:6;
        api->scale(unit,dim);
        memset(bank,0,sizeof(bank)); memset(&info,0,sizeof(info));
        info.range=geometry.meters[dim];
        last_az=api->azimuth(unit);
        direction=last_az>0?-1:1;
        next_gate=reported=0;
        change_time=clock_s;
        scanning=1;
    }
    double az=api->azimuth(unit);
    if(az>last_az) direction=1;
    if(az<last_az) direction=-1;
    last_az=az;
    if(!map_only) prefetch(az);
    AcquireSRWLockExclusive(&weather_lock);
    info.gain=gain; info.age=clock_s;
    int rays=info.rays,hits=info.wet,count=info.ready,skips=info.gaps,turns=info.reversals;
    double error=info.max_error;
    int checks=info.checks;
    ReleaseSRWLockExclusive(&weather_lock);
    if(scanning==1 && (map_only || bank[SECTORS/2-4].time>0) &&
       clock_s-change_time>.20){
        api->standby(unit,0);
        scanning=2;
    }
    if(!map_only && rays>=128*(reported+1) && reported<4){
        char str[256];
        snprintf(str,sizeof(str),"[B721Weather] Shared %.0f NM: %d rays, %d ready, %d wet, %d gaps, %d reversals, %d checks, max azimuth delta %.5f deg.\n",
                 nm,rays,count,hits,skips,turns,checks,error);
        XPLMDebugString(str); reported++;
    }
}
