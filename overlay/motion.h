/* Shared motion tokens for the in-game overlay (lightweight, event-driven). */
#ifndef GAMESBOOM_MOTION_H
#define GAMESBOOM_MOTION_H
#include <math.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define MOTION_FAST_MS 150
#define MOTION_NORMAL_MS 250
#define MOTION_SLOW_MS 400
#define MOTION_STAGGER_MS 30
#define MOTION_SPRING_STIFFNESS 280.0f
#define MOTION_SPRING_DAMPING 26.0f
#define MOTION_SPRING_MASS 1.0f

static bool motion_reduced(void) {
    const char *v = getenv("GAMESBOOM_REDUCED_MOTION");
    if (!v || !*v) v = getenv("FLASH_REDUCED_MOTION");
    if (!v) return false;
    return !strcmp(v, "1") || !strcmp(v, "true") || !strcmp(v, "yes") || !strcmp(v, "on");
}

static float motion_bezier_axis(float p1, float p2, float t) {
    return 3.0f * (1.0f - t) * (1.0f - t) * t * p1 +
           3.0f * (1.0f - t) * t * t * p2 + t * t * t;
}

/* CSS-style cubic-bezier(x1,y1,x2,y2) with a bounded bisection solve. */
static float motion_cubic_bezier(float x1, float y1, float x2, float y2, float x) {
    if (x <= 0.0f) return 0.0f;
    if (x >= 1.0f) return 1.0f;
    float lo = 0.0f, hi = 1.0f;
    for (int i = 0; i < 18; i++) {
        float mid = (lo + hi) * 0.5f;
        if (motion_bezier_axis(x1, x2, mid) < x) lo = mid; else hi = mid;
    }
    float t = (lo + hi) * 0.5f;
    return motion_bezier_axis(y1, y2, t);
}
static float motion_ease_standard(float x) { return motion_cubic_bezier(0.2f, 0.0f, 0.0f, 1.0f, x); }
static float motion_ease_emphasized(float x) { return motion_cubic_bezier(0.05f, 0.7f, 0.1f, 1.0f, x); }
static float motion_ease_out_quint(float x) { return motion_cubic_bezier(0.22f, 1.0f, 0.36f, 1.0f, x); }
static float motion_ease_out_expo(float x) { return motion_cubic_bezier(0.16f, 1.0f, 0.3f, 1.0f, x); }

static float motion_spring(float x, float stiffness, float damping, float mass) {
    if (x <= 0.0f || x >= 1.0f) return x <= 0.0f ? 0.0f : 1.0f;
    if (mass <= 0.001f) mass = 0.001f;
    float omega = sqrtf(stiffness / mass);
    float zeta = damping / (2.0f * sqrtf(stiffness * mass));
    float value;
    if (zeta < 1.0f) {
        float wd = omega * sqrtf(1.0f - zeta * zeta);
        value = 1.0f - expf(-zeta * omega * x * 4.5f) *
                (cosf(wd * x * 4.5f) + (zeta * omega / wd) * sinf(wd * x * 4.5f));
    } else {
        value = 1.0f - expf(-omega * x * 4.5f) * (1.0f + omega * x * 4.5f);
    }
    if (value < 0.0f) return 0.0f;
    if (value > 1.06f) return 1.06f;
    return value;
}
#endif
