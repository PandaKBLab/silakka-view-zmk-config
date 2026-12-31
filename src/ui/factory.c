/* SPDX-License-Identifier: MIT
 * R2 production test. Numbers follow the PCB switch designators, regardless
 * of the current layer or any Studio remaps. Coordinates precede LCD rotation.
 */
#include "render.h"
#include "assets/dh06_fonts.h"
#include <string.h>

enum { BLACK = 0, GREEN = 2, YELLOW = 3, CYAN = 6, WHITE = 7 };
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
enum { RIGHT_HAND = 1, TOTAL = 30 };
#else
enum { RIGHT_HAND = 0, TOTAL = 32 };
#endif

static void box(uint8_t *p, int x, int y, int w, int h, uint8_t color) {
    for (int i = 0; i < h; ++i) memset(p + (y + i) * SV_SCREEN_SIZE + x, color, w);
}

static void cap(uint8_t *p, int x, int y, int w, int h, uint8_t fill) {
    uint8_t edge = fill ? fill : WHITE;
    box(p, x + 1, y, w - 2, h, edge);
    box(p, x, y + 1, w, h - 2, edge);
    if (!fill) box(p, x + 1, y + 1, w - 2, h - 2, BLACK);
}

static void glyph(uint8_t *p, int x, int y, unsigned cp, uint8_t color, bool small) {
    const dh06_glyph_t *font = small ? dh06_font3 : dh06_font5;
    size_t count = small ? dh06_font3_count : dh06_font5_count;
    for (size_t i = 0; i < count; ++i) {
        const dh06_glyph_t *g = &font[i];
        if (g->codepoint != cp) continue;
        for (unsigned r = 0; r < g->height; ++r) {
            for (unsigned c = 0; c < g->width; ++c) {
                if (g->rows[r] & (1u << (g->width - c - 1))) {
                    p[(y + r) * SV_SCREEN_SIZE + x + c] = color;
                }
            }
        }
        return;
    }
}

static void text(uint8_t *p, int x, int y, const char *s, uint8_t color, bool small) {
    for (; *s; ++s, x += small ? 4 : 6) glyph(p, x, y, *s, color, small);
}

static void digits(uint8_t *p, int x, int y, unsigned n, uint8_t color) {
    glyph(p, x, y, '0' + n / 10, color, false);
    glyph(p, x + 6, y, '0' + n % 10, color, false);
}

static uint8_t color_for(const struct sv_factory_view *v, unsigned id) {
    uint32_t bit = UINT32_C(1) << id;
    if (v->down & bit) return YELLOW;
    if (v->flash & bit) return CYAN;
    return v->seen & bit ? GREEN : BLACK;
}

static void switches(uint8_t *p, const struct sv_factory_view *v) {
    static const uint8_t stagger[] = {3, 3, 1, 0, 1, 3};
    static const uint8_t thumb_y[] = {91, 94, 99};
    for (unsigned id = 0; id < 27; ++id) {
        unsigned col = id % 6, row = id / 6;
        unsigned physical = RIGHT_HAND ? 5 - col : col;
        int x = 5 + col * 20, y = 22 + row * 16 + stagger[physical];
        unsigned number = 1 + row * 6 + physical + (RIGHT_HAND ? 27 : 0);
        if (id >= 24) {
            unsigned thumb = id - 24;
            x = (RIGHT_HAND ? 49 : 19) + 21 * thumb;
            y = thumb_y[RIGHT_HAND ? 2 - thumb : thumb];
            number = RIGHT_HAND ? 54 - thumb : 25 + thumb;
        }
        uint8_t fill = color_for(v, id);
        cap(p, x, y, 18, 14, fill);
        digits(p, x + 3, y + 3, number, fill ? BLACK : WHITE);
    }
}

#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
static void control(uint8_t *p, const struct sv_factory_view *v) {
    /* Press in the center, two independent rotation indicators on the rim. */
    uint8_t push = color_for(v, 27);
    for (int y = -8; y <= 8; ++y) {
        for (int x = -8; x <= 8; ++x) {
            int d = x * x + y * y;
            if (d > 68) continue;
            p[(107 + y) * SV_SCREEN_SIZE + 24 + x] =
                push ? push : (d >= 50 ? WHITE : BLACK);
        }
    }
    box(p, 23, 100, 3, 4, push ? BLACK : WHITE);
    box(p, 23, 107, 3, 3, push ? BLACK : WHITE);
    for (int i = 0; i < 2; ++i) {
        int sign = i ? 1 : -1;
        uint8_t color = color_for(v, 28 + i);
        if (!color) color = WHITE;
        for (int y = -16; y <= 0; ++y) {
            for (int x = 2; x <= 16; ++x) {
                int d = x * x + y * y;
                if (d >= 196 && d <= 260) {
                    p[(107 + y) * SV_SCREEN_SIZE + 24 + sign * x] = color;
                }
            }
        }
        for (int j = 0; j < 5; ++j) {
            box(p, 24 + 15 * sign - 4 + j, 107 + j, 9 - 2 * j, 1, color);
        }
        text(p, i ? 33 : 1, 117, i ? "CW" : "CCW", color, false);
    }
}
#else
static void control(uint8_t *p, const struct sv_factory_view *v) {
    static const uint8_t x[] = {100, 100, 87, 113, 100};
    static const uint8_t y[] = {88, 114, 101, 101, 101};
    static const uint16_t icons[] = {0x2191, 0x2193, 0x2190, 0x2192, 'O'};
    for (unsigned i = 0; i < 5; ++i) {
        uint8_t fill = color_for(v, 27 + i);
        cap(p, x[i], y[i], 11, 11, fill);
        glyph(p, x[i] + 3, y[i] + 2, icons[i], fill ? BLACK : WHITE, false);
    }
}
#endif

void sv_render_factory(const struct sv_factory_view *v, uint8_t p[SV_SCREEN_PIXELS]) {
    const uint32_t mask = UINT32_MAX >> (32 - TOTAL);
    unsigned count = 0;
    for (uint32_t bits = v->seen & mask; bits; bits &= bits - 1) ++count;
    const bool done = count == TOTAL && !(v->down & mask);
    memset(p, BLACK, SV_SCREEN_PIXELS);
    cap(p, 4, 2, 39, 13, CYAN);
    text(p, RIGHT_HAND ? 9 : 12, 5, RIGHT_HAND ? "RIGHT" : "LEFT", BLACK, false);
    text(p, 51, 5, done ? "DONE" : "TEST", done ? GREEN : WHITE, false);
    digits(p, 94, 5, count, done ? GREEN : WHITE);
    glyph(p, 106, 5, '/', WHITE, false);
    digits(p, 112, 5, TOTAL, WHITE);
    box(p, 4, 17, 120, 2, WHITE);
    box(p, 4, 17, 120 * count / TOTAL, 2, GREEN);
    switches(p, v);
    control(p, v);
    int x = RIGHT_HAND ? 54 : 9;
    text(p, x, 119, "NEW", WHITE, true);
    text(p, x + 16, 119, "OK", GREEN, true);
    text(p, x + 28, 119, "DOWN", YELLOW, true);
    text(p, x + 48, 119, "TAP", CYAN, true);
}
