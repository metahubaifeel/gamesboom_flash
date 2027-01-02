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
    const char *pad[]={I18N("overlay.pad_up"),I18N("overlay.pad_down"),I18N("overlay.pad_left"),I18N("overlay.pad_right")};
    for(int j=0;j<4;j++)if(vk==dir[j]){snprintf(o.list,sizeof(o.list),"%s",pad[j]);o.first=pad[j];o.count=1;break;}
 }
#endif
 return o;
}
static bool fits(TTF_Font *font,const char *s,int units){int w=0;return !TTF_SizeUTF8(font,s,&w,NULL) && w<=ui_px(units);}
static bool paint_grid(SDL_Renderer *r,TTF_Font *f,TTF_Font *small,int row,const int draft[NKEY],int focus){
 SDL_SetRenderDrawColor(r,UI_BG.r,UI_BG.g,UI_BG.b,255);SDL_RenderClear(r);
 bool ok=text(r,small,24,17,UI_TEXT2,"GAMESBOOM / FLASH");
 ok=ok&&text(r,small,616-tw(small,I18N("overlay.controls")),17,UI_MUTED,I18N("overlay.controls"));
 ui_round_rect(r,24,54,592,1,0,UI_STROKE);
 /* Show all simultaneous actions, not a single composite value. The focus
  * outline is distinct from membership, so moving does not look like saving. */
 char name[80];snprintf(name,sizeof(name),"%s  →",ui_name(row));
 ok=ok&&text(r,f,24,70,UI_TEXT,name);
 int x=24+tw(f,name)+16,count=0;
 for(int v=draft[row];v;v>>=8){
    char buf[64];const char *lab=label(v&255,buf);int width=tw(small,lab)+18;
    ui_round_rect(r,x,70,width,31,2,UI_SELECT);
    ok=ok&&text(r,small,x+9,ui_center_y(70,31,small),UI_ACCENT,lab);
    x+=width+8;count++;
 }
 char capacity[24];snprintf(capacity,sizeof(capacity),"%d / 3",count);
 ok=ok&&text(r,small,616-tw(small,capacity),77,UI_MUTED,capacity);
 int top=120;
 for(int i=0;i<NCAPS;i++){
    const Cap *c=caps+i;int x=24+56*c->col,y=top+40*c->row;bool enabled=available(row,c->vk);
#ifdef NGP_SESSION_MOUSE
    if(c->vk==NATIVE_SYSTEM && !enabled)continue;
#endif
    bool member=false;for(int v=draft[row];v;v>>=8)if((v&255)==c->vk)member=true;
    if(!draft[row] && !c->vk)member=true;
    KeyOwners o=cap_owners(c->vk,draft);int width=c->width*56-4;
    char lab[64];const char *lbl=label(c->vk,lab);
    if(c->vk==MOUSE_LEFT_ACTION)lbl=I18N("overlay.lmb");
    else if(c->vk==MOUSE_RIGHT_ACTION)lbl=I18N("overlay.rmb");
    else if(c->vk==NATIVE_SYSTEM)lbl=I18N("overlay.native");
    else if(c->vk==0)lbl=I18N("overlay.none");
    TTF_Font *kf=(strlen(lbl)<=1)?f:small;
    /* White outline: navigation focus. Filled accent + check: assigned. */
    ui_round_rect(r,x,y,width,36,3,i==focus?UI_TEXT:UI_STROKE);
    int border=i==focus?2:1;
    ui_round_rect(r,x+border,y+border,width-2*border,36-2*border,2,member?UI_ACCENT:UI_SURFACE2);
    ok=ok&&text(r,kf,x+(width-tw(kf,lbl))/2,ui_center_y(y,36,kf),member?UI_ACCENT_INK:enabled?UI_TEXT:UI_DIM,lbl);
    if(member)text(r,small,x+width-13,y-1,UI_ACCENT_INK,"✓");
    else if(o.count)ui_disc(r,x+width-6,y+6,2,UI_MUTED);
 }
 char detail[220],vlabel[64];KeyOwners here=cap_owners(caps[focus].vk,draft);
 snprintf(detail,sizeof(detail),"%s  ←  %s",label(caps[focus].vk,vlabel),here.count?here.list:I18N("overlay.no_action"));
 ok=ok&&ui_text_fit(r,small,24,392,592,UI_TEXT2,detail);
 ui_round_rect(r,24,434,592,1,0,UI_STROKE);
 ok=ok&&text(r,small,24,445,UI_ACCENT,"A");
 ok=ok&&text(r,small,46,445,UI_TEXT2,TR("添加 / 移除","Add / remove"));
 ok=ok&&text(r,small,230,445,UI_ACCENT,"X");
 ok=ok&&text(r,small,252,445,UI_TEXT2,TR("清空","Clear"));
 ok=ok&&text(r,small,345,445,UI_ACCENT,"B");
 ok=ok&&text(r,small,367,445,UI_TEXT2,I18N("overlay.done"));
 if(ok)ui_present(r);return ok;
}
