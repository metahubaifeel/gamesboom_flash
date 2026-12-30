/* QWERTY keycaps for the in-game ten-control editor (640x480 layout units).
 * Grey keys show the physical keyboard layout but cannot take another route's VK. */
typedef struct {int vk,row,col,width;} Cap;
#define CAP(k,r,c) {k,r,c,1}
static const Cap caps[]={
 CAP('1',0,0),CAP('2',0,1),CAP('3',0,2),CAP('4',0,3),CAP('5',0,4),CAP('6',0,5),CAP('7',0,6),CAP('8',0,7),CAP('9',0,8),CAP('0',0,9),
 CAP('Q',1,0),CAP('W',1,1),CAP('E',1,2),CAP('R',1,3),CAP('T',1,4),CAP('Y',1,5),CAP('U',1,6),CAP('I',1,7),CAP('O',1,8),CAP('P',1,9),
 CAP('A',2,0),CAP('S',2,1),CAP('D',2,2),CAP('F',2,3),CAP('G',2,4),CAP('H',2,5),CAP('J',2,6),CAP('K',2,7),CAP('L',2,8),
 CAP('Z',3,0),CAP('X',3,1),CAP('C',3,2),CAP('V',3,3),CAP('B',3,4),CAP('N',3,5),CAP('M',3,6),
 {0,4,0,2},{32,4,2,4},CAP(37,4,6),CAP(38,4,7),CAP(40,4,8),CAP(39,4,9)
#ifdef NGP_SESSION_MOUSE
 ,{MOUSE_LEFT_ACTION,5,0,2},{MOUSE_RIGHT_ACTION,5,2,2},{9,5,4,2},{16,5,6,2},{17,5,8,2},{NATIVE_SYSTEM,3,7,3}
#endif
};
#undef CAP
enum {NCAPS=sizeof(caps)/sizeof(caps[0])};
static bool available(int row,int vk){
#ifdef NGP_SESSION_MOUSE
 if(vk==NATIVE_SYSTEM)return row==SELECT_ROW || row==START_ROW;
#else
 (void)row;
#endif
 return allowed_vk(vk);
}
static int focus_vk(int vk){for(int i=0;i<NCAPS;i++)if(caps[i].vk==vk)return i;return 0;}
static int move_focus(int row,int cur,int dx,int dy){
 const Cap *c=caps+cur;int best=cur,score=100;
 for(int i=0;i<NCAPS;i++){
    const Cap *n=caps+i;if(!available(row,n->vk) || n->row!=c->row+dy)continue;
    int dist=(n->col*2+n->width)-(c->col*2+c->width);
    if(dx && dx*dist<=0)continue;
    if(abs(dist)<score){score=abs(dist);best=i;}
 }
 return best;
}
/* Invert the whole editable draft, not just the active row or currently held inputs. */
typedef struct {char list[96];const char *first;int count;} KeyOwners;
static KeyOwners cap_owners(int vk,const int draft[NKEY]){
 KeyOwners o={{0},NULL,0};if(!vk)return o;
 for(int i=0;i<NKEY;i++){
    int v=draft[i];while(v && (v&255)!=vk)v>>=8;if(!v)continue;
    if(!o.first)o.first=ui_name(i);
    size_t n=strlen(o.list);snprintf(o.list+n,sizeof(o.list)-n,"%s%s",o.count?" / ":"",ui_name(i));o.count++;
 }
#ifndef NGP_SESSION_MOUSE
 if(!o.count){
    const int *dir=arrows_template()?(const int[]){38,40,37,39}:(const int[]){'W','S','A','D'};
    const char *pad[]={"十字↑","十字↓","十字←","十字→"};
    for(int j=0;j<4;j++)if(vk==dir[j]){snprintf(o.list,sizeof(o.list),"%s",pad[j]);o.first=pad[j];o.count=1;break;}
 }
#endif
 return o;
}
static bool fits(TTF_Font *font,const char *s,int units){int w=0;return !TTF_SizeUTF8(font,s,&w,NULL) && w<=ui_px(units);}
static bool paint_grid(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],int focus){
 int vk=draft[row];
 SDL_SetRenderDrawColor(r,UI_BG.r,UI_BG.g,UI_BG.b,255);SDL_RenderClear(r);
 /* top bar */
 bool ok=text(r,f,20,12,UI_TEXT,"Gamesboom");
 ok=ok&&text(r,f,20+tw(f,"Gamesboom")+6,12,UI_ACCENT,"Flash");
 ok=ok&&text(r,small,620-tw(small,TR("按键映射","Controls")),17,UI_MUTED,TR("按键映射","Controls"));
 ui_round_rect(r,0,56,640,1,0,UI_STROKE);
 char title[160],cur[64];
 snprintf(title,sizeof(title),"%s  →  %s",ui_name(row),label(vk,cur));
 ok=ok&&ui_text_fit(r,f,20,66,590,UI_TEXT,title);
 ok=ok&&ui_text_fit(r,small,20,96,600,UI_MUTED,TR("选择要发送给 Flash 游戏的键盘键 / 鼠标动作（字母不是文字识别）","Pick the keyboard key or mouse action sent to the Flash game (not OCR)"));
 ui_panel(r,16,120,608,258,16,UI_SURFACE,UI_STROKE);
 int top=130;
 for(int i=0;i<NCAPS;i++){
    const Cap *c=caps+i;int x=24+56*c->col,y=top+40*c->row;bool enabled=available(row,c->vk);
#ifdef NGP_SESSION_MOUSE
    if(c->vk==NATIVE_SYSTEM && !enabled)continue;
#endif
    /* Hide rarely used function keys unless this control already uses one;
     * the picker stays a clean gamepad-to-keyboard reference. */
    if(c->vk==9 || c->vk==16 || c->vk==17){
        bool used=false;for(int q=0;q<NKEY;q++)if(((draft[q]&0xff)==c->vk)||(((draft[q]>>8)&0xff)==c->vk)||(((draft[q]>>16)&0xff)==c->vk))used=true;
        if(!used)continue;
    }
    KeyOwners o=cap_owners(c->vk,draft);int width=c->width*56-4;
    char lab[64];const char *raw=label(c->vk,lab);
    const char *lbl=raw;char shortlbl[32];
    if(c->vk==MOUSE_LEFT_ACTION)lbl=TR("左键","LMB");
    else if(c->vk==MOUSE_RIGHT_ACTION)lbl=TR("右键","RMB");
    else if(c->vk==NATIVE_SYSTEM)lbl=TR("原生","Native");
    else if(c->vk==0)lbl=TR("空","None");
    (void)shortlbl;
    TTF_Font *kf=(strlen(lbl)<=1)?f:small;
    if(i==focus){
        ui_round_rect(r,x-1,y-1,width+2,38,9,UI_ACCENT);
        ui_round_rect(r,x,y,width,36,8,UI_ACCENT);
        int lw=tw(kf,lbl);
        ok=ok&&text(r,kf,x+(width-lw)/2,y+(36-tw(kf,"Ag"))/2-1,UI_ACCENT_INK,lbl);
    }else{
        ui_panel(r,x,y,width,36,8,UI_SURFACE2,UI_STROKE);
        int lw=tw(kf,lbl);
        ok=ok&&text(r,kf,x+(width-lw)/2,y+(36-tw(kf,"Ag"))/2-1,enabled?UI_TEXT:UI_DIM,lbl);
        if(o.count)ui_disc(r,x+width-6,y+6,2,UI_ACCENT2);
    }
 }
 char detail[220],vlabel[64];
 KeyOwners here=cap_owners(caps[focus].vk,draft);
 snprintf(detail,sizeof(detail),"%s  ←  %s",label(caps[focus].vk,vlabel),here.count?here.list:TR("暂无绑定","No action"));
 ok=ok&&ui_text_fit(r,small,20,386,550,UI_ACCENT,detail);
 const char *note=TR("A 替换为所选键 · Y 追加组合动作 · 圆点 = 其它手柄键也在用",
                     "A replaces · Y adds a combo · dot = shared with another control");
#ifdef NGP_SESSION_MOUSE
 if(row==SELECT_ROW||row==START_ROW)note=TR("改绑后单放点按；Select + Start 仍直接退出游戏",
                                           "Custom tap fires on release; Select + Start still exits");
 if(pointer_owns_row(row,draft_src))note=TR("这组方向正控制鼠标；更改指针来源后恢复按键",
                                             "These directions drive the pointer; change pointer source to use them");
#endif
 ok=ok&&ui_text_fit(r,small,20,410,600,UI_MUTED,note);
 ui_round_rect(r,0,430,640,1,0,UI_STROKE);
 const SDL_Color key=UI_ACCENT,lab=UI_TEXT2;
 int x=18;
 ok=ok&&text(r,small,x,442,key,"A");x+=tw(small,"A")+4;
 ok=ok&&text(r,small,x,442,lab,TR("设定","Set"));x+=tw(small,TR("设定","Set"))+11;
 ok=ok&&text(r,small,x,442,key,"X");x+=tw(small,"X")+4;
 ok=ok&&text(r,small,x,442,lab,TR("移除","Remove"));x+=tw(small,TR("移除","Remove"))+11;
 ok=ok&&text(r,small,x,442,key,"Y");x+=tw(small,"Y")+4;
 ok=ok&&text(r,small,x,442,lab,TR("组合","Add"));x+=tw(small,TR("组合","Add"))+11;
 ok=ok&&text(r,small,x,442,key,"B");x+=tw(small,"B")+4;
 ok=ok&&text(r,small,x,442,lab,TR("完成","Done"));x+=tw(small,TR("完成","Done"))+11;
 ok=ok&&text(r,small,x,442,UI_MUTED,TR("M 丢弃","M discard"));
 if(ok)SDL_RenderPresent(r);
 return ok;
}
