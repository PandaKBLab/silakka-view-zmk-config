/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT pandakb_behavior_theme_hold
#include <errno.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>
#include <drivers/behavior.h>
#include <pandakb/theme.h>

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>

static struct k_spinlock theme_lock;
static struct sv_theme_gesture gesture;
static uint8_t selected = SV_THEME_DEFAULT;

uint8_t sv_theme_get(void) {
    k_spinlock_key_t key = k_spin_lock(&theme_lock);
    uint8_t value = selected;
    k_spin_unlock(&theme_lock, key);
    return value;
}

#if IS_ENABLED(CONFIG_SETTINGS)
/* Start upgrades on Rally once, then remember each new choice independently
 * of the old six-theme setting. Leave pairings and Studio data untouched. */
#define THEME_SETTING "theme_v2"
static int load_theme(const char *name, size_t len, settings_read_cb read_cb, void *arg) {
    uint8_t value;
    if (name && !strcmp(name, "theme")) return 0;
    if (!name || strcmp(name, THEME_SETTING)) return -ENOENT;
    if (len != sizeof(value)) return -EINVAL;
    ssize_t err = read_cb(arg, &value, sizeof(value));
    if (err != (ssize_t)sizeof(value)) return err < 0 ? (int)err : -EINVAL;
    if (value >= SV_THEME_COUNT) return -EINVAL;
    k_spinlock_key_t key = k_spin_lock(&theme_lock);
    selected = value;
    k_spin_unlock(&theme_lock, key);
    return 0;
}
SETTINGS_STATIC_HANDLER_DEFINE(silakka_theme, "silakka", NULL, load_theme, NULL, NULL);

static void save_theme(struct k_work *work) {
    ARG_UNUSED(work);
    uint8_t value = sv_theme_get();
    settings_save_one("silakka/" THEME_SETTING, &value, sizeof(value));
}
K_WORK_DELAYABLE_DEFINE(theme_save, save_theme);
#endif

/* Leave both thumb events to ZMK's combo listener. Consume only directions
 * used for selection, including their key-up if a thumb was released first. */
static int theme_arrow_event(const zmk_event_t *event) {
    const struct zmk_position_state_changed *pos = as_zmk_position_state_changed(event);
    if (!pos || (pos->position != SV_ARROW_LEFT_POS && pos->position != SV_ARROW_RIGHT_POS)) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    k_spinlock_key_t key = k_spin_lock(&theme_lock);
    uint8_t before = selected;
    bool consumed = sv_theme_direction(&gesture, &selected, pos->position, pos->state);
    bool changed = selected != before;
    k_spin_unlock(&theme_lock, key);
    if (changed) {
        sv_theme_notify();
#if IS_ENABLED(CONFIG_SETTINGS)
        k_work_reschedule(&theme_save, K_MSEC(750));
#endif
    }
    return consumed ? ZMK_EV_EVENT_HANDLED : ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sv_arrows, theme_arrow_event);
ZMK_SUBSCRIPTION(sv_arrows, zmk_position_state_changed);
#endif

static int pressed(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding); ARG_UNUSED(event);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    k_spinlock_key_t key = k_spin_lock(&theme_lock);
    gesture.held = true;
    k_spin_unlock(&theme_lock, key);
#endif
    return ZMK_BEHAVIOR_OPAQUE;
}

static int released(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    ARG_UNUSED(binding); ARG_UNUSED(event);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    k_spinlock_key_t key = k_spin_lock(&theme_lock);
    gesture.held = false;
    k_spin_unlock(&theme_lock, key);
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
