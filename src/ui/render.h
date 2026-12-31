/* SPDX-License-Identifier: MIT */
#pragma once

#include <pandakb/split_status.h>
#include <pandakb/theme.h>
#include <pandakb/factory.h>

enum { SV_SCREEN_SIZE = 128, SV_SCREEN_PIXELS = SV_SCREEN_SIZE * SV_SCREEN_SIZE };

enum sv_endpoint { SV_OFF, SV_BLE, SV_USB, SV_SPLIT };

enum sv_profile_state { SV_PROFILE_OPEN, SV_PROFILE_OFFLINE, SV_PROFILE_CONNECTED };

struct sv_screen_state {
    struct sv_layer layer;
    uint8_t battery; /* UINT8_MAX while waiting for a local sample. */
    uint8_t endpoint;
    uint8_t profile; /* Zero-based host profile. */
    uint8_t profile_state; /* Selected slot, independent of the current output. */
    uint8_t wpm;
    uint8_t frame;
    uint8_t theme, mods;
    uint8_t history[19];
    bool usb_power;
};

void sv_render_bars(const struct sv_screen_state *state, uint8_t pixels[SV_SCREEN_PIXELS]);
void sv_render_screen(const struct sv_screen_state *state, uint8_t pixels[SV_SCREEN_PIXELS]);

void sv_render_artwork(const struct sv_screen_state *state, uint8_t pixels[SV_SCREEN_PIXELS]);

void sv_render_factory(const struct sv_factory_view *view, uint8_t pixels[SV_SCREEN_PIXELS]);
