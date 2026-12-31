/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/ui/render.h"
#include "../src/ui/assets/dh06_fonts.h"

#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
enum { TOTAL = 30 };
static const unsigned cx[] = {20, 9, 39}, cy[] = {107, 107, 107};
static const unsigned row_y[] = {25, 23, 22, 23, 25, 25};
static const unsigned thumb_x[] = {49, 70, 91}, thumb_y[] = {99, 94, 91};
static const unsigned first_key[] = {33, 39, 45, 51, 54};
enum { STEP = -1 };
#else
enum { TOTAL = 32 };
static const unsigned cx[] = {101, 101, 88, 114, 101}, cy[] = {89, 115, 102, 102, 102};
static const unsigned row_y[] = {25, 25, 23, 22, 23, 25};
static const unsigned thumb_x[] = {19, 40, 61}, thumb_y[] = {91, 94, 99};
static const unsigned first_key[] = {1, 7, 13, 19, 25};
enum { STEP = 1 };
#endif

static uint8_t storage[SV_SCREEN_PIXELS + 256];
static uint8_t *const p = storage + 128;

static uint8_t at(unsigned x, unsigned y) {
    assert(x < 128 && y < 128);
    return p[128 * y + x];
}

static void render(uint32_t down, uint32_t seen, uint32_t flash) {
    memset(storage, 0xa5, sizeof(storage));
    const struct sv_factory_view state = {.down = down, .seen = seen, .flash = flash};
    sv_render_factory(&state, p);
    for (unsigned i = 0; i < 128; ++i) {
        assert(storage[i] == 0xa5 && storage[128 + SV_SCREEN_PIXELS + i] == 0xa5);
    }
    for (unsigned i = 0; i < SV_SCREEN_PIXELS; ++i) assert(p[i] <= 7);
}

static void check_char(unsigned x, unsigned y, unsigned cp, uint8_t color) {
    for (size_t i = 0; i < dh06_font5_count; ++i) {
        const dh06_glyph_t *g = &dh06_font5[i];
        if (g->codepoint != cp) continue;
        for (unsigned r = 0; r < 7; ++r) {
            for (unsigned c = 0; c < 5; ++c) {
                assert(at(x + c, y + r) == ((g->rows[r] & (16u >> c)) ? color : 0));
            }
        }
        return;
    }
    assert(0 && "Missing glyph");
}

static void check_id(unsigned id, uint8_t color) {
    if (id >= 27) {
        unsigned i = id - 27;
        /* The two rotary direction arrows are white at rest. */
        assert(at(cx[i], cy[i]) == (TOTAL == 30 && i && !color ? 7 : color));
        return;
    }
    unsigned col = id % 6;
    unsigned x = id < 24 ? 5 + 20 * col : thumb_x[id - 24];
    unsigned y = id < 24 ? row_y[col] + 16 * (id / 6) : thumb_y[id - 24];
    assert(at(x + 1, y + 1) == color);
    if (!color) {
        unsigned key = first_key[id / 6] + STEP * (int)col;
        check_char(x + 3, y + 3, '0' + key / 10, 7);
        check_char(x + 9, y + 3, '0' + key % 10, 7);
    }
}

int main(void) {
    render(0, 0, 0);
    check_char(51, 5, 'T', 7);
    check_char(94, 5, '0', 7);
    check_char(100, 5, '0', 7);
    check_char(112, 5, '3', 7);
    check_char(118, 5, '0' + TOTAL % 10, 7);
    for (unsigned id = 0; id < TOTAL; ++id) check_id(id, 0);

    for (unsigned id = 0; id < TOTAL; ++id) {
        uint32_t bit = UINT32_C(1) << id;
        render(bit, bit, bit);
        check_char(100, 5, '1', 7);
        for (unsigned i = 0; i < TOTAL; ++i) check_id(i, i == id ? 3 : 0);
        render(0, bit, bit);
        check_id(id, 6);
        render(0, bit, 0);
        check_id(id, 2);
    }

    /* All previously actuated, but a contact remains held. */
    render(1, UINT32_MAX, 0);
    check_char(51, 5, 'T', 7);
    check_id(0, 3);
    render(0, UINT32_MAX, 0);
    for (unsigned i = 0; i < TOTAL; ++i) check_id(i, 2);
    check_char(51, 5, 'D', 2);
    check_char(94, 5, '3', 2);
    check_char(100, 5, '0' + TOTAL % 10, 2);
    assert(at(123, 17) == 2);
    printf("PASS: %d factory indicators, PCB labels, held/tapped/seen states, completion\n", TOTAL);
    return 0;
}
