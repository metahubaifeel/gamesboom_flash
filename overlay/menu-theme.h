/* Gamesboom Flash overlay design system: one token set, reusable components. */
#include <math.h>

#define TR(zh,en) (ui_en ? (en) : (zh))

/* Tokens: OLED-first dark palette, one mint accent, warm warning, coral danger. */
static const SDL_Color UI_BG       = { 8, 11, 16, 255};
static const SDL_Color UI_SURFACE  = {17, 22, 31, 255};
static const SDL_Color UI_SURFACE2 = {24, 31, 43, 255};
static const SDL_Color UI_SURFACE3 = {32, 41, 56, 255};
static const SDL_Color UI_STROKE   = {43, 55, 74, 255};
static const SDL_Color UI_SELECT   = {31, 48, 59, 255};
static const SDL_Color UI_TEXT     = {244, 248, 252, 255};
static const SDL_Color UI_TEXT2    = {186, 197, 212, 255};
static const SDL_Color UI_MUTED    = {126, 141, 160, 255};
static const SDL_Color UI_DIM      = { 73, 87, 105, 255};
static const SDL_Color UI_ACCENT   = { 94, 231, 195, 255};
static const SDL_Color UI_ACCENT2  = { 60, 180, 156, 255};
static const SDL_Color UI_ACCENT_INK = { 7, 34, 30, 255};
static const SDL_Color UI_BLUE     = {124, 171, 255, 255};
static const SDL_Color UI_WARN     = {255, 190, 105, 255};
static const SDL_Color UI_DANGER   = {255, 112, 126, 255};
static const SDL_Color UI_DANGER_BG= { 58, 24, 32, 255};

/* Spacing scale (px): 4 / 8 / 12 / 16 / 24 / 32. */
#define UI_SPACE_4 4
#define UI_SPACE_8 8
#define UI_SPACE_12 12
#define UI_SPACE_16 16
#define UI_SPACE_24 24
#define UI_SPACE_32 32
#define UI_PAD UI_SPACE_16
#define UI_GAP UI_SPACE_8

static int tw(TTF_Font *f, const char *s) {
    int w = 0;
    if (!s || !*s || TTF_SizeUTF8(f, s, &w, NULL) != 0) return 0;
    return (int)(w / ui_density + 0.5f);
}
/* Rendered line box height, used for optical vertical centering. */
static int th(TTF_Font *f) {
    int h = 0;
    if (!f || TTF_SizeUTF8(f, "Ag", NULL, &h) != 0 || h <= 0) return 0;
    return (int)(h / ui_density + 0.5f);
}
static int ui_center_y(int y, int h, TTF_Font *f) {
    int line = th(f);
    return line > 0 && line < h ? y + (h - line) / 2 : y;
}
static void ink(SDL_Renderer *r, int R, int G, int B, int A) {
    SDL_SetRenderDrawColor(r, (Uint8)R, (Uint8)G, (Uint8)B, (Uint8)(A * ui_alpha / 255));
}
static void px_line(SDL_Renderer *r, float x0, float y0, float x1, float y1) {
    SDL_RenderDrawLineF(r, x0, y0, x1, y1);
}
static void seg(SDL_Renderer *r, int x, int y, float x0, float y0, float x1, float y1) {
    px_line(r, ui_px(x) + x0 * ui_density, ui_px(y) + y0 * ui_density,
               ui_px(x) + x1 * ui_density, ui_px(y) + y1 * ui_density);
}
static void poly(SDL_Renderer *r, int x, int y, const float *pts, int n) {
    for (int i = 0; i < n; i += 2) {
        int j = (i + 2) % n;
        seg(r, x, y, pts[i], pts[i + 1], pts[j], pts[j + 1]);
    }
}
static void ring(SDL_Renderer *r, int x, int y, float cx, float cy, float rad, float from, float to) {
    float step = 6.0f;
    for (float a = from; a < to; a += step) {
        float b = a + step > to ? to : a + step;
        float x0 = cx + rad * cosf(a * 3.14159265f / 180), y0 = cy + rad * sinf(a * 3.14159265f / 180);
        float x1 = cx + rad * cosf(b * 3.14159265f / 180), y1 = cy + rad * sinf(b * 3.14159265f / 180);
        seg(r, x, y, x0, y0, x1, y1);
    }
}
/* 16x16 monoline icon family; same grid and stroke weight everywhere. */
static void icon(SDL_Renderer *r, int kind, int x, int y, int S) {
    (void)S;
    static const float pad[] = {2,5, 12,5, 14,7, 14,11, 12,13, 2,13};
    static const float arrow[] = {2,1, 2,12, 5,9, 8,14, 10,13, 7,8, 11,8};
    static const float tri[] = {6,4.8, 11.5,8, 6,11.2};
    switch (kind) {
    case 0: /* controller */
        poly(r, x, y, pad, 12);
        seg(r, x, y, 5, 8, 5, 10); seg(r, x, y, 4, 9, 6, 9);
        seg(r, x, y, 11, 8, 11, 9); seg(r, x, y, 12.5f, 9.5f, 12.5f, 10.5f);
        break;
    case 1: /* pointer */
        poly(r, x, y, arrow, 14);
        break;
    case 2: /* brightness */
        ring(r, x, y, 8, 8, 3.2f, 0, 360);
        seg(r, x, y, 8, 1, 8, 3); seg(r, x, y, 8, 13, 8, 15);
        seg(r, x, y, 1, 8, 3, 8); seg(r, x, y, 13, 8, 15, 8);
        seg(r, x, y, 3.2f, 3.2f, 4.6f, 4.6f); seg(r, x, y, 11.4f, 11.4f, 12.8f, 12.8f);
        seg(r, x, y, 12.8f, 3.2f, 11.4f, 4.6f); seg(r, x, y, 4.6f, 11.4f, 3.2f, 12.8f);
        break;
    case 3: /* backup */
        seg(r, x, y, 8, 1, 8, 9);
        seg(r, x, y, 5, 6, 8, 9); seg(r, x, y, 8, 9, 11, 6);
        seg(r, x, y, 2, 12, 2, 14); seg(r, x, y, 2, 14, 14, 14); seg(r, x, y, 14, 14, 14, 12);
        break;
    case 4: /* restore */
        ring(r, x, y, 8, 8, 6, 150, 390);
        seg(r, x, y, 2.8f, 11, 1.9f, 7.6f); seg(r, x, y, 2.8f, 11, 6.4f, 11.4f);
        break;
    case 5: /* save */
        ring(r, x, y, 8, 8, 6, 0, 360);
        seg(r, x, y, 4.4f, 8.2f, 6.9f, 10.8f); seg(r, x, y, 6.9f, 10.8f, 11.6f, 5.6f);
        break;
    case 6: /* play */
        ring(r, x, y, 8, 8, 6.5f, 0, 360);
        poly(r, x, y, tri, 6);
        break;
    case 7: /* exit */
        ring(r, x, y, 8, 9, 5.5f, -60, 240);
        seg(r, x, y, 8, 1, 8, 8);
        break;
    case 8: /* stick */
        ring(r, x, y, 8, 8, 5.5f, 0, 360);
        seg(r, x, y, 8, 1, 8, 15); seg(r, x, y, 1, 8, 15, 8);
        break;
    case 9: /* language */
        ring(r, x, y, 8, 8, 6, 0, 360);
        seg(r, x, y, 2.2f, 8, 13.8f, 8);
        seg(r, x, y, 8, 2, 8, 14);
        seg(r, x, y, 4.2f, 4.2f, 11.8f, 4.2f);
        seg(r, x, y, 4.2f, 11.8f, 11.8f, 11.8f);
        break;
    case 10: /* volume */
        seg(r, x, y, 2, 6, 5, 6);
        seg(r, x, y, 5, 6, 8, 3);
        seg(r, x, y, 8, 3, 8, 13);
        seg(r, x, y, 8, 13, 5, 10);
        seg(r, x, y, 5, 10, 2, 10);
        seg(r, x, y, 2, 10, 2, 6);
        ring(r, x, y, 9, 8, 4.5f, -48, 48);
        break;
    }
}
static const char *game_title(void) {
    const char *e = getenv("FLASH_GAME_TITLE");
    return e && *e ? e : I18N("overlay.flash_game");
}

