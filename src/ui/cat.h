/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define SV_CAT_FRAME_MS 40

struct sv_cat {
    uint32_t local_presses;
    uint32_t started;
    uint32_t pending_at;
    uint8_t remote_presses;
    bool remote_ready;
    bool active;
    bool right;
    bool pending;
    bool pending_right;
};

unsigned sv_cat_tick(struct sv_cat *cat, uint32_t now, uint32_t local_presses,
                     bool remote_ready, uint8_t remote_presses);
