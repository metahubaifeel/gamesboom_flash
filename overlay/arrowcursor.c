/* Single visible arrow cursor for Ruffle Native on KMSDRM.
 *
 * Ruffle never creates or shows an SDL cursor, and SDL's KMSDRM cursor is not
 * visible on this setup; the old crosshair shim was double-layered. This shim
 * hides any SDL cursor and paints ONE crisp white arrow with a black outline
 * into the game's GL framebuffer in SDL_GL_SwapWindow. Position comes from the
 * same SDL_WarpMouseInWindow calls quick-menu uses to move the pointer.
 *
 * Size/hotspot contract: 12x18 logical pixels at 1x, 24x36 physical pixels at
 * HiDPI (>=1.5x). Both assets share the same tip at bitmap cell (1,1); drawing
 * offsets by the pixel scale so the tip is exactly on the mouse coordinate. */
#define _GNU_SOURCE
#include <SDL.h>
#include <dlfcn.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "cursor-assets.h"

typedef void (*swap_fn)(SDL_Window *);
typedef void (*warp_fn)(SDL_Window *, int, int);
typedef int (*show_fn)(int);
typedef void (*set_cur_fn)(SDL_Cursor *);
typedef SDL_Cursor *(*create_sys_fn)(SDL_SystemCursor);
typedef void *(*gl_proc_fn)(const char *);

static swap_fn real_swap;
static warp_fn real_warp;
static show_fn real_show;
static set_cur_fn real_set_cur;
static create_sys_fn real_create_sys;
static gl_proc_fn gl_get_proc;

static int cur_x = -1, cur_y = -1;
static int logged;
static int arrow_ready;

typedef void (*gl_getiv)(unsigned, int *);
typedef void (*gl_getbv)(unsigned, unsigned char *);
typedef void (*gl_getfv)(unsigned, float *);
typedef void (*gl_bindfb)(unsigned, unsigned);
typedef void (*gl_uint)(unsigned);
typedef unsigned char (*gl_isen)(unsigned);
typedef void (*gl_mask)(unsigned char, unsigned char, unsigned char, unsigned char);
typedef void (*gl_scissor)(int, int, int, int);
typedef void (*gl_clearcolor)(float, float, float, float);
static gl_getiv p_getiv; static gl_getbv p_getbv; static gl_getfv p_getfv;
static gl_bindfb p_bindfb; static gl_uint p_enable, p_disable, p_clear;
static gl_isen p_isen; static gl_mask p_mask; static gl_scissor p_scissor;
static gl_clearcolor p_clearcolor;

/* Cursor bitmaps live in cursor-assets.h as explicit 1x and 2x icon assets. */
static int cursor_scale_for(float sx) {
    return sx >= 1.5f ? 2 : 1;
}

static void resolve_gl(void) {
    if (arrow_ready) return;
    if (!gl_get_proc) gl_get_proc = (gl_proc_fn)dlsym(RTLD_NEXT, "SDL_GL_GetProcAddress");
    if (!gl_get_proc) return;
    p_getiv = (gl_getiv)gl_get_proc("glGetIntegerv");
    p_getbv = (gl_getbv)gl_get_proc("glGetBooleanv");
    p_getfv = (gl_getfv)gl_get_proc("glGetFloatv");
    p_bindfb = (gl_bindfb)gl_get_proc("glBindFramebuffer");
    p_enable = (gl_uint)gl_get_proc("glEnable");
    p_disable = (gl_uint)gl_get_proc("glDisable");
    p_clear = (gl_uint)gl_get_proc("glClear");
    p_isen = (gl_isen)gl_get_proc("glIsEnabled");
    p_mask = (gl_mask)gl_get_proc("glColorMask");
    p_scissor = (gl_scissor)gl_get_proc("glScissor");
    p_clearcolor = (gl_clearcolor)gl_get_proc("glClearColor");
    if (p_getiv && p_getbv && p_getfv && p_bindfb && p_enable && p_disable && p_clear &&
        p_isen && p_mask && p_scissor && p_clearcolor) arrow_ready = 1;
}

static void rect(int w, int h, int x, int y, int rw, int rh, float c) {
    if (rw <= 0 || rh <= 0) return;
    p_scissor(x, h - y - rh, rw, rh);
    p_clearcolor(c, c, c, 1.0f);
    p_clear(0x4000);
}

static void draw_mask(int dw, int dh, int px, int py, int s,
                      const char *const *rows, int cols, int nrows, char ink, float color) {
    for (int y = 0; y < nrows; y++) {
        int x = 0;
        while (x < cols) {
            if (rows[y][x] != ink) { x++; continue; }
            int x0 = x;
            while (x < cols && rows[y][x] == ink) x++;
            rect(dw, dh, px + x0 * s, py + y * s, (x - x0) * s, s, color);
        }
    }
}

