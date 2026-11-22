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

void sv_preview_build(struct sv_key_preview *preview, bool right);
bool sv_preview_receive(struct sv_key_preview *preview);
