/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>

enum {
    SV_FRAME_MS = 100,
    SV_FRAME_COUNT = 60,
    SV_LOOP_MS = SV_FRAME_MS * SV_FRAME_COUNT,
    SV_LAYER_CHARS = 19,
};

struct sv_layer {
    uint8_t index;
    char name[SV_LAYER_CHARS + 1];
};

static inline uint16_t sv_phase(uint16_t phase, int64_t elapsed_ms) {
    return (uint16_t)((phase + elapsed_ms) % SV_LOOP_MS);
}

void sv_screen_changed(void);
/* The left display follows the central clock while the two halves are linked. */
uint16_t sv_split_display(int64_t now, struct sv_layer *layer, uint8_t *theme, uint8_t *mods);
