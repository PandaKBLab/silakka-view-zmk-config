/* SPDX-License-Identifier: MIT */
#include <stdlib.h>
#include <string.h>
#include <zephyr/devicetree.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <lvgl.h>
#include <pandakb/key_preview.h>
#include <zmk/display.h>
#include <zmk/display/status_screen.h>
#include <zmk/display/widgets/battery_status.h>
#include <zmk/events/position_state_changed.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/display/widgets/output_status.h>
static struct zmk_widget_output_status host;
#define SV_IS_RIGHT true
#else
#include <zmk/display/widgets/peripheral_status.h>
static struct zmk_widget_peripheral_status link;
#define SV_IS_RIGHT false
#endif

#define VIEW_X 2
#define VIEW_Y 33
#define VIEW_WIDTH 124
#define VIEW_HEIGHT 93
#define SCALE_UNIT 4096
#define SV_LAYOUT DT_NODELABEL(sv_layout)
#define KEY_ATTR(i, attr) ((int16_t)(int32_t)DT_PHA_BY_IDX(SV_LAYOUT, keys, i, attr))
#define KEY_GEOMETRY(i, _)                                                                        \
    { KEY_ATTR(i, width), KEY_ATTR(i, height), KEY_ATTR(i, x), KEY_ATTR(i, y),                      \
      KEY_ATTR(i, rx), KEY_ATTR(i, ry), KEY_ATTR(i, r) }

struct key_geometry {
    int16_t width, height;
    int16_t x, y;
    int16_t pivot_x, pivot_y, angle;
};

static const struct key_geometry geometry[] = {
    LISTIFY(DT_PROP_LEN(SV_LAYOUT, keys), KEY_GEOMETRY, (,), _)
};
BUILD_ASSERT(ARRAY_SIZE(geometry) == 60, "The display uses Studio's 60 physical positions");

/* All fields are in half-coordinate units to preserve centers without rounding twice. */
struct projected_key {
    int x2, y2;
    int half_w2, half_h2;
};

struct layout_bounds {
    int left, top, right, bottom;
};

static struct projected_key project_key(const struct key_geometry *key) {
    const int x2 = 2 * key->x + key->width;
    const int y2 = 2 * key->y + key->height;
    if (key->angle == 0) {
        return (struct projected_key){x2, y2, key->width, key->height};
    }

    const int sine = lv_trigo_sin(key->angle / 100);
    const int cosine = lv_trigo_sin(key->angle / 100 + 90);
    const int pivot_x2 = 2 * key->pivot_x;
    const int pivot_y2 = 2 * key->pivot_y;
    const int dx2 = x2 - pivot_x2;
    const int dy2 = y2 - pivot_y2;
    return (struct projected_key){
        .x2 = pivot_x2 + (dx2 * cosine - dy2 * sine) / LV_TRIGO_SIN_MAX,
        .y2 = pivot_y2 + (dx2 * sine + dy2 * cosine) / LV_TRIGO_SIN_MAX,
        .half_w2 = DIV_ROUND_UP(abs(cosine) * key->width + abs(sine) * key->height,
                                LV_TRIGO_SIN_MAX),
        .half_h2 = DIV_ROUND_UP(abs(sine) * key->width + abs(cosine) * key->height,
                                LV_TRIGO_SIN_MAX),
    };
}

static struct layout_bounds get_bounds(void) {
    struct layout_bounds bounds = {INT16_MAX, INT16_MAX, INT16_MIN, INT16_MIN};
    for (unsigned i = 0; i < sv_preview_key_count(SV_IS_RIGHT); ++i) {
        const struct projected_key pt = project_key(&geometry[sv_preview_position(i, SV_IS_RIGHT)]);
        bounds.left = MIN(bounds.left, pt.x2 - pt.half_w2);
        bounds.top = MIN(bounds.top, pt.y2 - pt.half_h2);
        bounds.right = MAX(bounds.right, pt.x2 + pt.half_w2);
        bounds.bottom = MAX(bounds.bottom, pt.y2 + pt.half_h2);
    }
    return bounds;
}

static struct zmk_widget_battery_status battery;
static lv_obj_t *layer_label;
static lv_obj_t *cells[SV_PREVIEW_KEYS];
static uint8_t cell_width[SV_PREVIEW_KEYS];
static struct sv_key_preview shown;
static bool shown_valid;
static atomic_t view_ready, down_keys, labels_dirty;
static uint32_t shown_down;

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
    for (unsigned i = 0; i < sv_preview_key_count(SV_IS_RIGHT); ++i) {
        if (!shown_valid || memcmp(next.labels[i], shown.labels[i], SV_PREVIEW_LABEL_SIZE)) {
            char label[SV_PREVIEW_LABEL_SIZE + 1] = {0};
            memcpy(label, next.labels[i], SV_PREVIEW_LABEL_SIZE);
            size_t length = strlen(label);
            while (length > 1 &&
                   lv_text_get_width(label, length, &lv_font_montserrat_8, 0,
                                     LV_TEXT_FLAG_NONE) > cell_width[i] - 1) {
                label[--length] = 0;
            }
            lv_label_set_text(cells[i], label);
        }
    }
    shown = next;
    shown_valid = true;
}

