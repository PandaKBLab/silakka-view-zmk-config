/* SPDX-License-Identifier: MIT
 * Color View Studio Panda. Coordinates are logical, before R2 mount compensation.
 */
#include "render.h"
#include <stdio.h>
#include <string.h>
#include "assets/dh06_fonts.h"
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
#include "assets/panda_right.inc"
#else
#include "assets/panda_left.inc"
#endif

enum { BLACK, RED, GREEN, YELLOW, BLUE, MAGENTA, CYAN, WHITE };
enum { SCENE_TOP = 16, SCENE_HEIGHT = 96 };
_Static_assert(sizeof(row_offsets) / sizeof(*row_offsets) == SV_FRAME_COUNT * SCENE_HEIGHT,
               "Missing Panda rows");

static void rect(uint8_t *p, int x, int y, int w, int h, uint8_t color) {
    for (int row = 0; row < h; row++) {
        memset(p + (y + row) * SV_SCREEN_SIZE + x, color, w);
    }
}

static void symbol(uint8_t *p, int x, int y, const uint32_t *rows,
                   int width, int height, uint8_t color) {
    for (int r = 0; r < height; r++) {
        for (int c = 0; c < width; c++) {
            if (rows[r] & (1u << (width - 1 - c))) {
                p[(y + r) * SV_SCREEN_SIZE + x + c] = color;
            }
        }
    }
}

static void label(uint8_t *p, const char *s, int x, int y, int w, int h, uint8_t color) {
    size_t len = strlen(s);
    const bool large = (int)len * 6 - 1 <= w;
    const int step = large ? 6 : 4;
    const dh06_glyph_t *font = large ? dh06_font5 : dh06_font3;
    const size_t count = large ? dh06_font5_count : dh06_font3_count;
    if ((int)len * step > w + 1) len = (w + 1) / step;
    x += (w + 1 - (int)len * step) / 2;
    y += (h - (large ? 7 : 5)) / 2;
    for (size_t i = 0; i < len; i++, x += step) {
        const unsigned char ch = s[i] >= 'a' && s[i] <= 'z' ? s[i] - 'a' + 'A' : s[i];
        for (size_t j = 0; j < count; j++) {
            if (font[j].codepoint != ch) continue;
            for (unsigned r = 0; r < font[j].height; r++) {
                for (unsigned c = 0; c < font[j].width; c++) {
                    if (font[j].rows[r] & (1u << (font[j].width - 1 - c))) {
                        p[(y + r) * SV_SCREEN_SIZE + x + c] = color;
                    }
                }
            }
            break;
        }
    }
}

static void header(uint8_t *p, const struct sv_screen_state *s) {
    static const uint32_t bluetooth[] = {24,28,22,403,214,120,120,214,403,22,28,24};
    static const uint32_t usb[] = {896,1984,8128,15236,487430,1048575,1048575,461830,1780,1008,240,240};
    static const uint32_t plug[] = {10,10,31,17,14,4,4};
    static const uint32_t off[] = {51,30,12,30,51};
    static const uint32_t profiles[][7] = {
        {12,28,12,12,12,12,30}, {14,27,3,6,12,24,31}, {30,3,3,14,3,3,30},
        {11,27,27,27,31,3,3}, {31,24,24,30,3,3,30},
    };
    const char *link = "OFF";
    char profile[] = "BT1";
    if (s->endpoint == SV_USB) {
        symbol(p, 5, 2, usb, 20, 12, GREEN);
        link = "USB";
    } else if (s->endpoint == SV_BLE && s->profile < 5) {
        symbol(p, 5, 2, bluetooth, 9, 12, BLUE);
        symbol(p, 16, 7, profiles[s->profile], 5, 7, BLUE);
        profile[2] += s->profile;
        link = profile;
    } else if (s->endpoint == SV_SPLIT) {
        symbol(p, 5, 2, bluetooth, 9, 12, CYAN);
        link = "LNK";
    } else {
        symbol(p, 7, 5, off, 6, 5, RED);
        rect(p, 4, 15, 120, 1, WHITE);
    }
    label(p, link, 27, 0, 17, 16, WHITE);
    if (s->usb_power) symbol(p, 49, 4, plug, 5, 7, WHITE);

    /* R2 exposes USB power, but no charger status signal. */
    const uint8_t edge = s->battery == 0 ? RED : WHITE;
    rect(p, 80, 2, 13, 1, edge);
    rect(p, 80, 13, 13, 1, edge);
    rect(p, 79, 3, 1, 10, edge);
    rect(p, 93, 3, 1, 10, edge);
    rect(p, 94, 6, 2, 4, edge);
    rect(p, 96, 7, 1, 2, edge);
    if (s->battery <= 100) {
        const int bars = (s->battery + 24) / 25;
        const uint8_t fill = bars < 2 ? RED : bars == 2 ? YELLOW : GREEN;
        for (int i = 0; i < bars; i++) rect(p, 81 + 3 * i, 4, 2, 8, fill);
    } else {
        rect(p, 84, 7, 5, 1, WHITE);
    }
}

