/* NGP 199408 pilot only. Ruffle polls SDL on its render thread. Borrow that
 * thread and window, not DRM from a second process. Closing returns from the
 * poll hook; there is no exec, relaunch, SIGSTOP or save-state trick here. */
#define _GNU_SOURCE
#include <SDL.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <limits.h>
#include <math.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
#include "motion.h"
static bool ui_en, saved_ui_en;
#include "locales.generated.h"

static void ui_present(SDL_Renderer *r);

/* Public SDL_ttf ABI; dArkOS provides the runtime but not its dev headers. */
typedef struct _TTF_Font TTF_Font;
extern int TTF_Init(void);
extern void TTF_Quit(void);
extern TTF_Font *TTF_OpenFont(const char *,int);
extern void TTF_CloseFont(TTF_Font *);
extern int TTF_SizeUTF8(TTF_Font *,const char *,int *,int *);
extern SDL_Surface *TTF_RenderUTF8_Blended(TTF_Font *,const char *,SDL_Color);

static float stick_deadzone=0.20f, stick_curve=1.0f, pointer_speed=1.0f;
static float saved_deadzone=0.20f, saved_curve=1.0f, saved_pointer_speed=1.0f;
static unsigned click_count;
static bool test_pressed[SDL_CONTROLLER_BUTTON_MAX];
static float test_x=320.0f,test_y=240.0f;
static Uint32 test_tick;
static float clampf(float v,float lo,float hi){return v<lo?lo:v>hi?hi:v;}
static int brightness=-1;
static struct { SDL_JoystickID joy; int x,y; bool wait_center; } raw_right;
/* Tiny parsers avoid glibc 2.38's C23 scanf symbol redirects; this module
 * must load on glibc 2.30 handheld images as well as newer distros. */
static bool jjf_parse_num(const char *s,int base,int *out){
    while(*s==' '||*s=='\t')s++;
    int sign=1;if(*s=='+'||*s=='-'){if(*s=='-')sign=-1;s++;}
    int any=0,val=0;
    for(;*s;s++){
        int d;if(*s>='0'&&*s<='9')d=*s-'0';else if(*s>='a'&&*s<='f')d=*s-'a'+10;else if(*s>='A'&&*s<='F')d=*s-'A'+10;else break;
        if(d>=base)break;any=1;if(val>1000000)return false;val=val*base+d;
    }
    if(!any)return false;
    while(*s==' '||*s=='\t'||*s=='\r'||*s=='\n')s++;
    if(*s)return false;*out=sign*val;return true;
}
static bool jjf_parse_line(const char *line,char *key,size_t kn,int *value){
    const char *eq=strchr(line,'=');if(!eq)return false;
    size_t len=(size_t)(eq-line);if(len==0||len>=kn)return false;
    memcpy(key,line,len);key[len]=0;
    return jjf_parse_num(eq+1,10,value);
}
static bool jjf_parse_comment(const char *line,const char *prefix,int base,int *value){
    size_t n=strlen(prefix);if(strncmp(line,prefix,n)!=0)return false;
    return jjf_parse_num(line+n,base,value);
}
static int (*poll_next)(SDL_Event *);
static SDL_AudioDeviceID audio;
SDL_AudioDeviceID SDL_OpenAudioDevice(const char *dev,int capture,const SDL_AudioSpec *want,SDL_AudioSpec *got,int flags){
    static SDL_AudioDeviceID (*open_next)(const char *,int,const SDL_AudioSpec *,SDL_AudioSpec *,int);
    if(!open_next) open_next=dlsym(RTLD_NEXT,"SDL_OpenAudioDevice");
    SDL_AudioDeviceID id=open_next(dev,capture,want,got,flags);
    if(!capture && id) audio=id;
    return id;
}

/* In the final game SDL row the engraved A uses RIGHTSHOULDER as its safe
 * RON slot. The other face slots are B/X/Y. Swap logical slots in events,
 * not the controller DB. Releases must follow the mapping used on press. */
/* Candidate only: use the independent Paddle1 slot provided by the source-built frontend. */
#ifdef NGP_FREE_KEYS
#ifdef NGP_SESSION_MOUSE
#include "session-mouse.h"
#include "menu-stick.h"
#define HOME_ROWS 11
enum { HOME_BIND=0, HOME_STICK=1, HOME_POINTER=2, HOME_BRIGHT=3, HOME_VOLUME=4, HOME_BACKUP=5, HOME_RESTORE=6, HOME_LANG=7, HOME_SAVE=8, HOME_RESUME=9, HOME_EXIT=10 };
/* Panel backlight: discover the actual /sys/class/backlight device. ArkOS,
 * ArkOS4Clone and ROCKNIX use different names/maxima; no root is needed when
 * udev makes the brightness node group-writable, otherwise the menu reports unavailable. */
static char bright_path[PATH_MAX]="/sys/class/backlight/backlight/brightness";
static int bright_max=255;
static int bright_ready=-1;
static void bright_discover(void){
 if(bright_ready>=0)return;
 bright_ready=0;
 const char *roots[]={"/sys/class/backlight","/sys/devices/virtual/backlight",NULL};
 for(int r=0;roots[r];r++){
  DIR *d=opendir(roots[r]);if(!d)continue;
  struct dirent *de;
  while((de=readdir(d))){
   if(de->d_name[0]=='.')continue;
   char dir[PATH_MAX],p[PATH_MAX];
   snprintf(dir,sizeof(dir),"%s/%s",roots[r],de->d_name);
   snprintf(p,sizeof(p),"%s/brightness",dir);
   if(access(p,W_OK)!=0)continue;
   int m=0;char mp[PATH_MAX];snprintf(mp,sizeof(mp),"%s/max_brightness",dir);
   FILE *mf=fopen(mp,"r");if(mf){char mb[32];if(fgets(mb,sizeof(mb),mf)){if(!jjf_parse_num(mb,10,&m))m=0;}else m=0;fclose(mf);}
   if(m<1||m>65535)m=255;
   snprintf(bright_path,sizeof(bright_path),"%s",p);bright_max=m;bright_ready=1;break;
  }
  closedir(d);if(bright_ready)break;
 }
}
static int bright_step(void){int s=bright_max/32;return s>0?s:1;}
static int bright_read(void){
 bright_discover();if(!bright_ready)return -1;
 FILE *f=fopen(bright_path,"r");int v=-1;
 if(f){char vb[32];if(fgets(vb,sizeof(vb),f)){if(!jjf_parse_num(vb,10,&v))v=-1;}else v=-1;fclose(f);}
 if(v<0)return -1;
 int mn=bright_max>4?2:1;if(v<mn)v=mn;if(v>bright_max)v=bright_max;return v;
}
static int bright_set(int v){
 bright_discover();if(!bright_ready)return -1;
 int mn=bright_max>4?2:1;if(v<mn)v=mn;if(v>bright_max)v=bright_max;
 FILE *f=fopen(bright_path,"w");if(!f)return -1;
 bool ok=fprintf(f,"%d\n",v)>0;if(fclose(f)!=0)ok=false;return ok?v:-1;
}
/* System volume through fixed amixer control names (no user input enters shell). */
static int volume=-1,osd_percent=-1,osd_from=0,osd_to=0;
static Uint32 osd_until,osd_start;
static char volume_ctrl[32]="";
static int vol_fd=-1,vol_pending=0,vol_before=-1;
static Uint32 vol_due;
static int amixer_read_ctrl(const char *ctrl,int *pct){
 char cmd[128];snprintf(cmd,sizeof(cmd),"amixer sget '%s' 2>/dev/null",ctrl);
 FILE *p=popen(cmd,"r");if(!p)return -1;
 char line[512];int value=-1;
 while(fgets(line,sizeof(line),p)){
  char *b=line;
  while((b=strchr(b,'['))){
   char *pc=strchr(b,'%');if(!pc){b++;continue;}
   int n=0;bool ok=true;
   for(char *q=b+1;q<pc;q++){if(*q<'0'||*q>'9'){ok=false;break;}n=n*10+(*q-'0');}
   if(ok && n>=0 && n<=100){value=n;break;}
   b++;
  }
  if(value>=0)break;
 }
 int rc=pclose(p);
 if(value<0 || !WIFEXITED(rc) || WEXITSTATUS(rc)!=0)return -1;
 *pct=value;return 0;
}
static int volume_read(void){
 static const char *names[]={"Master","Playback","Speaker","PCM","Headphone","Digital",NULL};
 int pct=-1;
 if(volume_ctrl[0] && amixer_read_ctrl(volume_ctrl,&pct)==0){volume=pct;return volume;}
 for(int i=0;names[i];i++){
  if(amixer_read_ctrl(names[i],&pct)==0){snprintf(volume_ctrl,sizeof(volume_ctrl),"%s",names[i]);volume=pct;return volume;}
 }
 volume=-1;return -1;
}
static int volume_set(int v){
 if(v<0)v=0;if(v>100)v=100;
 if(!volume_ctrl[0] && volume_read()<0)return -1;
 char cmd[160];snprintf(cmd,sizeof(cmd),"amixer sset '%s' %d%% >/dev/null 2>&1",volume_ctrl,v);
 FILE *p=popen(cmd,"r");if(!p)return -1;
 int rc=pclose(p);if(!WIFEXITED(rc)||WEXITSTATUS(rc)!=0)return -1;
 int got=-1;if(amixer_read_ctrl(volume_ctrl,&got)==0){volume=got;return got;}
 volume=v;return v;
}
static void volume_open_keys(void){
 DIR *d=opendir("/dev/input");if(!d)return;struct dirent *de;
 while((de=readdir(d))){
  if(strncmp(de->d_name,"event",5)!=0)continue;
  char sp[PATH_MAX],nm[128]="";
  snprintf(sp,sizeof(sp),"/sys/class/input/%s/device/name",de->d_name);
  FILE *f=fopen(sp,"r");if(f){if(!fgets(nm,sizeof(nm),f))nm[0]=0;fclose(f);}
  for(char *q=nm;*q;q++)if(*q=='\n'||*q=='\r')*q=0;
  if(!strstr(nm,"odroidgo3-keys") && !(strstr(nm,"keys") && !strstr(nm,"gamepad") && !strstr(nm,"joystick")))continue;
  char dp[64];snprintf(dp,sizeof(dp),"/dev/input/%s",de->d_name);
  vol_fd=open(dp,O_RDONLY|O_NONBLOCK);break;
 }
 closedir(d);
}
static void volume_poll_keys(void){
 if(vol_fd<0)volume_open_keys();if(vol_fd<0)return;
 unsigned char buf[24*16];ssize_t n;
 while((n=read(vol_fd,(char*)buf,sizeof(buf)))>0){
  for(ssize_t off=0;off+24<=n;off+=24){
   const unsigned char *b=buf+off;
   unsigned short type=(unsigned short)(b[16]|(b[17]<<8));
   unsigned short code=(unsigned short)(b[18]|(b[19]<<8));
   int value=(int)(b[20]|(b[21]<<8)|(b[22]<<16)|((unsigned)b[23]<<24));
   if(type==1 && value==1 && (code==114||code==115)){
    if(volume<0)volume_read();
    if(volume>=0){vol_before=volume;vol_pending=(code==115)?1:-1;vol_due=SDL_GetTicks()+90;}
   }
  }
 }
}
static void set_osd_volume(int pct){
 if(pct<0)pct=0;if(pct>100)pct=100;
 int prev=osd_percent>=0?osd_percent:pct;
 osd_from=prev;osd_to=pct;osd_percent=pct;
 osd_start=SDL_GetTicks();osd_until=osd_start+1600;
}
static void volume_tick(void){
 volume_poll_keys();
 if(vol_pending && SDL_TICKS_PASSED(SDL_GetTicks(),vol_due)){
  int now=-1;if(volume_ctrl[0] && amixer_read_ctrl(volume_ctrl,&now)!=0)now=-1;
  if(now<0)now=volume_read();
  int dir=vol_pending;vol_pending=0;
  if(now>=0 && now==vol_before){int got=volume_set(now+dir*5);if(got>=0)now=got;}
  if(now>=0){volume=now;set_osd_volume(now);}
 }
}
/* Volume OSD drawn on the game's GL swap (top-left coordinates below). */
typedef void (*gl_getiv_f)(unsigned,int*);
typedef void (*gl_getbv_f)(unsigned,unsigned char*);
typedef void (*gl_getfv_f)(unsigned,float*);
typedef void (*gl_bindfb_f)(unsigned,unsigned);
typedef void (*gl_uint_f)(unsigned);
typedef unsigned char (*gl_isen_f)(unsigned);
typedef void (*gl_mask_f)(unsigned char,unsigned char,unsigned char,unsigned char);
typedef void (*gl_scissor_f)(int,int,int,int);
typedef void (*gl_clearcolor_f)(float,float,float,float);
static gl_getiv_f p_glGetIntegerv;
static gl_getbv_f p_glGetBooleanv;
static gl_getfv_f p_glGetFloatv;
static gl_bindfb_f p_glBindFramebuffer;
static gl_uint_f p_glEnable,p_glDisable,p_glClear;
static gl_isen_f p_glIsEnabled;
static gl_mask_f p_glColorMask;
static gl_scissor_f p_glScissor;
static gl_clearcolor_f p_glClearColor;
static void osd_rect(int w,int h,int x,int y,int rw,int rh,float cr,float cg,float cb){
 if(rw<1||rh<1)return;
 p_glScissor(x,h-y-rh,rw,rh);p_glClearColor(cr,cg,cb,1.0f);p_glClear(0x4000);
}
static void osd_disc(int w,int h,int cx,int cy,int rad,float cr,float cg,float cb){
 if(rad<1)return;
 for(int dy=-rad;dy<=rad;dy++){
  float dx=sqrtf((float)(rad*rad-dy*dy));
  int rw=(int)(dx*2);if(rw<1)continue;
  p_glScissor(cx-(int)dx,h-(cy+dy)-1,rw,1);p_glClearColor(cr,cg,cb,1.0f);p_glClear(0x4000);
 }
}
static void draw_volume_osd(SDL_Window *win){
 if(!p_glGetIntegerv){
  p_glGetIntegerv=(gl_getiv_f)SDL_GL_GetProcAddress("glGetIntegerv");
  p_glGetBooleanv=(gl_getbv_f)SDL_GL_GetProcAddress("glGetBooleanv");
  p_glGetFloatv=(gl_getfv_f)SDL_GL_GetProcAddress("glGetFloatv");
  p_glBindFramebuffer=(gl_bindfb_f)SDL_GL_GetProcAddress("glBindFramebuffer");
  p_glEnable=(gl_uint_f)SDL_GL_GetProcAddress("glEnable");
  p_glDisable=(gl_uint_f)SDL_GL_GetProcAddress("glDisable");
  p_glIsEnabled=(gl_isen_f)SDL_GL_GetProcAddress("glIsEnabled");
  p_glColorMask=(gl_mask_f)SDL_GL_GetProcAddress("glColorMask");
  p_glScissor=(gl_scissor_f)SDL_GL_GetProcAddress("glScissor");
  p_glClearColor=(gl_clearcolor_f)SDL_GL_GetProcAddress("glClearColor");
  p_glClear=(gl_uint_f)SDL_GL_GetProcAddress("glClear");
 }
 if(!p_glGetIntegerv||!p_glScissor||!p_glClearColor||!p_glClear||!p_glEnable||!p_glDisable||
    !p_glBindFramebuffer||!p_glColorMask||!p_glGetBooleanv||!p_glGetFloatv||!p_glIsEnabled||!p_glGetIntegerv)return;
 int w=640,h=480;SDL_GetWindowSize(win,&w,&h);if(w<1||h<1)return;
 Uint32 now=SDL_GetTicks();
 float t=osd_start?(float)(now-osd_start)/180.0f:1.0f;if(t<0)t=0;if(t>1)t=1;
 float ease=1.0f-(1.0f-t)*(1.0f-t)*(1.0f-t);
 int shown=osd_from+(int)((osd_to-osd_from)*ease+0.5f);
 int fbo=0,sc[4]={0,0,w,h};unsigned char mask[4]={1,1,1,1};float clear[4]={0,0,0,1};
 p_glGetIntegerv(0x8CA6,&fbo);p_glGetIntegerv(0x0C10,sc);p_glGetBooleanv(0x0C23,mask);p_glGetFloatv(0x0C22,clear);
 unsigned char sc_on=p_glIsEnabled(0x0C11);
 p_glBindFramebuffer(0x8D40,0);p_glEnable(0x0C11);p_glColorMask(1,1,1,1);
 int bw=214,bh=8,bx=(w-bw)/2,by=h-72;
 osd_rect(w,h,bx-10,by-10,bw+20,28,0.055f,0.075f,0.095f);
 osd_rect(w,h,bx,by,bw,bh,0.18f,0.24f,0.30f);
 int fill=(bw-4)*shown/100;if(fill<0)fill=0;if(fill>bw-4)fill=bw-4;
 osd_rect(w,h,bx+2,by+2,fill,bh-4,0.34f,0.88f,0.78f);
 osd_disc(w,h,bx+2+fill,by+bh/2,8,0.95f,0.98f,1.0f);
 p_glBindFramebuffer(0x8D40,(unsigned)fbo);
 p_glScissor(sc[0],sc[1],sc[2],sc[3]);
 p_glClearColor(clear[0],clear[1],clear[2],clear[3]);
 p_glColorMask(mask[0],mask[1],mask[2],mask[3]);
 if(sc_on)p_glEnable(0x0C11);else p_glDisable(0x0C11);
}
#endif
#include "free-keys.h"
#define VALUE(i) (i)
static unsigned owners[256]; /* held before a remap: release only after last owner */
#else
#define VALUE(i) vk[i]
#ifdef NGP_R1_TRIAL
#define EXTRA(value) , value
#else
#define EXTRA(value)
#endif
static const Uint8 slots[]={SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,SDL_CONTROLLER_BUTTON_B,
                            SDL_CONTROLLER_BUTTON_X,SDL_CONTROLLER_BUTTON_Y,SDL_CONTROLLER_BUTTON_LEFTSHOULDER EXTRA(SDL_CONTROLLER_BUTTON_PADDLE1)};
