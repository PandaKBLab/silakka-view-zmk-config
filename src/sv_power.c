/* SPDX-License-Identifier: MIT */
#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/util.h>
#include <pandakb/dh06.h>
#include <pandakb/rgb_power.h>
#include <pandakb/sv_power.h>

LOG_MODULE_REGISTER(sv_power, CONFIG_ZMK_LOG_LEVEL);

static const struct gpio_dt_spec aux_enable =
    GPIO_DT_SPEC_GET(DT_NODELABEL(sv_aux_control), enable_gpios);
static bool aux_cut_requested;

int sv_power_prepare_sleep(void) {
    if (!gpio_is_ready_dt(&aux_enable)) {
        return -ENODEV;
    }

#if IS_ENABLED(CONFIG_PANDAKB_RGB_POWER)
    int ret = sv_rgb_prepare_sleep();
    if (ret < 0) {
        return ret;
    }
#endif
#if IS_ENABLED(CONFIG_PANDAKB_DH06)
    return sm_dh06_prepare_sleep(DEVICE_DT_GET(DT_CHOSEN(zephyr_display)));
#else
    return 0;
#endif
}

int sv_power_cut_aux(void) {
    /* The boot-time GPIO hog has already configured this pin as an output. */
    aux_cut_requested = true;
    return gpio_pin_set_dt(&aux_enable, 0);
}

void sv_power_abort_sleep(void) {
    if (aux_cut_requested) {
        int ret = gpio_pin_set_dt(&aux_enable, 1);
        if (ret < 0) {
            LOG_ERR("Failed to restore 3V3_AUX (%d)", ret);
            return;
        }
        aux_cut_requested = false;
        k_msleep(10);
    }

#if IS_ENABLED(CONFIG_PANDAKB_DH06)
    sm_dh06_abort_sleep(DEVICE_DT_GET(DT_CHOSEN(zephyr_display)));
#endif
#if IS_ENABLED(CONFIG_PANDAKB_RGB_POWER)
    sv_rgb_abort_sleep();
#endif
}