/* Forward declarations: components live in ui-kit.h, included after the base
 * drawing helpers in quick-menu.c; keyboard-grid.h may call them earlier. */
static void ui_round_rect(SDL_Renderer *r,int x,int y,int w,int h,int rad,SDL_Color col);
static void ui_disc(SDL_Renderer *r,int cx,int cy,int rad,SDL_Color col);
static void ui_panel(SDL_Renderer *r,int x,int y,int w,int h,int rad,SDL_Color fill,SDL_Color stroke);
static void ui_focus_panel(SDL_Renderer *r,int x,int y,int w,int h,int rad,bool selected,bool danger);
static bool ui_keycap(SDL_Renderer *r,TTF_Font *f,int x,int y,int w,int h,const char *label,bool active);
static int ui_pill(SDL_Renderer *r,TTF_Font *f,int x,int y,int h,const char *label,SDL_Color bg,SDL_Color fg);
static void ui_progress(SDL_Renderer *r,int x,int y,int w,int h,int pct,SDL_Color fill);
static bool ui_text_fit(SDL_Renderer *r,TTF_Font *f,int x,int y,int maxw,SDL_Color col,const char *s);
static const char *ui_shorten(const char *src,char *buf,size_t n,size_t maxchars);

#ifdef NGP_FREE_KEYS
static const char *ui_name(int i){
    static const char *keys[NKEY]={"overlay.a","overlay.b","overlay.x","overlay.y","overlay.l1","overlay.r1","overlay.l2","overlay.r2","overlay.l3","overlay.r3","overlay.select_3","overlay.start","overlay.d_pad_up","overlay.d_pad_down","overlay.d_pad_left","overlay.d_pad_right","overlay.l_stick_up","overlay.l_stick_down","overlay.l_stick_left","overlay.l_stick_right","overlay.r_stick_up","overlay.r_stick_down","overlay.r_stick_left","overlay.r_stick_right"};
    return (i>=0&&i<NKEY)?I18N(keys[i]):"";
}
#endif
#ifdef NGP_SESSION_MOUSE
static const char *ui_source_name(int i){
    static const char *keys[4]={"overlay.pointer_source_none","overlay.pointer_source_left","overlay.pointer_source_right","overlay.pointer_source_dpad"};
    return I18N(keys[i&3]);
}
static const char *ui_source_desc(int i){
    static const char *keys[4]={"overlay.do_not_move_the_pointer","overlay.control_the_pointer_with_the_left_stick","overlay.control_the_pointer_with_the_right_stick","overlay.control_the_pointer_with_the_d_pad"};
    return I18N(keys[i&3]);
}
#endif
