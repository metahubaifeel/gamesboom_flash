/* Run with two private profiles, never the real per-game file. */
#define NGP_FREE_KEYS
#define NGP_SESSION_MOUSE
#include "quick-menu.c"
#include <assert.h>
static SDL_Event input; static Uint32 clock_ms; static int have;
Uint32 SDL_GetTicks(void){return clock_ms;}
static int inject(SDL_Event *e){if(!have)return 0;*e=input;have=0;return 1;}
static void btn(int row,bool on){SDL_zero(input);input.type=on?SDL_CONTROLLERBUTTONDOWN:SDL_CONTROLLERBUTTONUP;input.cbutton.button=slots[row];have=1;}
static void edge(Uint32 type,int code){SDL_Event e;assert(SDL_PollEvent(&e)==1 && e.type==type);if(type==SDL_KEYDOWN||type==SDL_KEYUP)assert((int)e.key.keysym.scancode==code);}
static void none(void){SDL_Event e;assert(SDL_PollEvent(&e)==0);}
int main(int argc,char **argv){
 assert(argc==2 && free_profile());poll_next=inject;draft_src=mouse_src;
 if(!strcmp(argv[1],"save")){
    assert(!turbo_mask);int m[NKEY];memcpy(m,idx,sizeof m);m[0]='J'|(MOUSE_LEFT_ACTION<<8);m[1]='K';m[2]='J';turbo_draft=3;assert(dirty_layout(m)&&save_layout(m));
 }else assert(!strcmp(argv[1],"reload"));
 assert(turbo_mask==3 && !dirty_layout(idx));
 btn(0,true);edge(SDL_KEYDOWN,SDL_SCANCODE_J);edge(SDL_MOUSEBUTTONDOWN,0);
 clock_ms=20;btn(1,true);edge(SDL_KEYDOWN,SDL_SCANCODE_K);
 btn(2,true);none(); /* J now has a non-turbo owner as well */
 clock_ms=80;edge(SDL_MOUSEBUTTONUP,0);none();
 clock_ms=100;edge(SDL_KEYUP,SDL_SCANCODE_K);btn(1,false);none();
 clock_ms=2000;edge(SDL_MOUSEBUTTONDOWN,0);none(); /* no catch-up burst */
 btn(0,false);edge(SDL_MOUSEBUTTONUP,0);btn(2,false);edge(SDL_KEYUP,SDL_SCANCODE_J);none();
 btn(1,true);edge(SDL_KEYDOWN,SDL_SCANCODE_K);SDL_zero(input);input.type=SDL_CONTROLLERDEVICEREMOVED;have=1;
 edge(SDL_KEYUP,SDL_SCANCODE_K);edge(SDL_CONTROLLERDEVICEREMOVED,0);assert(!pulsing);none();
 /* Turn BOTH into independent latches. Stop one in the off phase; the
  * other keeps its own binding, and can be stopped without a modifier. */
 turbo_mask=turbo_draft=cycle_turbo(cycle_turbo(3,0),1);
 btn(0,true);edge(SDL_KEYDOWN,SDL_SCANCODE_J);edge(SDL_MOUSEBUTTONDOWN,0);btn(0,false);none();
 btn(1,true);edge(SDL_KEYDOWN,SDL_SCANCODE_K);btn(1,false);none();
 clock_ms+=80;edge(SDL_KEYUP,SDL_SCANCODE_J);edge(SDL_MOUSEBUTTONUP,0);edge(SDL_KEYUP,SDL_SCANCODE_K);
 btn(0,true);none();btn(0,false);none();clock_ms+=80;edge(SDL_KEYDOWN,SDL_SCANCODE_K);
 btn(1,true);edge(SDL_KEYUP,SDL_SCANCODE_K);btn(1,false);none();assert(!pulsing && !owners['J'] && !owners['K'] && !click_mask);
 puts("PASS independent hold/latch, shared hold, mouse chord, cancel, persistence");
}
