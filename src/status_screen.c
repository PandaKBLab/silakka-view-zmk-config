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
#include <pandakb/theme.h>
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
#include <zmk/hid.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/keymap.h>
static uint8_t history[19];
static int64_t history_slot = -1;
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

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    const struct zmk_keycode_state_changed *keycode = as_zmk_keycode_state_changed(event);
    if (keycode && (sv_theme_get() != SV_EYES || keycode->usage_page != 7 ||
                    keycode->keycode < 0xe0 || keycode->keycode > 0xe7)) return ZMK_EV_EVENT_BUBBLE;
#endif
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
ZMK_SUBSCRIPTION(silakka_screen, zmk_keycode_state_changed);
#endif

static void refresh_screen(struct k_work *work) {
    ARG_UNUSED(work);
    struct sv_factory_view test;
    if (sv_factory_snapshot(false, &test)) {
        static bool showing_test;
        static struct sv_factory_view previous_test;
        bool retry = false;
        if (rendered || !showing_test || memcmp(&previous_test, &test, sizeof(test))) {
            sv_render_factory(&test, pixels);
            retry = sm_dh06_write_indexed(panel, pixels, sizeof(pixels)) != 0;
            if (!retry) {
                if (!rendered && !showing_test) display_blanking_off(panel);
                showing_test = true;
                previous_test = test;
                /* Force the complete normal artwork to be restored on exit. */
                rendered = false;
            }
        }
        if (retry || (IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL) && test.flash))
            k_work_schedule_for_queue(&queue, &refresh, K_MSEC(50));
        return;
    }
    struct sv_screen_state next = {0};
    const int64_t now = k_uptime_get();
    const bool active = zmk_activity_get_state() == ZMK_ACTIVITY_ACTIVE;
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    const uint16_t phase = sv_phase(0, now);
    const struct zmk_endpoint_instance output = zmk_endpoint_get_selected();
    /* BT_SEL can change while the selected HID endpoint stays USB (or offline).
     * Use the same profile index for both the label and its connection state. */
    next.profile = zmk_ble_active_profile_index();
    if (zmk_ble_profile_is_open(next.profile)) {
        next.profile_state = SV_PROFILE_OPEN;
    } else {
        next.profile_state = zmk_ble_profile_is_connected(next.profile) ?
                             SV_PROFILE_CONNECTED : SV_PROFILE_OFFLINE;
    }
    if (output.transport == ZMK_TRANSPORT_USB && zmk_usb_is_hid_ready()) {
        next.endpoint = SV_USB;
    } else if (output.transport == ZMK_TRANSPORT_BLE &&
               output.ble.profile_index == next.profile &&
               next.profile_state == SV_PROFILE_CONNECTED) {
        next.endpoint = SV_BLE;
    }
    next.wpm = zmk_wpm_get_state();
    next.theme = sv_theme_get();
    next.mods = next.theme == SV_EYES ? zmk_hid_get_explicit_mods() : 0;
    /* Sample WPM into a rolling trend: 19 equal bins over roughly one minute. */
    const int64_t slot = now / 3158;
    if (history_slot < 0 || slot - history_slot >= 19) memset(history, 0, sizeof(history));
    else if (slot > history_slot) {
        size_t n = (size_t)(slot - history_slot);
        memmove(history, history + n, sizeof(history) - n);
        memset(history + sizeof(history) - n, 0, n);
    }
    history_slot = slot;
    history[18] = next.wpm;
    if (next.theme == SV_ORBIT || next.theme == SV_METER) {
        memcpy(next.history, history, sizeof(history));
    } else if (next.theme == SV_RALLY) {
        /* The 12 Rally bars span the same minute, including the latest sample. */
        for (unsigned i = 0; i < 12; ++i) {
            next.history[7 + i] = history[(i * 18 + 5) / 11];
        }
    }
#else
    const uint16_t phase = sv_split_display(now, &next.layer, &next.theme, &next.mods);
    if (zmk_split_bt_peripheral_is_connected()) next.endpoint = SV_SPLIT;
#endif
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    next.usb_power = zmk_usb_is_powered();
#endif
    const uint8_t charge = zmk_battery_state_of_charge();
    next.battery = charge || atomic_get(&battery_seen) ? charge : UINT8_MAX;
    next.frame = active ? phase / SV_FRAME_MS : previous.frame;
    if (!rendered || memcmp(&next, &previous, sizeof(next))) {
        if (!rendered || next.frame != previous.frame || next.theme != previous.theme ||
            next.theme == SV_EYES || next.theme == SV_METER) {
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
