"""Shared motion tokens and helper curves for all Gamesboom Flash UIs.

Only transform + opacity are animated at the page layer. Callers use the
tokens below so handheld, desktop and overlay transitions stay consistent.
Set GAMESBOOM_REDUCED_MOTION=1 (or FLASH_REDUCED_MOTION=1) to disable motion.
"""
import math
import os
import time

# Duration tokens (seconds)
DURATION_FAST = 0.15
DURATION_NORMAL = 0.25
DURATION_SLOW = 0.40

# Easing curves as cubic-bezier control points: ease-out-quint / expo / emphasized
EASE_STANDARD = (0.2, 0.0, 0.0, 1.0)
EASE_EMPHASIZED = (0.05, 0.7, 0.1, 1.0)
EASE_OUT_QUINT = (0.22, 1.0, 0.36, 1.0)
EASE_OUT_EXPO = (0.16, 1.0, 0.3, 1.0)

STAGGER = 0.03  # 30 ms between staggered rows
SPRING = {"stiffness": 280.0, "damping": 26.0, "mass": 1.0}


def reduced_motion():
    for name in ("GAMESBOOM_REDUCED_MOTION", "FLASH_REDUCED_MOTION"):
        value = os.environ.get(name, "").strip().lower()
        if value in ("1", "true", "yes", "on"):
            return True
    return False


def _bezier_axis(p1, p2, t):
    return 3 * (1 - t) ** 2 * t * p1 + 3 * (1 - t) * t * t * p2 + t ** 3


def cubic_bezier(curve, x):
    """Evaluate y for x in [0,1] on a CSS-style cubic-bezier curve."""
    x = max(0.0, min(1.0, float(x)))
    if x <= 0.0:
        return 0.0
    if x >= 1.0:
        return 1.0
    x1, y1, x2, y2 = curve
    lo, hi = 0.0, 1.0
    for _ in range(18):
        mid = (lo + hi) / 2
        if _bezier_axis(x1, x2, mid) < x:
            lo = mid
        else:
            hi = mid
    t = (lo + hi) / 2
    return _bezier_axis(y1, y2, t)


def ease_standard(x):
    return cubic_bezier(EASE_STANDARD, x)


def ease_emphasized(x):
    return cubic_bezier(EASE_EMPHASIZED, x)


def ease_out_quint(x):
    return cubic_bezier(EASE_OUT_QUINT, x)


def ease_out_expo(x):
    return cubic_bezier(EASE_OUT_EXPO, x)


def spring(x, stiffness=SPRING["stiffness"], damping=SPRING["damping"], mass=SPRING["mass"]):
    """Normalized damped-spring response (0 -> 1), clamped for stable paints."""
    x = max(0.0, min(1.0, float(x)))
    if x <= 0.0 or x >= 1.0:
        return x
    omega = math.sqrt(stiffness / max(mass, 0.001))
    zeta = damping / (2.0 * math.sqrt(stiffness * max(mass, 0.001)))
    if zeta < 1.0:
        wd = omega * math.sqrt(1.0 - zeta * zeta)
        value = 1.0 - math.exp(-zeta * omega * x * 4.5) * (
            math.cos(wd * x * 4.5) + (zeta * omega / wd) * math.sin(wd * x * 4.5)
        )
    else:
        value = 1.0 - math.exp(-omega * x * 4.5) * (1.0 + omega * x * 4.5)
    return max(0.0, min(1.06, value))


class Motion:
    """Per-session transition state for the SDL/Cairo launcher."""

    def __init__(self, enabled=True):
        self.reduced = reduced_motion()
        self.enabled = bool(enabled) and not self.reduced
        self.page = None
        self.idx = 0
        self.rel = None
        self.started = 0.0
        self.duration = DURATION_NORMAL
        self.old_surface = None
        self.shared = None
        self.active = False
        self.finished_at = 0.0

    def snapshot_state(self, page, idx, rel):
        self.page = page
        self.idx = idx
        self.rel = rel

    def begin(self, ui, now, old_page, old_idx, old_rel, new_page, new_idx, new_rel, shared):
        if not self.enabled:
            return None
        self.old_surface = ui.snapshot()
        self.started = now
        self.finished_at = now + self.duration + STAGGER * 6
        self.shared = shared
        self.active = True
        return self

    def elapsed(self, now):
        return max(0.0, now - self.started)

    def page_progress(self, now):
        if not self.active:
            return 1.0
        return max(0.0, min(1.0, self.elapsed(now) / self.duration))

    def done(self, now):
        return (not self.active) or (now >= self.finished_at)

    def item(self, index, now):
        if not self.active:
            return 1.0, 0.0, 1.0
        t = self.elapsed(now) - index * STAGGER
        p = max(0.0, min(1.0, t / 0.20))
        e = ease_out_quint(p)
        alpha = e
        dy = 12.0 * (1.0 - e)
        scale = 0.98 + 0.02 * e
        return alpha, dy, scale

    def finish(self, ui):
        if self.old_surface is not None:
            ui.free_surface(self.old_surface)
            self.old_surface = None
        self.active = False
        self.shared = None
