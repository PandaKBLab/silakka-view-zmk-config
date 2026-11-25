/* SPDX-License-Identifier: MIT */
#pragma once

#include <pandakb/key_preview.h>

enum {
    SV_SCREEN_SIZE = 128,
    SV_SCREEN_PIXELS = SV_SCREEN_SIZE * SV_SCREEN_SIZE,
    SV_BEE_WIDTH = 34,
    SV_BEE_HEIGHT = 48,
    SV_BEE_PIXELS = SV_BEE_WIDTH * SV_BEE_HEIGHT,
    SV_BEE_FRAME_MS = 125,
    SV_BEE_FRAME_COUNT = 26,
};

struct sv_screen_key {
    int16_t x;
    int16_t y;
    int16_t angle;
};

struct sv_screen_state {
    struct sv_display_status status;
    struct sv_key_preview preview;
    uint32_t pressed;
    unsigned animation_frame;
    int8_t encoder;
};

void sv_render_screen(const struct sv_screen_state *state,
                      const struct sv_screen_key keys[SV_PREVIEW_GRID_KEYS],
                      bool right, uint8_t pixels[SV_SCREEN_PIXELS]);
int sv_ui_bee_decode(unsigned frame, uint8_t pixels[SV_BEE_PIXELS]);
