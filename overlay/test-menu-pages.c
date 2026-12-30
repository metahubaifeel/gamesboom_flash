/* Host-only visual check of the overlay pages: software renderer, no player,
 * no controller and no game assets. Writes BMPs for review. */
#define NGP_FREE_KEYS
#define NGP_SESSION_MOUSE
#include "quick-menu.c"
#include <assert.h>
int main(int argc,char **argv){
    assert(argc==3);int w=atoi(argv[1]);ui_density=w/640.f;
    setenv("FLASH_GAME_TITLE","造梦西游3·大闹天庭篇",1);
    assert(!SDL_Init(0) && !TTF_Init());
    SDL_Surface *out=SDL_CreateRGBSurfaceWithFormat(0,w,w*3/4,32,SDL_PIXELFORMAT_ARGB8888);assert(out);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(out);assert(r);
    const char *path="/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
    TTF_Font *f=TTF_OpenFont(path,ui_px(22)),*small=TTF_OpenFont(path,ui_px(15));assert(f && small);
    SDL_RenderSetViewport(r,NULL);
    int draft[NKEY];memcpy(draft,standard_free,sizeof(draft));draft[0]='J'|(MOUSE_LEFT_ACTION<<8);draft[6]='J';draft[7]=' ';draft[9]=0;draft[10]=NATIVE_SYSTEM;draft[11]=NATIVE_SYSTEM;
    memcpy(idx,draft,sizeof(idx));draft[3]='I';draft[1]='K';
    mouse_src=draft_src=PTR_RIGHT;
    raw_left.x=-9000; raw_left.y=12000; raw_right.x=16000; raw_right.y=-7000; test_x=520; test_y=350; click_count=3; test_pressed[slots[0]]=true; test_pressed[slots[6]]=true;
    char name[64];
    assert(show_page(r,f,small,HOME,0,draft,"有未保存修改 · 保存后生效",true));
    snprintf(name,sizeof(name),"%s/home.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,BINDINGS,0,draft,"当前生效的键位",true));
    snprintf(name,sizeof(name),"%s/bindings.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,POINTER_SOURCE,2,draft,"当前生效的键位",true));
    snprintf(name,sizeof(name),"%s/pointer.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,STICK_TEST,0,draft,"当前生效的键位",true));
    snprintf(name,sizeof(name),"%s/stick.bmp",argv[2]);SDL_SaveBMP(out,name);
    TTF_CloseFont(small);TTF_CloseFont(f);SDL_DestroyRenderer(r);SDL_FreeSurface(out);TTF_Quit();SDL_Quit();
    puts("PASS rendered home, bindings, pointer and stick pages");
}