static void refresh_press_styles(void) {
    const uint32_t down = (uint32_t)atomic_get(&down_keys);
    const uint32_t changed = down ^ shown_down;
    for (unsigned i = 0; i < sv_preview_key_count(SV_IS_RIGHT); ++i) {
        if (changed & BIT(i)) {
            const bool pressed = down & BIT(i);
            lv_obj_set_style_bg_opa(cells[i], pressed ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
            lv_obj_set_style_text_color(cells[i],
                                        pressed ? lv_color_black() : lv_color_white(), 0);
        }
    }
    shown_down = down;
}

static void update_display(struct k_work *work) {
    ARG_UNUSED(work);
    refresh_press_styles();
    if (atomic_cas(&labels_dirty, 1, 0)) {
        refresh_preview(NULL);
    }
}

K_WORK_DEFINE(preview_refresh_work, update_display);

static void queue_display_refresh(void) {
    if (atomic_get(&view_ready)) {
        k_work_submit_to_queue(zmk_display_work_q(), &preview_refresh_work);
    }
}

void sv_preview_wake_display(void) {
    atomic_set(&labels_dirty, 1);
    queue_display_refresh();
}

static int preview_key_event(const zmk_event_t *event) {
    const struct zmk_position_state_changed *position = as_zmk_position_state_changed(event);
    if (!position || position->source != ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    for (unsigned i = 0; i < sv_preview_key_count(SV_IS_RIGHT); ++i) {
        if (position->position == sv_preview_position(i, SV_IS_RIGHT)) {
            if (position->state) {
                atomic_or(&down_keys, BIT(i));
            } else {
                atomic_and(&down_keys, ~BIT(i));
            }
            queue_display_refresh();
            break;
        }
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_preview_keys, preview_key_event);
ZMK_SUBSCRIPTION(silakka_preview_keys, zmk_position_state_changed);

static void status_style(lv_obj_t *label, lv_align_t align, int x) {
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_align(label, align, x, 1);
}

static void place_cells(lv_obj_t *screen) {
    const struct layout_bounds bounds = get_bounds();
    const int span_w = bounds.right - bounds.left;
    const int span_h = bounds.bottom - bounds.top;
    const int scale = MIN(VIEW_WIDTH * SCALE_UNIT / span_w, VIEW_HEIGHT * SCALE_UNIT / span_h);
    const int x0 = VIEW_X + (VIEW_WIDTH - span_w * scale / SCALE_UNIT) / 2;
    const int y0 = VIEW_Y + (VIEW_HEIGHT - span_h * scale / SCALE_UNIT) / 2;

    for (unsigned i = 0; i < sv_preview_key_count(SV_IS_RIGHT); ++i) {
        const struct key_geometry *key = &geometry[sv_preview_position(i, SV_IS_RIGHT)];
        const struct projected_key pt = project_key(key);
        const bool aux = i >= SV_PREVIEW_GRID_KEYS;
        const int width = MAX(aux ? 7 : 10, 2 * key->width * scale / SCALE_UNIT - 1);
        const int height = MAX(aux ? 8 : 11, 2 * key->height * scale / SCALE_UNIT - 1);
        const int x = x0 + (pt.x2 - bounds.left) * scale / SCALE_UNIT - width / 2;
        const int y = y0 + (pt.y2 - bounds.top) * scale / SCALE_UNIT - height / 2;

        lv_obj_t *label = lv_label_create(screen);
        cells[i] = label;
        cell_width[i] = width;
        lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
        lv_obj_set_size(label, width, height);
        lv_obj_set_pos(label, x, y);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_8, 0);
        lv_obj_set_style_text_color(label, lv_color_white(), 0);
        lv_obj_set_style_bg_color(label, lv_color_hex(0x00ffff), 0);
        lv_obj_set_style_bg_opa(label, LV_OPA_TRANSP, 0);
        lv_obj_set_style_outline_width(label, 1, 0);
        lv_obj_set_style_outline_pad(label, 0, 0);
        lv_obj_set_style_outline_color(label, lv_color_hex(aux ? 0x00ffff : 0x0000ff), 0);
        lv_obj_set_style_pad_top(label, MAX(0, (height - lv_font_montserrat_8.line_height) / 2), 0);
        if (key->angle) {
            lv_obj_set_style_transform_pivot_x(label, width / 2, 0);
            lv_obj_set_style_transform_pivot_y(label, height / 2, 0);
            lv_obj_set_style_transform_rotation(label, key->angle / 10, 0);
        }
    }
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

    place_cells(screen);
    refresh_preview(NULL);
    refresh_press_styles();
    atomic_set(&view_ready, 1);
    /* Periodic fallback also covers the end of the remote snapshot's lease. */
    lv_timer_create(refresh_preview, 250, NULL);
    return screen;
}
