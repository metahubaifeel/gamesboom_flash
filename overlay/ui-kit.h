/* Reusable UI components for the Gamesboom Flash overlay. All coordinates
 * are 640x480 layout units scaled by ui_density. No page draws its own
 * selection / button / card language. */
#include <string.h>

static void ui_panel(SDL_Renderer *r,int x,int y,int w,int h,int rad,SDL_Color fill,SDL_Color stroke){
    if(w<1||h<1)return;
    if(rad>4)rad=4;
    ui_round_rect(r,x,y,w,h,rad,stroke);
    ui_round_rect(r,x+1,y+1,w-2,h-2,rad>1?rad-1:0,fill);
}
static void ui_focus_panel(SDL_Renderer *r,int x,int y,int w,int h,int rad,bool selected,bool danger){
    if(rad>3)rad=3;
    SDL_Color fill=selected?(danger?UI_DANGER_BG:UI_SELECT):UI_SURFACE2;
    SDL_Color stroke=selected?(danger?UI_DANGER:UI_ACCENT):UI_STROKE;
    int bw=selected?2:1;
    ui_round_rect(r,x,y,w,h,rad,stroke);
    ui_round_rect(r,x+bw,y+bw,w-2*bw,h-2*bw,rad>bw?rad-bw:0,fill);
}
static int ui_pill(SDL_Renderer *r,TTF_Font *f,int x,int y,int h,const char *label,SDL_Color bg,SDL_Color fg){
    int w=tw(f,label)+UI_SPACE_16;
    if(h<18)h=18;
    ui_round_rect(r,x,y,w,h,h/2,bg);
    text(r,f,x+UI_SPACE_8,ui_center_y(y,h,f),fg,label);
    return w;
}
static bool ui_keycap(SDL_Renderer *r,TTF_Font *f,int x,int y,int w,int h,const char *label,bool active){
    SDL_Color fill=active?UI_ACCENT:UI_SURFACE3;
    SDL_Color inkc=active?UI_ACCENT_INK:UI_TEXT;
    ui_round_rect(r,x,y,w,h,7,active?UI_ACCENT:UI_STROKE);
    ui_round_rect(r,x+1,y+1,w-2,h-2,6,fill);
    int lw=tw(f,label);
    return text(r,f,x+(w-lw)/2,ui_center_y(y,h,f),inkc,label);
}
static void ui_progress(SDL_Renderer *r,int x,int y,int w,int h,int pct,SDL_Color fill){
    if(pct<0)pct=0;if(pct>100)pct=100;
    ui_round_rect(r,x,y,w,h,h/2,UI_SURFACE3);
    int fw=w*pct/100;
    if(fw>h)ui_round_rect(r,x,y,fw,h,h/2,fill);
    else if(fw>0)ui_round_rect(r,x,y,fw,h,fw/2,fill);
    int kx=x+fw; if(kx<x+h/2)kx=x+h/2; if(kx>x+w-h/2)kx=x+w-h/2;
    ui_disc(r,kx,y+h/2,h/2+3,UI_BG);
    ui_disc(r,kx,y+h/2,h/2+1,UI_TEXT);
}
static const char *ui_shorten(const char *src,char *buf,size_t n,size_t maxchars){
    if(!src)src="";
    size_t out=0,cps=0;const unsigned char *p=(const unsigned char*)src;
    while(*p && cps<maxchars){
        size_t len=(*p<0x80)?1:(*p<0xE0)?2:(*p<0xF0)?3:4;
        if(out+len+(p[len]?3:0)+1>n)break;
        memcpy(buf+out,p,len);out+=len;p+=len;cps++;
    }
    if(*p && out+4<n){buf[out++]=0xE2;buf[out++]=0x80;buf[out++]=0xA6;}
    buf[out]=0;return buf;
}
static bool ui_text_fit(SDL_Renderer *r,TTF_Font *f,int x,int y,int maxw,SDL_Color col,const char *s){
    if(tw(f,s)<=maxw)return text(r,f,x,y,col,s);
    char buf[192];
    for(size_t cps=32;cps>2;cps-=2){
        ui_shorten(s,buf,sizeof(buf),cps);
        if(tw(f,buf)<=maxw)return text(r,f,x,y,col,buf);
    }
    return text(r,f,x,y,col,"...");
}

static bool ui_text_wrap(SDL_Renderer *r,TTF_Font *f,int x,int y,int maxw,int lineh,SDL_Color col,const char *src,int maxlines){
    if(!src||!*src)return true;
    char line[320];size_t out=0;int lines=0;
    const unsigned char *p=(const unsigned char*)src;
    while(*p && lines<maxlines){
        if(*p=='\n'){
            line[out]=0;if(out)text(r,f,x,y+lines*lineh,col,line);
            lines++;out=0;p++;continue;
        }
        size_t len=(*p<0x80)?1:(*p<0xE0)?2:(*p<0xF0)?3:4;
        if(out+len+1>sizeof(line))break;
        memcpy(line+out,p,len);line[out+len]=0;
        if(tw(f,line)>maxw && out>0){
            line[out]=0;text(r,f,x,y+lines*lineh,col,line);
            lines++;out=0;
            if(lines>=maxlines)break;
            continue;
        }
        out+=len;p+=len;
    }
    if(out && lines<maxlines){line[out]=0;text(r,f,x,y+lines*lineh,col,line);}
    return true;
}
