/* Render a synthetic draft only. Optional output BMP contains no game assets. */
#define NGP_FREE_KEYS
#define NGP_SESSION_MOUSE
#include "quick-menu.c"
#include <assert.h>
int main(int argc,char **argv){
 assert(argc==3);int w=atoi(argv[1]),h=w*3/4;ui_density=w/640.f;
 int draft[NKEY];memcpy(draft,standard_free,sizeof(draft));draft[0]='J'|(MOUSE_LEFT_ACTION<<8);draft[6]=MOUSE_LEFT_ACTION;draft[7]=draft[9]='J';
 assert(!strcmp(cap_owners('J',draft).list,"A / R2 / R3"));assert(!strcmp(cap_owners(MOUSE_LEFT_ACTION,draft).list,"A / L2"));assert(!cap_owners(0,draft).count);
 draft[7]='P';assert(!strcmp(cap_owners('J',draft).list,"A / R3"));draft[7]='J';assert(!strcmp(cap_owners('W',draft).list,"十字↑"));draft_src=PTR_DPAD;assert(!cap_owners('W',draft).count);draft_src=PTR_RIGHT;
 int all[NKEY];for(int j=0;j<NKEY;j++)all[j]='J';assert(cap_owners('J',all).count==NKEY && strstr(cap_owners('J',all).list,"Select / Start"));
 assert(!SDL_Init(0) && !TTF_Init());SDL_Surface *out=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);assert(out);SDL_Renderer *r=SDL_CreateSoftwareRenderer(out);assert(r);
 const char *path="/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";TTF_Font *f=TTF_OpenFont(path,ui_px(22)),*small=TTF_OpenFont(path,ui_px(15));assert(f && small);assert(paint_grid(r,f,small,0,draft,focus_vk('J')));assert(!SDL_SaveBMP(out,argv[2]));
 TTF_CloseFont(small);TTF_CloseFont(f);SDL_DestroyRenderer(r);SDL_FreeSurface(out);TTF_Quit();SDL_Quit();puts("PASS draft owners, shared keyboard/mouse overlays, direction reservations, all owners, grid render");return 0;
}
