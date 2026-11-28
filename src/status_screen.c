/* SPDX-License-Identifier: MIT */
#include <errno.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/init.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/atomic.h>
#include <zmk/activity.h>
#include <zmk/battery.h>
#include <zmk/event_manager.h>
#include <zmk/events/activity_state_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/position_state_changed.h>
#include <pandakb/dh06.h>
#include <pandakb/key_preview.h>
#include "ui/render.h"

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/sensor_event.h>
#define IS_RIGHT true
#else
#include <zmk/events/split_peripheral_status_changed.h>
#include "ui/cat.h"
#define IS_RIGHT false
#endif

#define SV_LAYOUT DT_NODELABEL(sv_layout)
#define KEY_ATTR(i, attr) ((int16_t)(int32_t)DT_PHA_BY_IDX(SV_LAYOUT, keys, i, attr))
#define KEY_GEOMETRY(i, _) { KEY_ATTR(i, x) + KEY_ATTR(i, width) / 2, \
                             KEY_ATTR(i, y) + KEY_ATTR(i, height) / 2, KEY_ATTR(i, r) }

static const struct sv_screen_key geometry[] = {
    LISTIFY(DT_PROP_LEN(SV_LAYOUT, keys), KEY_GEOMETRY, (,), _)
};
BUILD_ASSERT(ARRAY_SIZE(geometry) == 60, "Screen positions follow the Studio physical layout");

static struct sv_screen_key local_keys[SV_PREVIEW_GRID_KEYS];
static const struct device *const panel = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
static uint8_t pixels[SV_SCREEN_PIXELS];
static atomic_t started, pressed, battery_seen;
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
static atomic_t encoder_direction, encoder_at;
#else
static atomic_t linked, activity_token;
static struct sv_cat cat;
#endif
static bool rendered;
static struct sv_screen_state previous;
static struct k_work_q queue;
static struct k_work_delayable refresh;
K_THREAD_STACK_DEFINE(screen_stack, 4096);

void sv_preview_wake_display(void) {
    if (atomic_get(&started)) {
        k_work_reschedule_for_queue(&queue, &refresh, K_NO_WAIT);
    }
}

static int handle_event(const zmk_event_t *event) {
    const struct zmk_position_state_changed *key = as_zmk_position_state_changed(event);
    if (key && key->source == ZMK_POSITION_STATE_CHANGE_SOURCE_LOCAL) {
        for (unsigned i = 0; i < sv_preview_key_count(IS_RIGHT); i++) {
            if (key->position == sv_preview_position(i, IS_RIGHT)) {
                if (key->state) {
                    atomic_or(&pressed, BIT(i));
#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
                    atomic_inc(&activity_token);
#endif
                } else {
                    atomic_and(&pressed, ~BIT(i));
                }
                sv_preview_wake_display();
                break;
            }
        }
    }
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    const struct zmk_sensor_event *sensor = as_zmk_sensor_event(event);
    if (sensor && sensor->sensor_index == 0 && sensor->channel_data_size) {
        const struct sensor_value step = sensor->channel_data[0].value;
        const int direction = step.val1 ? step.val1 : step.val2;
        if (direction) {
            atomic_set(&encoder_at, k_uptime_get_32());
            atomic_set(&encoder_direction, direction < 0 ? -1 : 1);
            sv_preview_wake_display();
        }
    }
#endif
#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    const struct zmk_split_peripheral_status_changed *split =
        as_zmk_split_peripheral_status_changed(event);
    if (split) {
        atomic_set(&linked, split->connected);
        sv_preview_wake_display();
    }
#endif
    if (as_zmk_battery_state_changed(event)) {
        atomic_set(&battery_seen, 1);
        sv_preview_wake_display();
    }
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    if (as_zmk_endpoint_changed(event)) {
        sv_preview_wake_display();
    }
#endif
    if (as_zmk_activity_state_changed(event)) {
        sv_preview_wake_display();
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_screen, handle_event);
ZMK_SUBSCRIPTION(silakka_screen, zmk_position_state_changed);
ZMK_SUBSCRIPTION(silakka_screen, zmk_activity_state_changed);
ZMK_SUBSCRIPTION(silakka_screen, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
ZMK_SUBSCRIPTION(silakka_screen, zmk_sensor_event);
ZMK_SUBSCRIPTION(silakka_screen, zmk_endpoint_changed);
#else
ZMK_SUBSCRIPTION(silakka_screen, zmk_split_peripheral_status_changed);
#endif

static void refresh_screen(struct k_work *work) {
    ARG_UNUSED(work);
    struct sv_screen_state next = {0};
    next.pressed = atomic_get(&pressed);
    const uint32_t now = k_uptime_get_32();
    unsigned wait_ms = 250;
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    sv_preview_build(&next.preview, true);
    sv_preview_central_status(&next.status);
    if (now - (uint32_t)atomic_get(&encoder_at) < 180) {
        next.encoder = atomic_get(&encoder_direction);
    }
    if (zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE) {
        next.animation_frame = (now / SV_BEE_FRAME_MS) % SV_BEE_FRAME_COUNT;
        wait_ms = next.encoder ? 40 : SV_BEE_FRAME_MS;
    }
#else
    if (!sv_preview_receive(&next.preview)) {
        sv_preview_build(&next.preview, false);
    }
    struct sv_preview_feedback feedback = {0};
    next.status.linked = atomic_get(&linked);
    const bool synced = next.status.linked && sv_preview_receive_feedback(&feedback);
    next.status.modifiers = feedback.modifiers;
    next.status.locks = feedback.locks;
    next.animation_frame = sv_cat_tick(&cat, now, (uint32_t)atomic_get(&activity_token),
                                       synced && feedback.has_right_presses,
                                       feedback.right_presses);
    if (cat.active) {
        wait_ms = SV_CAT_FRAME_MS;
    }
#endif
    /* ZMK initializes the battery reading to zero before its first sample. */
    const uint8_t charge = zmk_battery_state_of_charge();
    next.status.battery = charge || atomic_get(&battery_seen) ? charge : UINT8_MAX;
    if (!rendered || memcmp(&next, &previous, sizeof(next))) {
        sv_render_screen(&next, local_keys, IS_RIGHT, pixels);
        if (!sm_dh06_write_indexed(panel, pixels, sizeof(pixels))) {
            if (!rendered) {
                display_blanking_off(panel);
            }
            previous = next;
            rendered = true;
        }
    }
    k_work_schedule_for_queue(&queue, &refresh, K_MSEC(wait_ms));
}

static int start_screen(void) {
    if (!device_is_ready(panel)) {
        return -ENODEV;
    }
    for (unsigned i = 0; i < ARRAY_SIZE(local_keys); i++) {
        local_keys[i] = geometry[sv_preview_position(i, IS_RIGHT)];
    }
    k_work_init_delayable(&refresh, refresh_screen);
    k_work_queue_start(&queue, screen_stack, K_THREAD_STACK_SIZEOF(screen_stack), 9, NULL);
    atomic_set(&started, 1);
    sv_preview_wake_display();
    return 0;
}

SYS_INIT(start_screen, APPLICATION, 90);