enum { NKEY = sizeof(slots)/sizeof(slots[0]), NHOME = 4 };
static const char *keys[NKEY]={"south","east","west","north","left_trigger" EXTRA("r1_vk")};
static const char *names[NKEY]={"A","B","X","Y","L1" EXTRA("R1")};
static int vk[NKEY],idx[NKEY]={0,1,2,3,4 EXTRA(5)};
#endif
#ifndef HOME_ROWS
#define HOME_ROWS NHOME
#endif
static int down[SDL_CONTROLLER_BUTTON_MAX]; /* target+1, zero = not held */
static bool menu_only[SDL_CONTROLLER_BUTTON_MAX]; /* absorb menu-held releases after M */
static int face(Uint8 button){for(int i=0;i<NKEY;i++) if(slots[i]==button)return i;return -1;}
#ifdef NGP_FREE_KEYS
#define read_base free_profile
#else
static bool read_base(void){
    const char *path=getenv("RUFFLE_PROFILE"); FILE *f=path?fopen(path,"r"):NULL;
    if(!f)return false;
    char line[256],key[32];int v,mask=0;
    while(fgets(line,sizeof(line),f)) if(jjf_parse_line(line,key,sizeof(key),&v) && v>0 && v<256)
        for(int i=0;i<NKEY;i++)if(!strcmp(key,keys[i])){vk[i]=v;mask|=1<<i;}
    fclose(f);return mask==(1<<NKEY)-1;
}
#endif
static bool dirty_layout(const int next[NKEY]){
    if(ui_en!=saved_ui_en)return true;
#ifdef NGP_SESSION_MOUSE
    if(draft_src!=mouse_src || turbo_draft!=turbo_mask)return true;
    if(fabsf(stick_deadzone-saved_deadzone)>0.001f || fabsf(stick_curve-saved_curve)>0.001f || fabsf(pointer_speed-saved_pointer_speed)>0.001f)return true;
#endif
    return memcmp(next,idx,sizeof(idx))!=0;
}
static bool save_layout(const int next[NKEY]){
    const char *path=getenv("FLASH_PILOT_FACE_PROFILE");
    char *tmp=NULL;
    if(!path || asprintf(&tmp,"%s.tmp.XXXXXX",path)<0)return false;
    int fd=mkstemp(tmp),ok=0;
    if(fd>=0){
        bool good=true;
        if(dprintf(fd,"#ui_lang=%d\n",ui_en?1:0)<0)good=false;
#ifdef NGP_SESSION_MOUSE
        if(dprintf(fd,"#stick_deadzone=%d\n",(int)(stick_deadzone*100.0f+0.5f))<0)good=false;
        if(dprintf(fd,"#stick_curve=%d\n",(int)(stick_curve*100.0f+0.5f))<0)good=false;
        if(dprintf(fd,"#pointer_speed=%d\n",(int)(pointer_speed*100.0f+0.5f))<0)good=false;
        if(dprintf(fd,"pointer_source=%s\n",source_ids[draft_src])<0)good=false;
        if(turbo_draft && dprintf(fd,"#turbo_mask=%x\n",turbo_draft&TURBO_LOW)<0)good=false;
        if((turbo_draft>>SELECT_ROW) && dprintf(fd,"#auto_mask=%x\n",turbo_draft>>SELECT_ROW)<0)good=false;
#endif
        for(int i=0;i<NKEY;i++){
            int v=VALUE(next[i]);
#ifdef NGP_SESSION_MOUSE
            if(i>=SELECT_ROW && v==NATIVE_SYSTEM)continue; /* omitted = native default */
            if(v){if(dprintf(fd,"%s=",keys[i])<0)good=false;
                for(;v;v>>=8){int k=v&255;char num[8];snprintf(num,sizeof(num),"%d",k);
                    if(dprintf(fd,"%s%s",k==MOUSE_LEFT_ACTION?"mouse_left":k==MOUSE_RIGHT_ACTION?"mouse_right":num,v>255?"+":"\n")<0)good=false;}continue;}
#endif
            if(dprintf(fd,"%s=%d\n",keys[i],v)<0)good=false;
        }
        if(fsync(fd))good=false;
        if(close(fd))good=false;
        if(good && rename(tmp,path)==0){ memcpy(idx,next,sizeof(idx));ok=1;saved_ui_en=ui_en;
#ifdef NGP_SESSION_MOUSE
            turbo_mask=turbo_draft;mouse_src=draft_src;mouse_stop_motion();
            saved_deadzone=stick_deadzone;saved_curve=stick_curve;saved_pointer_speed=pointer_speed;
#endif
         }
    }
    if(!ok)unlink(tmp);
    free(tmp);return ok;
}
static const char *label(int n,char out[64]){
    if((n>=65 && n<=90)||(n>=48 && n<=57)){out[0]=(char)n;out[1]=0;return out;}
#ifdef NGP_SESSION_MOUSE
    if(n>255){out[0]=0;for(;n;n>>=8){int k=n&255;char b[64];size_t used=strlen(out);snprintf(out+used,64-used,"%s%s",used?"+":"",k==MOUSE_LEFT_ACTION?I18N("overlay.lmb"):k==MOUSE_RIGHT_ACTION?I18N("overlay.rmb"):label(k,b));}return out;}
    if(n==NATIVE_SYSTEM)return I18N("overlay.native_2");
    if(n==MOUSE_LEFT_ACTION)return I18N("overlay.mouse_l");
    if(n==MOUSE_RIGHT_ACTION)return I18N("overlay.mouse_r");
#endif
    switch(n){case 0:return I18N("overlay.unbound");case 9:return "Tab";case 16:return "Shift";case 17:return "Ctrl";case 37:return "←";case 38:return "↑";case 39:return "→";case 40:return "↓";case 32:return I18N("overlay.space");case 13:return I18N("overlay.enter");case 27:return "Esc";}
    snprintf(out,16,"VK%d",n);return out;
}
/* Only scale the layout and font request. Copy the resulting glyph surface
 * 1:1 into the renderer's actual drawable, never a 640x480 text texture. */
static float ui_density;
static unsigned ui_alpha=255;
static int ui_dy;
static int ui_px(int n){return (int)(n*ui_density+0.5f);}
static TTF_Font *open_ui_font(int px){
    static const char *paths[]={
        "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
        "/usr/share/fonts/truetype/noto-cjk/NotoSansCJKsc-Regular.otf",
        "/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf",
        "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansCondensed.ttf",
        "/usr/share/fonts/liberation/LiberationSans-Regular.ttf",NULL};
    for(int i=0;paths[i];i++){TTF_Font *f=TTF_OpenFont(paths[i],px);if(f)return f;}
    return NULL;
}
/* Small texture cache: the stick test page redraws live values while the
 * static labels stay identical. Reusing textures cuts RK3326 frame cost. */
#define T_CACHE 192
typedef struct { TTF_Font *font; SDL_Color col; char s[96]; SDL_Texture *tex; int w,h; Uint32 used; } UiTextCache;
static UiTextCache text_cache[T_CACHE];
static Uint32 text_cache_clock;
static void text_cache_clear(void){
    for(int i=0;i<T_CACHE;i++){if(text_cache[i].tex)SDL_DestroyTexture(text_cache[i].tex);text_cache[i].tex=NULL;text_cache[i].s[0]=0;}
    text_cache_clock=0;
}
static bool text(SDL_Renderer *r,TTF_Font *font,int x,int y,SDL_Color col,const char *s){
    if(!s||!*s)return true;
    if(ui_alpha!=255 || strlen(s)>=sizeof(text_cache[0].s)){
        SDL_Surface *surf=TTF_RenderUTF8_Blended(font,s,col);if(!surf)return false;
        SDL_Rect rect={ui_px(x),ui_px(y),surf->w,surf->h};SDL_Texture *t=SDL_CreateTextureFromSurface(r,surf);SDL_FreeSurface(surf);
        if(!t)return false;SDL_SetTextureAlphaMod(t,(Uint8)ui_alpha);
        int rc=SDL_RenderCopy(r,t,NULL,&rect);SDL_DestroyTexture(t);return rc==0;
    }
    int slot=-1;Uint32 oldest=0xffffffffu;
    for(int i=0;i<T_CACHE;i++){
        UiTextCache *c=&text_cache[i];
        if(c->tex && c->font==font && c->col.r==col.r && c->col.g==col.g && c->col.b==col.b && !strcmp(c->s,s)){
            c->used=++text_cache_clock;
            SDL_Rect rect={ui_px(x),ui_px(y),c->w,c->h};
            return SDL_RenderCopy(r,c->tex,NULL,&rect)==0;
        }
        if(!c->tex){if(slot<0)slot=i;}
        else if(c->tex && c->used<oldest && (slot<0 || text_cache[slot].tex)){oldest=c->used;slot=i;}
    }
    if(slot<0)slot=0;
    UiTextCache *c=&text_cache[slot];
    if(c->tex){SDL_DestroyTexture(c->tex);c->tex=NULL;}
    SDL_Surface *surf=TTF_RenderUTF8_Blended(font,s,col);if(!surf)return false;
    SDL_Texture *tex=SDL_CreateTextureFromSurface(r,surf);if(!tex){SDL_FreeSurface(surf);return false;}
    c->font=font;c->col=col;snprintf(c->s,sizeof(c->s),"%s",s);c->tex=tex;c->w=surf->w;c->h=surf->h;c->used=++text_cache_clock;
    SDL_FreeSurface(surf);
    SDL_Rect rect={ui_px(x),ui_px(y),c->w,c->h};
    return SDL_RenderCopy(r,tex,NULL,&rect)==0;
}
#include "menu-theme.h"

/* Thumbnail of the moment the menu was opened: GLES2 entry points are not in
 * the dArkOS dev headers, so resolve them by name and read the frame the game
 * last presented. Best effort only: a driver that discards the back buffer
 * after eglSwapBuffers yields no picture and the snapshot simply has none. */
#define THUMB_W 160
#define THUMB_H 120
static unsigned char thumb_rgb[THUMB_W * THUMB_H * 3];
static bool thumb_valid;
typedef void (*gl_read_pixels)(int, int, int, int, unsigned, unsigned, void *);

