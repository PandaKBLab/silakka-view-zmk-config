/* SPDX-License-Identifier: MIT
 * SHARP LS013B7DH06 RGB3 panel. Independent queue keeps SPI out of key scanning.
 */
#define DT_DRV_COMPAT pandakb_dh06
#include <errno.h>
#include <string.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/byteorder.h>
#include <pandakb/protocol.h>
#include <pandakb/display_frame.h>
#include <pandakb/dh06.h>
LOG_MODULE_REGISTER(sc_dh06, CONFIG_ZMK_LOG_LEVEL);

struct sc_lcd_config { struct spi_dt_spec spi; bool rotate180; };
struct sc_lcd_data {
    const struct device *dev;
    struct k_mutex lock;
    struct k_work_q queue;
    struct k_work_delayable work;
    K_KERNEL_STACK_MEMBER(stack, 2048);
    uint8_t frame[SC_LCD_FRAME_BYTES];
    uint8_t tx[SC_LCD_PACKET_BYTES];
    bool dirty[SC_LCD_HEIGHT];
    bool blanked, clear_pending, vcom, preparing_sleep;
    int64_t last_full;
    unsigned failures;
};

static void sc_lcd_work(struct k_work *work) {
    struct sc_lcd_data *d = CONTAINER_OF(k_work_delayable_from_work(work), struct sc_lcd_data, work);
    const struct sc_lcd_config *cfg = d->dev->config;
    bool phase = ((k_uptime_get() / 500) & 1) != 0;
    bool clearing = false, writing = false, all_rows = false;
    size_t n = 0;
    k_mutex_lock(&d->lock, K_FOREVER);
    if (d->preparing_sleep) {
        k_mutex_unlock(&d->lock);
        return;
    }
    if (!d->blanked && k_uptime_get() - d->last_full >= 3600000) {
        memset(d->dirty, 1, sizeof(d->dirty));
    }
    if (d->clear_pending) {
        clearing = true;
        d->clear_pending = false;
        d->tx[0] = sc_reverse8((uint8_t)(0x04 | (phase ? 0x02 : 0)));
        d->tx[1] = 0; n = 2;
    } else if (!d->blanked) {
        unsigned rows = 0;
        for (unsigned y = 0; y < SC_LCD_HEIGHT; y++) rows += d->dirty[y];
        if (rows) {
            writing = true; all_rows = rows == SC_LCD_HEIGHT;
            n = sc_pack_rows(d->tx, d->frame, d->dirty, phase);
            memset(d->dirty, 0, sizeof(d->dirty));
        }
    }
    if (!n && phase != d->vcom) {
        d->tx[0] = sc_reverse8(phase ? 0x02 : 0x00);
        d->tx[1] = 0; n = 2;
    }
    k_mutex_unlock(&d->lock);
    int rc = 0;
    if (n) {
        struct spi_buf b = {.buf = d->tx, .len = n};
        struct spi_buf_set tx = {.buffers = &b, .count = 1};
        rc = spi_write_dt(&cfg->spi, &tx);
    }
    k_mutex_lock(&d->lock, K_FOREVER);
    if (n) {
        if (rc < 0) {
            if (clearing) d->clear_pending = true;
            if (writing) memset(d->dirty, 1, sizeof(d->dirty));
            if (++d->failures == 1 || d->failures % 20 == 0)
                LOG_ERR("LCD transfer/VCOM failed: %d (%u)", rc, d->failures);
        } else {
            d->vcom = phase;
            d->failures = 0;
            if (all_rows) d->last_full = k_uptime_get();
        }
    }
    /* VCOM continues while the panel stays powered, including ordinary blanking. */
    if (!d->preparing_sleep) {
        /* A draw reschedules immediately. At rest wake only at the next
         * half-period, or retry a failed transaction after 50 ms. */
        const int64_t now = k_uptime_get();
        int delay_ms = 500 - (int)(now % 500);
        if (rc < 0) {
            delay_ms = 50;
        } else if ((clearing && !d->blanked) || (((now / 500) & 1) != d->vcom)) {
            delay_ms = 0;
        }
        k_work_schedule_for_queue(&d->queue, &d->work, K_MSEC(delay_ms));
    }
    k_mutex_unlock(&d->lock);
}

