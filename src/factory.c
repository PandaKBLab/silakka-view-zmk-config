/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT pandakb_behavior_factory_test
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <pandakb/factory_state.h>
#include <pandakb/split_status.h>
#include <pandakb/theme.h>

static struct k_spinlock factory_lock;

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/events/sensor_event.h>
#include <zmk/sensors.h>

static struct sv_factory_state state;
static bool armed;

bool sv_factory_snapshot(bool left, struct sv_factory_view *view) {
    k_spinlock_key_t k = k_spin_lock(&factory_lock);
    bool active = state.active;
    if (active) *view = sv_panel_read(left ? &state.left : &state.right, k_uptime_get_32());
    k_spin_unlock(&factory_lock, k);
    return active;
}

/* Clear stale remote downs on a link loss. A reconnect can resume this test. */
void sv_factory_unlink(void) {
    k_spinlock_key_t k = k_spin_lock(&factory_lock);
    for (unsigned pos = 0; pos < 60; ++pos) {
        bool left;
        if (sv_contact(pos, &left) >= 0 && left) state.held &= ~(UINT64_C(1) << pos);
    }
    state.left = (struct sv_factory_panel){0};
    state.exiting = false;
    armed = false;
    k_spin_unlock(&factory_lock, k);
}

static int factory_listener(const zmk_event_t *event) {
    const struct zmk_position_state_changed *pos = as_zmk_position_state_changed(event);
    const struct zmk_sensor_event *sensor = as_zmk_sensor_event(event);
    uint32_t now = k_uptime_get_32();
    k_spinlock_key_t k = k_spin_lock(&factory_lock);
    bool testing = state.active;
    bool consume = false;
    if (pos) {
        consume = sv_factory_key(&state, pos->position, pos->state, now);
    } else if (sensor && testing) {
        consume = true;
        if (sensor->sensor_index == 0 && sensor->channel_data_size &&
            sensor->channel_data[0].channel == SENSOR_CHAN_ROTATION) {
            struct sensor_value v = sensor->channel_data[0].value;
            sv_factory_rotation(&state, v.val1, v.val2,
                                DT_PROP(ZMK_KEYMAP_SENSORS_NODE, triggers_per_rotation), now);
        }
    }
    bool exited = testing && !state.active;
    k_spin_unlock(&factory_lock, k);
    if (exited) sv_theme_notify();
    else if (consume) sv_screen_changed();
    return consume ? ZMK_EV_EVENT_HANDLED : ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sv_factory, factory_listener);
ZMK_SUBSCRIPTION(sv_factory, zmk_position_state_changed);
ZMK_SUBSCRIPTION(sv_factory, zmk_sensor_event);
#else
/* Only the central decides whether a contact reached the split transport. */
static bool following;
static struct sv_factory_view remote;
bool sv_factory_snapshot(bool left, struct sv_factory_view *view) {
    ARG_UNUSED(left);
    k_spinlock_key_t k = k_spin_lock(&factory_lock);
    bool active = following;
    *view = remote;
    k_spin_unlock(&factory_lock, k);
    return active;
}
void sv_factory_follow(const struct sv_factory_view *view) {
    k_spinlock_key_t k = k_spin_lock(&factory_lock);
    bool changed = following != (view != NULL);
    following = view != NULL;
    if (view) {
        changed |= view->down != remote.down || view->seen != remote.seen ||
                   view->flash != remote.flash;
        remote = *view;
    }
    k_spin_unlock(&factory_lock, k);
    if (changed) sv_screen_changed();
}
#endif

static int pressed(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    ARG_UNUSED(event);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    k_spinlock_key_t k = k_spin_lock(&factory_lock);
    armed = state.held == SV_FACTORY_CHORD;
    k_spin_unlock(&factory_lock, k);
#endif
    return ZMK_BEHAVIOR_OPAQUE;
}
static int released(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding);
    ARG_UNUSED(event);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    k_spinlock_key_t k = k_spin_lock(&factory_lock);
    bool start = armed && sv_factory_begin(&state);
    armed = false;
    k_spin_unlock(&factory_lock, k);
    if (start) sv_theme_notify();
#endif
    return ZMK_BEHAVIOR_OPAQUE;
}
static const struct behavior_driver_api api = {
    .binding_pressed = pressed, .binding_released = released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                       CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &api);
