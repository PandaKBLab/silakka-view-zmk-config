/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <pandakb/display_frame.h>
#include "../src/ui/render.h"
#define SV_VERIFY_FRAMES
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
#include "../src/ui/assets/panda_right.inc"
#include "../src/ui/assets/orbit_right.inc"
#include "../src/ui/assets/analog_right.inc"
#include "../src/ui/assets/eyes_right.inc"
#include "../src/ui/assets/quest_right.inc"
#include "../src/ui/assets/rally_right.inc"
#else
#include "../src/ui/assets/panda_left.inc"
#include "../src/ui/assets/orbit_left.inc"
#include "../src/ui/assets/analog_left.inc"
#include "../src/ui/assets/eyes_left.inc"
#include "../src/ui/assets/quest_left.inc"
#include "../src/ui/assets/rally_left.inc"
#endif

static uint8_t pixels[SV_SCREEN_PIXELS], original[SV_SCREEN_PIXELS];

static uint32_t scene_hash(void) {
    uint32_t hash = 2166136261u;
    for (unsigned i = 16 * 128; i < 112 * 128; i++) {
        hash = (hash ^ pixels[i]) * 16777619u;
    }
    return hash;
}

/* On USB or with no active host, changing the selected slot must alter only
 * the BTn field. Left-side OFF must not acquire a bogus host number. */
static void check_profile_header(void) {
    const uint8_t modes[] = {SV_USB, SV_OFF};
    for (unsigned m = 0; m < sizeof(modes); ++m) {
        struct sv_screen_state s = {
            .endpoint = modes[m], .battery = 75, .usb_power = true,
            .profile = UINT8_MAX, .profile_state = SV_PROFILE_OPEN,
        };
        sv_render_screen(&s, original);
        for (int state = SV_PROFILE_OPEN; state <= SV_PROFILE_CONNECTED; ++state) {
            s.profile_state = state;
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
            const uint8_t colors[] = {6, 3, 2};
            uint64_t digits[5] = {0};
#endif
            for (int slot = 0; slot < 5; ++slot) {
                s.profile = slot;
                sv_render_bars(&s, pixels);
                for (int y = 0; y < 16; ++y) {
                    for (int x = 0; x < 128; ++x) {
                        int i = y * 128 + x;
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
                        if (x >= 58 && x <= 74 && y >= 4 && y < 11) {
                            if (pixels[i]) {
                                assert(pixels[i] == colors[state]);
                                if (x >= 70)
                                    digits[slot] |= UINT64_C(1) << (5 * (y - 4) + x - 70);
                            }
                            continue;
                        }
#endif
                        assert(pixels[i] == original[i]);
                    }
                }
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
                assert(digits[slot] != 0);
                for (int j = 0; j < slot; ++j) assert(digits[j] != digits[slot]);
#endif
            }
        }
    }
    puts("PASS: BT1-BT5 selection, USB/OFF status, profile colors and left header isolation");
}

static void check_rally(void) {
    struct sv_screen_state s = {.theme = SV_THEME_DEFAULT, .layer = {.name = "QWERTY"}};
    sv_render_screen(&s, original);
    s.frame = SV_FRAME_COUNT;
    sv_render_screen(&s, pixels);
    assert(!memcmp(original, pixels, sizeof(pixels)));
    assert(scene_hash() == rally_hashes[0]);
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    assert(pixels[116 * 128 + 5] == 6); /* Cyan flag */
    s.wpm = 123;
    s.history[18] = 123;
    sv_render_bars(&s, pixels);
    assert(pixels[115 * 128 + 120] == 6); /* Last trend bar */
    assert(pixels[115 * 128 + 76] == 0);
#else
    assert(pixels[116 * 128 + 5] == 5); /* Magenta flag */
    s.layer.index = 3;
    strcpy(s.layer.name, "ADJUST");
    sv_render_bars(&s, pixels);
    assert(pixels[114 * 128 + 21] == 5);
#endif
    assert(!memcmp(original, pixels, 112 * 128));
    assert(memcmp(original + 112 * 128, pixels + 112 * 128, 16 * 128));
}

