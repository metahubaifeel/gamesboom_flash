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

/* Public SDL_ttf ABI; dArkOS provides the runtime but not its dev headers. */
typedef struct _TTF_Font TTF_Font;
extern int TTF_Init(void);
extern void TTF_Quit(void);
extern TTF_Font *TTF_OpenFont(const char *,int);
extern void TTF_CloseFont(TTF_Font *);
extern int TTF_SizeUTF8(TTF_Font *,const char *,int *,int *);
extern SDL_Surface *TTF_RenderUTF8_Blended(TTF_Font *,const char *,SDL_Color);

static float stick_deadzone=0.20f, stick_curve=1.0f;
static float saved_deadzone=0.20f, saved_curve=1.0f;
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
#define HOME_HELP "左摇杆 / 十字键导航   A 确定   FN 返回游戏"
#define HOME_HELP_HINT "改动回首页保存才生效"
#define HOME_ROWS 10
enum { HOME_BIND=0, HOME_STICK=1, HOME_POINTER=2, HOME_BRIGHT=3, HOME_VOLUME=4, HOME_BACKUP=5, HOME_RESTORE=6, HOME_SAVE=7, HOME_RESUME=8, HOME_EXIT=9 };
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
#define HOME_HELP "上下选择   A 确定   Select + Start 退出游戏"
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
#ifdef NGP_SESSION_MOUSE
    if(draft_src!=mouse_src || turbo_draft!=turbo_mask)return true;
    if(fabsf(stick_deadzone-saved_deadzone)>0.001f || fabsf(stick_curve-saved_curve)>0.001f)return true;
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
#ifdef NGP_SESSION_MOUSE
        if(dprintf(fd,"#stick_deadzone=%d\n",(int)(stick_deadzone*100.0f+0.5f))<0)good=false;
        if(dprintf(fd,"#stick_curve=%d\n",(int)(stick_curve*100.0f+0.5f))<0)good=false;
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
        if(good && rename(tmp,path)==0){ memcpy(idx,next,sizeof(idx));ok=1;
#ifdef NGP_SESSION_MOUSE
            turbo_mask=turbo_draft;mouse_src=draft_src;mouse_stop_motion();
            saved_deadzone=stick_deadzone;saved_curve=stick_curve;
#endif
         }
    }
    if(!ok)unlink(tmp);
    free(tmp);return ok;
}
static const char *label(int n,char out[64]){
    if((n>=65 && n<=90)||(n>=48 && n<=57)){out[0]=(char)n;out[1]=0;return out;}
#ifdef NGP_SESSION_MOUSE
    if(n>255){out[0]=0;for(;n;n>>=8){int k=n&255;char b[64];size_t used=strlen(out);snprintf(out+used,64-used,"%s%s",used?"+":"",k==MOUSE_LEFT_ACTION?"左键":k==MOUSE_RIGHT_ACTION?"右键":label(k,b));}return out;}
    if(n==NATIVE_SYSTEM)return "原生默认";
    if(n==MOUSE_LEFT_ACTION)return "鼠标左键";
    if(n==MOUSE_RIGHT_ACTION)return "鼠标右键";
#endif
    switch(n){case 0:return "未绑定";case 9:return "Tab";case 16:return "Shift";case 17:return "Ctrl";case 37:return "←";case 38:return "↑";case 39:return "→";case 40:return "↓";case 32:return "空格";case 13:return "回车";case 27:return "Esc";}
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
        "/usr/share/fonts/truetype/droid/DroidSansFallbackFull.ttf",
        "/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc",
        "/usr/share/fonts/TTF/DejaVuSans.ttf",NULL};
    for(int i=0;paths[i];i++){TTF_Font *f=TTF_OpenFont(paths[i],px);if(f)return f;}
    return NULL;
}
static bool text(SDL_Renderer *r,TTF_Font *font,int x,int y,SDL_Color col,const char *s){
    SDL_Surface *surf=TTF_RenderUTF8_Blended(font,s,col);if(!surf)return false;
    SDL_Rect rect={ui_px(x),ui_px(y),surf->w,surf->h}; SDL_Texture *t=SDL_CreateTextureFromSurface(r,surf);SDL_FreeSurface(surf);
    if(!t)return false;
    SDL_SetTextureAlphaMod(t,(Uint8)ui_alpha);
    int rc=SDL_RenderCopy(r,t,NULL,&rect);SDL_DestroyTexture(t);return rc==0;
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
enum Page { HOME, BINDINGS, KEYBOARD, POINTER_SOURCE, RESTORE_PICK, RESTORE_CONFIRM, STICK_TEST };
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
    return page==RESTORE_CONFIRM?"仅还原进度文件 · 不回到截图时刻"
        :"进度备份不是即时存档 · 截图仅供识别";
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
static void ui_slider(SDL_Renderer *r,int x,int y,int w,int pct){
    const SDL_Color track={38,48,62,255},accent={86,224,194,255},knob={244,247,250,255};
    if(pct<0)pct=0;if(pct>100)pct=100;
    ui_round_rect(r,x,y,w,6,3,track);
    int fw=w*pct/100;
    if(fw>2)ui_round_rect(r,x,y,fw,6,fw<6?fw/2:3,accent);
    int kx=x+fw;if(kx<x+6)kx=x+6;if(kx>x+w-6)kx=x+w-6;
    ui_disc(r,ui_px(kx),ui_px(y+3),ui_px(7),knob);
}
static SDL_Texture *menu_bg;
static TTF_Font *ui_large;
static void draw_backdrop(SDL_Renderer *r){
    ui_alpha=255;
    if(thumb_valid){
        if(!menu_bg){
            SDL_Surface *surf=SDL_CreateRGBSurfaceWithFormatFrom(thumb_rgb,THUMB_W,THUMB_H,24,THUMB_W*3,SDL_PIXELFORMAT_RGB24);
            if(surf){menu_bg=SDL_CreateTextureFromSurface(r,surf);SDL_FreeSurface(surf);
                if(menu_bg)SDL_SetTextureColorMod(menu_bg,78,84,94);}
        }
        if(menu_bg){
            SDL_Rect dst={0,0,ui_px(640),ui_px(480)};
            SDL_RenderCopy(r,menu_bg,NULL,&dst);
            SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
            ink(r,4,6,10,206);SDL_Rect scrim={0,0,ui_px(640),ui_px(480)};SDL_RenderFillRect(r,&scrim);
            SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
            return;
        }
    }
    ink(r,8,11,16,255);SDL_RenderClear(r);
}
static bool paint_header(SDL_Renderer *r,TTF_Font *f,TTF_Font *small){
    const SDL_Color title={240,244,248,255},quiet={142,153,166,255};
    draw_backdrop(r);
    char game[64];snprintf(game,sizeof(game),"%s",game_title());
    while(tw(small,game)>250 && strlen(game)>4)game[strlen(game)-4]=0;
    return text(r,f,28,16,title,"Gamesboom") &&
           text(r,f,28+tw(f,"Gamesboom")+8,16,(SDL_Color){86,224,194,255},"Flash") &&
           text(r,small,612-tw(small,game),22,quiet,game);
}
static bool paint_home_deck(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],const char *status){
    const SDL_Color fg={238,242,247,255},dim={145,156,170,255},accent={86,224,194,255},warn={240,164,93,255};
    const SDL_Color nav={15,21,29,255},detail={17,24,33,255},sel={35,52,68,255},sep={31,42,54,255};
    if(!paint_header(r,f,small))return false;
    ui_round_rect(r,20,54,244,324,18,nav);
    ui_round_rect(r,276,54,344,324,18,detail);
    static const char *items[]={"按键映射","摇杆与指针测试","鼠标指针","屏幕亮度","音量","备份进度","还原进度","保存设置","继续游戏","退出游戏"};
    int top=60,step=31;
    for(int i=0;i<HOME_ROWS;i++){
        int ry=top+step*i;
        if(i==row)ui_round_rect(r,27,ry,230,28,9,sel);
        if(i>0&&i!=row&&i-1!=row)ui_round_rect(r,40,ry-1,200,1,0,sep);
        bool ok=text(r,f,40,ry+2,i==row?(SDL_Color){246,249,252,255}:(SDL_Color){206,213,222,255},items[i]);
        if(!ok)return false;
    }
    TTF_Font *big=ui_large?ui_large:f;
    const char *title=items[row];
    char eyebrow[32]="SESSION";
    if(row==HOME_BIND)snprintf(eyebrow,sizeof(eyebrow),"CONTROLS");
    else if(row==HOME_STICK)snprintf(eyebrow,sizeof(eyebrow),"CALIBRATION");
    else if(row==HOME_POINTER)snprintf(eyebrow,sizeof(eyebrow),"POINTER");
    else if(row==HOME_BRIGHT)snprintf(eyebrow,sizeof(eyebrow),"DISPLAY");
    else if(row==HOME_VOLUME)snprintf(eyebrow,sizeof(eyebrow),"AUDIO");
    else if(row==HOME_BACKUP||row==HOME_RESTORE)snprintf(eyebrow,sizeof(eyebrow),"SAVES");
    bool ok=text(r,small,298,74,accent,eyebrow);
    ok=ok&&text(r,f,298,98,fg,title);
    if(row==HOME_BRIGHT){
        char v[32];int pct=brightness>=0?brightness*100/bright_max:-1;
        if(pct>=0){snprintf(v,sizeof(v),"%d%%",pct);ok=ok&&text(r,big,298,128,fg,v);ui_slider(r,298,186,280,pct);ok=ok&&text(r,small,298,212,dim,"左右调整 · 即改即生效");}
        else{ok=ok&&text(r,big,298,128,dim,"不可用");ok=ok&&text(r,small,298,212,dim,"没有可写的背光设备");}
    }else if(row==HOME_VOLUME){
        char v[32];int pct=volume>=0?volume:-1;
        if(pct>=0){snprintf(v,sizeof(v),"%d%%",pct);ok=ok&&text(r,big,298,128,fg,v);ui_slider(r,298,186,280,pct);ok=ok&&text(r,small,298,212,dim,"左右调整 · 实体音量键同步显示");}
        else{ok=ok&&text(r,big,298,128,dim,"不可用");ok=ok&&text(r,small,298,212,dim,"未找到 amixer Playback 控件");}
    }else if(row==HOME_POINTER){
        ok=ok&&text(r,big,298,128,fg,source_names[draft_src]);
        ok=ok&&text(r,small,298,212,dim,"A 选择指针来源：无 / 左摇杆 / 右摇杆 / 十字键");
        for(int i=0;i<4;i++){
            int x=298,y=238+i*23;
            if(i==draft_src)ui_disc(r,ui_px(x+5),ui_px(y+8),4,accent);
            else ui_disc(r,ui_px(x+5),ui_px(y+8),3,sep);
            ok=ok&&text(r,small,x+18,y,i==draft_src?accent:dim,source_names[i]);
        }
    }else if(row==HOME_BIND){
        char v[64];const char *face[]={"A","B","X","Y"};
        for(int i=0;i<4;i++){
            int y=142+i*34;
            ok=ok&&text(r,small,298,y,accent,face[i]);
            const char *val=label(draft[i],v);
            ok=ok&&text(r,f,334,y-3,fg,val);
            if(i<3&&(turbo_draft&(1u<<i))){const char *tag=(turbo_draft&(1u<<(i+SELECT_ROW)))?"连发·点按":"连发·按住";ok=ok&&text(r,small,608-tw(small,tag),y,dim,tag);}
        }
        ok=ok&&text(r,small,298,288,dim,"24 项可编辑：按键、方向、连发、鼠标动作");
        ok=ok&&text(r,small,298,312,dim,"A 打开映射 · 修改后回首页保存");
    }else if(row==HOME_STICK){
        char l[48],rr[48];snprintf(l,sizeof(l),"左  %d / %d",raw_left.x,raw_left.y);snprintf(rr,sizeof(rr),"右  %d / %d",raw_right.x,raw_right.y);
        ok=ok&&text(r,f,298,140,fg,l)&&text(r,f,298,176,fg,rr);
        char s[64];snprintf(s,sizeof(s),"死区 %d%%  ·  曲线 %.2fx",(int)(stick_deadzone*100+0.5f),stick_curve);
        ok=ok&&text(r,small,298,214,dim,s);
        ok=ok&&text(r,small,298,246,dim,"A 进入实时测试 / 点击靶心 / 曲线调整");
    }else if(row==HOME_BACKUP){
        ok=ok&&text(r,big,298,138,fg,"备份进度");
        ok=ok&&text(r,small,298,214,dim,"整树复制 + 校验 · 只保存文件，不是即时存档");
        ok=ok&&text(r,small,298,244,dim,"A 开始备份当前游戏");
    }else if(row==HOME_RESTORE){
        ok=ok&&text(r,big,298,138,restore_pending()?warn:fg,restore_pending()?"已排队还原":"还原进度");
        ok=ok&&text(r,small,298,214,dim,"还原前会自动备份当前进度 · 下次启动生效");
        ok=ok&&text(r,small,298,244,dim,"A 选择备份文件");
    }else if(row==HOME_SAVE){
        bool dirty=dirty_layout(draft);
        ok=ok&&text(r,big,298,138,dirty?warn:accent,dirty?"有未保存修改":"已保存");
        ok=ok&&text(r,small,298,214,dim,"仅写入当前游戏的按键 / 指针 / 死区曲线配置");
        ok=ok&&text(r,small,298,244,dim,"A 保存");
    }else if(row==HOME_RESUME){
        ok=ok&&text(r,big,298,138,accent,"继续游戏");
        if(dirty_layout(draft))ok=ok&&text(r,small,298,214,warn,"未保存修改将丢弃");
        else ok=ok&&text(r,small,298,214,dim,"关闭菜单回到当前游戏");
    }else if(row==HOME_EXIT){
        ok=ok&&text(r,big,298,138,warn,"退出游戏");
        ok=ok&&text(r,small,298,214,dim,"结束当前 Ruffle 进程，返回 EmulationStation");
        ok=ok&&text(r,small,298,244,dim,"也可在游戏内按 Select + Start");
    }
    if(status&&*status&&strcmp(status,"设置仅用于这款游戏")&&strcmp(status,"当前生效的键位")){
        SDL_Color st=(strstr(status,"未保存")||strstr(status,"失败")||strstr(status,"不可用"))?warn:dim;
        ok=ok&&text(r,small,28,398,st,status);
    }
    ok=ok&&text(r,small,28,444,dim,"A 选择   B 返回   FN 继续游戏");
    if(row==HOME_BRIGHT||row==HOME_VOLUME)ok=ok&&text(r,small,612-tw(small,"左右调整"),444,dim,"左右调整");
    else if(row==HOME_BIND||row==HOME_STICK||row==HOME_POINTER)ok=ok&&text(r,small,612-tw(small,"A 打开"),444,dim,"A 打开");
    if(ok)SDL_RenderPresent(r);
    return ok;
}
static bool paint_stick_test(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,const char *status){
    const SDL_Color fg={238,242,247,255},dim={142,153,166,255},accent={86,224,194,255},warn={240,164,93,255};
    const SDL_Color card={20,26,34,255},pane={28,37,48,255},track={38,48,62,255};
    bool ok=paint_header(r,f,small);
    ok=ok&&text(r,f,32,66,fg,"摇杆与指针测试");
    ui_round_rect(r,20,96,300,118,16,card);
    int cs[2]={94,244};const char *names_side[2]={"左摇杆","右摇杆"};
    for(int i=0;i<2;i++){
        int cx=cs[i],cy=154,rad=34;
        ok=ok&&text(r,small,cx-tw(small,names_side[i])/2,102,dim,names_side[i]);
        int ax=i?raw_right.x:raw_left.x,ay=i?raw_right.y:raw_left.y;
        char val[64];snprintf(val,sizeof(val),"%d / %d",ax,ay);
        ok=ok&&text(r,small,cx-tw(small,val)/2,194,dim,val);
        ui_disc(r,ui_px(cx),ui_px(cy),ui_px(rad),pane);
        ui_disc(r,ui_px(cx),ui_px(cy),ui_px((int)(rad*stick_deadzone+0.5f)),track);
        ui_disc(r,ui_px(cx),ui_px(cy),1,(SDL_Color){86,224,194,255});
        float nx=clampf(ax/32768.0f,-1,1),ny=clampf(ay/32768.0f,-1,1);
        int dx=cx+(int)(nx*rad*.78f),dy=cy+(int)(ny*rad*.78f);
        ui_disc(r,ui_px(dx),ui_px(dy),ui_px(4),accent);
    }
    ui_round_rect(r,20,224,300,68,16,card);
    ok=ok&&text(r,small,34,232,dim,"按键");
    for(int i=0;i<12;i++){
        int col=i%6,row=i/6,x=34+col*45,y=248+row*20;
        ok=ok&&text(r,small,x,y,test_pressed[slots[i]]?accent:fg,names[i]);
    }
    ui_round_rect(r,20,302,300,76,16,card);
    char dz[32],cv[32];int dp=(int)(stick_deadzone*100+0.5f),cp=(int)(stick_curve*100+0.5f);
    snprintf(dz,sizeof(dz),"%d%%",dp);snprintf(cv,sizeof(cv),"%.2fx",stick_curve);
    ok=ok&&text(r,small,34,309,dim,"死区")&&text(r,small,296-tw(small,dz),309,accent,dz);
    ui_slider(r,106,319,150,dp*2);
    ok=ok&&text(r,small,34,335,dim,"曲线")&&text(r,small,296-tw(small,cv),335,accent,cv);
    ui_slider(r,106,345,150,(cp-50)/2);
    ui_round_rect(r,332,96,288,154,16,card);
    ok=ok&&text(r,small,348,104,dim,"响应曲线");
    int gx=362,gy=138,gw=228,gh=92;
    ui_round_rect(r,gx,gy,gw,gh,10,pane);
    int lx=-1,ly=-1;
    for(int k=0;k<=36;k++){
        float x=k/36.0f,y=0;if(x>stick_deadzone)y=powf((x-stick_deadzone)/(1.0f-stick_deadzone),stick_curve);
        int px=gx+4+(int)(x*(gw-8)),py=gy+gh-4-(int)(clampf(y,0,1)*(gh-8));
        if(lx>=0){SDL_SetRenderDrawColor(r,86,224,194,255);SDL_RenderDrawLine(r,ui_px(lx),ui_px(ly),ui_px(px),ui_px(py));}
        lx=px;ly=py;
    }
    ui_round_rect(r,332,260,288,118,16,card);
    ok=ok&&text(r,small,348,268,dim,"点击测试");
    int tx=530,ty=326,tr=27;
    ui_disc(r,ui_px(tx),ui_px(ty),ui_px(tr),pane);
    ui_disc(r,ui_px(tx),ui_px(ty),ui_px(tr-4),track);
    char clicks[64];snprintf(clicks,sizeof(clicks),"点击命中 %u",click_count);
    ok=ok&&text(r,small,348,330,dim,clicks);
    int px=(int)test_x,py=(int)test_y;
    SDL_SetRenderDrawColor(r,255,181,92,255);
    SDL_RenderDrawLine(r,ui_px(px-8),ui_px(py),ui_px(px+8),ui_px(py));
    SDL_RenderDrawLine(r,ui_px(px),ui_px(py-8),ui_px(px),ui_px(py+8));
    if(status && *status && strcmp(status,"当前生效的键位") && strcmp(status,"设置仅用于这款游戏")){
        SDL_Color st=(strstr(status,"未保存")||strstr(status,"失败")||strstr(status,"不可用"))?warn:dim;
        ok=ok&&text(r,small,32,398,st,status);
    }
    ok=ok&&text(r,small,32,444,dim,"B 返回   摇杆移指针 · 左键点靶心 · 十字调死区/曲线");
    if(ok)SDL_RenderPresent(r);
    return ok;
}
static bool paint(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,enum Page page,int row,const int draft[NKEY],const char *status){
    const SDL_Color fg={238,242,247,255},dim={142,153,166,255},accent={86,224,194,255},warn={240,164,93,255};
    const SDL_Color card={20,26,34,255},selected={36,49,64,255},sep={31,40,52,255};
    bool home=page==HOME;
    if(page==STICK_TEST)return paint_stick_test(r,f,small,status);
    if(home)return paint_home_deck(r,f,small,row,draft,status);
    bool ok=paint_header(r,f,small);
    const char *page_name=home?NULL:page==POINTER_SOURCE?"鼠标指针":page==RESTORE_PICK?"进度备份":page==RESTORE_CONFIRM?"确认还原进度":NKEY>6?"按键映射":"动作交换";
    if(page_name)ok=ok&&text(r,f,32,68,fg,page_name);
    const char *items[]={"按键映射","摇杆与指针测试","鼠标指针","屏幕亮度","音量","备份进度","还原进度","保存设置","继续游戏","退出游戏"};
    int count=page==POINTER_SOURCE?4:page==RESTORE_PICK?snap_n:page==RESTORE_CONFIRM?2:home?HOME_ROWS:NKEY;
    int visible=count< (home?10:9)?count:(home?10:9);
    int card_y=home?58:104,pad=6,row_h=home?31:28,step=home?31:29;
    ui_round_rect(r,20,card_y,600,visible*step+pad*2,18,card);
    int first=!home && row>=9?row-8:0;
    int top=card_y+pad;
    for(int i=first;i<count && i<first+visible;i++){
        int ri=i-first,ry=top+step*ri;
        if(i==row)ui_round_rect(r,26,ry,588,row_h,10,selected);
        if(ri<visible-1)ui_round_rect(r,44,ry+step-1,556,1,0,sep);
        if(page==POINTER_SOURCE){
            ok=ok&&text(r,f,44,ry+3,i==row?fg:fg,source_names[i]);
            if(i==row)ok=ok&&text(r,f,590,ry+3,accent,"●");
        }else if(page==RESTORE_PICK){
            char number[32],when[32];snprintf(number,sizeof(number),"备份 %02d",i+1);snprintf(when,sizeof(when),"%.19s",snap_when[i]);
            if(strlen(when)>10 && when[10]=='T')when[10]=' ';
            ok=ok&&text(r,small,44,ry+7,i==row?accent:dim,number)&&text(r,small,128,ry+7,i==row?accent:fg,when);
        }else if(page==RESTORE_CONFIRM){
            ok=ok&&text(r,f,44,ry+3,i==row?fg:fg,i==0?"取消，返回备份列表":"确认并退出游戏（下次启动还原）");
        }else if(home){
            char value[64]="";bool has_slider=false;int pct=0;
            if(i==HOME_BIND||i==HOME_STICK)snprintf(value,sizeof(value),"%s","›");
            else if(i==HOME_POINTER)snprintf(value,sizeof(value),"%s",source_names[draft_src]);
            else if(i==HOME_BRIGHT){if(brightness>=0){snprintf(value,sizeof(value),"%d%%",brightness*100/bright_max);has_slider=true;pct=brightness*100/bright_max;}else snprintf(value,sizeof(value),"%s","不可用");}
            else if(i==HOME_VOLUME){if(volume>=0){snprintf(value,sizeof(value),"%d%%",volume);has_slider=true;pct=volume;}else snprintf(value,sizeof(value),"%s","不可用");}
            else if(i==HOME_RESTORE && restore_pending())snprintf(value,sizeof(value),"%s","已排队");
            else if(i==HOME_SAVE && dirty_layout(draft))snprintf(value,sizeof(value),"%s","有改动");
            else if(i==HOME_RESUME && dirty_layout(draft))snprintf(value,sizeof(value),"%s","放弃改动");
            else if(i==HOME_EXIT)snprintf(value,sizeof(value),"%s","回系统");
            ok=ok&&text(r,f,44,ry+3,fg,items[i]);
            if(has_slider)ui_slider(r,426,ry+12,96,pct);
            if(*value)ok=ok&&text(r,small,590-tw(small,value),ry+8,(i==HOME_SAVE&&dirty_layout(draft))?warn:((i==HOME_BRIGHT||i==HOME_VOLUME)&&strstr(value,"不可用")?dim:dim),value);
        }else{
            char v[64];const char *value=label(VALUE(draft[i]),v);
            ok=ok&&text(r,f,44,ry+2,fg,names[i]);
#ifdef NGP_SESSION_MOUSE
            if(i<SELECT_ROW && (turbo_draft&(1u<<i)))
                ok=ok&&text(r,small,200,ry+6,accent,(turbo_draft&(1u<<(i+SELECT_ROW)))?"连发·点按":"连发·按住");
            if(pointer_owns_row(i,draft_src))ok=ok&&text(r,small,200,ry+6,dim,"指针占用");
#endif
            ok=ok&&text(r,f,590-tw(f,value),ry+2,accent,value);
        }
    }
    if(status && *status && strcmp(status,"设置仅用于这款游戏") && strcmp(status,"当前生效的键位")){
        SDL_Color st=(strstr(status,"未保存")||strstr(status,"失败")||strstr(status,"不可用"))?warn:dim;
        ok=ok&&text(r,small,32,404,st,status);
    }
    ok=ok&&text(r,small,32,444,dim,"A 选择   B 返回   FN 继续游戏");
    if(page==BINDINGS)ok=ok&&text(r,small,608-tw(small,"Y 连发   X 默认"),444,dim,"Y 连发   X 默认");
    else if(page==RESTORE_PICK||page==RESTORE_CONFIRM)ok=ok&&text(r,small,608-tw(small,"非即时存档"),444,dim,"非即时存档");
    if(ok)SDL_RenderPresent(r);
    return ok;
}
static int ui_focus;
static bool show_page(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,enum Page page,int row,const int draft[NKEY],const char *status,bool anim){
    (void)anim;ui_alpha=255;ui_dy=0;
#ifdef NGP_FREE_KEYS
    return page==KEYBOARD?paint_grid(r,f,small,row,draft,ui_focus):paint(r,f,small,page,row,draft,status);
#else
    return paint(r,f,small,page,row,draft,status);
#endif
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
    if(on && !stick_down[dir]){stick_down[dir]=idx[STICK_ROW+dir]+1;queue_binding(e,stick_down[dir]-1,true);}
    else if(!on && stick_down[dir]){queue_binding(e,stick_down[dir]-1,false);stick_down[dir]=0;}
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
    test_x=clampf(test_x+640.0f*0.00072f*dt*nx,0,639);
    test_y=clampf(test_y+640.0f*0.00072f*dt*ny,0,479);
}
static bool guide_held;
static int modal(SDL_Event *out,SDL_JoystickID joy){
    SDL_Window *w=SDL_GL_GetCurrentWindow();SDL_GLContext game=SDL_GL_GetCurrentContext();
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
    fprintf(stderr,"[quick-menu] drawable=%dx%d font=%d\n",width,height,ui_px(22));
    menu_bg=NULL;
    if(SDL_RenderSetViewport(r,&view)!=0 || !(ttf=(TTF_Init()==0)) ||
       !(font=open_ui_font(ui_px(22))) ||
#ifdef NGP_FREE_KEYS
       !(small=open_ui_font(ui_px(15))) ||
#endif
       !show_page(r,font,small,page,row,draft,"设置仅用于这款游戏",true)){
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
                            show_page(r,font,small,page,row,draft,"摇杆设置已更新 · 回首页保存才生效",false);
                            continue;
                        }
                        if(b==SDL_CONTROLLER_BUTTON_DPAD_LEFT)stick_deadzone=clampf(stick_deadzone-0.02f,0.05f,0.50f);
                        else if(b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)stick_deadzone=clampf(stick_deadzone+0.02f,0.05f,0.50f);
                        else if(b==SDL_CONTROLLER_BUTTON_DPAD_UP)stick_curve=clampf(stick_curve+0.10f,0.50f,2.50f);
                        else if(b==SDL_CONTROLLER_BUTTON_DPAD_DOWN)stick_curve=clampf(stick_curve-0.10f,0.50f,2.50f);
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
            if(now-last_test_draw>=30){
                const char *st=dirty_layout(draft)?"有未保存修改 · 回首页保存才生效":"当前生效的键位";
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
            int rows=page==HOME?HOME_ROWS:page==POINTER_SOURCE?4:page==RESTORE_PICK?(snap_n>0?snap_n:1):page==RESTORE_CONFIRM?2:NKEY;
#ifdef NGP_FREE_KEYS
#ifdef NGP_SESSION_MOUSE
            if(page==POINTER_SOURCE && (b==slots[0] || b==slots[1])){
                if(b==slots[0])draft_src=row;
                page=HOME;row=dirty_layout(draft)?HOME_SAVE:HOME_BIND;
            }else
#endif
            if(page==KEYBOARD){
#ifdef NGP_SESSION_MOUSE
                if(b==slots[0] || b==slots[2])draft[row]=edit_member(draft[row],caps[focus].vk,b==slots[2]);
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
#ifdef NGP_SESSION_MOUSE
            else if(page==HOME && row==HOME_BRIGHT && brightness>=0 &&
                    (b==SDL_CONTROLLER_BUTTON_DPAD_LEFT || b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)){
                int next=bright_set(brightness+(b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT?bright_step():-bright_step()));
                if(next<0)notice="背光写入失败（video 组权限？）";
                else{brightness=next;snprintf(action_notice,sizeof(action_notice),"屏幕亮度 %d / %d",brightness,bright_max);notice=action_notice;}
            }
            else if(page==HOME && row==HOME_VOLUME &&
                    (b==SDL_CONTROLLER_BUTTON_DPAD_LEFT || b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT)){
                int cur=volume>=0?volume:volume_read();
                if(cur<0)notice="音量不可用（amixer 未找到）";
                else{
                    int next=volume_set(cur+(b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT?5:-5));
                    if(next<0)notice="音量写入失败";
                    else{volume=next;set_osd_volume(volume);snprintf(action_notice,sizeof(action_notice),"音量 %d%%",volume);notice=action_notice;}
                }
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
                notice=stage_defaults(draft)?"已恢复默认 · 回首页保存才生效":"本局未载入全部默认动作，无法热恢复";
            }
            else if(page==BINDINGS && b==slots[1]){page=HOME;row=dirty_layout(draft)?HOME_SAVE:HOME_BIND;}
#else
            else if(page==BINDINGS && (b==SDL_CONTROLLER_BUTTON_DPAD_LEFT || b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT))
                cycle_action(draft,row,b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT?1:-1);
            else if(page==BINDINGS && (b==slots[0] || b==slots[1])){
                page=HOME;row=b==slots[0]?HOME_SAVE:HOME_BIND; /* keep draft; only explicit save commits */
            }
#endif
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
                    notice=(rc==0 && action_notice[0])?action_notice:"备份失败";
                }
                else if(row==HOME_RESTORE){
                    if(saves_list()!=0)notice="读取备份列表失败";
                    else if(snap_n<=0)notice="还没有进度备份 · 先备份游戏进度";
                    else {row=0;page=RESTORE_PICK;}
                }
                else if(row==HOME_SAVE){
                    if(!dirty_layout(draft))break;
                    bool ok=save_layout(draft);fprintf(stderr,"[quick-menu] layout saved=%d\n",ok);
                    if(ok)break;
                    notice="保存失败 · 未应用，可再试";
                }
                else if(row==HOME_BRIGHT){
                    notice="左右调整屏幕亮度 · 即改即生效";
                }
                else if(row==HOME_VOLUME){
                    notice="左右调整音量 · 即改即生效";
                }
                else if(row==HOME_EXIT){
                    /* Same orderly exit as Select + Start: the player closes,
                     * the display worker's ExecStopPost brings ES back. */
                    SDL_zero(*out);out->type=SDL_QUIT;forward=1;break;
                }
                else break;
            }
#ifdef NGP_FREE_KEYS
#ifdef NGP_SESSION_MOUSE
            else if((page==RESTORE_PICK || page==RESTORE_CONFIRM) && (b==slots[0] || b==slots[1])){
                int result=restore_choice(&page,&row,&picked,b==slots[0]);
                if(result>0){SDL_zero(*out);out->type=SDL_QUIT;forward=1;break;}
                if(result<0)notice="写入还原请求失败 · 本局仍保留";
            }
#endif
#endif
            else continue;
            if(!notice)notice=(page==RESTORE_PICK || page==RESTORE_CONFIRM)?restore_help(page)
                :dirty_layout(draft)?"有未保存修改 · 保存后生效":"当前生效的键位";
#ifdef NGP_FREE_KEYS
            ui_focus=focus;
#endif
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
    if(font)TTF_CloseFont(font);
    if(ttf)TTF_Quit();
    clear_snapshot_texture(); /* SDL_DestroyRenderer also frees textures: don't keep dangling handles */
    if(menu_bg){SDL_DestroyTexture(menu_bg);menu_bg=NULL;}
    if(ui_large && ui_large!=font)TTF_CloseFont(ui_large);
    ui_large=NULL;
    if(r)SDL_DestroyRenderer(r);
    if(SDL_GL_MakeCurrent(w,game)<0){fprintf(stderr,"[quick-menu] restore GL failed: %s\n",SDL_GetError());out->type=SDL_QUIT;forward=1;}
    if(paused)SDL_PauseAudioDevice(audio,0);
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
        if(right_event(e)){track_right(e);if(raw_right.wait_center){if(right_centered())raw_right.wait_center=false;continue;}}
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