static void capture_thumbnail(SDL_Window *win) {
    thumb_valid = false;
    if (!win) return;
    gl_read_pixels rp = (gl_read_pixels)SDL_GL_GetProcAddress("glReadPixels");
    if (!rp) return;
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(win, &w, &h);
    if (w < THUMB_W || h < THUMB_H) return;
    unsigned char *px = malloc((size_t)w * h * 4);
    if (!px) return;
    memset(px, 0, (size_t)w * h * 4);
    rp(0, 0, w, h, 0x1908 /* GL_RGBA */, 0x1401 /* GL_UNSIGNED_BYTE */, px);
    unsigned long long sum = 0;
    for (size_t i = 0; i < (size_t)w * h * 4; i += 4) sum += px[i] + px[i + 1] + px[i + 2];
    if (sum) {
        for (int y = 0; y < THUMB_H; y++) {
            int sy = h - 1 - (int)((long)y * h / THUMB_H);
            for (int x = 0; x < THUMB_W; x++) {
                int sx = (int)((long)x * w / THUMB_W);
                unsigned char *sp = px + ((size_t)sy * w + sx) * 4;
                unsigned char *dp = thumb_rgb + ((size_t)y * THUMB_W + x) * 3;
                dp[0] = sp[0]; dp[1] = sp[1]; dp[2] = sp[2];
            }
        }
        thumb_valid = true;
    }
    free(px);
    fprintf(stderr, "[quick-menu] thumbnail %s (%dx%d)\n", thumb_valid ? "captured" : "unavailable", w, h);
}

/* Write the thumbnail next to the new snapshot; the helper copies it in. */
static char *thumbnail_file(void) {
    static char path[PATH_MAX * 2];
    const char *profile = getenv("FLASH_PILOT_FACE_PROFILE");
    if (!thumb_valid || !profile) return NULL;
    snprintf(path, sizeof(path), "%s.thumb.bmp", profile);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(thumb_rgb, THUMB_W, THUMB_H, 24,
                                                        THUMB_W * 3, SDL_PIXELFORMAT_RGB24);
    if (!s) return NULL;
    bool ok = SDL_SaveBMP(s, path) == 0;
    SDL_FreeSurface(s);
    if (!ok) { fprintf(stderr, "[quick-menu] thumbnail write failed\n"); return NULL; }
    return path;
}

/* Save snapshots are handled by a small python helper next to the launcher. */
static int saves_cmd(const char *verb, char *out, size_t n) {
    const char *helper = getenv("FLASH_SAVES"), *profile = getenv("FLASH_PILOT_FACE_PROFILE");
    if (!helper || !profile) return -1;
    char state[PATH_MAX];
    snprintf(state, sizeof(state), "%s", profile);
    char *slash = strrchr(state, '/');
    if (!slash) return -1;
    *slash = 0;
    char cmd[PATH_MAX * 3];
    snprintf(cmd, sizeof(cmd), "python3 '%s' %s '%s' 2>&1", helper, verb, state);
    FILE *p = popen(cmd, "r");
    if (!p) return -1;
    out[0] = 0;
    if (!fgets(out, (int)n, p)) out[0] = 0;
    for (char *c = out; *c; c++) if (*c == '\n') { *c = 0; break; }
    int rc = pclose(p);
    return WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
}

/* backup with a thumbnail path: python3 helper backup STATE --thumb FILE */
static int saves_cmd_arg(const char *verb, const char *arg, char *out, size_t n) {
    const char *helper = getenv("FLASH_SAVES"), *profile = getenv("FLASH_PILOT_FACE_PROFILE");
    if (!helper || !profile) return -1;
    char state[PATH_MAX];
    snprintf(state, sizeof(state), "%s", profile);
    char *slash = strrchr(state, '/');
    if (!slash) return -1;
    *slash = 0;
    char cmd[PATH_MAX * 4];
    snprintf(cmd, sizeof(cmd), "python3 '%s' %s '%s' --thumb '%s' 2>&1", helper, verb, state, arg);
    FILE *p = popen(cmd, "r");
    if (!p) return -1;
    out[0] = 0;
    if (!fgets(out, (int)n, p)) out[0] = 0;
    for (char *c = out; *c; c++) if (*c == '\n') { *c = 0; break; }
    int rc = pclose(p);
    return WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
}

/* Same helper, but keep every line: the restore picker needs the list. */
static int saves_run(const char *verb, char *out, size_t n) {
    const char *helper = getenv("FLASH_SAVES"), *profile = getenv("FLASH_PILOT_FACE_PROFILE");
    if (!helper || !profile) return -1;
    char state[PATH_MAX];
    snprintf(state, sizeof(state), "%s", profile);
    char *slash = strrchr(state, '/');
    if (!slash) return -1;
    *slash = 0;
    char cmd[PATH_MAX * 3];
    snprintf(cmd, sizeof(cmd), "python3 '%s' %s '%s' 2>&1", helper, verb, state);
    FILE *p = popen(cmd, "r");
    if (!p) return -1;
    size_t used = 0;
    out[0] = 0;
    while (used + 1 < n && fgets(out + used, (int)(n - used), p)) used += strlen(out + used);
    int rc = pclose(p);
    return WIFEXITED(rc) ? WEXITSTATUS(rc) : -1;
}

#define SNAP_MAX 8
static char snap_id[SNAP_MAX][64];
static char snap_when[SNAP_MAX][32];
static int snap_n;
/* Newest first, "id created" per line. Nothing is parsed from free-form text. */
static int saves_list(void) {
    static char buf[SNAP_MAX * 112];
    snap_n = 0;
    if (saves_run("list-short", buf, sizeof(buf)) != 0) return -1;
    for (char *line = buf; *line && snap_n < SNAP_MAX;) {
        char *nl = strchr(line, '\n');
        if (nl) *nl = 0;
        char *sp = strchr(line, ' ');
        if (sp) {
            *sp = 0;
            snprintf(snap_id[snap_n], sizeof(snap_id[0]), "%.*s",
                     (int)sizeof(snap_id[0]) - 1, line);
            snprintf(snap_when[snap_n], sizeof(snap_when[0]), "%.*s",
                     (int)sizeof(snap_when[0]) - 1, sp + 1);
            snap_n++;
        }
        if (!nl) break;
        line = nl + 1;
    }
    return 0;
}

/* Restore is applied by the launcher before the next session; the running
 * player must not swap its own save directory underneath itself. */
static bool write_restore_request(const char *id) {
    const char *profile = getenv("FLASH_PILOT_FACE_PROFILE");
    if (!profile) return false;
    char dir[PATH_MAX * 2];
    snprintf(dir, sizeof(dir), "%s", profile);
    char *slash = strrchr(dir, '/');
    if (!slash) return false;
    *slash = 0;
    char path[PATH_MAX * 2 + 24];
    snprintf(path, sizeof(path), "%s/restore.request", dir);
    FILE *f = fopen(path, "w");
    if (!f) return false;
    if (id && *id) fprintf(f, "%s\n", id);
    fclose(f);
    return true;
}

/* The frozen player's loaded RON actions are the live choice pool.
 * Exchange the owner of an action rather than mapping multiple buttons to
 * one logical slot (which would break independent button releases). */
enum Page { HOME, BINDINGS, KEYBOARD, POINTER_SOURCE, RESTORE_PICK, RESTORE_CONFIRM, EXIT_CONFIRM, STICK_TEST };
/* File backups are NOT VM save states. Selecting one must never quit the game.
 * Confirmation defaults to cancel; only an explicit second choice queues it. */
static int restore_choice(enum Page *page,int *row,int *picked,bool accept){
    if(*page==RESTORE_PICK){
        if(!accept){*page=HOME;*row=HOME_RESTORE;}
        else if(*row>=0 && *row<snap_n){*picked=*row;*page=RESTORE_CONFIRM;*row=0;}
        return 0;
    }
    if(*page!=RESTORE_CONFIRM)return 0;
    if(!accept || *row==0){*page=RESTORE_PICK;*row=*picked;return 0;}
    if(*row!=1 || *picked<0 || *picked>=snap_n)return -1;
    return write_restore_request(snap_id[*picked])?1:-1;
}
static const char *restore_help(enum Page page){
    if(page==RESTORE_CONFIRM)return I18N("overlay.restores_save_files_only_not_the_game_mo");
    return I18N("overlay.save_backup_not_a_save_state_thumbnail_i");
}
#ifdef NGP_FREE_KEYS
#include "keyboard-grid.h"
static bool stage_defaults(int draft[NKEY]){
    static const int six[NKEY]={'A','Z','S','X','D','C',0,0,0,0 SYSTEM_ROWS(NATIVE_SYSTEM,NATIVE_SYSTEM)};
    memcpy(draft,arrows_template()?six:standard_free,sizeof(standard_free));
#ifdef NGP_SESSION_MOUSE
    const char *s=getenv("FLASH_KEY_TEMPLATE");const int *v=s && !strcmp(s,"wasd-six")?(const int[]){'W','S','A','D'}:(const int[]){38,40,37,39};
    for(int i=0;i<4;i++)draft[PAD_ROW+i]=draft[STICK_ROW+i]=v[i];
#endif
    return true;
}
#else
static void cycle_action(int draft[NKEY],int row,int step){
    int from=draft[row],to=(from+step+NKEY)%NKEY;
    for(int i=0;i<NKEY;i++)if(draft[i]==to){draft[i]=from;draft[row]=to;return;}
}
static bool stage_defaults(int draft[NKEY]){
    const int standard[NKEY]={74,75,85,73,79 EXTRA(76)};int next[NKEY];
    for(int i=0;i<NKEY;i++){
        int j=0;while(j<NKEY && vk[j]!=standard[i])j++;
        if(j==NKEY)return false; /* never claim an unavailable live slot */
        next[i]=j;
    }
    memcpy(draft,next,sizeof(next));return true;
}
#endif
/* A queued restore is applied by the launcher before the next session. */
static bool restore_pending(void) {
    const char *profile = getenv("FLASH_PILOT_FACE_PROFILE");
    if (!profile) return false;
    char dir[PATH_MAX * 2];
    snprintf(dir, sizeof(dir), "%s", profile);
    char *slash = strrchr(dir, '/');
    if (!slash) return false;
    *slash = 0;
    char path[PATH_MAX * 2 + 24];
    snprintf(path, sizeof(path), "%s/restore.request", dir);
    return access(path, F_OK) == 0;
}

/* One cached texture for the snapshot under the cursor. */
static SDL_Texture *thumb_tex;
static char thumb_tex_id[64];
static void clear_snapshot_texture(void){
    if(thumb_tex)SDL_DestroyTexture(thumb_tex);
    thumb_tex=NULL;thumb_tex_id[0]=0;
}
static SDL_Texture *snapshot_texture(SDL_Renderer *r, const char *id) {
    if (thumb_tex && !strcmp(thumb_tex_id, id)) return thumb_tex;
    clear_snapshot_texture();
    const char *profile = getenv("FLASH_PILOT_FACE_PROFILE");
    if (!profile || !id || !*id) return NULL;
    char dir[PATH_MAX * 2];
    snprintf(dir, sizeof(dir), "%s", profile);
    char *slash = strrchr(dir, '/');
    if (!slash) return NULL;
    *slash = 0;
    char path[PATH_MAX * 2 + 160];
    snprintf(path, sizeof(path), "%s/snapshots/%s/thumb.bmp", dir, id);
    SDL_Surface *s = SDL_LoadBMP(path);
    if (!s) return NULL;
    thumb_tex = SDL_CreateTextureFromSurface(r, s);
    SDL_FreeSurface(s);
    if (thumb_tex) snprintf(thumb_tex_id, sizeof(thumb_tex_id), "%s", id);
    return thumb_tex;
}

static void ui_round_rect(SDL_Renderer *r,int x,int y,int w,int h,int rad,SDL_Color col){
    int X=ui_px(x),Y=ui_px(y),W=ui_px(w),H=ui_px(h),R=ui_px(rad);
    if(W<1||H<1)return;
    if(R>W/2)R=W/2;if(R>H/2)R=H/2;
    SDL_SetRenderDrawColor(r,col.r,col.g,col.b,255);
    for(int row=0;row<H;row++){
        int inset=0;
        if(R>0 && row<R){int dy=R-row-1;inset=R-(int)sqrtf((float)(R*R-dy*dy));}
        else if(R>0 && row>=H-R){int dy=row-(H-R);inset=R-(int)sqrtf((float)(R*R-dy*dy));}
        if(W-2*inset>0)SDL_RenderDrawLine(r,X+inset,Y+row,X+W-1-inset,Y+row);
    }
}
static void ui_disc(SDL_Renderer *r,int cx,int cy,int rad,SDL_Color col){
    SDL_SetRenderDrawColor(r,col.r,col.g,col.b,255);
    for(int dy=-rad;dy<=rad;dy++){
        int dx=(int)sqrtf((float)(rad*rad-dy*dy));
        SDL_RenderDrawLine(r,cx-dx,cy+dy,cx+dx,cy+dy);
    }
}
#include "ui-kit.h"

static int ui_picked;
static SDL_Texture *menu_bg;
static TTF_Font *ui_large;
static bool ui_offscreen;
static SDL_Texture *ui_frame_last, *ui_frame_work;
static int ui_frame_w, ui_frame_h;
static SDL_Rect ui_view_rect;
static bool ui_view_set;
static bool ui_frame_have;
static void ui_present(SDL_Renderer *r){
    if(!ui_offscreen)SDL_RenderPresent(r);
}
static void draw_backdrop(SDL_Renderer *r){
    ui_alpha=255;
    if(thumb_valid){
        if(!menu_bg){
            SDL_Surface *surf=SDL_CreateRGBSurfaceWithFormatFrom(thumb_rgb,THUMB_W,THUMB_H,24,THUMB_W*3,SDL_PIXELFORMAT_RGB24);
            if(surf){menu_bg=SDL_CreateTextureFromSurface(r,surf);SDL_FreeSurface(surf);
                if(menu_bg)SDL_SetTextureColorMod(menu_bg,112,120,132);}
        }
        if(menu_bg){
            SDL_Rect dst={0,0,ui_px(640),ui_px(480)};
            SDL_RenderCopy(r,menu_bg,NULL,&dst);
            SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
            ui_alpha=255;ink(r,5,7,11,186);SDL_Rect scrim={0,0,ui_px(640),ui_px(480)};SDL_RenderFillRect(r,&scrim);
            SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
            return;
        }
    }
    SDL_SetRenderDrawColor(r,UI_BG.r,UI_BG.g,UI_BG.b,255);
    SDL_RenderClear(r);
}

