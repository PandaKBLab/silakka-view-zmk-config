/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>
enum sv_theme { SV_PANDA, SV_ORBIT, SV_ANALOG, SV_EYES, SV_QUEST, SV_METER, SV_THEME_COUNT };
enum { SV_ARROW_LEFT_POS=56, SV_ARROW_RIGHT_POS=57 };
struct sv_theme_gesture { bool held; uint8_t captured; };
static inline uint8_t sv_theme_step(uint8_t theme, int turns) {
    int next = ((int)theme + turns % SV_THEME_COUNT) % SV_THEME_COUNT;
    return (uint8_t)(next < 0 ? next + SV_THEME_COUNT : next);
}
static inline bool sv_theme_direction(struct sv_theme_gesture *g, uint8_t *theme, uint32_t pos,
                                      bool pressed) {
    if (pos != SV_ARROW_LEFT_POS && pos != SV_ARROW_RIGHT_POS) return false;
    const uint8_t bit = pos == SV_ARROW_LEFT_POS ? 1 : 2;
    if (!pressed) {
        bool captured = (g->captured & bit) != 0;
        g->captured &= ~bit;
        return captured;
    }
    if (!g->held) return false;
    if (!(g->captured & bit)) {
        g->captured |= bit;
        *theme = sv_theme_step(*theme, pos == SV_ARROW_LEFT_POS ? -1 : 1);
    }
    return true;
}
uint8_t sv_theme_get(void);
bool sv_theme_direction_event(uint32_t position, bool pressed);
void sv_theme_notify(void);
