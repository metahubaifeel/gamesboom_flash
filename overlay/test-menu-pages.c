/* Host-only visual check of the overlay pages: software renderer, no player,
 * no controller and no game assets. Writes BMPs for review. */
#define NGP_FREE_KEYS
#define NGP_SESSION_MOUSE
#include "quick-menu.c"
#include <assert.h>
int main(int argc,char **argv){
    assert(argc==3);int w=atoi(argv[1]);ui_density=w/640.f;
    setenv("FLASH_GAME_TITLE","造梦西游3·大闹天庭篇",1);
    const char *lg=getenv("FLASH_UI_LANG");ui_en=saved_ui_en=(lg&&lg[0]=='e');
    const char *st_unsaved=ui_en?"Unsaved changes · save to apply":"有未保存修改 · 保存后生效";
    const char *st_active=ui_en?"Active layout":"当前生效的键位";
    const char *st_help=ui_en?"Save backup, not a save state; thumbnail is only an identifier":"进度备份不是即时存档 · 截图仅供识别";
    assert(!SDL_Init(0) && !TTF_Init());
    SDL_Surface *out=SDL_CreateRGBSurfaceWithFormat(0,w,w*3/4,32,SDL_PIXELFORMAT_ARGB8888);assert(out);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(out);assert(r);
    const char *path="/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
    TTF_Font *f=TTF_OpenFont(path,ui_px(22)),*small=TTF_OpenFont(path,ui_px(15));assert(f && small);
    SDL_RenderSetViewport(r,NULL);
    int draft[NKEY];memcpy(draft,standard_free,sizeof(draft));draft[0]='J'|(MOUSE_LEFT_ACTION<<8);draft[6]='J';draft[7]=' ';draft[9]=0;draft[10]=NATIVE_SYSTEM;draft[11]=NATIVE_SYSTEM;
    memcpy(idx,draft,sizeof(idx));draft[3]='I';draft[1]='K';
    mouse_src=draft_src=PTR_RIGHT;
    FILE *tf=fopen("/tmp/thumb.rgb","rb");if(tf){fread(thumb_rgb,1,sizeof(thumb_rgb),tf);fclose(tf);thumb_valid=true;}
    raw_left.x=-9000; raw_left.y=12000; raw_right.x=16000; raw_right.y=-7000; test_x=566; test_y=348; click_count=3; test_pressed[slots[0]]=true; test_pressed[slots[6]]=true;
    brightness=178;bright_max=255;bright_ready=1;volume=64;
    for(int i=0;i<3;i++){snprintf(snap_id[i],sizeof(snap_id[i]),"backup-abcdef%02d",i);snprintf(snap_when[i],sizeof(snap_when[i]),"2026-12-30T12:0%d:00",3-i);}snap_n=3;ui_picked=0;
    char name[64];
    assert(show_page(r,f,small,HOME,0,draft,st_unsaved,true));
    snprintf(name,sizeof(name),"%s/home.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,BINDINGS,0,draft,st_active,true));
    snprintf(name,sizeof(name),"%s/bindings.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,POINTER_SOURCE,2,draft,st_active,true));
    snprintf(name,sizeof(name),"%s/pointer.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,STICK_TEST,0,draft,st_active,true));
    snprintf(name,sizeof(name),"%s/stick.bmp",argv[2]);SDL_SaveBMP(out,name);
    ui_focus=focus_vk(draft[0]&255);
    assert(show_page(r,f,small,KEYBOARD,0,draft,st_active,true));
    snprintf(name,sizeof(name),"%s/keyboard.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,RESTORE_PICK,0,draft,st_help,true));
    snprintf(name,sizeof(name),"%s/restore-pick.bmp",argv[2]);SDL_SaveBMP(out,name);
    ui_picked=0;
    assert(show_page(r,f,small,RESTORE_CONFIRM,0,draft,ui_en?"Restores save files only, not the game moment":"仅还原进度文件 · 不回到截图时刻",true));
    snprintf(name,sizeof(name),"%s/restore-confirm.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,EXIT_CONFIRM,1,draft,ui_en?"Cancel returns to the game menu":"取消后返回游戏菜单",true));
    snprintf(name,sizeof(name),"%s/exit-confirm.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,HOME,HOME_LANG,draft,st_unsaved,true));
    snprintf(name,sizeof(name),"%s/home-lang.bmp",argv[2]);SDL_SaveBMP(out,name);
    assert(show_page(r,f,small,HOME,HOME_VOLUME,draft,st_active,true));
    snprintf(name,sizeof(name),"%s/home-volume.bmp",argv[2]);SDL_SaveBMP(out,name);
    TTF_CloseFont(small);TTF_CloseFont(f);SDL_DestroyRenderer(r);SDL_FreeSurface(out);TTF_Quit();SDL_Quit();
    puts("PASS rendered overlay pages");
}