int sm_dh06_prepare_sleep(const struct device *dev) {
    if (!device_is_ready(dev)) {
        return -ENODEV;
    }

    struct sc_lcd_data *d = dev->data;
    const struct sc_lcd_config *cfg = dev->config;
    struct k_work_sync sync;
    k_mutex_lock(&d->lock, K_FOREVER);
    d->preparing_sleep = true;
    k_mutex_unlock(&d->lock);
    k_work_cancel_delayable_sync(&d->work, &sync);

    /* Sharp power-off sequence: All Clear, then at least 30 us before power falls. */
    uint8_t clear[] = {sc_reverse8(0x04), 0};
    struct spi_buf buf = {.buf = clear, .len = sizeof(clear)};
    struct spi_buf_set tx = {.buffers = &buf, .count = 1};
    int rc = spi_write_dt(&cfg->spi, &tx);
    if (rc < 0) {
        return rc;
    }
    k_busy_wait(30);
    k_mutex_lock(&d->lock, K_FOREVER);
    d->vcom = false;
    k_mutex_unlock(&d->lock);
    return 0;
}

void sm_dh06_abort_sleep(const struct device *dev) {
    if (!device_is_ready(dev)) {
        return;
    }

    struct sc_lcd_data *d = dev->data;
    k_mutex_lock(&d->lock, K_FOREVER);
    if (d->preparing_sleep) {
        d->preparing_sleep = false;
        d->clear_pending = d->blanked;
        if (!d->blanked) {
            memset(d->dirty, 1, sizeof(d->dirty));
        }
        k_work_reschedule_for_queue(&d->queue, &d->work, K_NO_WAIT);
    }
    k_mutex_unlock(&d->lock);
}

/* Caller keeps the frame and sleep flag serialized with the driver worker. */
static void sc_lcd_request_update(struct sc_lcd_data *d) {
    if (!d->preparing_sleep) {
        k_work_reschedule_for_queue(&d->queue, &d->work, K_NO_WAIT);
    }
}

static int sc_lcd_write(const struct device *dev, uint16_t x, uint16_t y,
                        const struct display_buffer_descriptor *desc, const void *buf) {
    struct sc_lcd_data *d = dev->data;
    const struct sc_lcd_config *cfg = dev->config;
    if (!buf || !desc || !desc->width || !desc->height || desc->pitch < desc->width ||
        (uint32_t)x + desc->width > SC_LCD_WIDTH || (uint32_t)y + desc->height > SC_LCD_HEIGHT)
        return -EINVAL;
    size_t needed = ((size_t)(desc->height - 1) * desc->pitch + desc->width) * 2u;
    if (desc->buf_size < needed) return -EINVAL;
    const uint8_t *pixels = buf;
    k_mutex_lock(&d->lock, K_FOREVER);
    for (unsigned dy = 0; dy < desc->height; dy++) {
        for (unsigned dx = 0; dx < desc->width; dx++) {
            uint16_t c = sys_get_le16(pixels + ((size_t)dy * desc->pitch + dx) * 2u);
            sc_lcd_write_pixel(d->frame, d->dirty, x + dx, y + dy, c, cfg->rotate180);
        }
    }
    sc_lcd_request_update(d);
    k_mutex_unlock(&d->lock);
    return 0;
}

int sm_dh06_write_indexed(const struct device *dev,const uint8_t *pixels,size_t len) {
    if(!dev || !pixels || len!=SC_LCD_WIDTH*SC_LCD_HEIGHT) return -EINVAL;
    struct sc_lcd_data *d=dev->data;
    const struct sc_lcd_config *cfg=dev->config;
    bool changed=false;
    k_mutex_lock(&d->lock,K_FOREVER);
    for(unsigned y=0;y<SC_LCD_HEIGHT;y++) {
        uint8_t row[SC_LCD_ROW_BYTES];
        sc_lcd_make_indexed_row(row, pixels, y, cfg->rotate180);
        if(memcmp(row,d->frame+y*SC_LCD_ROW_BYTES,sizeof(row))) {
            memcpy(d->frame+y*SC_LCD_ROW_BYTES,row,sizeof(row));
            d->dirty[y]=true;changed=true;
        }
    }
    if (changed) {
        sc_lcd_request_update(d);
    }
    k_mutex_unlock(&d->lock);
    return 0;
}