int main(void) {
    check_profile_header();
    check_rally();
    struct sv_screen_state s = {
        .battery = 75, .endpoint = SV_BLE, .profile = 4, .profile_state = SV_PROFILE_CONNECTED, .layer = {.name = "QWERTY"},
    };
    assert(sv_phase(5999, 1) == 0 && sv_phase(123, 6000) == 123);
    assert(sv_phase(0, INT64_C(4294967296)) == 5296);
    sv_render_screen(&s, original);
    for (unsigned frame = 0; frame < SV_FRAME_COUNT; frame++) {
        s.frame = frame;
        memset(pixels, 255, sizeof(pixels));
        sv_render_screen(&s, pixels);
        assert(scene_hash() == frame_hashes[frame]);
        assert(!memcmp(pixels, original, 16 * 128));
        assert(!memcmp(pixels + 112 * 128, original + 112 * 128, 16 * 128));
        for (unsigned i = 0; i < sizeof(pixels); i++) assert(pixels[i] < 8);
        uint8_t row[SC_LCD_ROW_BYTES];
        for (unsigned y = 0; y < 128; y++) {
            sc_lcd_make_indexed_row(row, pixels, y, true);
            for (unsigned x = 0; x < 128; x++) {
                for (unsigned c = 0; c < 3; c++) {
                    const unsigned b = 3 * x + c;
                    assert(((row[b / 8] >> (b % 8)) & 1) ==
                           ((pixels[16383 - 128 * y - x] >> c) & 1));
                }
            }
        }
    }
    s.frame = 60;
    sv_render_screen(&s, pixels);
    assert(!memcmp(pixels, original, sizeof(pixels)));
    assert(pixels[4 * 128 + 87] == 2 && pixels[4 * 128 + 90] == 0);
    s.battery = 25;
    s.usb_power = true;
    s.endpoint = SV_USB;
    sv_render_bars(&s, pixels);
    assert(pixels[4 * 128 + 81] == 1 && pixels[4 * 128 + 84] == 0);
    assert(pixels[4 * 128 + 50] == 7);
    assert(memcmp(pixels, original, 16 * 128));
    assert(!memcmp(pixels + 16 * 128, original + 16 * 128, 112 * 128));
    s.battery = UINT8_MAX;
    s.endpoint = SV_OFF;
    sv_render_bars(&s, pixels);
    assert(pixels[4 * 128 + 81] == 0 && pixels[7 * 128 + 84] == 7);
    s.battery = 0;
    s.endpoint = SV_SPLIT;
    s.wpm = 160;
    s.layer.index = 6;
    strcpy(s.layer.name, "Bluetooth and setup");
    sv_render_bars(&s, pixels);
    assert(pixels[2 * 128 + 80] == 1);
    assert(scene_hash() == frame_hashes[0]);
    assert(memcmp(pixels + 112 * 128, original + 112 * 128, 16 * 128));
    const uint32_t *hashes[SV_THEME_COUNT] = {
        [SV_PANDA] = frame_hashes, [SV_ORBIT] = orbit_hashes, [SV_ANALOG] = analog_hashes,
        [SV_EYES] = eyes_hashes, [SV_QUEST] = quest_hashes, [SV_RALLY] = rally_hashes,
    };
    for (unsigned theme=0;theme<SV_THEME_COUNT;theme++) {
        s.theme=theme; s.mods=0xff;
        s.wpm=95; s.layer.index=5;
        for(unsigned i=0;i<19;i++) s.history[i]=i*5;
        for(unsigned frame=0;frame<SV_FRAME_COUNT;frame++) {
            s.frame=frame;
            memset(pixels,255,sizeof(pixels));
            sv_render_artwork(&s,pixels);
            if (theme != SV_METER) assert(scene_hash() == hashes[theme][frame]);
            sv_render_screen(&s,pixels);
            for(unsigned i=0;i<sizeof(pixels);i++) assert(pixels[i]<8);
        }
    }
    /* Reconnect, wake and theme changes can jump to any bank. */
    for (unsigned i = 0; i < SV_FRAME_COUNT * SV_THEME_COUNT; ++i) {
        s.theme = (i * 5) % SV_THEME_COUNT;
        if (s.theme == SV_METER) continue;
        s.frame = ((i / SV_THEME_COUNT) * 43 + s.theme) % SV_FRAME_COUNT;
        sv_render_artwork(&s, pixels);
        assert(scene_hash() == hashes[s.theme][s.frame]);
    }
    puts("PASS: 360 exact source art frames per hand, seven paired themes, RGB111 rotation, live readout and local status");
    return 0;
}
