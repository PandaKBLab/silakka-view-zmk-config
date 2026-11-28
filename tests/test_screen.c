/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/ui/render.h"
#include "../src/ui/cat.h"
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

static void test_cat_activity(void) {
    struct sv_cat cat = {0};
    assert(sv_cat_tick(&cat, 0, 0, true, 254) == 0 && !cat.active);
    assert(sv_cat_tick(&cat, 10, 0, true, 255) == 0 && cat.active && cat.right);
    assert(sv_cat_tick(&cat, 50, 0, true, 255) == 14);
    /* Wraparound during continued typing queues the next stroke without restarting. */
    assert(sv_cat_tick(&cat, 200, 0, true, 0) == 17 && cat.pending);
    assert(sv_cat_tick(&cat, 290, 0, true, 0) == 0 && cat.active && !cat.pending);
    assert(sv_cat_tick(&cat, 330, 0, true, 0) == 14);
    assert(sv_cat_tick(&cat, 570, 0, true, 0) == 0 && !cat.active);

    assert(sv_cat_tick(&cat, 580, 0, false, 0) == 0 && !cat.active);
    assert(sv_cat_tick(&cat, 600, 1, false, 0) == 0 && cat.active && !cat.right);
    assert(sv_cat_tick(&cat, 640, 1, false, 0) == 6);
    assert(sv_cat_tick(&cat, 900, 1, true, 11) == 0 && !cat.active);
    assert(sv_cat_tick(&cat, 910, 1, true, 12) == 0 && cat.active && cat.right);
}

int main(void) {
    test_cat_activity();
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
        .status = {.battery = 75, .endpoint = SV_ENDPOINT_USB, .linked = true},
    };
    strcpy(s.preview.layer, "QWERTY");
    memcpy(s.preview.labels[0], "ESC", 3);
    memcpy(s.preview.labels[1], "?", 2);
    sv_render_screen(&s, keys, right, original);
    assert(count_color(original + 14 * SV_SCREEN_SIZE, 48 * SV_SCREEN_SIZE, DH06_WHITE) > 0);
    assert(original[13 * SV_SCREEN_SIZE] == DH06_WHITE && original[119 * SV_SCREEN_SIZE] == DH06_WHITE);

    s.status.endpoint = SV_ENDPOINT_BLE;
    sv_render_screen(&s, keys, right, pixels);
    assert((memcmp(pixels, original, 13 * SV_SCREEN_SIZE) != 0) == right);
    s.status.endpoint = SV_ENDPOINT_USB;
    s.status.linked = false;
    sv_render_screen(&s, keys, right, pixels);
    assert((memcmp(pixels, original, 13 * SV_SCREEN_SIZE) != 0) == !right);
    s.status.linked = true;
    s.status.battery = 25;
    sv_render_screen(&s, keys, right, pixels);
    assert(pixels[5 * SV_SCREEN_SIZE + 111] == DH06_YELLOW);
    assert(pixels[5 * SV_SCREEN_SIZE + 114] == DH06_BLACK);
    s.status.battery = UINT8_MAX;
    sv_render_screen(&s, keys, right, pixels);
    assert(pixels[5 * SV_SCREEN_SIZE + 111] == DH06_BLACK);
    s.status.battery = 75;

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
    puts("PASS: local screen status, keys and release, and linked cat activity");
    return 0;
}