static bool ui_hint(SDL_Renderer *r,TTF_Font *f,int x,int y,const char *key,const char *lab,int *out_x){
    bool ok=true;
    if(key&&*key){ok=ok&&text(r,f,x,y,UI_ACCENT,key);x+=tw(f,key)+5;}
    if(lab&&*lab){ok=ok&&text(r,f,x,y,UI_TEXT2,lab);x+=tw(f,lab);}
    if(out_x)*out_x=x+14;
    return ok;
}
static void paint_footer(SDL_Renderer *r,TTF_Font *small,const char *const keys[],const char *const labs[],int n){
    ui_round_rect(r,0,434,640,1,0,UI_STROKE);
    int x=20;
    for(int i=0;i<n;i++){
        int nx=20;
        ui_hint(r,small,x,443,keys[i],labs[i],&nx);
        if(nx>630)break;
        x=nx;
    }
}
static bool paint_topbar(SDL_Renderer *r,TTF_Font *f,TTF_Font *small){
    draw_backdrop(r);
    ui_round_rect(r,20,14,26,26,8,UI_ACCENT);
    bool ok=text(r,f,20+(26-tw(f,"G"))/2,12,UI_ACCENT_INK,"G");
    ok=ok&&text(r,f,54,12,UI_TEXT,"Gamesboom");
    ok=ok&&text(r,f,54+tw(f,"Gamesboom")+6,12,UI_ACCENT,"Flash");
    char game[80];ui_shorten(game_title(),game,sizeof(game),ui_en?18:12);
    int gw=tw(small,game)+22;
    if(gw>230)gw=230;
    int gx=620-gw;
    ui_panel(r,gx,13,gw,28,14,UI_SURFACE,UI_STROKE);
    ok=ok&&ui_text_fit(r,small,gx+11,18,gw-20,UI_TEXT2,game);
    ui_round_rect(r,0,55,640,1,0,UI_STROKE);
    return ok;
}
static bool paint_heading(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,const char *title,const char *sub){
    bool ok=ui_text_fit(r,f,20,66,600,UI_TEXT,title);
    if(sub&&*sub)ok=ok&&ui_text_fit(r,small,20,96,600,UI_MUTED,sub);
    return ok;
}
static bool paint_status_line(SDL_Renderer *r,TTF_Font *small,const char *status){
    if(!status||!*status||!strcmp(status,I18N("overlay.status_game_only"))||!strcmp(status,I18N("overlay.status_active_layout")))return true;
    bool warn=strstr(status,I18N("overlay.token_failed"))||strstr(status,I18N("overlay.token_unavailable"))||
              strstr(status,I18N("overlay.token_unsaved"))||strstr(status,I18N("overlay.token_discard"));
    ui_disc(r,24,415,3,warn?UI_WARN:UI_ACCENT2);
    return ui_text_fit(r,small,34,406,586,warn?UI_WARN:UI_TEXT2,status);
}
static const char *home_name(int i){
    static const char *keys[]={"overlay.controls","overlay.stick_pointer_test","overlay.mouse_pointer_2","overlay.brightness","overlay.volume","overlay.back_up_saves","overlay.restore_saves","overlay.language","overlay.save_settings","overlay.resume_game","overlay.quit_game_3"};
    if(i<0||i>=HOME_ROWS)return "";
    return I18N(keys[i]);
}
static const char *home_nav(int i){
    static const char *keys[]={"overlay.controls","overlay.stick_test","overlay.pointer_2","overlay.brightness","overlay.volume","overlay.back_up","overlay.restore","overlay.language","overlay.save","overlay.resume_3","overlay.quit"};
    if(i<0||i>=HOME_ROWS)return "";
    return I18N(keys[i]);
}
static int home_icon(int i){
    static const int map[]={0,8,1,2,10,3,4,9,5,6,7};
    return (i>=0&&i<HOME_ROWS)?map[i]:0;
}
static const char *home_eyebrow(int i){
    static const char *keys[]={"overlay.controls_2","overlay.calibration","overlay.pointer_3","overlay.display","overlay.audio","overlay.saves","overlay.saves","overlay.language_2","overlay.session","overlay.session","overlay.session"};
    return (i>=0&&i<HOME_ROWS)?I18N(keys[i]):"";
}
static void home_desc(int i,const char **a,const char **b){
    static const char *k1[][2]={{"overlay.edit_24_controls","overlay.keyboard_mouse_and_turbo"},{"overlay.live_axes_and_button_test","overlay.tune_deadzone_curve_and_clicks"},{"overlay.choose_what_moves_the_pointer","overlay.off_left_right_stick_or_d_pad"},{"overlay.adjust_backlight_instantly","overlay.left_right_changes_one_step"},{"overlay.system_volume_0_100","overlay.hardware_keys_show_the_same_osd"},{"overlay.copy_and_verify_save_files","overlay.not_an_emulator_save_state"},{"overlay.backs_up_current_saves_first","overlay.applies_on_next_launch"},{"overlay.switch_between_english","overlay.saved_with_your_settings"},{"overlay.save_controls_pointer","overlay.stick_and_turbo_for_this_game"},{"overlay.close_the_menu_and_resume","overlay.unsaved_changes_are_discarded"},{"overlay.close_the_game_and_return","overlay.select_start_works_in_game_too"}};
    if(i<0||i>=HOME_ROWS)i=0;
    *a=I18N(k1[i][0]);*b=I18N(k1[i][1]);
}
static bool paint_stick_axis(SDL_Renderer *r,TTF_Font *small,int cx,int cy,int rad,const char *label,int ax,int ay){
    bool ok=text(r,small,cx-tw(small,label)/2,cy-rad-22,UI_MUTED,label);
    ui_disc(r,cx,cy,rad,UI_SURFACE3);
    ui_disc(r,cx,cy,rad-2,UI_SURFACE2);
    ui_disc(r,cx,cy,(int)(rad*stick_deadzone+0.5f),UI_SELECT);
    ui_disc(r,cx,cy,1,UI_ACCENT2);
    float nx=clampf(ax/32768.0f,-1,1),ny=clampf(ay/32768.0f,-1,1);
    int dx=cx+(int)(nx*rad*.72f),dy=cy+(int)(ny*rad*.72f);
    ui_disc(r,dx,dy,5,UI_ACCENT);
    char v[40];snprintf(v,sizeof(v),"%d / %d",ax,ay);
    ok=ok&&text(r,small,cx-tw(small,v)/2,cy+rad+8,UI_TEXT2,v);
    return ok;
}
static bool paint_home_deck(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],const char *status){
    if(!paint_topbar(r,f,small))return false;
    TTF_Font *big=ui_large?ui_large:f;
    bool ok=true;
    /* Left navigation card */
    ui_panel(r,16,62,232,336,16,UI_SURFACE,UI_STROKE);
    int top=67;
    for(int i=0;i<HOME_ROWS;i++){
        int ry=top+29*i;
        bool sel=i==row;
        if(sel){
            ui_focus_panel(r,22,ry,220,27,8,true,false);
            ui_round_rect(r,26,ry+5,4,17,2,UI_ACCENT);
        }else if(i>0&&i-1!=row)ui_round_rect(r,52,ry-1,180,1,0,UI_SURFACE2);
        SDL_Color ic=sel?UI_ACCENT:UI_MUTED;
        SDL_Color tx=sel?UI_TEXT:UI_TEXT2;
        SDL_SetRenderDrawColor(r,ic.r,ic.g,ic.b,255);
        icon(r,home_icon(i),37,ry+5,16);
        char val[48]="";bool hasval=true;
        if(i==HOME_BIND||i==HOME_STICK)hasval=false;
        else if(i==HOME_POINTER){
            snprintf(val,sizeof(val),"%s",I18N((const char *[]){"overlay.pointer_short_none","overlay.pointer_short_left","overlay.pointer_short_right","overlay.pointer_short_dpad"}[draft_src&3]));
        }
        else if(i==HOME_BRIGHT){if(brightness>=0)snprintf(val,sizeof(val),"%d%%",brightness*100/bright_max);else snprintf(val,sizeof(val),"%s",I18N("overlay.off"));}
        else if(i==HOME_VOLUME){if(volume>=0)snprintf(val,sizeof(val),"%d%%",volume);else snprintf(val,sizeof(val),"%s",I18N("overlay.off"));}
        else if(i==HOME_RESTORE&&restore_pending())snprintf(val,sizeof(val),"%s",I18N("overlay.queued"));
        else if(i==HOME_SAVE&&dirty_layout(draft))snprintf(val,sizeof(val),"%s",I18N("overlay.unsaved"));
        else if(i==HOME_RESUME&&dirty_layout(draft))snprintf(val,sizeof(val),"%s",I18N("overlay.discard"));
        else if(i==HOME_LANG)snprintf(val,sizeof(val),"%s",I18N("overlay.en"));
        else if(i==HOME_EXIT)snprintf(val,sizeof(val),"%s",I18N("overlay.es"));
        else hasval=false;
        int vw=hasval?tw(small,val)+6:0;
        if(vw>88)vw=88;
        int maxw=216-28-vw-10;
        if(i==HOME_POINTER&&vw>78)maxw=216-28-10;
        ok=ok&&ui_text_fit(r,f,56,ry+1,maxw,tx,home_nav(i));
        if(!hasval)ok=ok&&text(r,small,220,ry+7,sel?UI_ACCENT:UI_DIM,"›");
        else if(vw>0){
            char shortv[32];ui_shorten(val,shortv,sizeof(shortv),ui_en?9:5);
            ok=ok&&text(r,small,232-tw(small,shortv),ry+7,sel?UI_ACCENT:UI_MUTED,shortv);
        }
    }
    /* Right detail card */
    ui_panel(r,256,62,368,336,16,UI_SURFACE,UI_STROKE);
    ui_round_rect(r,272,78,34,34,11,UI_SURFACE3);
    SDL_SetRenderDrawColor(r,UI_ACCENT.r,UI_ACCENT.g,UI_ACCENT.b,255);
    icon(r,home_icon(row),281,87,16);
    ok=ok&&text(r,small,318,81,UI_ACCENT,home_eyebrow(row));
    ok=ok&&ui_text_fit(r,f,272,114,336,UI_TEXT,home_name(row));
    const char *d1,*d2;home_desc(row,&d1,&d2);
    if(row==HOME_BRIGHT||row==HOME_VOLUME){
        int pct=-1;
        if(row==HOME_BRIGHT&&brightness>=0)pct=brightness*100/bright_max;
        if(row==HOME_VOLUME&&volume>=0)pct=volume;
        if(pct>=0){
            char v[32];snprintf(v,sizeof(v),"%d%%",pct);
            ok=ok&&text(r,big,272,146,UI_TEXT,v);
            ui_progress(r,272,202,336,9,pct,UI_ACCENT);
            ok=ok&&ui_text_fit(r,small,272,222,336,UI_MUTED,d1);
            ok=ok&&ui_text_fit(r,small,272,246,336,UI_MUTED,d2);
            ok=ok&&ui_pill(r,small,272,286,24,I18N("overlay.left_right_live"),UI_SURFACE3,UI_TEXT2);
        }else{
            ok=ok&&text(r,f,272,150,UI_MUTED,I18N("overlay.unavailable"));
            ok=ok&&ui_text_fit(r,small,272,222,336,UI_MUTED,d1);
        }
    }else if(row==HOME_POINTER){
        for(int i=0;i<4;i++){
            int y=160+i*38;
            bool s=i==draft_src;
            if(s)ui_focus_panel(r,272,y,336,32,10,true,false);
            else ui_panel(r,272,y,336,32,10,UI_SURFACE2,UI_STROKE);
            SDL_Color c=s?UI_ACCENT:UI_MUTED;
            ui_disc(r,286,y+16,7,UI_STROKE);
            ui_disc(r,286,y+16,5,UI_SURFACE);
            if(s)ui_disc(r,286,y+16,3,UI_ACCENT);
            ok=ok&&ui_text_fit(r,small,304,y+7,270,s?UI_TEXT:UI_TEXT2,ui_source_name(i));
            if(i==mouse_src)ok=ok&&text(r,small,604-tw(small,I18N("overlay.active")),y+7,UI_ACCENT2,I18N("overlay.active"));
        }
        ok=ok&&ui_text_fit(r,small,272,320,336,UI_MUTED,d1);
        ok=ok&&ui_text_fit(r,small,272,342,336,UI_MUTED,d2);
        const char *mv=draft_src==PTR_LEFT?I18N("overlay.left_stick_moves"):draft_src==PTR_RIGHT?I18N("overlay.right_stick_moves"):draft_src==PTR_DPAD?I18N("overlay.d_pad_moves"):I18N("overlay.pointer_off");
        char chint[128];snprintf(chint,sizeof(chint),I18N("overlay.s_l2_click_r2_right"),mv);
        ok=ok&&ui_text_fit(r,small,272,368,336,UI_ACCENT2,chint);
    }else if(row==HOME_BIND){
        const char *face[4]={"A","B","X","Y"};
        for(int i=0;i<4;i++){
            int y=154+i*36;
            ui_panel(r,264,y,352,32,10,UI_SURFACE2,UI_STROKE);
            ok=ok&&ui_keycap(r,f,272,y+2,30,28,face[i],false);
            char raw[64];const char *lv=label(draft[i],raw);
            ok=ok&&ui_text_fit(r,f,314,y+3,200,UI_TEXT,lv);
            if(i<3&&(turbo_draft&(1u<<i))){
                const char *tag=(turbo_draft&(1u<<(i+SELECT_ROW)))?I18N("overlay.turbo_latch"):I18N("overlay.turbo_hold");
                ok=ok&&text(r,small,588-tw(small,tag),y+9,UI_ACCENT2,tag);
            }
        }
        ok=ok&&ui_text_fit(r,small,272,314,336,UI_MUTED,d1);
        ok=ok&&ui_text_fit(r,small,272,336,336,UI_MUTED,d2);
    }else if(row==HOME_STICK){
        ok=ok&&paint_stick_axis(r,small,340,200,36,I18N("overlay.left"),raw_left.x,raw_left.y);
        ok=ok&&paint_stick_axis(r,small,500,200,36,I18N("overlay.right"),raw_right.x,raw_right.y);
        char s[96];
        snprintf(s,sizeof(s),"%s %d%%   %s %.2fx",I18N("overlay.deadzone"),(int)(stick_deadzone*100+0.5f),I18N("overlay.curve"),stick_curve);
        ok=ok&&ui_text_fit(r,small,272,304,336,UI_ACCENT2,s);
        ok=ok&&ui_text_fit(r,small,272,330,336,UI_MUTED,d1);
        ok=ok&&ui_text_fit(r,small,272,352,336,UI_MUTED,d2);
    }else{
        const char *btn=I18N("overlay.open");SDL_Color bg=UI_ACCENT,fg=UI_ACCENT_INK;
        bool danger=false,warn=false;
        if(row==HOME_BACKUP){btn=I18N("overlay.back_up_now");}
        else if(row==HOME_RESTORE){btn=restore_pending()?I18N("overlay.queued"):I18N("overlay.choose_backup");warn=restore_pending();}
        else if(row==HOME_LANG){btn=I18N("overlay.english");}
        else if(row==HOME_SAVE){btn=dirty_layout(draft)?I18N("overlay.save_changes"):I18N("overlay.saved");warn=dirty_layout(draft);if(!dirty_layout(draft)){bg=UI_SURFACE3;fg=UI_TEXT2;}}
        else if(row==HOME_RESUME){btn=I18N("overlay.resume");}
        else if(row==HOME_EXIT){btn=I18N("overlay.quit_game");bg=UI_DANGER_BG;fg=UI_DANGER;danger=true;}
        if(warn){bg=UI_SURFACE3;fg=UI_WARN;}
        int bw=tw(small,btn)+28;
        ui_round_rect(r,272,158,bw,30,10,danger?UI_DANGER:(warn?UI_WARN:UI_ACCENT));
        ui_round_rect(r,273,159,bw-2,28,9,bg);
        ok=ok&&text(r,small,286,164,fg,btn);
        ok=ok&&ui_text_fit(r,small,272,220,336,UI_MUTED,d1);
        ok=ok&&ui_text_fit(r,small,272,244,336,UI_MUTED,d2);
        if(row==HOME_RESTORE&&restore_pending())ok=ok&&ui_pill(r,small,272,288,24,I18N("overlay.applied_next_launch"),UI_SURFACE3,UI_WARN);
        if(row==HOME_EXIT)ok=ok&&ui_text_fit(r,small,272,300,336 ,UI_MUTED,I18N("overlay.or_hold_select_start_in_game"));
    }
    ok=ok&&paint_status_line(r,small,status);
    const char *keys[]={"A","B","FN"};const char *labs[]={I18N("overlay.select"),I18N("overlay.resume_2"),I18N("overlay.close")};
    paint_footer(r,small,keys,labs,3);
    if(ok)ui_present(r);
    return ok;
}
static bool paint_bindings(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],const char *status){
    bool ok=paint_topbar(r,f,small);
    char sub[128];snprintf(sub,sizeof(sub),I18N("overlay.24_controls_item_d"),row+1);
    ok=ok&&paint_heading(r,f,small,I18N("overlay.controls"),sub);
    ui_panel(r,16,120,356,268,16,UI_SURFACE,UI_STROKE);
    int visible=7,first=row>=visible?row-(visible-1):0;
    for(int k=0;k<visible;k++){
        int i=first+k;if(i>=NKEY)break;
        int ry=126+k*36;
        bool sel=i==row;
        if(sel)ui_focus_panel(r,22,ry,344,32,10,true,false);
        else if(k>0)ui_round_rect(r,38,ry-2,312,1,0,UI_SURFACE2);
        ok=ok&&ui_text_fit(r,f,34,ry+3,116,sel?UI_TEXT:UI_TEXT2,ui_name(i));
        char buf[64];const char *v=label(draft[i],buf);
        if(i<SELECT_ROW&&(turbo_draft&(1u<<i))){
            const char *tag=(turbo_draft&(1u<<(i+SELECT_ROW)))?I18N("overlay.latch"):I18N("overlay.hold");
            ok=ok&&text(r,small,150,ry+8,UI_ACCENT2,tag);
        }
#ifdef NGP_SESSION_MOUSE
        if(pointer_owns_row(i,draft_src))ok=ok&&text(r,small,150,ry+8,UI_MUTED,I18N("overlay.pointer"));
#endif
        char vv[64];ui_shorten(v,vv,sizeof(vv),ui_en?14:8);
        ok=ok&&text(r,small,358-tw(small,vv)-8,ry+8,UI_ACCENT, vv);
    }
    ui_panel(r,384,120,240,268,16,UI_SURFACE,UI_STROKE);
    ok=ok&&text(r,small,400,134,UI_ACCENT2,I18N("overlay.selected"));
    ok=ok&&ui_text_fit(r,f,400,156,208,UI_TEXT,ui_name(row));
    char cur[64];const char *lab=label(draft[row],cur);
    char piece[64];ui_shorten(lab,piece,sizeof(piece),ui_en?14:7);
    ok=ok&&ui_keycap(r,f,400,194,208,38,piece,false);
    ok=ok&&ui_text_fit(r,small,400,238,208,UI_TEXT2,I18N("overlay.j_k_u_keys_sent_to_game"));
    ok=ok&&ui_text_fit(r,small,400,258,208,UI_MUTED,I18N("overlay.not_ocr_a_opens_picker"));
#ifdef NGP_SESSION_MOUSE
    if(row<SELECT_ROW){
        const char *tm=!(turbo_draft&(1u<<row))?I18N("overlay.off_2"):(turbo_draft&(1u<<(row+SELECT_ROW)))?I18N("overlay.latch_2"):I18N("overlay.hold");
        ok=ok&&text(r,small,400,282,UI_MUTED,I18N("overlay.turbo"));
        ok=ok&&ui_text_fit(r,small,466,282,146,UI_ACCENT2,tm);
    }
    if(pointer_owns_row(row,draft_src))ok=ok&&ui_text_fit(r,small,400,304,204,UI_WARN,I18N("overlay.this_group_drives_the_pointer"));
#endif
    ok=ok&&ui_text_fit(r,small,400,330,204,UI_MUTED,I18N("overlay.save_from_home"));
    ok=ok&&paint_status_line(r,small,status);
    const char *keys[]={"A","Y","X","B"};const char *labs[]={I18N("overlay.edit"),I18N("overlay.turbo_2"),I18N("overlay.defaults"),I18N("overlay.back")};
    paint_footer(r,small,keys,labs,4);
    if(ok)ui_present(r);
    return ok;
}
static bool paint_pointer(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],const char *status){
    (void)draft;
    bool ok=paint_topbar(r,f,small);
    ok=ok&&paint_heading(r,f,small,I18N("overlay.mouse_pointer"),I18N("overlay.choose_which_input_moves_the_arrow_curso"));
    for(int i=0;i<4;i++){
        int x=i%2?328:16,y=i<2?124:246;
        bool sel=i==row;
        ui_focus_panel(r,x,y,296,110,16,sel,false);
        ui_round_rect(r,x+16,y+16,34,34,11,UI_SURFACE3);
        SDL_SetRenderDrawColor(r,sel?UI_ACCENT.r:UI_MUTED.r,sel?UI_ACCENT.g:UI_MUTED.g,sel?UI_ACCENT.b:UI_MUTED.b,255);
        icon(r,1,x+25,y+25,16);
        ok=ok&&ui_text_fit(r,f,x+62,y+16,196,UI_TEXT,ui_source_name(i));
        ok=ok&&ui_text_fit(r,small,x+16,y+62,260,sel?UI_TEXT2:UI_MUTED,ui_source_desc(i));
        int rx=x+264,ry=y+25;
        ui_disc(r,rx,ry,8,sel?UI_ACCENT:UI_STROKE);
        ui_disc(r,rx,ry,6,sel?UI_SELECT:UI_SURFACE);
        if(sel)ui_disc(r,rx,ry,4,UI_ACCENT);
        if(i==mouse_src)ok=ok&&ui_pill(r,small,x+16,y+80,20,I18N("overlay.active_2"),UI_SURFACE3,UI_ACCENT2);
    }
    ok=ok&&ui_text_fit(r,small,20,366,600,UI_TEXT2,I18N("overlay.move_chosen_source_click_l2_left_r2_righ"));
    ok=ok&&ui_text_fit(r,small,20,386,600,UI_MUTED,I18N("overlay.a_b_x_y_remain_keyboard_keys_not_mouse_c"));
    char psp[96];snprintf(psp,sizeof(psp),ui_en?"Pointer speed %d%% (D-pad left/right or L1/R1)":"指针速度 %d%%（十字左右 或 L1/R1）",(int)(pointer_speed*100.0f+0.5f));
    ok=ok&&ui_text_fit(r,small,20,406,600,UI_ACCENT2,psp);
    ok=ok&&paint_status_line(r,small,status);
    const char *keys[]={"A","B","FN"};const char *labs[]={I18N("overlay.select_2"),I18N("overlay.back"),I18N("overlay.close")};
    paint_footer(r,small,keys,labs,3);
    if(ok)ui_present(r);
    return ok;
}
static bool paint_stick_test(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,const char *status){
    bool ok=paint_topbar(r,f,small);
    ok=ok&&paint_heading(r,f,small,I18N("overlay.stick_controller_test"),I18N("overlay.live_axes_buttons_response_curve_and_cli"));
    ui_panel(r,16,116,292,132,16,UI_SURFACE,UI_STROKE);
    ok=ok&&paint_stick_axis(r,small,92,186,34,I18N("overlay.left"),raw_left.x,raw_left.y);
    ok=ok&&paint_stick_axis(r,small,232,186,34,I18N("overlay.right"),raw_right.x,raw_right.y);
    ui_panel(r,16,258,292,144,16,UI_SURFACE,UI_STROKE);
    ok=ok&&text(r,small,30,266,UI_ACCENT2,I18N("overlay.buttons"));
    for(int i=0;i<12;i++){
        int col=i%4,rw=i/4;
        int x=28+col*67,y=286+rw*30;
        char nm[32];ui_shorten(ui_name(i),nm,sizeof(nm),ui_en?9:5);
        bool down=test_pressed[slots[i]];
        ui_focus_panel(r,x,y,62,26,8,down,false);
        ok=ok&&ui_text_fit(r,small,x+4,y+5,54,down?UI_ACCENT:UI_TEXT2,nm);
    }
    ui_panel(r,316,116,308,168,16,UI_SURFACE,UI_STROKE);
    ok=ok&&text(r,small,332,124,UI_ACCENT2,I18N("overlay.response"));
    int dp=(int)(stick_deadzone*100+0.5f),cp=(int)(stick_curve*100+0.5f);
    char dz[32],cv[32];snprintf(dz,sizeof(dz),"%d%%",dp);snprintf(cv,sizeof(cv),"%.2fx",stick_curve);
    ok=ok&&text(r,small,332,148,UI_MUTED,I18N("overlay.deadzone"));
    ok=ok&&text(r,small,482-tw(small,dz),148,UI_ACCENT,dz);
    ui_progress(r,332,176,140,6,dp*2,UI_ACCENT);
    ok=ok&&text(r,small,332,198,UI_MUTED,I18N("overlay.curve"));
    ok=ok&&text(r,small,482-tw(small,cv),198,UI_ACCENT,cv);
    ui_progress(r,332,226,140,6,(cp-50)/2,UI_ACCENT);
    char sp[64];snprintf(sp,sizeof(sp),ui_en?"Pointer speed %d%% (L1/R1)":"指针速度 %d%% (L1/R1)",(int)(pointer_speed*100.0f+0.5f));
    ok=ok&&ui_text_fit(r,small,332,244,276,UI_ACCENT2,sp);
    (void)cv;
    int gx=496,gy=148,gw=112,gh=112;
    ui_panel(r,gx,gy,gw,gh,10,UI_SURFACE2,UI_STROKE);
    int lx=-1,ly=-1;
    for(int k=0;k<=36;k++){
        float x=k/36.0f,y=0;if(x>stick_deadzone)y=powf((x-stick_deadzone)/(1.0f-stick_deadzone),stick_curve);
        int px=gx+5+(int)(x*(gw-10)),py=gy+gh-5-(int)(clampf(y,0,1)*(gh-10));
        if(lx>=0){SDL_SetRenderDrawColor(r,UI_ACCENT.r,UI_ACCENT.g,UI_ACCENT.b,255);SDL_RenderDrawLine(r,ui_px(lx),ui_px(ly),ui_px(px),ui_px(py));}
        lx=px;ly=py;
    }
    ui_panel(r,316,294,308,108,16,UI_SURFACE,UI_STROKE);
    ok=ok&&text(r,small,332,302,UI_ACCENT2,I18N("overlay.click_test"));
    char clicks[64];snprintf(clicks,sizeof(clicks),I18N("overlay.u_clicks"),click_count);
    ok=ok&&text(r,f,332,334,UI_TEXT,clicks);
    ok=ok&&ui_text_fit(r,small,332,370,176,UI_MUTED,I18N("overlay.click_the_target_with_mouse_l"));
    int tx=566,ty=348,tr=28;
    ui_disc(r,tx,ty,tr,UI_SURFACE3);
    ui_disc(r,tx,ty,tr-3,UI_SURFACE2);
    int px=(int)test_x,py=(int)test_y;
    SDL_SetRenderDrawColor(r,UI_WARN.r,UI_WARN.g,UI_WARN.b,255);
    SDL_RenderDrawLine(r,ui_px(px-8),ui_px(py),ui_px(px+8),ui_px(py));
    SDL_RenderDrawLine(r,ui_px(px),ui_px(py-8),ui_px(px),ui_px(py+8));
    ok=ok&&paint_status_line(r,small,status);
    const char *keys[]={"B",I18N("overlay.d_pad")};const char *labs[]={I18N("overlay.back"),I18N("overlay.tune")};
    paint_footer(r,small,keys,labs,2);
    if(ok)ui_present(r);
    return ok;
}
static bool paint_restore_pick(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const char *status){
    bool ok=paint_topbar(r,f,small);
    ok=ok&&paint_heading(r,f,small,I18N("overlay.restore_saves"),I18N("overlay.save_files_only_not_a_save_state"));
    ui_panel(r,16,120,608,268,16,UI_SURFACE,UI_STROKE);
    int visible=5,first=row>=visible?row-(visible-1):0;
    if(snap_n<=0){
        ok=ok&&text(r,f,40,190,UI_MUTED,I18N("overlay.no_backups_yet"));
    }
    for(int k=0;k<visible;k++){
        int i=first+k;if(i>=snap_n)break;
        int ry=128+k*50;
        bool sel=i==row;
        if(sel)ui_focus_panel(r,24,ry,592,44,11,true,false);
        else if(k>0)ui_round_rect(r,44,ry-3,552,1,0,UI_SURFACE2);
        char num[32];snprintf(num,sizeof(num),I18N("overlay.backup_02d"),i+1);
        ok=ok&&ui_pill(r,small,38,ry+10,24,num,sel?UI_ACCENT:UI_SURFACE3,sel?UI_ACCENT_INK:UI_TEXT2);
        char when[40];snprintf(when,sizeof(when),"%.19s",snap_when[i]);
        if(strlen(when)>10&&when[10]=='T')when[10]=' ';
        ok=ok&&ui_text_fit(r,f,146,ry+6,410,sel?UI_TEXT:UI_TEXT2,when);
        if(sel)ok=ok&&text(r,small,604-tw(small,"A"),ry+12,UI_ACCENT,"A");
    }
    if(snap_n>visible)ok=ok&&text(r,small,590-tw(small,"1-5 / 8"),374,UI_MUTED,"");
    ok=ok&&paint_status_line(r,small,status);
    const char *keys[]={"A","B"};const char *labs[]={I18N("overlay.choose"),I18N("overlay.back")};
    paint_footer(r,small,keys,labs,2);
    if(ok)ui_present(r);
    return ok;
}
static bool paint_confirm(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,enum Page page,int row,int picked,const char *status){
    (void)status;
    draw_backdrop(r);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    ui_alpha=255;ink(r,2,4,8,184);
    SDL_Rect scrim={0,0,ui_px(640),ui_px(480)};SDL_RenderFillRect(r,&scrim);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    bool restore=page==RESTORE_CONFIRM;
    int mx=76,my=70,mw=488,mh=340;
    ui_panel(r,mx,my,mw,mh,20,UI_SURFACE,restore?UI_STROKE:UI_DANGER);
    SDL_Color badge=restore?UI_WARN:UI_DANGER;
    ui_round_rect(r,mx+24,my+22,40,40,12,restore?UI_SURFACE3:UI_DANGER_BG);
    SDL_SetRenderDrawColor(r,badge.r,badge.g,badge.b,255);
    icon(r,restore?4:7,mx+36,my+34,16);
    bool ok=true;
    ok=ok&&text(r,f,mx+78,my+22,UI_TEXT,restore?I18N("overlay.restore_saves_2"):I18N("overlay.quit_game_2"));
    ok=ok&&text(r,small,mx+78,my+50,badge,restore?I18N("overlay.file_backup_not_a_save_state"):I18N("overlay.destructive_action_confirm"));
    if(restore){
        ok=ok&&ui_text_wrap(r,small,mx+24,my+82,mw-48,22,UI_TEXT2,I18N("overlay.current_saves_are_backed_up_first_the_ch"),2);
        ui_panel(r,mx+24,my+132,mw-48,48,10,UI_SURFACE2,UI_STROKE);
        char when[40];snprintf(when,sizeof(when),"%.19s",picked>=0&&picked<snap_n?snap_when[picked]:"");
        if(strlen(when)>10&&when[10]=='T')when[10]=' ';
        char info[112];snprintf(info,sizeof(info),I18N("overlay.backup_02d_s"),picked+1,when);
        ok=ok&&ui_text_fit(r,small,mx+38,my+144,mw-72,UI_TEXT2,info);
    }else{
        ok=ok&&ui_text_wrap(r,small,mx+24,my+88,mw-48,22,UI_TEXT2,I18N("overlay.the_game_closes_and_returns_to_emulation"),2);
        ok=ok&&ui_text_wrap(r,small,mx+24,my+134,mw-48,22,UI_MUTED,I18N("overlay.unsaved_game_progress_may_be_lost"),2);
    }
    int oy=restore?my+192:my+176;
    for(int i=0;i<2;i++){
        int y=oy+i*54;bool sel=i==row;bool danger=i==1;
        if(sel)ui_focus_panel(r,mx+24,y,mw-48,44,11,true,danger);
        else ui_panel(r,mx+24,y,mw-48,44,11,UI_SURFACE2,UI_STROKE);
        const char *t0=restore?(i==0?I18N("overlay.cancel_back_to_backups"):I18N("overlay.restore_on_next_launch")):
                                (i==0?I18N("overlay.cancel_keep_playing"):I18N("overlay.quit_game"));
        ok=ok&&ui_text_fit(r,f,mx+42,y+8,mw-104,sel?(danger?UI_DANGER:UI_TEXT):UI_TEXT2,t0);
        if(sel)ok=ok&&text(r,small,mx+mw-48,y+13,danger?UI_DANGER:UI_ACCENT,"A");
    }
    ok=ok&&text(r,small,mx+24,my+mh-26,UI_MUTED,I18N("overlay.a_confirm_b_cancel"));
    if(ok)ui_present(r);
    return ok;
}
#ifdef NGP_FREE_KEYS
static bool paint(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,enum Page page,int row,const int draft[NKEY],const char *status){
    if(page==STICK_TEST)return paint_stick_test(r,f,small,status);
    if(page==HOME)return paint_home_deck(r,f,small,row,draft,status);
    if(page==BINDINGS)return paint_bindings(r,f,small,row,draft,status);
    if(page==POINTER_SOURCE)return paint_pointer(r,f,small,row,draft,status);
    if(page==RESTORE_PICK)return paint_restore_pick(r,f,small,row,status);
    if(page==RESTORE_CONFIRM||page==EXIT_CONFIRM)return paint_confirm(r,f,small,page,row,ui_picked,status);
    return paint_home_deck(r,f,small,0,draft,status);
}
#else
static bool paint(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,enum Page page,int row,const int draft[NKEY],const char *status){
    (void)draft;(void)status;
    bool ok=paint_topbar(r,f,small);
    static const char *item_keys[]={"overlay.home_controls","overlay.home_stick_pointer_test","overlay.home_mouse_pointer","overlay.home_brightness","overlay.home_volume","overlay.home_back_up_saves","overlay.home_restore_saves","overlay.home_save_settings","overlay.home_resume_game","overlay.home_quit_game"};
    const char *items[10];for(int q=0;q<10;q++)items[q]=I18N(item_keys[q]);
    ok=ok&&paint_heading(r,f,small,page==HOME?I18N("overlay.home"):I18N("overlay.settings"),"");
    ui_panel(r,16,120,608,268,16,UI_SURFACE,UI_STROKE);
    for(int i=0;i<HOME_ROWS;i++){
        int y=132+i*34;bool sel=i==row;
        if(sel)ui_focus_panel(r,24,y,592,30,9,true,false);
        ok=ok&&ui_text_fit(r,f,36,y+2,560,sel?UI_TEXT:UI_TEXT2,items[i<10?i:0]);
    }
    const char *keys[]={"A","B"};const char *labs[]={I18N("overlay.select"),I18N("overlay.back")};
    paint_footer(r,small,keys,labs,2);
    if(ok)ui_present(r);
    return ok;
}
#endif
static int ui_focus;
static int ui_picked;
static bool paint_page_only(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,enum Page page,int row,const int draft[NKEY],const char *status){
    ui_alpha=255;ui_dy=0;
#ifdef NGP_FREE_KEYS
    return page==KEYBOARD?paint_grid(r,f,small,row,draft,ui_focus):paint(r,f,small,page,row,draft,status);
#else
    return paint(r,f,small,page,row,draft,status);
#endif
}

