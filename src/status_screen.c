/* SPDX-License-Identifier: MIT */
#include <string.h>
#include <zephyr/sys/util.h>
#include <lvgl.h>
#include <pandakb/key_preview.h>
#include <zmk/display/status_screen.h>
#include <zmk/display/widgets/battery_status.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/display/widgets/output_status.h>
static struct zmk_widget_output_status host;
#define SV_IS_RIGHT true
#else
#include <zmk/display/widgets/peripheral_status.h>
static struct zmk_widget_peripheral_status link;
#define SV_IS_RIGHT false
#endif

static struct zmk_widget_battery_status battery;
static lv_obj_t *layer_label;
static lv_obj_t *cells[SV_PREVIEW_KEYS];
static struct sv_key_preview shown;
static bool shown_valid;

static void refresh_preview(lv_timer_t *timer) {
    ARG_UNUSED(timer);
    struct sv_key_preview next;
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    sv_preview_build(&next, true);
#else
    if (!sv_preview_receive(&next)) {
        sv_preview_build(&next, false);
    }
#endif

    if (!shown_valid || memcmp(next.layer, shown.layer, SV_PREVIEW_LAYER_SIZE)) {
        char name[SV_PREVIEW_LAYER_SIZE + 1] = {0};
        memcpy(name, next.layer, SV_PREVIEW_LAYER_SIZE);
        lv_label_set_text(layer_label, name);
    }
    for (unsigned i = 0; i < ARRAY_SIZE(cells); ++i) {
        if (cells[i] && (!shown_valid ||
                         memcmp(next.labels[i], shown.labels[i], SV_PREVIEW_LABEL_SIZE))) {
            char text[SV_PREVIEW_LABEL_SIZE + 1] = {0};
            memcpy(text, next.labels[i], SV_PREVIEW_LABEL_SIZE);
            lv_label_set_text(cells[i], text);
        }
    }
    shown = next;
    shown_valid = true;
}

static void status_style(lv_obj_t *label, lv_align_t align, int x) {
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, align, x, 1);
}

static lv_obj_t *key_cell(lv_obj_t *parent, unsigned x, unsigned y, bool auxiliary) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
    lv_obj_set_size(label, 19, 13);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_8, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_style_pad_top(label, 1, 0);
    lv_obj_set_style_border_width(label, 1, 0);
    lv_obj_set_style_border_color(label, lv_color_hex(auxiliary ? 0x00ffff : 0x0000ff), 0);
    return label;
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(screen);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    zmk_widget_battery_status_init(&battery, screen);
    status_style(zmk_widget_battery_status_obj(&battery), LV_ALIGN_TOP_RIGHT, -3);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    zmk_widget_output_status_init(&host, screen);
    status_style(zmk_widget_output_status_obj(&host), LV_ALIGN_TOP_LEFT, 3);
#else
    zmk_widget_peripheral_status_init(&link, screen);
    status_style(zmk_widget_peripheral_status_obj(&link), LV_ALIGN_TOP_LEFT, 3);
#endif

    layer_label = lv_label_create(screen);
    lv_label_set_long_mode(layer_label, LV_LABEL_LONG_CLIP);
    lv_obj_set_width(layer_label, 122);
    lv_obj_set_style_text_align(layer_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(layer_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(layer_label, lv_color_hex(0x00ffff), 0);
    lv_obj_set_pos(layer_label, 3, 16);

    for (unsigned i = 0; i < 24; ++i) {
        cells[i] = key_cell(screen, 2 + (i % 6) * 21, 34 + (i / 6) * 14, false);
    }
    for (unsigned i = 0; i < 3; ++i) {
        const unsigned column = i + (SV_IS_RIGHT ? 0 : 3);
        cells[24 + i] = key_cell(screen, 2 + column * 21, 94, false);
    }

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    lv_obj_t *encoder_label = lv_label_create(screen);
    lv_label_set_text_static(encoder_label, "ENC");
    lv_obj_set_style_text_color(encoder_label, lv_color_white(), 0);
    lv_obj_set_style_text_font(encoder_label, &lv_font_montserrat_8, 0);
    lv_obj_set_pos(encoder_label, 2, 112);
    cells[27] = key_cell(screen, 23, 110, true);
#else
    /* UP, DOWN, LEFT, RIGHT, PRESS in physical input order. */
    for (unsigned i = 0; i < 5; ++i) {
        cells[27 + i] = key_cell(screen, 12 + i * 21, 110, true);
    }
#endif

    refresh_preview(NULL);
    lv_timer_create(refresh_preview, 100, NULL);
    return screen;
}
