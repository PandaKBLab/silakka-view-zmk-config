/* SPDX-License-Identifier: MIT */
#include <zephyr/kernel.h>
#include <lvgl.h>
#include <zmk/display/status_screen.h>
#include <zmk/display/widgets/battery_status.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/display.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/display/widgets/output_status.h>
#include <zmk/display/widgets/wpm_status.h>

static lv_obj_t *layer_label;
static struct zmk_widget_output_status host;
static struct zmk_widget_wpm_status wpm;

struct layer_status {
    unsigned index;
    const char *name;
};

static struct layer_status get_layer_status(const zmk_event_t *event) {
    ARG_UNUSED(event);
    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    return (struct layer_status){
        .index = index,
        .name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index)),
    };
}

static void update_layer_label(struct layer_status status) {
    if (status.name && status.name[0]) {
        lv_label_set_text(layer_label, status.name);
    } else {
        lv_label_set_text_fmt(layer_label, "%u", status.index);
    }
}

ZMK_DISPLAY_WIDGET_LISTENER(silakka_layer, struct layer_status, update_layer_label, get_layer_status)
ZMK_SUBSCRIPTION(silakka_layer, zmk_layer_state_changed);
#else
#include <zmk/display/widgets/peripheral_status.h>

static struct zmk_widget_peripheral_status split_link;
#endif

static struct zmk_widget_battery_status battery;

static void caption(lv_obj_t *parent, const char *text, int x, int y) {
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_pos(label, x, y);
}

static void status_value(lv_obj_t *label, int y) {
    lv_obj_set_style_text_font(label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, LV_ALIGN_TOP_RIGHT, -8, y);
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(screen);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    lv_obj_t *title = lv_label_create(screen);
    lv_label_set_text(title, "SILAKKA MOD");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0x00ffff), 0);
    lv_obj_set_pos(title, 8, 7);

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    caption(screen, "RIGHT / CENTRAL", 8, 28);
#else
    caption(screen, "LEFT / PERIPHERAL", 8, 28);
#endif

    caption(screen, "BATTERY", 8, 48);
    zmk_widget_battery_status_init(&battery, screen);
    status_value(zmk_widget_battery_status_obj(&battery), 45);

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    caption(screen, "HOST", 8, 67);
    zmk_widget_output_status_init(&host, screen);
    status_value(zmk_widget_output_status_obj(&host), 64);

    caption(screen, "LAYER", 8, 84);
    layer_label = lv_label_create(screen);
    lv_obj_set_style_text_font(layer_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(layer_label, lv_color_white(), 0);
    lv_obj_set_width(layer_label, 112);
    lv_label_set_long_mode(layer_label, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(layer_label, 8, 99);
    silakka_layer_init();

    /* ZMK's WPM widget places its value at its parent's bottom-right. */
    lv_obj_t *wpm_row = lv_obj_create(screen);
    lv_obj_remove_style_all(wpm_row);
    lv_obj_clear_flag(wpm_row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(wpm_row, 62, 15);
    lv_obj_set_pos(wpm_row, 58, 82);
    caption(wpm_row, "WPM", 0, 1);
    zmk_widget_wpm_status_init(&wpm, wpm_row);
    lv_obj_t *wpm_label = zmk_widget_wpm_status_obj(&wpm);
    lv_obj_set_style_text_font(wpm_label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(wpm_label, lv_color_white(), 0);
#else
    caption(screen, "SPLIT LINK", 8, 75);
    zmk_widget_peripheral_status_init(&split_link, screen);
    status_value(zmk_widget_peripheral_status_obj(&split_link), 72);
#endif

    return screen;
}