static void ui_frame_cleanup(void){
    if(ui_frame_last){SDL_DestroyTexture(ui_frame_last);ui_frame_last=NULL;}
    if(ui_frame_work){SDL_DestroyTexture(ui_frame_work);ui_frame_work=NULL;}
    ui_frame_w=ui_frame_h=0;ui_frame_have=false;ui_offscreen=false;
}
static bool ui_render_page_tex(SDL_Renderer *r,SDL_Texture *tex,TTF_Font *f,TTF_Font *small,enum Page page,int row,const int draft[NKEY],const char *status){
    SDL_Rect saved;SDL_RenderGetViewport(r,&saved);
    if(SDL_SetRenderTarget(r,tex)!=0)return false;
    SDL_Rect view=ui_view_set?ui_view_rect:(SDL_Rect){0,0,ui_frame_w,ui_frame_h};
    SDL_RenderSetViewport(r,&view);
    SDL_SetRenderDrawColor(r,UI_BG.r,UI_BG.g,UI_BG.b,255);
    SDL_RenderClear(r);
    ui_offscreen=true;
    bool ok=paint_page_only(r,f,small,page,row,draft,status);
    ui_offscreen=false;
    SDL_SetRenderTarget(r,NULL);
    SDL_RenderSetViewport(r,&saved);
    return ok;
}
static void ui_blit_frame(SDL_Renderer *r,SDL_Texture *tex,int ow,int oh,float alpha,float scale,float dy){
    if(!tex||alpha<=0.001f)return;
    int w=(int)(ow*scale+0.5f),h=(int)(oh*scale+0.5f);
    SDL_Rect dst={(ow-w)/2,(oh-h)/2+(int)(dy*ui_density+(dy<0?-0.5f:0.5f)),w,h};
    SDL_SetTextureBlendMode(tex,SDL_BLENDMODE_BLEND);
    SDL_SetTextureAlphaMod(tex,(Uint8)(alpha*255.0f+0.5f));
    SDL_RenderCopy(r,tex,NULL,&dst);
}
static bool show_page(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,enum Page page,int row,const int draft[NKEY],const char *status,bool anim){
    if(!anim || motion_reduced())return paint_page_only(r,f,small,page,row,draft,status);
    int ow=0,oh=0;
    if(SDL_GetRendererOutputSize(r,&ow,&oh)!=0||ow<1||oh<1)
        return paint_page_only(r,f,small,page,row,draft,status);
    if(!ui_frame_last||!ui_frame_work||ui_frame_w!=ow||ui_frame_h!=oh){
        ui_frame_cleanup();
        ui_frame_last=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,ow,oh);
        ui_frame_work=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,ow,oh);
        ui_frame_w=ow;ui_frame_h=oh;
    }
    if(!ui_frame_last||!ui_frame_work)
        return paint_page_only(r,f,small,page,row,draft,status);
    /* First page: render once and present. Later page changes render the new
     * page offscreen and composite last -> new with transform + opacity only. */
    if(!ui_frame_have){
        bool ok=ui_render_page_tex(r,ui_frame_work,f,small,page,row,draft,status);
        if(!ok){ui_offscreen=false;return false;}
        SDL_RenderSetViewport(r,NULL);
        SDL_SetRenderDrawColor(r,UI_BG.r,UI_BG.g,UI_BG.b,255);SDL_RenderClear(r);
        ui_blit_frame(r,ui_frame_work,ow,oh,1.0f,1.0f,0.0f);
        SDL_RenderPresent(r);
        SDL_Texture *tmp=ui_frame_last;ui_frame_last=ui_frame_work;ui_frame_work=tmp;
        ui_frame_have=true;
        if(ui_view_set)SDL_RenderSetViewport(r,&ui_view_rect);
        return true;
    }
    if(!ui_render_page_tex(r,ui_frame_work,f,small,page,row,draft,status))return false;
    Uint32 start=SDL_GetTicks();
    for(;;){
        Uint32 now=SDL_GetTicks();
        float t=(float)(now-start)/(float)MOTION_NORMAL_MS;
        if(t>1.0f)t=1.0f;
        float e=motion_ease_emphasized(t);
        SDL_RenderSetViewport(r,NULL);
        SDL_SetRenderDrawColor(r,UI_BG.r,UI_BG.g,UI_BG.b,255);SDL_RenderClear(r);
        /* Symmetric exit + enter: transform/opacity only, no layout reflow. */
        ui_blit_frame(r,ui_frame_last,ow,oh,1.0f-e,1.0f-0.02f*e,-8.0f*e);
        ui_blit_frame(r,ui_frame_work,ow,oh,e,0.98f+0.02f*e,16.0f*(1.0f-e));
        SDL_RenderPresent(r);
        if(t>=1.0f)break;
        SDL_Delay(16);
    }
    SDL_Texture *tmp=ui_frame_last;ui_frame_last=ui_frame_work;ui_frame_work=tmp;
    if(ui_view_set)SDL_RenderSetViewport(r,&ui_view_rect);
    return true;
}

