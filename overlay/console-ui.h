/* Native handheld UI draft. No HTML, gradients, blur or per-page card stack.
 * Only the focused row expands. Animation is retargetable and event-driven;
 * the SDL input loop is never held inside a transition. */
static struct {
    int action,group;
    float y[4],h[4],from_y[4],from_h[4],focus_y,focus_h,from_focus_y,from_focus_h;
    Uint32 start,last;
    bool active,ready;
} console_motion;
#define CONSOLE_FOCUS_MS 110
static void console_reset(void){memset(&console_motion,0,sizeof(console_motion));}
static void console_pose(int selected,int i,float *y,float *h){
    *y=156.f+i*52.f+(i>selected?28.f:0.f);
    *h=i==selected?76.f:48.f;
}
static void console_update(int action,Uint32 now){
    int group=console_group(action),sel=console_index(action);
    bool jump=!console_motion.ready || console_motion.group!=group || motion_reduced();
    if(jump){
        for(int i=0;i<4;i++)console_pose(sel,i,&console_motion.y[i],&console_motion.h[i]);
        console_motion.focus_y=console_motion.y[sel];console_motion.focus_h=console_motion.h[sel];
        console_motion.active=false;
    }else if(console_motion.action!=action){
        memcpy(console_motion.from_y,console_motion.y,sizeof(console_motion.y));
        memcpy(console_motion.from_h,console_motion.h,sizeof(console_motion.h));
        console_motion.from_focus_y=console_motion.focus_y;console_motion.from_focus_h=console_motion.focus_h;
        console_motion.start=now;console_motion.active=true;
    }
    console_motion.ready=true;console_motion.group=group;console_motion.action=action;
    if(console_motion.active){
        float t=clampf((now-console_motion.start)/(float)CONSOLE_FOCUS_MS,0,1);
        float e=1.f-powf(1.f-t,3.f);
        for(int i=0;i<4;i++){
            float y,h;console_pose(sel,i,&y,&h);
            console_motion.y[i]=console_motion.from_y[i]+(y-console_motion.from_y[i])*e;
            console_motion.h[i]=console_motion.from_h[i]+(h-console_motion.from_h[i])*e;
        }
        float y,h;console_pose(sel,sel,&y,&h);
        console_motion.focus_y=console_motion.from_focus_y+(y-console_motion.from_focus_y)*e;
        console_motion.focus_h=console_motion.from_focus_h+(h-console_motion.from_focus_h)*e;
        if(t>=1.f)console_motion.active=false;
    }
    console_motion.last=now;
}
static bool console_frame_due(Uint32 now){
    return console_motion.active && now-console_motion.last>=16;
}
static const char *console_action_hint(int action){
    if(action==HOME_BRIGHT || action==HOME_VOLUME)return TR("← → 即时调整","← → Adjust live");
    if(action==HOME_LANG)return TR("← → 切换语言","← → Change language");
    if(action==HOME_FF)return TR("A / ← → 切换速度","A / ← → Change speed");
    if(action==HOME_BIND)return TR("A 编辑按键","A Edit controls");
    if(action==HOME_POINTER)return TR("A 选择来源与速度","A Source & speed");
    if(action==HOME_STICK)return TR("A 打开实测","A Live test");
    if(action==HOME_RESTORE)return TR("A 选择备份","A Choose backup");
    if(action==HOME_EXIT)return TR("A 打开确认","A Review exit");
    if(action==HOME_SAVE)return TR("A 保存并继续","A Save & resume");
    if(action==HOME_BACKUP)return TR("A 备份进度文件","A Back up save files");
    return TR("A 返回游戏","A Return to game");
}
static bool console_rule(SDL_Renderer *r,TTF_Font *small,int y,const char *name,const char *value){
    bool ok=text(r,small,330,y,UI_MUTED,name);
    return ok && ui_text_fit(r,small,438,y,162,UI_TEXT,value);
}
static void console_meter(SDL_Renderer *r,int x,int y,int w,int pct){
    int gap=3,n=24,bw=(w-gap*(n-1))/n;
    for(int i=0;i<n;i++)ui_round_rect(r,x+i*(bw+gap),y,bw,26,1,
        i*100<n*pct?UI_ACCENT:UI_SURFACE3);
}
static bool console_controller(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,const int draft[NKEY]){
    bool ok=text(r,small,330,162,UI_MUTED,TR("本游戏键位","THIS GAME'S CONTROLS"));
    for(int i=0;i<4;i++){
        int y=201+i*43;char buf[64];
        ui_disc(r,345,y+13,13,i==0?UI_ACCENT:UI_SURFACE3);
        const char *names[]={"A","B","X","Y"};
        ok=ok&&text(r,small,345-tw(small,names[i])/2,ui_center_y(y,26,small),i==0?UI_ACCENT_INK:UI_TEXT,names[i]);
        ok=ok&&ui_text_fit(r,f,377,y-1,220,UI_TEXT,label(draft[i],buf));
    }
    return ok;
}
static bool console_context(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int action,const int draft[NKEY]){
    TTF_Font *large=ui_large?ui_large:f;
    bool ok=true;char buf[80];
    if(action==HOME_BIND || action==HOME_SAVE)return console_controller(r,f,small,draft);
    if(action==HOME_BRIGHT || action==HOME_VOLUME){
        int pct=action==HOME_BRIGHT?(brightness>=0?brightness*100/bright_max:-1):volume;
        ok=text(r,small,330,162,UI_MUTED,action==HOME_BRIGHT?TR("屏幕背光","DISPLAY BACKLIGHT"):TR("系统音量","SYSTEM VOLUME"));
        if(pct<0)snprintf(buf,sizeof(buf),"%s",TR("不可用","Unavailable"));else snprintf(buf,sizeof(buf),"%d%%",pct);
        ok=ok&&text(r,large,330,207,UI_TEXT,buf);
        console_meter(r,330,285,270,pct<0?0:pct);
        ok=ok&&text(r,small,330,329,UI_MUTED,TR("调整后立即生效","Changes take effect immediately"));
    }else if(action==HOME_LANG){
        ok=text(r,small,330,162,UI_MUTED,TR("界面语言","INTERFACE LANGUAGE"));
        ok=ok&&text(r,large,330,207,UI_TEXT,ui_en?"English":"简体中文");
        ok=ok&&text(r,f,330,285,UI_MUTED,ui_en?"简体中文":"English");
    }else if(action==HOME_FF){
        ok=text(r,small,330,162,UI_MUTED,TR("游戏速度","GAME SPEED"));
        if(!turbo_available()){
            ok=ok&&text(r,large,330,207,UI_MUTED,TR("不可用","Unavailable"));
            ok=ok&&ui_text_wrap(r,small,330,286,270,23,UI_TEXT2,TR("当前播放器不支持快进，请同步更新播放器与菜单","This player does not support fast-forward; update player and menu together"),2);
        }else{
            const char *name=fast_forward==1?TR("正常  1×","Normal  1×"):fast_forward==2?TR("快进  2×","Fast  2×"):TR("快进  4×","Fast  4×");
            ok=ok&&text(r,large,330,207,fast_forward>1?UI_ACCENT:UI_TEXT,name);
            ok=ok&&ui_text_wrap(r,small,330,286,270,23,UI_TEXT2,TR("快进时静音；加速游戏帧与计时器，不是跳关。每次启动恢复 1×","Mutes audio while fast; speeds game frames and timers, not a skip. Resets to 1× next launch"),3);
        }
    }else if(action==HOME_POINTER){
        ok=text(r,small,330,162,UI_MUTED,TR("指针输入","POINTER INPUT"));
        ok=ok&&text(r,f,330,207,UI_TEXT,ui_source_name(draft_src));
        snprintf(buf,sizeof(buf),"%d%%",(int)(pointer_speed*100+.5f));
        ok=ok&&console_rule(r,small,269,TR("速度","Speed"),buf);
        KeyOwners click=cap_owners(MOUSE_LEFT_ACTION,draft);
        ok=ok&&console_rule(r,small,310,TR("鼠标左键","Left click"),click.count?click.list:"—");
    }else if(action==HOME_STICK){
        ok=text(r,small,330,162,UI_MUTED,TR("手柄与摇杆","GAMEPAD & STICKS"));
        paint_stick_axis(r,small,386,265,35,"L",raw_left.x,raw_left.y);
        paint_stick_axis(r,small,532,265,35,"R",raw_right.x,raw_right.y);
        snprintf(buf,sizeof(buf),"%d%%  /  %.2fx",(int)(stick_deadzone*100),stick_curve);
        ok=ok&&text(r,small,330,349,UI_TEXT2,buf);
    }else if(action==HOME_BACKUP || action==HOME_RESTORE){
        ok=text(r,small,330,162,UI_MUTED,TR("游戏进度文件","GAME SAVE FILES"));
        /* A file metaphor, not a fake screenshot/save-state affordance. */
        ui_round_rect(r,338,213,93,113,2,UI_SURFACE3);
        ui_round_rect(r,330,205,93,113,2,UI_TEXT2);
        ui_round_rect(r,348,231,55,3,0,UI_BG);
        ui_round_rect(r,348,248,55,3,0,UI_BG);
        ui_round_rect(r,348,265,35,3,0,UI_BG);
        ok=ok&&text(r,f,455,222,UI_TEXT,action==HOME_BACKUP?TR("备份","Back up"):TR("还原","Restore"));
        ok=ok&&ui_text_wrap(r,small,455,264,146,23,UI_MUTED,action==HOME_BACKUP?TR("复制当前进度","Copy current saves"):TR("下次启动生效","On next launch"),2);
        ok=ok&&text(r,small,330,352,UI_TEXT2,TR("不是即时存档","Not an emulator save state"));
    }else if(action==HOME_EXIT){
        ok=text(r,small,330,162,UI_MUTED,TR("退出游戏","EXIT GAME"));
        ok=ok&&text(r,large,330,218,UI_TEXT,TR("回到系统","Back to system"));
        ok=ok&&ui_text_wrap(r,small,330,292,270,25,UI_TEXT2,TR("需再次确认，不会立即退出","Requires confirmation before quitting"),2);
    }else{
        ok=text(r,small,330,162,UI_MUTED,TR("当前游戏","CURRENT GAME"));
        if(thumb_valid && menu_bg){
            SDL_Rect dst={ui_px(330),ui_px(195),ui_px(270),ui_px(180)};
            SDL_RenderCopy(r,menu_bg,NULL,&dst);
        }else{
            /* No invented game art when no real frame is available. */
            ui_round_rect(r,330,195,270,157,2,UI_SURFACE2);
            text(r,large,354,238,UI_TEXT,"FLASH");
            text(r,small,354,293,UI_MUTED,"Gamesboom / 机机爆");
        }
    }
    return ok;
}
static bool console_home(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],const char *status){
    console_update(row,SDL_GetTicks());
    draw_backdrop(r);
    bool dirty=dirty_layout(draft);
    bool ok=text(r,small,24,14,UI_TEXT2,"GAMESBOOM  /  FLASH");
    const char *stamp=dirty?TR("● 修改未保存","● Unsaved changes"):TR("机机爆","机机爆");
    ok=ok&&text(r,small,616-tw(small,stamp),14,dirty?UI_WARN:UI_MUTED,stamp);
    ok=ok&&ui_text_fit(r,f,24,52,590,UI_TEXT,game_title());
    int g=console_group(row),n=console_count(g);
    const char *tabs[]={TR("游戏","GAME"),TR("操作","CONTROLS"),TR("设备","DEVICE")};
    text(r,small,24,111,UI_MUTED,"L1");
    text(r,small,593,111,UI_MUTED,"R1");
    for(int i=0;i<3;i++){
        int x=80+i*162;
        ok=ok&&text(r,f,x,103,i==g?UI_TEXT:UI_MUTED,tabs[i]);
        if(i==g)ui_round_rect(r,x,137,130,3,0,UI_ACCENT);
    }
    ui_round_rect(r,24,144,592,1,0,UI_STROKE);
    ui_round_rect(r,24,(int)console_motion.focus_y,266,(int)console_motion.focus_h,3,UI_SELECT);
    ui_round_rect(r,24,(int)console_motion.focus_y+10,3,(int)console_motion.focus_h-20,1,UI_ACCENT);
    for(int i=0;i<n;i++){
        int a=console_actions[g][i],y=(int)console_motion.y[i];bool sel=a==row;
        SDL_Color ic=a==HOME_EXIT?UI_DANGER:sel?UI_ACCENT:UI_MUTED;
        SDL_SetRenderDrawColor(r,ic.r,ic.g,ic.b,255);icon(r,home_icon(a),38,y+16,16);
        ok=ok&&ui_text_fit(r,f,66,y+10,207,sel?UI_TEXT:UI_TEXT2,home_nav(a));
        if(sel && console_motion.h[i]>=67)
            ok=ok&&ui_text_fit(r,small,66,y+45,210,UI_ACCENT,console_action_hint(a));
    }
    ui_round_rect(r,309,162,1,220,0,UI_STROKE);
    ok=ok&&console_context(r,f,small,row,draft);
    /* Never suppress actual failure/success notices as the previous home did. */
    if(status && *status && strcmp(status,I18N("overlay.active_layout")) && strcmp(status,I18N("overlay.status_game_only")))
        ok=ok&&ui_text_fit(r,small,24,403,592,UI_WARN,status);
    const char *keys[]={"A","B","L1/R1"};
    const char *labs[]={TR("确定","Select"),TR("继续游戏","Resume"),TR("切换分组","Switch group")};
    paint_footer(r,small,keys,labs,3);
    if(ok)ui_present(r);
    return ok;
}
static bool console_bindings(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],const char *status){
    bool ok=paint_topbar(r,f,small);
    ok=ok&&paint_heading(r,f,small,TR("按键映射","Controls"),"");
    char index[24];snprintf(index,sizeof(index),"%02d / %02d",row+1,NKEY);
    ok=ok&&text(r,small,616-tw(small,index),77,UI_MUTED,index);
    int first=row<8?0:row-7;
    for(int k=0;k<8 && first+k<NKEY;k++){
        int i=first+k,y=114+k*35;bool selected=i==row;char buf[64];
        if(selected){ui_round_rect(r,24,y,374,33,2,UI_SELECT);ui_round_rect(r,24,y+5,3,23,1,UI_ACCENT);}
        ok=ok&&ui_text_fit(r,f,38,y+1,140,selected?UI_TEXT:UI_TEXT2,ui_name(i));
        ok=ok&&ui_text_fit(r,small,191,y+7,193,selected?UI_ACCENT:UI_MUTED,label(draft[i],buf));
    }
    ui_round_rect(r,416,114,1,278,0,UI_STROKE);
    TTF_Font *large=ui_large?ui_large:f;
    int nw=tw(large,ui_name(row));
    if(nw<=50){
        ui_disc(r,520,157,31,UI_ACCENT);
        ok=ok&&text(r,large,520-nw/2,ui_center_y(126,62,large),UI_ACCENT_INK,ui_name(row));
    }else{
        ok=ok&&ui_text_fit(r,f,440,144,176,UI_TEXT,ui_name(row));
    }
    int count=0;for(int v=draft[row];v;v>>=8)count++;
    char capacity[24];snprintf(capacity,sizeof(capacity),"%d / 3",count);
    ok=ok&&text(r,small,440,211,UI_MUTED,TR("同时触发","Send together"));
    ok=ok&&text(r,small,616-tw(small,capacity),211,UI_ACCENT,capacity);
    for(int i=0;i<3;i++){
        int v=(draft[row]>>(i*8))&255,y=247+i*34;char buf[64];
        text(r,small,442,y,UI_DIM,i==0?"1":i==1?"2":"3");
        ok=ok&&ui_text_fit(r,f,468,y-5,148,v?UI_TEXT:UI_DIM,v?label(v,buf):"—");
    }
    if(row<SELECT_ROW){
        const char *turbo=!(turbo_draft&(1u<<row))?TR("关闭","Off"):(turbo_draft&(1u<<(row+SELECT_ROW)))?TR("开关","Latch"):TR("按住","Hold");
        ok=ok&&text(r,small,440,365,UI_MUTED,TR("连发","Turbo"));
        ok=ok&&text(r,small,616-tw(small,turbo),365,UI_TEXT2,turbo);
    }
    if(dirty_layout(draft))ok=ok&&text(r,small,24,409,UI_WARN,TR("● 修改未保存","● Unsaved changes"));
    (void)status;
    const char *keys[]={"A","Y","X","B"};
    const char *labs[]={TR("编辑","Edit"),TR("连发","Turbo"),TR("恢复默认","Defaults"),TR("返回","Back")};
    paint_footer(r,small,keys,labs,4);
    if(ok)ui_present(r);return ok;
}
static bool console_pointer(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],const char *status){
    (void)draft;(void)status;
    bool ok=paint_topbar(r,f,small);
    ok=ok&&paint_heading(r,f,small,TR("鼠标指针","Mouse pointer"),"");
    for(int i=0;i<4;i++){
        int y=122+i*57;
        if(i==row){ui_round_rect(r,24,y,254,50,3,UI_SELECT);ui_round_rect(r,24,y+8,3,34,1,UI_ACCENT);}
        ok=ok&&text(r,f,42,y+10,i==row?UI_TEXT:UI_TEXT2,ui_source_name(i));
        if(i==draft_src)ok=ok&&text(r,small,247,y+15,UI_ACCENT,"✓");
    }
    ui_round_rect(r,309,125,1,218,0,UI_STROKE);
    ok=ok&&text(r,small,338,125,UI_MUTED,TR("选中来源","SELECTED SOURCE"));
    /* The sketch identifies stick vs pad; not four identical mouse cards. */
    int cx=469,cy=237;
    if(row==PTR_NONE){
        ok=ok&&text(r,f,338,205,UI_TEXT,TR("关闭指针移动","Pointer movement off"));
    }else if(row==PTR_DPAD){
        ui_round_rect(r,cx-13,cy-47,26,94,2,UI_TEXT2);
        ui_round_rect(r,cx-47,cy-13,94,26,2,UI_TEXT2);
        ui_disc(r,cx,cy,8,UI_BG);
    }else{
        ui_disc(r,cx,cy,48,UI_SURFACE3);ui_disc(r,cx,cy,40,UI_SURFACE2);
        ui_disc(r,cx+12,cy-12,22,UI_TEXT2);
        text(r,f,cx-tw(f,row==PTR_LEFT?"L":"R")/2,cy+53,UI_ACCENT,row==PTR_LEFT?"L":"R");
    }
    ok=ok&&ui_text_fit(r,small,338,328,270,UI_MUTED,ui_source_desc(row));
    ui_round_rect(r,24,367,592,1,0,UI_STROKE);
    ok=ok&&text(r,small,24,386,UI_TEXT2,TR("指针速度","Pointer speed"));
    char val[24];snprintf(val,sizeof(val),"%d%%",(int)(pointer_speed*100+.5f));
    ui_progress(r,200,396,290,6,(int)((pointer_speed-.5f)/2.5f*100+.5f),row==PTR_NONE?UI_MUTED:UI_ACCENT);
    ok=ok&&text(r,f,614-tw(f,val),379,UI_TEXT,val);
    const char *keys[]={"A","B","L1/R1"};
    const char *labs[]={TR("应用来源","Apply source"),TR("返回","Back"),TR("调节速度","Adjust speed")};
    paint_footer(r,small,keys,labs,3);
    if(ok)ui_present(r);
    return ok;
}
