/* SPDX-License-Identifier: MIT
 * Serialize RGB transfers and supply switching. The AUX rail stays on.
 * RGB_OFF sends black while powered, holds DIN low, then opens Q1/Q2.
 * Queued animation frames cannot repower a strip after RGB_OFF.
 */
#define DT_DRV_COMPAT pandakb_rgb_power
#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/led_strip.h>
#include <zmk/rgb_underglow.h>

#define SV_RGB_COUNT DT_INST_PROP(0, chain_length)
struct sv_rgb_config {
    const struct device *strip;
    struct gpio_dt_spec enable;
    struct gpio_dt_spec din;
};
struct sv_rgb_data {
    struct k_mutex lock;
    bool powered;
    struct led_rgb black[SV_RGB_COUNT];
};

static int sv_update(const struct device *dev, struct led_rgb *pixels, size_t count) {
    const struct sv_rgb_config *cfg = dev->config;
    struct sv_rgb_data *data = dev->data;
    bool on = false;
    int ret = 0;
    k_mutex_lock(&data->lock, K_FOREVER);
    if (zmk_rgb_underglow_get_state(&on) < 0) {
        on = false;
    }
    if (!on) {
        if (data->powered) {
            memset(data->black, 0, sizeof(data->black));
            ret = led_strip_update_rgb(cfg->strip, data->black, SV_RGB_COUNT);
        }
        /* The synchronous SPI transfer has finished before GPIO/supply changes. */
        int din_ret = gpio_pin_set_dt(&cfg->din, 0);
        int power_ret = gpio_pin_set_dt(&cfg->enable, 0);
        data->powered = false;
        if (!ret) { ret = din_ret ? din_ret : power_ret; }
    } else {
        if (!data->powered) {
            ret = gpio_pin_set_dt(&cfg->din, 0);
            if (!ret) { ret = gpio_pin_set_dt(&cfg->enable, 1); }
            if (!ret) {
                data->powered = true;
                k_msleep(1);
            }
        }
        if (!ret) { ret = led_strip_update_rgb(cfg->strip, pixels, count); }
    }
    k_mutex_unlock(&data->lock);
    return ret;
}

static size_t sv_length(const struct device *dev) {
    ARG_UNUSED(dev);
    return SV_RGB_COUNT;
}
static const struct led_strip_driver_api sv_api = {
    .update_rgb = sv_update,
    .length = sv_length,
};
static int sv_init(const struct device *dev) {
    const struct sv_rgb_config *cfg = dev->config;
    struct sv_rgb_data *data = dev->data;
    if (!device_is_ready(cfg->strip) ||
        !gpio_is_ready_dt(&cfg->enable) || !gpio_is_ready_dt(&cfg->din)) {
        return -ENODEV;
    }
    k_mutex_init(&data->lock);
    int ret = gpio_pin_configure_dt(&cfg->enable, GPIO_OUTPUT_INACTIVE);
    if (ret) { return ret; }
    ret = gpio_pin_configure_dt(&cfg->din, GPIO_OUTPUT_INACTIVE);
    data->powered = false;
    return ret;
}
static struct sv_rgb_data sv_data;
static const struct sv_rgb_config sv_config = {
    .strip = DEVICE_DT_GET(DT_INST_PHANDLE(0, strip)),
    .enable = GPIO_DT_SPEC_INST_GET(0, enable_gpios),
    .din = GPIO_DT_SPEC_INST_GET(0, data_gpios),
};
DEVICE_DT_INST_DEFINE(0, sv_init, NULL, &sv_data, &sv_config,
                      POST_KERNEL, 95, &sv_api);