/* A player-owned button that was held at menu entry may be released inside
 * the menu. Deliver that release on resume instead of leaving it stuck. */
/* At most three actions per physical button, plus two axes. */
static SDL_Event pending[3*(SDL_CONTROLLER_BUTTON_MAX+8)+8];static int pend_n,pend_i;
#ifdef NGP_FREE_KEYS
static void queue_binding(SDL_Event source,int binding,bool press){
    for(;binding;binding>>=8){
        int k=binding&255;if(!k)continue;
        if(press){if(owners[k]++)continue;}else if(--owners[k])continue;
        SDL_Event edge=source;free_event(&edge,k,press);pending[pend_n++]=edge;
    }
}
#endif
#ifdef NGP_SESSION_MOUSE
/* At most one transition per poll cycle, never replay missed pulses. Down/up
 * go through the same ownership counters as ordinary keys and mouse clicks. */
static struct Pulse { int binding; bool on; Uint32 due; } pulses[SELECT_ROW];
static unsigned pulsing;
static void pulse_start(int row,int binding,Uint32 now){
    pulses[row]=(struct Pulse){binding,true,now+80};pulsing|=1u<<row;
}
static void pulse_stop(int row,SDL_Event e){
    if(pulses[row].on)queue_binding(e,pulses[row].binding,false);
    pulses[row]=(struct Pulse){0};pulsing&=~(1u<<row);down[slots[row]]=0;
}
static void pulse_cancel(SDL_Event e){
    for(int i=0;i<SELECT_ROW;i++)if(pulsing&(1u<<i))pulse_stop(i,e);
}
static void pulse_tick(Uint32 now){
    SDL_Event e;SDL_zero(e);e.common.timestamp=now;
    for(int i=0;i<SELECT_ROW;i++)if((pulsing&(1u<<i)) && SDL_TICKS_PASSED(now,pulses[i].due)){
        pulses[i].on=!pulses[i].on;pulses[i].due=now+80;
        queue_binding(e,pulses[i].binding,pulses[i].on);
    }
}
/* Axis directions have their own held bindings, separate from D-pad buttons.
 * Release the old sign before pressing the new one; diagonals keep both axes. */
static int stick_down[8];
/* Track right tilt during the modal loop as well. Changing a source while
 * tilted must not send an inherited keystroke or move the pointer on resume. */
