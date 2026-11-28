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

enum sv_endpoint {
    SV_ENDPOINT_OFF,
    SV_ENDPOINT_BLE,
    SV_ENDPOINT_USB,
};

struct sv_display_status {
    uint8_t battery; /* Local battery; UINT8_MAX means unavailable. */
    uint8_t endpoint;
    uint8_t profile;
    uint8_t modifiers;
    uint8_t locks;
    uint8_t linked;
};

struct sv_preview_feedback {
    uint8_t modifiers;
    uint8_t locks;
    uint8_t right_presses;
    bool has_right_presses;
};

/* Schedule display work from a link or input thread. */
void sv_preview_wake_display(void);

void sv_preview_build(struct sv_key_preview *preview, bool right);
bool sv_preview_receive(struct sv_key_preview *preview);
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
void sv_preview_central_status(struct sv_display_status *status);
#else
bool sv_preview_receive_feedback(struct sv_preview_feedback *feedback);
#endif
