/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum sv_theme { SV_PANDA, SV_ORBIT, SV_ANALOG, SV_EYES, SV_QUEST, SV_METER, SV_THEME_COUNT };
struct sv_theme_gesture { bool held, used; };

static inline uint8_t sv_theme_step(uint8_t theme, int turns) {
    int next = ((int)theme + turns % SV_THEME_COUNT) % SV_THEME_COUNT;
    return (uint8_t)(next < 0 ? next + SV_THEME_COUNT : next);
}
static inline void sv_theme_hold(struct sv_theme_gesture *g) {
    if (!g->held) { g->held = true; g->used = false; }
}
static inline bool sv_theme_turn(struct sv_theme_gesture *g, uint8_t *theme, int turns) {
    if (!g->held || !turns) return false;
    g->used = true;
    *theme = sv_theme_step(*theme, turns);
    return true;
}
static inline bool sv_theme_release(struct sv_theme_gesture *g) {
    bool tap = g->held && !g->used;
    g->held = g->used = false;
    return tap;
}

uint8_t sv_theme_get(void);
bool sv_theme_rotate(int turns);
void sv_theme_notify(void);
