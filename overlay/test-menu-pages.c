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
    /* The visual redesign must not replace J + left click when adding a key. */
    assert(standard_free[0]==('J'|(MOUSE_LEFT_ACTION<<8)));
    /* Profile values are decimal percentages, including after reopening. */
    char speed_file[]="/tmp/gamesboom-speed-test.XXXXXX";int speed_fd=mkstemp(speed_file);assert(speed_fd>=0);
    assert(write(speed_fd,"#pointer_speed=110\n",19)==19);close(speed_fd);
    char *prior_profile=getenv("FLASH_PILOT_FACE_PROFILE")?strdup(getenv("FLASH_PILOT_FACE_PROFILE")):NULL;
    setenv("FLASH_PILOT_FACE_PROFILE",speed_file,1);read_turbo();
    assert(fabsf(pointer_speed-1.10f)<.001f && fabsf(saved_pointer_speed-1.10f)<.001f);
    pointer_speed=saved_pointer_speed=1.f;unlink(speed_file);
    /* Fast-forward is a validated session-only file request, never a profile field. */
    char turbo_file[]="/tmp/gamesboom-turbo-test.XXXXXX";int turbo_fd=mkstemp(turbo_file);assert(turbo_fd>=0);close(turbo_fd);
    setenv("GAMESBOOM_TURBO","1",1);setenv("GAMESBOOM_TURBO_FILE",turbo_file,1);
    assert(turbo_available());
    assert(turbo_next(1)==2 && turbo_next(2)==4 && turbo_next(4)==1);
    assert(turbo_write(2));{FILE *tf2=fopen(turbo_file,"r");char tb[8]={0};assert(tf2 && fgets(tb,sizeof(tb),tf2) && !strcmp(tb,"2\n"));if(tf2)fclose(tf2);}
    assert(turbo_write(4));{FILE *tf2=fopen(turbo_file,"r");char tb[8]={0};assert(tf2 && fgets(tb,sizeof(tb),tf2) && !strcmp(tb,"4\n"));if(tf2)fclose(tf2);}
    assert(!turbo_write(0));
    unsetenv("GAMESBOOM_TURBO");assert(!turbo_available());unsetenv("GAMESBOOM_TURBO_FILE");fast_forward=1;
    if(prior_profile){setenv("FLASH_PILOT_FACE_PROFILE",prior_profile,1);free(prior_profile);}else unsetenv("FLASH_PILOT_FACE_PROFILE");
    int combo=edit_member(draft[0],'U',false);
    assert(combo==('J'|(MOUSE_LEFT_ACTION<<8)|('U'<<16)));
    assert(edit_member(combo,'I',false)==combo); /* fourth action is not added */
    assert(edit_member(combo,'U',true)==draft[0]);
    assert(edit_member(combo,'J',true)==(MOUSE_LEFT_ACTION|('U'<<8)));
    assert(draft[0]==('J'|(MOUSE_LEFT_ACTION<<8)));
    memcpy(idx,draft,sizeof(idx));draft[3]='I';draft[1]='K';
    mouse_src=draft_src=PTR_RIGHT;
    FILE *tf=fopen("/tmp/thumb.rgb","rb");if(tf){fread(thumb_rgb,1,sizeof(thumb_rgb),tf);fclose(tf);thumb_valid=true;}
    raw_left.x=-9000; raw_left.y=12000; raw_right.x=16000; raw_right.y=-7000; test_x=566; test_y=348; click_count=3; test_pressed[slots[0]]=true; test_pressed[slots[6]]=true;
    brightness=178;bright_max=255;bright_ready=1;volume=64;
    for(int i=0;i<3;i++){snprintf(snap_id[i],sizeof(snap_id[i]),"backup-abcdef%02d",i);snprintf(snap_when[i],sizeof(snap_when[i]),"2026-12-30T12:0%d:00",3-i);}snap_n=3;ui_picked=0;
    /* Retarget midway without snapping; reduced motion finishes instantly. */
    char *rm=getenv("FLASH_REDUCED_MOTION")?strdup(getenv("FLASH_REDUCED_MOTION")):NULL;
    char *gm=getenv("GAMESBOOM_REDUCED_MOTION")?strdup(getenv("GAMESBOOM_REDUCED_MOTION")):NULL;
    unsetenv("FLASH_REDUCED_MOTION");unsetenv("GAMESBOOM_REDUCED_MOTION");
    console_reset();console_update(HOME_BIND,0);assert(!console_motion.active);
    console_update(HOME_POINTER,10);assert(console_motion.active);
    console_update(HOME_POINTER,65);float before=console_motion.focus_y;
    console_update(HOME_STICK,65);assert(fabsf(before-console_motion.focus_y)<.001f);
    console_update(HOME_STICK,175);assert(!console_motion.active);
    assert(console_motion.h[2]==76.f && console_motion.h[1]==48.f);
    setenv("FLASH_REDUCED_MOTION","1",1);console_update(HOME_SAVE,180);
    assert(!console_motion.active && console_motion.h[3]==76.f);
    if(rm){setenv("FLASH_REDUCED_MOTION",rm,1);free(rm);}else unsetenv("FLASH_REDUCED_MOTION");
    if(gm){setenv("GAMESBOOM_REDUCED_MOTION",gm,1);free(gm);}else unsetenv("GAMESBOOM_REDUCED_MOTION");
    console_reset();
    char name[128];
    ui_large=TTF_OpenFont(path,ui_px(38));assert(ui_large);
    assert(show_page(r,f,small,HOME,HOME_RESUME,draft,st_active,true));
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
    setenv("GAMESBOOM_TURBO","1",1);setenv("GAMESBOOM_TURBO_FILE",turbo_file,1);fast_forward=2;
    assert(show_page(r,f,small,HOME,HOME_FF,draft,st_active,true));
    snprintf(name,sizeof(name),"%s/home-fast-forward.bmp",argv[2]);SDL_SaveBMP(out,name);
    unsetenv("GAMESBOOM_TURBO");unsetenv("GAMESBOOM_TURBO_FILE");fast_forward=1;unlink(turbo_file);
    /* Home actions in their real groups, plus non-blocking focus frames. */
    const int actions[]={HOME_BIND,HOME_POINTER,HOME_STICK,HOME_SAVE,HOME_BACKUP,HOME_RESTORE};
    const char *files[]={"home-controls","home-pointer","home-test","home-save","home-backup","home-restore"};
    for(int i=0;i<6;i++){
        console_reset();assert(show_page(r,f,small,HOME,actions[i],draft,st_active,false));
        snprintf(name,sizeof(name),"%s/%s.bmp",argv[2],files[i]);SDL_SaveBMP(out,name);
    }
    if(getenv("GAMESBOOM_CAPTURE_FOCUS")){
        unsetenv("FLASH_REDUCED_MOTION");unsetenv("GAMESBOOM_REDUCED_MOTION");
        console_reset();console_update(HOME_BIND,SDL_GetTicks());
        const int sequence[]={HOME_POINTER,HOME_STICK,HOME_SAVE,HOME_BIND};int frame=0;
        for(int i=0;i<4;i++){
            console_update(sequence[i],SDL_GetTicks());
            for(int ms=0;ms<=120;ms+=20){
                console_motion.start=SDL_GetTicks()-(Uint32)ms;
                assert(show_page(r,f,small,HOME,sequence[i],draft,st_active,false));
                snprintf(name,sizeof(name),"%s/focus-%02d.bmp",argv[2],frame++);SDL_SaveBMP(out,name);
            }
        }
    }
    clear_snapshot_texture();if(menu_bg){SDL_DestroyTexture(menu_bg);menu_bg=NULL;}
    text_cache_clear();TTF_CloseFont(ui_large);ui_large=NULL;
    TTF_CloseFont(small);TTF_CloseFont(f);SDL_DestroyRenderer(r);SDL_FreeSurface(out);TTF_Quit();SDL_Quit();
    puts("PASS rendered overlay pages");
}