static void readout(uint8_t *p, const struct sv_screen_state *s) {
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    static const uint32_t bolt[] = {4,12,24,62,12,24,16};
    char speed[4];
    snprintf(speed, sizeof(speed), "%u", (unsigned)s->wpm);
    for (int i = 0; i < 4; i++) {
        rect(p, 12 + 4 * i, 121 - 2 * i, 3, 2 + 2 * i, s->wpm > i * 30 ? YELLOW : WHITE);
    }
    label(p, speed, 33, 112, 28, 16, WHITE);
    label(p, "WPM", 67, 112, 23, 16, WHITE);
    symbol(p, 109, 116, bolt, 7, 7, YELLOW);
#else
    static const uint32_t bamboo[] = {18,28,73,107,62,8,8};
    char tag[5];
    snprintf(tag, sizeof(tag), "L%u", (unsigned)s->layer.index);
    const char *name = s->layer.name[0] ? s->layer.name : tag;
    const int width = (int)strlen(name) * 6 + 5;
    const int span = width > 74 ? 74 : width;
    const int x = (96 - span) / 2;
    rect(p, x + 1, 114, 20, 11, CYAN);
    rect(p, x, 115, 22, 9, CYAN);
    label(p, tag, x, 114, 22, 11, BLACK);
    label(p, name, x + 31, 112, span, 16, WHITE);
    if (span < 54) symbol(p, 109, 116, bamboo, 7, 7, GREEN);
#endif
}

void sv_render_bars(const struct sv_screen_state *s, uint8_t p[SV_SCREEN_PIXELS]) {
    memset(p, BLACK, SCENE_TOP * SV_SCREEN_SIZE);
    memset(p + 112 * SV_SCREEN_SIZE, BLACK, 16 * SV_SCREEN_SIZE);
    header(p, s);
    readout(p, s);
}

void sv_render_screen(const struct sv_screen_state *s, uint8_t p[SV_SCREEN_PIXELS]) {
    sv_render_bars(s, p);
    /* Each entry references an independent row. The top five bits store run length - 1. */
    const unsigned first = (s->frame % SV_FRAME_COUNT) * SCENE_HEIGHT;
    for (unsigned y = 0; y < SCENE_HEIGHT; y++) {
        uint8_t *dst = p + (SCENE_TOP + y) * SV_SCREEN_SIZE;
        unsigned pos = row_offsets[first + y];
        unsigned x = 0;
        while (x < SV_SCREEN_SIZE && pos < sizeof(row_runs)) {
            const unsigned run = row_runs[pos++];
            unsigned len = (run >> 3) + 1;
            if (len > SV_SCREEN_SIZE - x) len = SV_SCREEN_SIZE - x;
            memset(dst + x, run & 7u, len);
            x += len;
        }
    }
}