static bool right_event(const SDL_Event *e){return e->type==SDL_CONTROLLERAXISMOTION && (e->caxis.axis==SDL_CONTROLLER_AXIS_RIGHTX || e->caxis.axis==SDL_CONTROLLER_AXIS_RIGHTY);}
static void track_right(const SDL_Event *e){if(e->caxis.axis==SDL_CONTROLLER_AXIS_RIGHTX)raw_right.x=e->caxis.value;else raw_right.y=e->caxis.value;}
static bool right_centered(void){return abs(raw_right.x)<=STICK_CENTER && abs(raw_right.y)<=STICK_CENTER;}
static void stick_edge(SDL_Event e,int dir,bool on){
    if(on && !stick_down[dir]){stick_down[dir]=idx[STICK_ROW+dir]+1;
        fprintf(stderr,"[in] stick dir=%d down key=%d\n",dir,stick_down[dir]-1);
        queue_binding(e,stick_down[dir]-1,true);}
    else if(!on && stick_down[dir]){queue_binding(e,stick_down[dir]-1,false);
        fprintf(stderr,"[in] stick dir=%d up key=%d\n",dir,stick_down[dir]-1);
        stick_down[dir]=0;}
}
static void stick_motion(SDL_Event e){
    int first=right_event(&e)?4:0,v=e.caxis.value;
    if(e.caxis.axis==SDL_CONTROLLER_AXIS_LEFTX || e.caxis.axis==SDL_CONTROLLER_AXIS_RIGHTX)first+=2;
    int dead=(int)(stick_deadzone*32768.0f);if(dead<1800)dead=1800;int hold=(int)(dead*0.8f);
    bool neg=v<-(stick_down[first]?hold:dead),pos=v>(stick_down[first+1]?hold:dead);
    if(!neg)stick_edge(e,first,false);
    if(!pos)stick_edge(e,first+1,false);
    if(neg)stick_edge(e,first,true);
    if(pos)stick_edge(e,first+1,true);
}
#include "system-taps.h"
#endif
static void test_move_pointer(void){
    Uint32 now=SDL_GetTicks();if(!test_tick){test_tick=now;return;}
    Uint32 dt=now-test_tick;if(dt<12)return;test_tick=now;if(dt>40)dt=40;
    int ax=0,ay=0;
    if(mouse_src==PTR_LEFT){ax=raw_left.x;ay=raw_left.y;}
    else if(mouse_src==PTR_RIGHT){ax=raw_right.x;ay=raw_right.y;}
    else if(mouse_src==PTR_DPAD){
        ax=(test_pressed[SDL_CONTROLLER_BUTTON_DPAD_RIGHT]?28000:0)-(test_pressed[SDL_CONTROLLER_BUTTON_DPAD_LEFT]?28000:0);
        ay=(test_pressed[SDL_CONTROLLER_BUTTON_DPAD_DOWN]?28000:0)-(test_pressed[SDL_CONTROLLER_BUTTON_DPAD_UP]?28000:0);
    }
    if(!mouse_src)return;
    float nx=ax/32768.0f,ny=ay/32768.0f,mag=sqrtf(nx*nx+ny*ny);
    if(mag<=stick_deadzone)return;
    float out=powf((mag-stick_deadzone)/(1.0f-stick_deadzone),stick_curve);
    nx=nx*out/mag;ny=ny*out/mag;
    test_x=clampf(test_x+640.0f*0.00022f*dt*nx*pointer_speed,0,639);
    test_y=clampf(test_y+640.0f*0.00022f*dt*ny*pointer_speed,0,479);
}
static bool guide_held;
static int modal(SDL_Event *out,SDL_JoystickID joy){
    SDL_Window *w=SDL_GL_GetCurrentWindow();SDL_GLContext game=SDL_GL_GetCurrentContext();
    const char *le=getenv("FLASH_UI_LANG");
    if(le&&*le){ui_en=saved_ui_en=!strncmp(le,"en",2);}else{ui_en=saved_ui_en=false;}
    if(!w || !game || !read_base()){fprintf(stderr,"[quick-menu] no current game context/profile\n");return 0;}
    capture_thumbnail(w);
    int driver=-1;
    for(int i=0;i<SDL_GetNumRenderDrivers();i++){SDL_RendererInfo info;if(!SDL_GetRenderDriverInfo(i,&info)&&!strcmp(info.name,"opengles2")){driver=i;break;}}
    if(driver<0){fprintf(stderr,"[quick-menu] no SDL opengles2 renderer\n");return 0;}
    SDL_Renderer *r=SDL_CreateRenderer(w,driver,0);
    TTF_Font *font=NULL;
#ifdef NGP_FREE_KEYS
    TTF_Font *small=NULL;
#endif
    bool ttf=false,paused=false;int forward=0,row=0,picked=0,draft[NKEY];
    char action_notice[192]; /* lives through the next paint, unlike a block-local msg */
    enum Page page=HOME,last_page=HOME;
#ifdef NGP_FREE_KEYS
    int focus=0;
#endif
    memcpy(draft,idx,sizeof(draft));
    bool held[SDL_CONTROLLER_BUTTON_MAX];
    for(int i=0;i<SDL_CONTROLLER_BUTTON_MAX;i++)held[i]=down[i]!=0 || menu_only[i];
#ifdef NGP_SESSION_MOUSE
    sys_cancel();
    struct StickNav nav;
    if(raw_left.joy!=joy){raw_left.joy=joy;raw_left.x=raw_left.y=0;}
    arm_nav(&nav);
    turbo_draft=turbo_mask;draft_src=mouse_src;
    /* Neutralize old game directions; navigation must never leave one stuck. */
    SDL_Event neutral;SDL_zero(neutral);neutral.common.timestamp=SDL_GetTicks();
    pulse_cancel(neutral);
    for(int i=0;i<8;i++)stick_edge(neutral,i,false);
    for(int i=0;i<2;i++)if(game_axes[i]){SDL_Event *z=&pending[pend_n++];SDL_zero(*z);z->type=SDL_CONTROLLERAXISMOTION;z->caxis.which=joy;z->caxis.axis=i?SDL_CONTROLLER_AXIS_LEFTY:SDL_CONTROLLER_AXIS_LEFTX;game_axes[i]=0;}
    for(int b=0;b<SDL_CONTROLLER_BUTTON_MAX;b++){
        int bit=dir_bit(b);
        if(dirs&bit)held[b]=true;
        if(!down[b])continue;
        if(bit){queue_binding(neutral,down[b]-1,false);down[b]=0;}
    }
    mouse_stop_motion();
#endif
#ifdef NGP_SESSION_MOUSE
    brightness = bright_read();
    volume = volume_read();
#endif
    int width=0,height=0;
    if(!r || SDL_GetRendererOutputSize(r,&width,&height)!=0 || width<=0 || height<=0){
        fprintf(stderr,"[quick-menu] no drawable: %s\n",SDL_GetError());goto done;
    }
    ui_density=width/640.f < height/480.f ? width/640.f : height/480.f;
    SDL_Rect view={(width-ui_px(640))/2,(height-ui_px(480))/2,ui_px(640),ui_px(480)};
    ui_view_rect=view;ui_view_set=true;
    fprintf(stderr,"[quick-menu] drawable=%dx%d font=%d\n",width,height,ui_px(22));
    menu_bg=NULL;text_cache_clear();
    if(SDL_RenderSetViewport(r,&view)!=0 || !(ttf=(TTF_Init()==0)) ||
       !(font=open_ui_font(ui_px(22))) ||
#ifdef NGP_FREE_KEYS
       !(small=open_ui_font(ui_px(15))) ||
#endif
       !show_page(r,font,small,page,row,draft,I18N("overlay.status_game_only"),true)){
        fprintf(stderr,"[quick-menu] open failed: %s\n",SDL_GetError());goto done;
    }
    ui_large=open_ui_font(ui_px(38));if(!ui_large)ui_large=font;
    if(audio && SDL_GetAudioDeviceStatus(audio)==SDL_AUDIO_PLAYING){ SDL_PauseAudioDevice(audio,1); paused=true; }
    fprintf(stderr,"[quick-menu] opened pid=%ld joy=%d\n",(long)getpid(),joy);
    for(;;){
#ifdef NGP_SESSION_MOUSE
        volume_tick();
#endif
        SDL_Event e;int got=poll_next(&e);bool stick=false;
        if(page==STICK_TEST){
            if(got){
                if(e.type==SDL_QUIT || (e.type==SDL_CONTROLLERDEVICEREMOVED && e.cdevice.which==joy)){*out=e;forward=1;break;}
                if(e.type==SDL_CONTROLLERAXISMOTION && e.caxis.which==joy){
                    if(left_event(&e))track_left(&e);
                    else if(right_event(&e))track_right(&e);
                }else if(e.type==SDL_CONTROLLERBUTTONDOWN || e.type==SDL_CONTROLLERBUTTONUP){
                    if(e.cbutton.which!=joy)continue;
                    Uint8 b=e.cbutton.button;if(b>=SDL_CONTROLLER_BUTTON_MAX)continue;
                    if(b==SDL_CONTROLLER_BUTTON_GUIDE){
                        if(e.type==SDL_CONTROLLERBUTTONUP)guide_held=false;
                        else if(!guide_held){guide_held=true;break;}
                    }else if(e.type==SDL_CONTROLLERBUTTONUP){test_pressed[b]=false;}
                    else{
                        test_pressed[b]=true;
                        if(b==slots[1]){
                            page=HOME;row=HOME_STICK;
                            show_page(r,font,small,page,row,draft,I18N("overlay.status_stick_updated"),false);
                            continue;
                        }
                        if(b==SDL_CONTROLLER_BUTTON_DPAD_LEFT)stick_deadzone=clampf(stick_deadzone-0.02f,0.05f,0.50f);
                        else if(b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)stick_deadzone=clampf(stick_deadzone+0.02f,0.05f,0.50f);
                        else if(b==SDL_CONTROLLER_BUTTON_DPAD_UP)stick_curve=clampf(stick_curve+0.10f,0.50f,2.50f);
                        else if(b==SDL_CONTROLLER_BUTTON_DPAD_DOWN)stick_curve=clampf(stick_curve-0.10f,0.50f,2.50f);
                        else if(b==slots[4])pointer_speed=clampf(pointer_speed-0.10f,0.50f,3.00f);
                        else if(b==slots[5])pointer_speed=clampf(pointer_speed+0.10f,0.50f,3.00f);
                        int fi=face(b);
                        if(fi>=0 && fi<SELECT_ROW){
                            int keys=draft[fi];
                            for(int vv=keys;vv;vv>>=8)if((vv&255)==MOUSE_LEFT_ACTION){
                                float dx=test_x-530.0f,dy=test_y-326.0f;
                                if(dx*dx+dy*dy<=27.0f*27.0f)click_count++;
                            }
                        }
                    }
                }
            }
            test_move_pointer();
            Uint32 now=SDL_GetTicks();
            static Uint32 last_test_draw;
            if(now-last_test_draw>=50){
                const char *st=dirty_layout(draft)?I18N("overlay.unsaved_changes_save_from_home_to_apply"):I18N("overlay.active_layout");
                if(!show_page(r,font,small,STICK_TEST,0,draft,st,false))break;
                last_test_draw=now;
            }
            if(!got)SDL_Delay(8);
            continue;
        }
#ifdef NGP_SESSION_MOUSE
        if(got && right_event(&e) && e.caxis.which==joy){track_right(&e);continue;}
        if(!got || (left_event(&e) && e.caxis.which==joy)){
            if(got)track_left(&e);
            int pulse=nav_pulse(&nav,SDL_GetTicks());
            if(pulse<0){if(!got)SDL_Delay(8);continue;}
            SDL_zero(e);e.type=SDL_CONTROLLERBUTTONDOWN;e.cbutton.which=joy;e.cbutton.button=(Uint8)pulse;stick=true;
        }
#else
        if(!got){SDL_Delay(8);continue;}
#endif
        if(e.type==SDL_QUIT || (e.type==SDL_CONTROLLERDEVICEREMOVED && e.cdevice.which==joy)){*out=e;forward=1;break;}
        if(e.type!=SDL_CONTROLLERBUTTONUP && e.type!=SDL_CONTROLLERBUTTONDOWN)continue;
        if(e.cbutton.which!=joy)continue;
        Uint8 b=e.cbutton.button;if(b>=SDL_CONTROLLER_BUTTON_MAX)continue;
#ifdef NGP_SESSION_MOUSE
        if(sys_button(e,true))continue;
#endif
        if(b==SDL_CONTROLLER_BUTTON_GUIDE){
            if(e.type==SDL_CONTROLLERBUTTONUP)guide_held=false;
            else if(!guide_held){guide_held=true;break;}
        }else if(e.type==SDL_CONTROLLERBUTTONUP){
            held[b]=false;
            if(down[b]){
#ifdef NGP_FREE_KEYS
                if(face(b)>=0){queue_binding(e,down[b]-1,false);down[b]=0;continue;}else
#endif
                {e.cbutton.button=down[b]-1;}down[b]=0;pending[pend_n++]=e; }
        }else if(stick || !held[b]){
            if(!stick)held[b]=true;
#ifdef NGP_SESSION_MOUSE
            if(b==slots[0] || b==slots[1])arm_nav(&nav); /* no held repeat across a page transition */
#endif
            const char *notice=NULL;
            int rows=page==HOME?HOME_ROWS:page==POINTER_SOURCE?4:page==RESTORE_PICK?(snap_n>0?snap_n:1):(page==RESTORE_CONFIRM||page==EXIT_CONFIRM)?2:NKEY;
#ifdef NGP_FREE_KEYS
#ifdef NGP_SESSION_MOUSE
            if(page==POINTER_SOURCE && (b==slots[4] || b==slots[5])){
                pointer_speed=clampf(pointer_speed+(b==slots[5]?0.10f:-0.10f),0.50f,3.00f);
            }else if(page==POINTER_SOURCE && (b==slots[0] || b==slots[1])){
                if(b==slots[0])draft_src=row;
                page=HOME;row=dirty_layout(draft)?HOME_SAVE:HOME_BIND;
            }else
#endif
            if(page==KEYBOARD){
#ifdef NGP_SESSION_MOUSE
                if(b==slots[0]){ /* A: replace with the highlighted key (intuitive remap) */
                    if(available(row,caps[focus].vk))draft[row]=caps[focus].vk;
                }
                else if(b==slots[2])draft[row]=edit_member(draft[row],caps[focus].vk,true);
                else if(b==slots[3])draft[row]=edit_member(draft[row],caps[focus].vk,false);
#else
                if(b==slots[0]){draft[row]=caps[focus].vk;page=BINDINGS;}
#endif
                else if(b==slots[1])page=BINDINGS;
                else {
                    int dx=(b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)-(b==SDL_CONTROLLER_BUTTON_DPAD_LEFT);
                    int dy=(b==SDL_CONTROLLER_BUTTON_DPAD_DOWN)-(b==SDL_CONTROLLER_BUTTON_DPAD_UP);
                    if(!dx && !dy)continue;
                    focus=move_focus(row,focus,dx,dy);
                }
            }else
#endif
            if(b==SDL_CONTROLLER_BUTTON_DPAD_UP)row=(row+rows-1)%rows;
            else if(b==SDL_CONTROLLER_BUTTON_DPAD_DOWN)row=(row+1)%rows;
            else if(page==POINTER_SOURCE && b==SDL_CONTROLLER_BUTTON_DPAD_LEFT)pointer_speed=clampf(pointer_speed-0.10f,0.50f,3.00f);
            else if(page==POINTER_SOURCE && b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)pointer_speed=clampf(pointer_speed+0.10f,0.50f,3.00f);
#ifdef NGP_SESSION_MOUSE
            else if(page==HOME && row==HOME_BRIGHT && brightness>=0 &&
                    (b==SDL_CONTROLLER_BUTTON_DPAD_LEFT || b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)){
                int next=bright_set(brightness+(b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT?bright_step():-bright_step()));
                if(next<0)notice=I18N("overlay.backlight_write_failed_video_group");
                else{brightness=next;snprintf(action_notice,sizeof(action_notice),I18N("overlay.brightness_d_d"),brightness,bright_max);notice=action_notice;}
            }
            else if(page==HOME && row==HOME_VOLUME &&
                    (b==SDL_CONTROLLER_BUTTON_DPAD_LEFT || b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)){
                int cur=volume>=0?volume:volume_read();
                if(cur<0)notice=I18N("overlay.volume_unavailable_amixer_not_found");
                else{
                    int next=volume_set(cur+(b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT?5:-5));
                    if(next<0)notice=I18N("overlay.volume_write_failed");
                    else{volume=next;set_osd_volume(volume);snprintf(action_notice,sizeof(action_notice),I18N("overlay.volume_d"),volume);notice=action_notice;}
                }
            }
            else if(page==HOME && row==HOME_LANG &&
                    (b==SDL_CONTROLLER_BUTTON_DPAD_LEFT || b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)){
                ui_en=!ui_en;snprintf(action_notice,sizeof(action_notice),I18N("overlay.language_english"));notice=action_notice;
            }
#endif
#ifdef NGP_FREE_KEYS
            else if(page==BINDINGS && b==slots[0]){focus=focus_vk(draft[row]&255);page=KEYBOARD;}
#ifdef NGP_SESSION_MOUSE
            else if(page==BINDINGS && b==slots[3] && row<SELECT_ROW){turbo_draft=cycle_turbo(turbo_draft,row);}
#endif
            else if(page==BINDINGS && b==slots[2]){
#ifdef NGP_SESSION_MOUSE
                turbo_draft=0;draft_src=PTR_NONE;
#endif
                notice=stage_defaults(draft)?I18N("overlay.defaults_restored_save_from_home_to_appl"):I18N("overlay.defaults_unavailable_in_this_session");
            }
            else if(page==BINDINGS && b==slots[1]){page=HOME;row=dirty_layout(draft)?HOME_SAVE:HOME_BIND;}
#else
            else if(page==BINDINGS && (b==SDL_CONTROLLER_BUTTON_DPAD_LEFT || b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
                cycle_action(draft,row,b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT?1:-1);
            else if(page==BINDINGS && (b==slots[0] || b==slots[1])){
                page=HOME;row=b==slots[0]?HOME_SAVE:HOME_BIND; /* keep draft; only explicit save commits */
            }
#endif
            else if(page==HOME && b==slots[1]){break;}
            else if(page==HOME && b==slots[0]){
                if(row==HOME_BIND){page=BINDINGS;}
                else if(row==HOME_STICK){
                    page=STICK_TEST;row=0;click_count=0;memset(test_pressed,0,sizeof(test_pressed));
                    test_x=320;test_y=240;test_tick=SDL_GetTicks();raw_left.joy=raw_right.joy=joy;
                }
#ifdef NGP_SESSION_MOUSE
                else if(row==HOME_POINTER){row=draft_src;page=POINTER_SOURCE;}
#endif
                else if(row==HOME_BACKUP){
                    char *shot=thumbnail_file();
                    int rc=shot?saves_cmd_arg("backup",shot,action_notice,sizeof(action_notice)):saves_cmd("backup",action_notice,sizeof(action_notice));
                    notice=(rc==0 && action_notice[0])?action_notice:I18N("overlay.backup_failed");
                }
                else if(row==HOME_RESTORE){
                    if(saves_list()!=0)notice=I18N("overlay.could_not_read_backup_list");
                    else if(snap_n<=0)notice=I18N("overlay.no_backups_yet_back_up_first");
                    else {row=0;page=RESTORE_PICK;}
                }
                else if(row==HOME_SAVE){
                    if(!dirty_layout(draft))break;
                    bool ok=save_layout(draft);fprintf(stderr,"[quick-menu] layout saved=%d\n",ok);
                    if(ok)break;
                    notice=I18N("overlay.save_failed_changes_not_applied");
                }
                else if(row==HOME_LANG){
                    ui_en=!ui_en;snprintf(action_notice,sizeof(action_notice),I18N("overlay.language_english"));notice=action_notice;
                }
                else if(row==HOME_BRIGHT){
                    notice=I18N("overlay.left_right_adjusts_brightness_live");
                }
                else if(row==HOME_VOLUME){
                    notice=I18N("overlay.left_right_adjusts_volume_live");
                }
                else if(row==HOME_EXIT){
                    page=EXIT_CONFIRM;row=0;
                }
                else break;
            }
#ifdef NGP_FREE_KEYS
#ifdef NGP_SESSION_MOUSE
            else if((page==RESTORE_PICK || page==RESTORE_CONFIRM) && (b==slots[0] || b==slots[1])){
                int result=restore_choice(&page,&row,&picked,b==slots[0]);
                if(result>0){SDL_zero(*out);out->type=SDL_QUIT;forward=1;break;}
                if(result<0)notice=I18N("overlay.could_not_queue_restore_current_session");
            }
            else if(page==EXIT_CONFIRM && (b==slots[0] || b==slots[1])){
                bool accept=b==slots[0];
                if(!accept || row==0){page=HOME;row=HOME_EXIT;}
                else {SDL_zero(*out);out->type=SDL_QUIT;forward=1;break;}
            }
#endif
#endif
            else continue;
            if(!notice)notice=(page==RESTORE_PICK || page==RESTORE_CONFIRM)?restore_help(page)
                :page==EXIT_CONFIRM?I18N("overlay.cancel_is_default_prevents_accidental_ex")
                :dirty_layout(draft)?I18N("overlay.unsaved_changes_save_to_apply"):I18N("overlay.active_layout");
#ifdef NGP_FREE_KEYS
            ui_focus=focus;
#endif
            ui_picked=picked;
            if(!show_page(r,font,small,page,row,draft,notice,page!=last_page))break;
            last_page=page;
        }
    }
done:
    memset(test_pressed,0,sizeof(test_pressed));
#ifdef NGP_SESSION_MOUSE
    raw_right.wait_center=!right_centered();
    raw_left.wait_center=!centered(); /* don't turn a menu tilt into movement or a mouse drag on resume */
#endif
    for(int i=0;i<SDL_CONTROLLER_BUTTON_MAX;i++)menu_only[i]=held[i] && !down[i];
#ifdef NGP_FREE_KEYS
    if(small)TTF_CloseFont(small);
#endif
    /* Text textures die with TTF/renderer: clear cache first. */
    text_cache_clear();
    /* TTF_CloseFont must run before TTF_Quit; closing a mixed font after
     * TTF_Quit crashed the player when the menu resumed. */
    if(ui_large && ui_large!=font)TTF_CloseFont(ui_large);
    ui_large=NULL;
    if(font)TTF_CloseFont(font);
    if(ttf)TTF_Quit();
    clear_snapshot_texture(); /* SDL_DestroyRenderer also frees textures: don't keep dangling handles */
    ui_frame_cleanup();
    ui_view_set=false;
    if(menu_bg){SDL_DestroyTexture(menu_bg);menu_bg=NULL;}
    if(r)SDL_DestroyRenderer(r);
    if(SDL_GL_MakeCurrent(w,game)<0){fprintf(stderr,"[quick-menu] restore GL failed: %s\n",SDL_GetError());out->type=SDL_QUIT;forward=1;}
    if(paused)SDL_PauseAudioDevice(audio,0);
    /* Only the keyboard backend understands GBRS. Return it before draining
     * held-key releases so the next Flash tick excludes time spent in FN. */
    if(!forward && getenv("GAMESBOOM_RESUME_CLOCK")){
        SDL_zero(*out);out->type=SDL_USEREVENT;out->user.code=0x47425253;forward=1;
    }
    fprintf(stderr,"[quick-menu] closed pid=%ld\n",(long)getpid());return forward;
}
int SDL_PollEvent(SDL_Event *e){
    if(!poll_next){poll_next=dlsym(RTLD_NEXT,"SDL_PollEvent");fprintf(stderr,"[quick-menu] FN listener active pid=%ld\n",(long)getpid());}
#ifdef NGP_SESSION_MOUSE
    volume_tick();
#endif
    if(!e)return poll_next(NULL);
    for(;;){
        if(pend_i<pend_n){*e=pending[pend_i++];return 1;}pend_i=pend_n=0;
#ifdef NGP_SESSION_MOUSE
        sys_tick();if(pend_n)continue;
        if(free_profile() && mouse_move(e))return 1;
#endif
        int rc=poll_next(e);
#ifdef NGP_SESSION_MOUSE
        if(rc==0 && pulsing){pulse_tick(SDL_GetTicks());if(pend_n)continue;}
#endif
        if(rc<=0)return rc;
#ifdef NGP_SESSION_MOUSE
        if(pulsing && (e->type==SDL_CONTROLLERDEVICEREMOVED || (e->type==SDL_WINDOWEVENT && e->window.event==SDL_WINDOWEVENT_FOCUS_LOST))){
            SDL_Event original=*e;pulse_cancel(original);pending[pend_n++]=original;continue;
        }
        if(left_event(e)){track_left(e);if(raw_left.wait_center){if(centered())raw_left.wait_center=false;continue;}}
        if(right_event(e)){track_right(e);
            static int rstick_on;
            int act=(abs(raw_right.x)>12000 || abs(raw_right.y)>12000);
            if(act!=rstick_on){fprintf(stderr,"[in] rstick %s x=%d y=%d ptr=%.0f,%.0f\n",act?"move":"center",raw_right.x,raw_right.y,mx,my);rstick_on=act;}
            if(raw_right.wait_center){if(right_centered())raw_right.wait_center=false;continue;}}
        if(e->type==SDL_MOUSEMOTION){if(mouse_src)continue;mx=e->motion.x;my=e->motion.y;positioned=true;}
        if(e->type==SDL_CONTROLLERAXISMOTION){int a=e->caxis.axis;
            bool left=a==SDL_CONTROLLER_AXIS_LEFTX||a==SDL_CONTROLLER_AXIS_LEFTY;
            bool right=a==SDL_CONTROLLER_AXIS_RIGHTX||a==SDL_CONTROLLER_AXIS_RIGHTY;
            if((left&&mouse_src==PTR_LEFT)||(right&&mouse_src==PTR_RIGHT)){axes[a==SDL_CONTROLLER_AXIS_LEFTY||a==SDL_CONTROLLER_AXIS_RIGHTY]=e->caxis.value;continue;}
            if((left||right) && free_profile()){stick_motion(*e);continue;}
            if(left)game_axes[a==SDL_CONTROLLER_AXIS_LEFTY]=e->caxis.value;
        }
#endif
        if((e->type==SDL_JOYBUTTONDOWN || e->type==SDL_JOYBUTTONUP) && e->jbutton.button==10)continue;
        if(e->type!=SDL_CONTROLLERBUTTONDOWN && e->type!=SDL_CONTROLLERBUTTONUP)return rc;
        Uint8 b=e->cbutton.button;if(b>=SDL_CONTROLLER_BUTTON_MAX)return rc;
        fprintf(stderr,"[in] button b=%d %s which=%d\n",b,e->type==SDL_CONTROLLERBUTTONDOWN?"down":"up",e->cbutton.which);
        if(b==SDL_CONTROLLER_BUTTON_GUIDE){
            if(e->type==SDL_CONTROLLERBUTTONUP)guide_held=false;
            else if(!guide_held){ guide_held=true;if(modal(e,e->cbutton.which))return 1; }
            continue;
        }
#ifdef NGP_SESSION_MOUSE
        if(free_profile() && sys_button(*e,false))continue;
#endif
        if(menu_only[b]){if(e->type==SDL_CONTROLLERBUTTONUP)menu_only[b]=false;continue;}
#ifdef NGP_FREE_KEYS
#ifdef NGP_SESSION_MOUSE
        int bit=dir_bit(b);if(mouse_src==PTR_DPAD && bit){if(e->type==SDL_CONTROLLERBUTTONDOWN)dirs|=bit;else dirs&=~(unsigned)bit;continue;}
#endif
        int i=face(b);if(i>=0){
            bool press=e->type==SDL_CONTROLLERBUTTONDOWN;
            if(!free_profile())continue;
            if(press){if(down[b] || !idx[i])continue;down[b]=idx[i]+1;}else if(!down[b])continue;
            int key=down[b]-1;
#ifdef NGP_SESSION_MOUSE
            if(i<SELECT_ROW){
                if((pulsing&(1u<<i)) && (turbo_mask&(1u<<(i+SELECT_ROW)))){
                    if(press){pulse_stop(i,*e);menu_only[b]=true;} /* swallow stop tap's release */
                    else down[b]=0; /* released physically; pulse still owns its current phase */
                    continue;
                }
                if(!press && (pulsing&(1u<<i))){pulse_stop(i,*e);continue;}
                if(press && (turbo_mask&(1u<<i)))pulse_start(i,key,SDL_GetTicks());
            }
#endif
            if(!press)down[b]=0;
            queue_binding(*e,key,press);continue;
        }
#endif
        if(e->type==SDL_CONTROLLERBUTTONDOWN){int i=face(b);if(i>=0)e->cbutton.button=slots[idx[i]];down[b]=e->cbutton.button+1;}
        else if(down[b]){e->cbutton.button=down[b]-1;down[b]=0;}
        return rc;
    }
}
