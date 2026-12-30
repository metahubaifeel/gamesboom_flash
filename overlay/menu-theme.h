/* One visual language for the overlay: rounded cards, key pills and a short
 * fade/slide when the page changes. Drawing only; no input semantics here. */
#include <math.h>

static int tw(TTF_Font *f, const char *s) {
    int w = 0;
    if (!s || !*s || TTF_SizeUTF8(f, s, &w, NULL) != 0) return 0;
    return (int)(w / ui_density + 0.5f);
}
static void ink(SDL_Renderer *r, int R, int G, int B, int A) {
    SDL_SetRenderDrawColor(r, (Uint8)R, (Uint8)G, (Uint8)B, (Uint8)(A * ui_alpha / 255));
}
/* TreeOS glyphs: one 16x16 line-art family, drawn from segments so no image
 * assets ship. Same stroke and grid for every row, teal when selected. */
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
static void icon(SDL_Renderer *r, int kind, int x, int y, int S) {
    static const float pad[] = {2,5, 12,5, 14,7, 14,11, 12,13, 2,13};
    static const float arrow[] = {2,1, 2,12, 5,9, 8,14, 10,13, 7,8, 11,8};
    static const float tri[] = {6,4.8, 11.5,8, 6,11.2};
    switch (kind) {
    case 0: /* 按键映射：手柄轮廓 + 十字键 + 两个按键点 */
        poly(r, x, y, pad, 12);
        seg(r, x, y, 5, 8, 5, 10); seg(r, x, y, 4, 9, 6, 9);
        seg(r, x, y, 11, 8, 11, 9); seg(r, x, y, 12.5f, 9.5f, 12.5f, 10.5f);
        break;
    case 1: /* 鼠标指针：光标箭头 */
        poly(r, x, y, arrow, 14);
        break;
    case 2: /* 屏幕亮度：太阳 */
        ring(r, x, y, 8, 8, 3.2f, 0, 360);
        seg(r, x, y, 8, 1, 8, 3); seg(r, x, y, 8, 13, 8, 15);
        seg(r, x, y, 1, 8, 3, 8); seg(r, x, y, 13, 8, 15, 8);
        seg(r, x, y, 3.2f, 3.2f, 4.6f, 4.6f); seg(r, x, y, 11.4f, 11.4f, 12.8f, 12.8f);
        seg(r, x, y, 12.8f, 3.2f, 11.4f, 4.6f); seg(r, x, y, 4.6f, 11.4f, 3.2f, 12.8f);
        break;
    case 3: /* 备份：向下存入托盘 */
        seg(r, x, y, 8, 1, 8, 9);
        seg(r, x, y, 5, 6, 8, 9); seg(r, x, y, 8, 9, 11, 6);
        seg(r, x, y, 2, 12, 2, 14); seg(r, x, y, 2, 14, 14, 14); seg(r, x, y, 14, 14, 14, 12);
        break;
    case 4: /* 还原：逆时针回转箭头 */
        ring(r, x, y, 8, 8, 6, 150, 390);
        seg(r, x, y, 2.8f, 11, 1.9f, 7.6f); seg(r, x, y, 2.8f, 11, 6.4f, 11.4f);
        break;
    case 5: /* 保存：圆圈对勾 */
        ring(r, x, y, 8, 8, 6, 0, 360);
        seg(r, x, y, 4.4f, 8.2f, 6.9f, 10.8f); seg(r, x, y, 6.9f, 10.8f, 11.6f, 5.6f);
        break;
    case 6: /* 继续游戏：圆圈播放 */
        ring(r, x, y, 8, 8, 6.5f, 0, 360);
        poly(r, x, y, tri, 6);
        break;
    case 7: /* 退出：电源 */
        ring(r, x, y, 8, 9, 5.5f, -60, 240);
        seg(r, x, y, 8, 1, 8, 8);
        break;
    case 8: /* 摇杆/校准：十字准星 */
        ring(r, x, y, 8, 8, 5.5f, 0, 360);
        seg(r, x, y, 8, 1, 8, 15); seg(r, x, y, 1, 8, 15, 8);
        break;
    }
    (void)S;
}
static const char *game_title(void) {
    const char *e = getenv("FLASH_GAME_TITLE");
    return e && *e ? e : "Flash 游戏";
}
