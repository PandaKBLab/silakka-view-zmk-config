/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define SV_PREVIEW_GRID_KEYS 27
#define SV_PREVIEW_KEYS 32
#define SV_PREVIEW_LABEL_SIZE 3
#define SV_PREVIEW_LAYER_SIZE 12

/* Fixed-width ASCII fields, padded with zeroes. */
struct sv_key_preview {
    char layer[SV_PREVIEW_LAYER_SIZE];
    char labels[SV_PREVIEW_KEYS][SV_PREVIEW_LABEL_SIZE];
};

static inline unsigned sv_preview_key_count(bool right) {
    return right ? SV_PREVIEW_GRID_KEYS + 1 : SV_PREVIEW_KEYS;
}

unsigned sv_preview_position(unsigned index, bool right);

/* LVGL calls are confined to the display queue. This hook is safe from link/input threads. */
void sv_preview_wake_display(void);

void sv_preview_build(struct sv_key_preview *preview, bool right);
bool sv_preview_receive(struct sv_key_preview *preview);
