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
#include <pandakb/dh06.h>
#include "ui/render.h"

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zmk/usb.h>
#include <zmk/events/usb_conn_state_changed.h>
#endif
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/wpm.h>
#else
#include <zmk/split/bluetooth/peripheral.h>
#endif

static const struct device *const panel = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
static uint8_t pixels[SV_SCREEN_PIXELS];
static atomic_t started, battery_seen;
static bool rendered;
static struct sv_screen_state previous;
static struct k_work_q queue;
static struct k_work_delayable refresh;
K_THREAD_STACK_DEFINE(screen_stack, 4096);

void sv_screen_changed(void) {
    if (atomic_get(&started)) {
        k_work_reschedule_for_queue(&queue, &refresh, K_NO_WAIT);
    }
}

static int handle_event(const zmk_event_t *event) {
    if (as_zmk_battery_state_changed(event)) atomic_set(&battery_seen, 1);
    sv_screen_changed();
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(silakka_screen, handle_event);
ZMK_SUBSCRIPTION(silakka_screen, zmk_activity_state_changed);
ZMK_SUBSCRIPTION(silakka_screen, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(silakka_screen, zmk_usb_conn_state_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
ZMK_SUBSCRIPTION(silakka_screen, zmk_endpoint_changed);
ZMK_SUBSCRIPTION(silakka_screen, zmk_ble_active_profile_changed);
#endif

static void refresh_screen(struct k_work *work) {
    ARG_UNUSED(work);
    struct sv_screen_state next = {0};
    const int64_t now = k_uptime_get();
    const bool active = zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE;
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    const uint16_t phase = sv_phase(0, now);
    const struct zmk_endpoint_instance output = zmk_endpoint_get_selected();
    if (output.transport == ZMK_TRANSPORT_USB && zmk_usb_is_hid_ready()) {
        next.endpoint = SV_USB;
    } else if (output.transport == ZMK_TRANSPORT_BLE && zmk_ble_active_profile_is_connected()) {
        next.endpoint = SV_BLE;
        next.profile = output.ble.profile_index;
    }
    next.wpm = zmk_wpm_get_state();
#else
    const uint16_t phase = sv_split_display(now, &next.layer);
    if (zmk_split_bt_peripheral_is_connected()) next.endpoint = SV_SPLIT;
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    next.usb_power = zmk_usb_is_powered();
#endif
    const uint8_t charge = zmk_battery_state_of_charge();
    next.battery = charge || atomic_get(&battery_seen) ? charge : UINT8_MAX;
    next.frame = active ? phase / SV_FRAME_MS : previous.frame;
    if (!rendered || memcmp(&next, &previous, sizeof(next))) {
        if (!rendered || next.frame != previous.frame) {
            sv_render_screen(&next, pixels);
        } else {
            sv_render_bars(&next, pixels);
        }
        if (!sm_dh06_write_indexed(panel, pixels, sizeof(pixels))) {
            if (!rendered) display_blanking_off(panel);
            previous = next;
            rendered = true;
        }
    }
    /* Idle is event-driven. Count rendering time against the current frame. */
    if (active || !rendered) {
        const int64_t until = now + SV_FRAME_MS - phase % SV_FRAME_MS;
        k_work_schedule_for_queue(&queue, &refresh, K_MSEC(MAX(1, until - k_uptime_get())));
    }
}

static int start_screen(void) {
    if (!device_is_ready(panel)) return -ENODEV;
    k_work_init_delayable(&refresh, refresh_screen);
    k_work_queue_start(&queue, screen_stack, K_THREAD_STACK_SIZEOF(screen_stack), 9, NULL);
    atomic_set(&started, 1);
    sv_screen_changed();
    return 0;
}

SYS_INIT(start_screen, APPLICATION, 90);