static int sc_lcd_blank(const struct device *dev) {
    struct sc_lcd_data *d = dev->data;
    k_mutex_lock(&d->lock, K_FOREVER);
    d->blanked = true; d->clear_pending = true;
    sc_lcd_request_update(d);
    k_mutex_unlock(&d->lock);
    return 0;
}
static int sc_lcd_unblank(const struct device *dev) {
    struct sc_lcd_data *d = dev->data;
    k_mutex_lock(&d->lock, K_FOREVER);
    d->blanked = false;
    memset(d->dirty, 1, sizeof(d->dirty));
    sc_lcd_request_update(d);
    k_mutex_unlock(&d->lock);
    return 0;
}
static void sc_lcd_caps(const struct device *dev, struct display_capabilities *caps) {
    ARG_UNUSED(dev); memset(caps, 0, sizeof(*caps));
    caps->x_resolution = SC_LCD_WIDTH; caps->y_resolution = SC_LCD_HEIGHT;
    caps->supported_pixel_formats = PIXEL_FORMAT_RGB_565;
    caps->current_pixel_format = PIXEL_FORMAT_RGB_565;
    caps->current_orientation = DISPLAY_ORIENTATION_NORMAL;
}
static int sc_lcd_format(const struct device *dev, enum display_pixel_format fmt) {
    ARG_UNUSED(dev); return fmt == PIXEL_FORMAT_RGB_565 ? 0 : -ENOTSUP;
}
static int sc_lcd_orientation(const struct device *dev, enum display_orientation orientation) {
    ARG_UNUSED(dev); return orientation == DISPLAY_ORIENTATION_NORMAL ? 0 : -ENOTSUP;
}
static int sc_lcd_init(const struct device *dev) {
    const struct sc_lcd_config *cfg = dev->config;
    struct sc_lcd_data *d = dev->data;
    if (!spi_is_ready_dt(&cfg->spi)) return -ENODEV;
    d->dev = dev; k_mutex_init(&d->lock);
    memset(d->frame, 0xff, sizeof(d->frame));
    d->blanked = true; d->clear_pending = true;
    d->last_full = k_uptime_get();
    k_msleep(10);
    k_work_queue_start(&d->queue, d->stack, K_KERNEL_STACK_SIZEOF(d->stack), 7, NULL);
    k_work_init_delayable(&d->work, sc_lcd_work);
    k_work_schedule_for_queue(&d->queue, &d->work, K_NO_WAIT);
    return 0;
}
static DEVICE_API(display, sc_lcd_api) = {
    .write = sc_lcd_write, .blanking_on = sc_lcd_blank, .blanking_off = sc_lcd_unblank,
    .get_capabilities = sc_lcd_caps, .set_pixel_format = sc_lcd_format,
    .set_orientation = sc_lcd_orientation,
};
#define SC_LCD_DEFINE(n) \
    BUILD_ASSERT(DT_INST_PROP(n, width) == SC_LCD_WIDTH && DT_INST_PROP(n, height) == SC_LCD_HEIGHT); \
    static const struct sc_lcd_config sc_lcd_config_##n = { \
        .spi = SPI_DT_SPEC_INST_GET(n, SPI_WORD_SET(8) | SPI_TRANSFER_MSB | SPI_CS_ACTIVE_HIGH, 3), \
        .rotate180 = DT_INST_PROP(n, mount_rotation) == 180, \
    }; \
    static struct sc_lcd_data sc_lcd_data_##n; \
    DEVICE_DT_INST_DEFINE(n, sc_lcd_init, NULL, &sc_lcd_data_##n, &sc_lcd_config_##n, \
                          POST_KERNEL, CONFIG_DISPLAY_INIT_PRIORITY, &sc_lcd_api);
DT_INST_FOREACH_STATUS_OKAY(SC_LCD_DEFINE)
