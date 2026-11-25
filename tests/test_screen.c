/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/ui/render.h"
#include "../src/ui/assets/dh06_assets.h"

static uint8_t pixels[SV_SCREEN_PIXELS];
static uint8_t original[SV_SCREEN_PIXELS];
static uint8_t previous[SV_SCREEN_PIXELS];

static int count_color(const uint8_t *p, unsigned len, uint8_t color) {
    int n = 0;
    for (unsigned i = 0; i < len; i++) {
        assert(p[i] <= DH06_WHITE);
        n += p[i] == color;
    }
    return n;
}

int main(void) {
    struct sv_screen_key keys[SV_PREVIEW_GRID_KEYS] = {0};
    for (unsigned i = 0; i < 24; i++) {
        keys[i].x = (i % 6) * 100;
        keys[i].y = (i / 6) * 100;
    }
    keys[24] = (struct sv_screen_key){312, 413, 0};
    keys[25] = (struct sv_screen_key){419, 427, 1500};
    keys[26] = (struct sv_screen_key){525, 459, 3000};
    const bool right =
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
        true;
#else
        false;
#endif
    struct sv_screen_state s = {
        .status = {.battery = {75, 25}, .endpoint = SV_ENDPOINT_USB, .linked = true},
    };
    strcpy(s.preview.layer, "QWERTY");
    memcpy(s.preview.labels[0], "ESC", 3);
    memcpy(s.preview.labels[1], "?", 2);
    sv_render_screen(&s, keys, right, original);
    assert(count_color(original + 14 * SV_SCREEN_SIZE, 48 * SV_SCREEN_SIZE, DH06_WHITE) > 0);
    assert(original[13 * SV_SCREEN_SIZE] == DH06_WHITE && original[119 * SV_SCREEN_SIZE] == DH06_WHITE);

    for (unsigned key = 0; key < sv_preview_key_count(right); key++) {
        s.pressed = UINT32_C(1) << key;
        sv_render_screen(&s, keys, right, pixels);
        assert(count_color(pixels + 72 * SV_SCREEN_SIZE, 56 * SV_SCREEN_SIZE, DH06_YELLOW) > 5);
        assert(!memcmp(original, pixels, 72 * SV_SCREEN_SIZE));
    }
    s.pressed = 0;
    sv_render_screen(&s, keys, right, pixels);
    assert(!memcmp(original, pixels, sizeof(pixels)));

    const unsigned count = right ? SV_BEE_FRAME_COUNT : 11;
    bool varied = false;
    memcpy(previous, original, sizeof(previous));
    for (s.animation_frame = 1; s.animation_frame < count; s.animation_frame++) {
        sv_render_screen(&s, keys, right, pixels);
        assert(count_color(pixels, sizeof(pixels), DH06_WHITE) > 0);
        assert(!memcmp(original + 62 * SV_SCREEN_SIZE, pixels + 62 * SV_SCREEN_SIZE,
                       66 * SV_SCREEN_SIZE));
        varied |= memcmp(previous, pixels, sizeof(pixels)) != 0;
        memcpy(previous, pixels, sizeof(previous));
    }
    assert(varied);
    puts("PASS: Color View animation, status separators, every local key, and release");
    return 0;
}
