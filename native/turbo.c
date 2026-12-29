/* SPDX-License-Identifier: MIT. Classic SDL2 player only. Transform the original
 * poll stream: no uinput device, no second gameplay mapper, no global mappings. */
#include <SDL.h>
static int (SDLCALL *next_poll)(SDL_Event *);
static int mode[4], init;
static struct pulse { int active, down; Uint32 due; SDL_ControllerButtonEvent event; } pulses[4];
static void setup(void) {
    void *lib = SDL_LoadObject("libSDL2-2.0.so.0");
    next_poll = lib ? (int (SDLCALL *)(SDL_Event *))SDL_LoadFunction(lib,"SDL_PollEvent") : NULL;
    const char *s=SDL_getenv("JJF_TURBO");
    if(s && SDL_strlen(s)==3) for(int i=1;i<=3;i++) mode[i]=(s[i-1]=='h')?1:(s[i-1]=='t')?2:0;
    init=1;
}
int SDLCALL SDL_PollEvent(SDL_Event *e) {
    if(!init) setup();
    if(!next_poll) return 0;
    if(!e) return next_poll(NULL);
    while(next_poll(e)) {
        if(e->type==SDL_CONTROLLERDEVICEREMOVED) {
            for(int i=1;i<=3;i++) if(pulses[i].event.which==e->cdevice.which) pulses[i].active=0;
            return 1;
        }
        if(e->type!=SDL_CONTROLLERBUTTONDOWN && e->type!=SDL_CONTROLLERBUTTONUP) return 1;
        int b=e->cbutton.button;
        if(b<1 || b>3 || !mode[b]) return 1;
        struct pulse *p=&pulses[b];
        if(p->active && p->event.which!=e->cbutton.which) return 1;
        if(e->type==SDL_CONTROLLERBUTTONDOWN && !p->active) {
            p->event=e->cbutton;p->active=p->down=1;p->due=SDL_GetTicks()+70;return 1;
        }
        if((mode[b]==1 && e->type==SDL_CONTROLLERBUTTONUP) || (mode[b]==2 && e->type==SDL_CONTROLLERBUTTONDOWN)) {
            p->active=0;
            if(p->down) {p->down=0;e->type=SDL_CONTROLLERBUTTONUP;e->cbutton.state=SDL_RELEASED;return 1;}
        }
    }
    Uint32 now=SDL_GetTicks();
    for(int i=1;i<=3;i++) {
        struct pulse *p=&pulses[i];
        if(!p->active || !SDL_TICKS_PASSED(now,p->due)) continue;
        p->due=now+70;p->down=!p->down;e->cbutton=p->event;
        e->type=p->down?SDL_CONTROLLERBUTTONDOWN:SDL_CONTROLLERBUTTONUP;
        e->cbutton.timestamp=now;e->cbutton.state=p->down?SDL_PRESSED:SDL_RELEASED;return 1;
    }
    return 0;
}