static void draw_arrow(SDL_Window *win) {
    if (cur_x < 0 || cur_y < 0) {
        int ww = 640, wh = 480;
        SDL_GetWindowSize(win, &ww, &wh);
        cur_x = ww / 2; cur_y = wh / 2;
    }
    resolve_gl();
    if (!arrow_ready) return;
    int dw = 640, dh = 480, ww = 640, wh = 480;
    SDL_GL_GetDrawableSize(win, &dw, &dh);
    SDL_GetWindowSize(win, &ww, &wh);
    if (dw < 1 || dh < 1 || ww < 1 || wh < 1) return;
    float sx = (float)dw / ww, sy = (float)dh / wh;
    int px = (int)lroundf(cur_x * sx), py = (int)lroundf(cur_y * sy);
    int s = cursor_scale_for(sx < sy ? sy : sx);
    const char *const *rows = s == 2 ? CURSOR_2X : CURSOR_1X;
    int cols = s == 2 ? CURSOR_2X_W : CURSOR_1X_W;
    int nrows = s == 2 ? CURSOR_2X_H : CURSOR_1X_H;
    /* Bitmap cell (1,1) is the white tip; offset it by the scale so the tip,
     * not the outline, sits exactly on SDL's mouse coordinate. */
    int ox = px - CURSOR_HOTSPOT * s, oy = py - CURSOR_HOTSPOT * s;

    int fbo = 0, sc[4] = {0, 0, dw, dh};
    unsigned char mask[4] = {1, 1, 1, 1}; float clear[4] = {0, 0, 0, 1};
    p_getiv(0x8CA6, &fbo); p_getiv(0x0C10, sc);
    p_getbv(0x0C23, mask); p_getfv(0x0C22, clear);
    unsigned char sc_on = p_isen(0x0C11);
    p_bindfb(0x8D40, 0); p_enable(0x0C11); p_mask(1, 1, 1, 1);

    /* Outline first, then the white fill, both from the same 1x/2x asset. */
    draw_mask(dw, dh, ox, oy, s, rows, cols, nrows, '#', 0.0f);
    draw_mask(dw, dh, ox, oy, s, rows, cols, nrows, 'X', 1.0f);
    p_bindfb(0x8D40, (unsigned)fbo);
    p_scissor(sc[0], sc[1], sc[2], sc[3]);
    p_clearcolor(clear[0], clear[1], clear[2], clear[3]);
    p_mask(mask[0], mask[1], mask[2], mask[3]);
    if (sc_on) p_enable(0x0C11); else p_disable(0x0C11);
    if (!logged) {
        logged = 1;
        fprintf(stderr, "[cursor] software arrow cursor ready (%dx%d drawable, %dx asset, hotspot %d,%d)\n", dw, dh, s, CURSOR_HOTSPOT, CURSOR_HOTSPOT);
    }
}

SDL_Cursor *SDL_CreateSystemCursor(SDL_SystemCursor id) {
    if (!real_create_sys) real_create_sys = (create_sys_fn)dlsym(RTLD_NEXT, "SDL_CreateSystemCursor");
    return real_create_sys ? real_create_sys(SDL_SYSTEM_CURSOR_ARROW) : NULL;
}

void SDL_SetCursor(SDL_Cursor *cursor) {
    (void)cursor;
    if (!real_set_cur) real_set_cur = (set_cur_fn)dlsym(RTLD_NEXT, "SDL_SetCursor");
    /* Never show SDL's own cursor: this shim draws the one cursor. */
    (void)real_set_cur;
}

int SDL_ShowCursor(int toggle) {
    (void)toggle;
    if (!real_show) real_show = (show_fn)dlsym(RTLD_NEXT, "SDL_ShowCursor");
    return real_show ? real_show(SDL_DISABLE) : 0;
}

void SDL_WarpMouseInWindow(SDL_Window *window, int x, int y) {
    if (!real_warp) real_warp = (warp_fn)dlsym(RTLD_NEXT, "SDL_WarpMouseInWindow");
    cur_x = x; cur_y = y;
    if (real_warp) real_warp(window, x, y);
}

void SDL_GL_SwapWindow(SDL_Window *window) {
    if (!real_swap) real_swap = (swap_fn)dlsym(RTLD_NEXT, "SDL_GL_SwapWindow");
    static int hid;
    if (!hid) {
        hid = 1;
        if (!real_show) real_show = (show_fn)dlsym(RTLD_NEXT, "SDL_ShowCursor");
        if (real_show) real_show(SDL_DISABLE);
    }
    draw_arrow(window);
    if (real_swap) real_swap(window);
}
