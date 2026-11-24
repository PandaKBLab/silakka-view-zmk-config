/* SPDX-License-Identifier: MIT
 * Silakka-specific startup and pin configuration. Gesture handling and
 * communication recovery adapted from PandaKBLab/sofle-mod-zmk-config
 * at 461ce032 (beekeeb/zmk_driver_azoteq@52fcfe5).
 * Driver license: LICENSES/azoteq-tps43-MIT.txt.
 */
#ifdef SV_TPS43_TEST
#include "../../tests/tps43_test_support.h"
#else
#include <stdint.h>
#define DT_DRV_COMPAT azoteq_tps43

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/byteorder.h>
#include <zephyr/input/input.h>
#include <zephyr/dt-bindings/input/input-event-codes.h>
#include <zephyr/logging/log.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>
#endif

#include "tps43.h"

LOG_MODULE_REGISTER(tps43, CONFIG_INPUT_LOG_LEVEL);

/* Recovery sleeps must never stall the keyboard/Bluetooth system workqueue. */
K_THREAD_STACK_DEFINE(tps43_stack, 2048);
static struct k_work_q tps43_queue;
static bool tps43_queue_started;

#define TPS43_VERIFY_MS 40
#define TPS43_RETRY_MS 20
#define TPS43_ERROR_LIMIT 3
#define TPS43_INPUT_TIMEOUT K_MSEC(20)
#define TPS43_DEFAULT_TAP_DISTANCE 25
#define TPS43_TAP_DEBOUNCE_MS 20
#define TPS43_INPUT_CONTACT 0

static int tps43_recover(const struct device *dev);
static int tps43_release_buttons(const struct device *dev);

static void tps43_watchdog_handler(struct k_work *work) {
    struct k_work_delayable *dw = k_work_delayable_from_work(work);
    struct tps43_drv_data *data = CONTAINER_OF(dw, struct tps43_drv_data, watchdog);
    if (atomic_get(&data->initialized) && !data->suspended) {
        k_work_submit_to_queue(&tps43_queue, &data->work);
    }
}

/* All input state is changed on tps43_queue, under data->lock. */
static int tps43_mouse_button(const struct device *dev, uint16_t code, bool pressed) {
    struct tps43_drv_data *data = dev->data;
    bool *state = code == INPUT_BTN_0 ? &data->drag_active : &data->right_pressed;
    if (*state == pressed) return 0;
    int ret = input_report_key(dev, code, pressed, true, TPS43_INPUT_TIMEOUT);
    if (ret == 0) *state = pressed;
    return ret;
}

static int tps43_click(const struct device *dev, uint16_t code) {
    int ret = tps43_mouse_button(dev, code, true);
    return ret == 0 ? tps43_mouse_button(dev, code, false) : ret;
}

/* ZMK maps INPUT_BTN_TOUCH to left click. Use a device event so contact
 * counts as activity without changing the mouse report or its button state.
 */
static int tps43_report_contact(const struct device *dev, bool touching) {
    return input_report(dev, INPUT_EV_DEVICE, TPS43_INPUT_CONTACT, touching, false,
                        TPS43_INPUT_TIMEOUT);
}

static int tps43_release_buttons(const struct device *dev) {
    struct tps43_drv_data *data = dev->data;
    int ret = tps43_mouse_button(dev, INPUT_BTN_0, false);
    int right_ret = tps43_mouse_button(dev, INPUT_BTN_1, false);
    if (ret == 0) ret = right_ret;
    if (data->touching) {
        int touch_ret = tps43_report_contact(dev, false);
        if (touch_ret == 0) data->touching = false;
        if (ret == 0) ret = touch_ret;
    }
    /* Retry a failed release; never forget a button still visible to the host. */
    data->release_pending = ret != 0;
    return ret;
}

static void tps43_schedule_next(const struct device *dev) {
    struct tps43_drv_data *data = dev->data;
    const struct tps43_config *config = dev->config;
    int64_t wait = 0;
    if (data->suspended) {
        k_work_cancel_delayable(&data->watchdog);
        return;
    }
    if (data->release_pending || data->io_errors || !data->device_ready) {
        wait = MAX(TPS43_RETRY_MS, data->recovery_not_before - k_uptime_get());
    } else if (data->touching || data->drag_active || data->hold_inhibited) {
        /* Verify contact even if the final RDY edge was missed. Idle has no polling. */
        wait = TPS43_VERIFY_MS;
    } else if (config->rdy_gpio.port && gpio_pin_get_dt(&config->rdy_gpio) > 0) {
        /* Drain a level that stayed active while the previous work was running. */
        wait = 8;
    }
    if (wait) {
        k_work_reschedule_for_queue(&tps43_queue, &data->watchdog, K_MSEC(wait));
    } else {
        k_work_cancel_delayable(&data->watchdog);
    }
}

/**
 * @brief Ends communication window with trackpad
 *
 * After each read of trackpad registers, it is necessary to end the communication window
 * by writing the special address 0xEEEE, which causes a NACK from the device.
 * This is a mandatory step according to the IQS5xx protocol.
 *
 * @param dev Pointer to trackpad device
 */
static void tps43_end_communication_window(const struct device *dev) {
    const struct tps43_config *config = dev->config;
    uint8_t end_buf[2];

    sys_put_be16(TPS43_REG_END_COMM_WINDOW, end_buf);

    int ret = i2c_write_dt(&config->i2c_bus, end_buf, sizeof(end_buf));
    if (ret != 0 && ret != -EIO) {
        LOG_INF("End communication window write returned: %d (NACK expected)", ret);
    }
}

/**
 * @brief Reads a sequence of trackpad registers
 *
 * Performs reading of multiple bytes from sequential trackpad registers,
 * starting from the specified address. Used for reading related registers,
 * such as gesture events (GESTURE_EVENTS_0 and GESTURE_EVENTS_1).
 *
 * @param dev Pointer to trackpad device
 * @param reg Starting register address (16-bit)
 * @param val Pointer to buffer for data
 * @param len Number of bytes to read
 * @return 0 on success, negative error code on failure
 */
static int read_sequence_registers(const struct device *dev, uint16_t reg, void *val, size_t len) {
    const struct tps43_config *config = dev->config;
    uint8_t addr_buf[2];
    addr_buf[0] = (uint8_t)((reg >> 8) & 0xFF);
    addr_buf[1] = (uint8_t)(reg & 0xFF);

    return i2c_write_read_dt(&config->i2c_bus, addr_buf, 2, val, len);
}

/**
 * @brief Reads a 16-bit trackpad register via I2C
 *
 * Performs reading of a 16-bit value from the specified trackpad register.
 * Data is interpreted as big-endian (MSB first).
 *
 * @param dev Pointer to trackpad device
 * @param reg Register address (16-bit)
 * @param val Pointer to variable to store the read value
 * @return 0 on success, negative error code on failure
 */
/**
 * @brief Writes a 16-bit value to trackpad register via I2C
 *
 * Performs writing of a 16-bit value to the specified trackpad register.
 * Data is transmitted as big-endian (MSB first).
 *
 * @param dev Pointer to trackpad device
 * @param reg Register address (16-bit)
 * @param val Value to write (16-bit)
 * @return 0 on success, negative error code on failure
 */
static __maybe_unused int tps43_i2c_write_reg16(const struct device *dev, uint16_t reg,
                                                uint16_t val)
{
    const struct tps43_config *config = dev->config;
    // forms 4-byte register address: (MSB, LSB, MSB_VALUE, LSB_VALUE)
    uint8_t buf[4] = {reg >> 8, reg & 0xFF, val >> 8, val & 0xFF};
    int ret;

    ret = i2c_write_dt(&config->i2c_bus, buf, sizeof(buf));
    if (ret < 0) {
        LOG_ERR("Register 0x%04x write error: %d", reg, ret);
        return ret;
    }

    return 0;
}

/**
 * @brief Reads an 8-bit trackpad register via I2C
 *
 * Performs reading of an 8-bit value from the specified trackpad register.
 * Used for reading most configuration and status registers.
 *
 * @param dev Pointer to trackpad device
 * @param reg Register address (16-bit)
 * @param val Pointer to variable to store the read value
 * @param with_err Flag to log error or expected behavior
 * @return 0 on success, negative error code on failure
 */
static int tps43_i2c_read_reg8_w_err(const struct device *dev, uint16_t reg, uint8_t *val, bool with_err)
{
    const struct tps43_config *config = dev->config;
    // forms 2-byte register address: (MSB, LSB)
    uint8_t reg_buf[2] = {reg >> 8, reg & 0xFF};
    int ret;

    ret = i2c_write_read_dt(&config->i2c_bus, reg_buf, sizeof(reg_buf), val, 1);
    if (ret != 0) {
        if (!with_err) {
            LOG_INF("Expected completion of register 0x%04x read: %d", reg, ret);
        } else {
            LOG_ERR("Register 0x%04x read error: %d", reg, ret);
        }
        return ret;
    }
    return ret;
}

static inline int tps43_i2c_read_reg8(const struct device *dev, uint16_t reg, uint8_t *val)
{
    return tps43_i2c_read_reg8_w_err(dev, reg, val, true);
}

/**
 * @brief Writes an 8-bit value to trackpad register via I2C
 *
 * Performs writing of an 8-bit value to the specified trackpad register.
 * Used for writing configuration and control registers.
 *
 * @param dev Pointer to trackpad device
 * @param reg Register address (16-bit)
 * @param val Value to write (8-bit)
 * @return 0 on success, negative error code on failure
 */
static int tps43_i2c_write_reg8(const struct device *dev, uint16_t reg, uint8_t val)
{
    const struct tps43_config *config = dev->config;
    uint8_t buf[3] = {reg >> 8, reg & 0xFF, val};
    int ret;

    ret = i2c_write_dt(&config->i2c_bus, buf, sizeof(buf));
    if (ret < 0) {
        LOG_ERR("Register 0x%04x write error: %d", reg, ret);
        return ret;
    }

    return 0;
}

/**
 * @brief Callback handler for RDY pin interrupt from trackpad
 *
 * Called when the RDY (Ready) pin state of the trackpad changes,
 * signaling that new data is available for reading.
 * Schedules execution of work handler to read the data.
 *
 * @param dev Pointer to trackpad device
 * @param cb Pointer to GPIO callback structure
 * @param pins Mask of pins that triggered the interrupt
 */
static void tps43_rdy_callback(const struct device *dev, struct gpio_callback *cb, uint32_t pins) {
    struct tps43_drv_data *data = CONTAINER_OF(cb, struct tps43_drv_data, rdy_cb);

    if (atomic_get(&data->initialized) && !data->suspended) {
        k_work_submit_to_queue(&tps43_queue, &data->work);
    }
}


/** Force communication start with the trackpad.  See datasheet 8.8.2 */
static void tps43_force_communication(const struct device *dev) {
    // Do a bogus read where we don't care about a possible NACK
    uint8_t control_reg = 0;
    tps43_i2c_read_reg8_w_err(dev, TPS43_REG_SYSTEM_CONTROL_1, &control_reg, false);
}

/**
 * @brief Internal function to put trackpad into suspend/resume mode
 *
 * Controls the SYSTEM_CONTROL_1 register (0x0432), setting or clearing the SUSPEND bit.
 * In suspend mode, the trackpad enters a low power consumption state and does not process
 * touches until wake-up.
 *
 * @param dev Pointer to trackpad device
 * @param suspend true - enter suspend, false - exit suspend
 * @param lock_held true if semaphore is already held (for internal use)
 * @return 0 on success, negative error code on failure
 */
static int tps43_set_suspend_internal(const struct device *dev, bool suspend, bool lock_held) {
    struct tps43_drv_data *drv_data = dev->data;
    const struct tps43_config *config = dev->config;
    int ret = 0;

    // If power management is disabled, or device is already in the desired state, do nothing
    if (drv_data->suspended == suspend || !config->enable_power_management) {
        return 0;
    }

    // Acquire semaphore if not already held
    if (!lock_held) {
        if (k_sem_take(&drv_data->lock, K_MSEC(100)) != 0) {
            LOG_WRN("Failed to acquire semaphore for suspend/resume");
            return -EBUSY;
        }
    }

    if (suspend) {
        drv_data->hold_inhibited = true;
        ret = tps43_release_buttons(dev);
        if (ret != 0) {
            tps43_schedule_next(dev);
            if (!lock_held) {
                k_sem_give(&drv_data->lock);
            }
            return ret;
        }
        k_work_cancel_delayable(&drv_data->watchdog);
    }

    // Disable RDY interrupts when entering suspend (before any I2C operations)
    // This prevents race condition when RDY fires between suspend attempt and flag setting
    if (suspend && config->rdy_gpio.port != NULL) {
        ret = gpio_pin_interrupt_configure_dt(&config->rdy_gpio, GPIO_INT_DISABLE);
        if (ret == 0) {
            LOG_INF("RDY interrupts disabled before suspend");
        }
    }

    uint8_t control_reg = 0;

    // When exiting suspend, first transaction will return NACK (section 7.3.1)
    if (drv_data->suspended && !suspend) {
        tps43_force_communication(dev);
        k_sleep(K_MSEC(1)); // need at least 200uS before 2nd read
        LOG_INF("I2C Wake: device awakened from suspend");

        // After wake-up, read register again
        ret = tps43_i2c_read_reg8(dev, TPS43_REG_SYSTEM_CONTROL_1, &control_reg);

    } else if (!drv_data->suspended) {
        tps43_force_communication(dev);

        // Read current value
        ret = tps43_i2c_read_reg8(dev, TPS43_REG_SYSTEM_CONTROL_1, &control_reg);
    }

    if (suspend) {
        control_reg |= TPS43_SUSPEND;
        LOG_INF("Entering suspend (low power consumption)");
    } else {
        control_reg &= ~TPS43_SUSPEND;
        LOG_INF("Exiting suspend");
    }

    ret = tps43_i2c_write_reg8(dev, TPS43_REG_SYSTEM_CONTROL_1, control_reg);
    if (ret != 0) {
        if (ret == -EIO && suspend) {
            LOG_INF("Failed to write suspend, device already in suspend");
            drv_data->suspended = true;
            ret = 0;
            goto done;
        }
        LOG_ERR("SYSTEM_CONTROL_1 write error: %d", ret);
        goto done;
    }

    drv_data->suspended = suspend;

done:
    if (!suspend) k_work_reschedule_for_queue(&tps43_queue, &drv_data->watchdog, K_NO_WAIT);
    // Enable RDY interrupts after resume
    if (!suspend && config->rdy_gpio.port != NULL) {
        ret = gpio_pin_interrupt_configure_dt(&config->rdy_gpio, GPIO_INT_EDGE_TO_ACTIVE);
        if (ret == 0) {
            LOG_INF("RDY interrupts enabled");
        }
    }
    tps43_end_communication_window(dev);
    if (!lock_held) {
        k_sem_give(&drv_data->lock);
    }
    return ret;
}

/** Common swipe handling for 1 and 3 finger variants */
static void tps43_handle_swipe(const struct device *dev, uint8_t num_fingers, int16_t rel_x, int16_t rel_y) {
    const struct tps43_config *config = dev->config;
    struct tps43_drv_data *drv_data = dev->data;

    bool enabled = false;

    if (num_fingers == 3) {
        if (config->swipes || config->three_finger_swipe) {
            enabled = true;
        }
    }

    if (num_fingers == 1) {
        if (config->swipes) {
            enabled = true;
        }
    }

    if (!enabled) {
        return;
    }

    // Three-finger swipe is derived from raw movement deltas on every report while
    // 3 fingers are down, rather than a single hardware-gated gesture event like the
    // 1-finger swipe. Throttle it so one continuous swipe motion doesn't fire repeatedly.
    if (num_fingers == 3 && config->three_finger_swipe_throttle_ms > 0) {
        int64_t now = k_uptime_get();
        if ((now - drv_data->last_three_finger_swipe_ms) < config->three_finger_swipe_throttle_ms) {
            return;
        }
        drv_data->last_three_finger_swipe_ms = now;
    }

    if (rel_x < 0) {
        LOG_INF("%d-finger swipe left - INPUT_BTN_WEST", num_fingers);
        input_report_key(dev, INPUT_BTN_WEST, 1, true, K_FOREVER);
        input_report_key(dev, INPUT_BTN_WEST, 0, true, K_FOREVER);
    }
    if (rel_x > 0) {
        LOG_INF("%d-finger swipe right - INPUT_BTN_EAST", num_fingers);
        input_report_key(dev, INPUT_BTN_EAST, 1, true, K_FOREVER);
        input_report_key(dev, INPUT_BTN_EAST, 0, true, K_FOREVER);
    }
    if (rel_y < 0) {
        LOG_INF("%d-finger swipe up - INPUT_BTN_NORTH", num_fingers);
        input_report_key(dev, INPUT_BTN_NORTH, 1, true, K_FOREVER);
        input_report_key(dev, INPUT_BTN_NORTH, 0, true, K_FOREVER);
    }
    if (rel_y > 0) {
        LOG_INF("%d-finger swipe down - INPUT_BTN_SOUTH", num_fingers);
        input_report_key(dev, INPUT_BTN_SOUTH, 1, true, K_FOREVER);
        input_report_key(dev, INPUT_BTN_SOUTH, 0, true, K_FOREVER);
    }
}

/**
 * @brief Main work handler for processing trackpad events
 *
 * Executed when receiving an interrupt from the trackpad (RDY pin).
 * Reads and processes gesture events, cursor movement and scrolling,
 * converting them into input events for the ZMK system.
 * Also manages trackpad wake-up from suspend mode when activity is detected.
 *
 * Protected by semaphore to prevent interruption by other I2C operations,
 * which ensures smooth cursor movement without interruptions.
 *
 * @param work Pointer to work structure
 */
static void tps43_work_handler(struct k_work *work) {
    struct tps43_drv_data *drv_data = CONTAINER_OF(work, struct tps43_drv_data, work);
    const struct device *dev = drv_data->dev;
    const struct tps43_config *config = dev->config;
    int ret;

    if (!atomic_get(&drv_data->initialized) || drv_data->suspended) return;
    if (k_sem_take(&drv_data->lock, TPS43_INPUT_TIMEOUT) != 0) {
        k_work_reschedule_for_queue(&tps43_queue, &drv_data->watchdog, K_MSEC(TPS43_RETRY_MS));
        return;
    }
    if (drv_data->release_pending && tps43_release_buttons(dev) != 0) goto done;
    if (!drv_data->device_ready || drv_data->io_errors >= TPS43_ERROR_LIMIT) {
        if (k_uptime_get() >= drv_data->recovery_not_before) {
            tps43_recover(dev);
        }
        goto done;
    }

    /* A quiet/event-mode pad may need its communication window opened explicitly. */
    if (!config->rdy_gpio.port || gpio_pin_get_dt(&config->rdy_gpio) <= 0) {
        tps43_force_communication(dev);
        k_sleep(K_MSEC(1)); /* IQS5xx requires >=200 us after a forced wake. */
    }
    uint8_t touch_data[(TPS43_REG_REL_Y + 2) - TPS43_REG_GESTURE_EVENTS_0];
    ret = read_sequence_registers(dev, TPS43_REG_GESTURE_EVENTS_0, touch_data, sizeof(touch_data));
    if (ret < 0) {
        LOG_WRN("Touch read failed: %d; releasing pointer buttons", ret);
        if (drv_data->io_errors < TPS43_ERROR_LIMIT) drv_data->io_errors++;
        drv_data->hold_inhibited = true;
        tps43_release_buttons(dev);
        goto done;
    }
    drv_data->io_errors = 0;
    if (touch_data[2] & TPS43_SHOW_RESET) {
        /* The controller rebooted: do not interpret its stale gesture registers. */
        drv_data->hold_inhibited = true;
        tps43_release_buttons(dev);
        drv_data->device_ready = false;
        goto done;
    }

    const uint8_t gestures_events[2] = {touch_data[0], touch_data[1]};
    uint8_t num_fingers = touch_data[4];
    int16_t rel_x = (int16_t)((touch_data[5] << 8) | touch_data[6]);
    int16_t rel_y = (int16_t)((touch_data[7] << 8) | touch_data[8]);
    const unsigned tap_limit = config->tap_distance < 0
                                   ? TPS43_DEFAULT_TAP_DISTANCE
                                   : (unsigned)config->tap_distance;
    /* A swipe remains a swipe even if the finger returns to where it started. */
    if (drv_data->tap_motion <= tap_limit) {
        drv_data->tap_motion += abs(rel_x) + abs(rel_y);
    }

    const int64_t now = k_uptime_get();
    if (num_fingers == 0) {
        const bool can_tap = !drv_data->hold_inhibited && !drv_data->gesture_dragged &&
                             drv_data->tap_motion <= tap_limit &&
                             drv_data->scroll_axis == TPS43_SCROLL_NONE;
        const uint8_t gesture_fingers = drv_data->gesture_fingers;
        drv_data->gesture_fingers = 0;
        drv_data->gesture_dragged = false;
        drv_data->tap_motion = 0;
        drv_data->scroll_axis = TPS43_SCROLL_NONE;
        drv_data->scroll_remainder = 0;
        if (tps43_release_buttons(dev) != 0) goto done;
        drv_data->hold_inhibited = false;

        /* A brief re-contact immediately after a tap is likely contact bounce. */
        const bool tap_bounced = drv_data->contact_started_at < drv_data->tap_debounce_until &&
                                 now - drv_data->contact_started_at < TPS43_TAP_DEBOUNCE_MS;
        if (can_tap && !tap_bounced && gesture_fingers == 1 && config->single_tap &&
            (gestures_events[0] & TPS43_SINGLE_TAP)) {
            if (tps43_click(dev, INPUT_BTN_0) != 0) goto input_error;
            drv_data->tap_debounce_until = now + TPS43_TAP_DEBOUNCE_MS;
        }
        if (can_tap && gesture_fingers == 2 && config->two_finger_tap &&
            (gestures_events[1] & TPS43_TWO_FINGER_TAP) && tps43_click(dev, INPUT_BTN_1) != 0) {
            goto input_error;
        }
        goto done;
    }

    /* After a read failure or reset, wait for a clean lift before accepting gestures. */
    if (drv_data->hold_inhibited) goto done;
    const bool single_contact_continued = drv_data->gesture_fingers == 1 && num_fingers == 1;
    if (drv_data->gesture_fingers == 0) drv_data->contact_started_at = now;
    if (num_fingers > drv_data->gesture_fingers) drv_data->gesture_fingers = num_fingers;
    if (!drv_data->touching) {
        ret = tps43_report_contact(dev, true);
        if (ret != 0) goto input_error;
        drv_data->touching = true;
    }
    if (num_fingers != 1 && tps43_mouse_button(dev, INPUT_BTN_0, false) != 0) goto input_error;
    /* The controller times the hold. A swipe or multi-finger contact cannot arm a drag. */
    if (config->press_and_hold && single_contact_continued && !drv_data->gesture_dragged &&
        drv_data->tap_motion <= tap_limit && (gestures_events[0] & TPS43_PRESS_AND_HOLD)) {
        if (tps43_mouse_button(dev, INPUT_BTN_0, true) != 0) goto input_error;
        drv_data->gesture_dragged = true;
    }

    if ((config->swipes || config->three_finger_swipe) &&
        ((gestures_events[0] & (TPS43_SWIPE_UP | TPS43_SWIPE_DOWN |
                               TPS43_SWIPE_LEFT | TPS43_SWIPE_RIGHT)) ||
         (num_fingers == 3 && (rel_x || rel_y)))) {
        tps43_handle_swipe(dev, num_fingers, rel_x, rel_y);
    }

    if (rel_x == 0 && rel_y == 0) goto done;
    if (config->scroll && num_fingers == 2 && (gestures_events[1] & TPS43_SCROLL)) {
        if (drv_data->scroll_axis == TPS43_SCROLL_NONE) {
            drv_data->scroll_axis = abs(rel_x) > abs(rel_y) ? TPS43_SCROLL_HORIZONTAL
                                                           : TPS43_SCROLL_VERTICAL;
        }
        const bool horizontal = drv_data->scroll_axis == TPS43_SCROLL_HORIZONTAL;
        const bool invert = horizontal ? config->invert_scroll_x : config->invert_scroll_y;
        int32_t delta = horizontal ? rel_x : rel_y;
        if (invert) delta = -delta;
        int32_t scaled = delta * config->scroll_sensitivity + drv_data->scroll_remainder;
        int32_t wheel = scaled / 100;
        drv_data->scroll_remainder = scaled % 100;
        if (wheel) {
            ret = input_report_rel(dev, horizontal ? INPUT_REL_HWHEEL : INPUT_REL_WHEEL,
                                   CLAMP(wheel, INT16_MIN, INT16_MAX), true, TPS43_INPUT_TIMEOUT);
            if (ret != 0) goto input_error;
        }
    } else if (config->zoom && (gestures_events[1] & TPS43_ZOOM)) {
        int32_t zoom_delta = (int32_t)rel_x * config->zoom_sensitivity / 100;
        ret = input_report_rel(dev, INPUT_REL_MISC, CLAMP(zoom_delta, INT16_MIN, INT16_MAX),
                               true, TPS43_INPUT_TIMEOUT);
        if (ret != 0) goto input_error;
    } else if (drv_data->gesture_fingers == 1) {
        int32_t x = (int32_t)rel_x * config->sensitivity / 100;
        int32_t y = (int32_t)rel_y * config->sensitivity / 100;
        if (x) {
            ret = input_report_rel(dev, INPUT_REL_X, CLAMP(x, INT16_MIN, INT16_MAX),
                                   y == 0, TPS43_INPUT_TIMEOUT);
            if (ret != 0) goto input_error;
        }
        if (y) {
            ret = input_report_rel(dev, INPUT_REL_Y, CLAMP(y, INT16_MIN, INT16_MAX),
                                   true, TPS43_INPUT_TIMEOUT);
            if (ret != 0) goto input_error;
        }
    }
    goto done;

input_error:
    drv_data->hold_inhibited = true;
    tps43_release_buttons(dev);
done:
    tps43_end_communication_window(dev);
    tps43_schedule_next(dev);
    k_sem_give(&drv_data->lock);
}

/**
 * @brief Configures trackpad system registers for operation
 *
 * Sets up trackpad registers to track touch events, gestures and movement.
 * Enables necessary gestures (single tap, press and hold, scroll, two finger tap),
 * configures axis inversion and sets setup complete flag.
 *
 * @param dev Pointer to trackpad device
 * @return 0 on success, negative error code on failure
 */
static int tps43_configure_device(const struct device *dev) {

    const struct tps43_config *config = dev->config;
    int ret;

    // write to TPS43_REG_SYSTEM_CONFIG_1 events to track
    uint8_t events_to_track = TPS43_TP_EVENT | TPS43_EVENT_MODE;

    // Gestures (single_tap, press_and_hold, scroll, two_finger_tap)
    if (config->single_tap || config->press_and_hold ||
        config->scroll || config->two_finger_tap) {
        events_to_track |= TPS43_GESTURE_EVENT;
    }

    // Touch events for absolute coordinates
    events_to_track |= TPS43_TOUCH_EVENT;

    ret = tps43_i2c_write_reg8(dev, TPS43_REG_SYSTEM_CONFIG_1, events_to_track);
    if (ret != 0) {
        LOG_WRN("Events to track write error: %d", ret);
        return ret;
    }
    LOG_INF("Events configured: 0x%02X", events_to_track);

    // axis configuration
    uint8_t xy_config = 0;
    xy_config |= config->invert_x ? TPS43_FLIP_X : 0;
    xy_config |= config->invert_y ? TPS43_FLIP_Y : 0;
    xy_config |= config->switch_xy ? TPS43_SWITCH_XY_AXIS : 0;
    ret = tps43_i2c_write_reg8(dev, TPS43_REG_XY_CONFIG_0, xy_config);
    if (ret != 0) {
        LOG_WRN("XY configuration write error: %d", ret);
        return ret;
    }

    // enable single gestures at hardware level
    if (config->single_tap || config->press_and_hold || config->swipes || config->three_finger_swipe) {
        uint8_t single_gestures = 0;
        single_gestures |= config->single_tap ? TPS43_SINGLE_TAP : 0;
        single_gestures |= config->press_and_hold ? TPS43_PRESS_AND_HOLD : 0;
        single_gestures |= config->swipes ? TPS43_SWIPE_UP : 0;
        single_gestures |= config->swipes ? TPS43_SWIPE_DOWN : 0;
        single_gestures |= config->swipes ? TPS43_SWIPE_LEFT : 0;
        single_gestures |= config->swipes ? TPS43_SWIPE_RIGHT : 0;

        ret = tps43_i2c_write_reg8(dev, TPS43_REG_SINGLE_FINGER_GESTURES, single_gestures);
        if (ret != 0) {
            LOG_WRN("Single gestures configuration error: %d", ret);
            return ret;
        }
        LOG_INF("Single gestures enabled: 0x%02X", single_gestures);
    }

    // enable multi-gestures
    if (config->two_finger_tap || config->scroll || config->zoom) {
        uint8_t multi_gestures = 0;
        multi_gestures |= config->two_finger_tap ? TPS43_TWO_FINGER_TAP : 0;
        multi_gestures |= config->scroll ? TPS43_SCROLL : 0;
        multi_gestures |= config->zoom ? TPS43_ZOOM : 0;

        ret = tps43_i2c_write_reg8(dev, TPS43_REG_MULTI_FINGER_GESTURES, multi_gestures);
        if (ret != 0) {
            LOG_WRN("Multi-gesture configuration error: %d", ret);
            return ret;
        }
        LOG_INF("Multi-gestures enabled: 0x%02X", multi_gestures);
    }

    // filter configuration
    ret = tps43_i2c_write_reg8(dev, TPS43_REG_FILTER_SETTINGS, config->filter_settings);
    if (ret != 0) {
        LOG_WRN("Filter settings write error: %d", ret);
        return ret;
    }
    LOG_INF("Filter settings set: 0x%02X", config->filter_settings);

    // dynamic filter configuration (only if set in DT)
    if (config->filter_dynamic_bottom != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_XY_DYNAMIC_FILTER_BOTTOM,
                                   (uint8_t)config->filter_dynamic_bottom);
        if (ret != 0) {
            LOG_WRN("Dynamic filter bottom write error: %d", ret);
            return ret;
        }
        LOG_INF("Dynamic filter bottom set: 0x%02X", (uint8_t)config->filter_dynamic_bottom);
    }

    if (config->filter_dynamic_lower != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_XY_DYNAMIC_FILTER_LOWER,
                                   (uint8_t)config->filter_dynamic_lower);
        if (ret != 0) {
            LOG_WRN("Dynamic filter lower write error: %d", ret);
            return ret;
        }
        LOG_INF("Dynamic filter lower set: 0x%02X", (uint8_t)config->filter_dynamic_lower);
    }

    if (config->filter_dynamic_upper != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_XY_DYNAMIC_FILTER_UPPER,
                                    (uint16_t)config->filter_dynamic_upper);
        if (ret != 0) {
            LOG_WRN("Dynamic filter upper write error: %d", ret);
            return ret;
        }
        LOG_INF("Dynamic filter upper set: 0x%04X", (uint16_t)config->filter_dynamic_upper);
    }

    // resolution configuration (only if set in DT)
    if (config->x_resolution != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_X_RESOLUTION,
                                    (uint16_t)config->x_resolution);
        if (ret != 0) {
            LOG_WRN("X resolution write error: %d", ret);
            return ret;
        }
        LOG_INF("X resolution set: %d", (uint16_t)config->x_resolution);
    }

    if (config->y_resolution != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_Y_RESOLUTION,
                                    (uint16_t)config->y_resolution);
        if (ret != 0) {
            LOG_WRN("Y resolution write error: %d", ret);
            return ret;
        }
        LOG_INF("Y resolution set: %d", (uint16_t)config->y_resolution);
    }

    // swipe configuration (only if set in DT)
    if (config->swipe_initial_distance != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_SWIPE_INITIAL_DISTANCE,
                                    (uint16_t)config->swipe_initial_distance);
        if (ret != 0) {
            LOG_WRN("Swipe distance write error: %d", ret);
            return ret;
        }
        LOG_INF("Swipe initial distance set: %u px", (uint16_t)config->swipe_initial_distance);
    }

    if (config->swipe_initial_time != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_SWIPE_INITIAL_TIME,
                                    (uint16_t)config->swipe_initial_time);
        if (ret != 0) {
            LOG_WRN("Swipe time write error: %d", ret);
            return ret;
        }
        LOG_INF("Swipe initial time set: %u ms", (uint16_t)config->swipe_initial_time);
    }

    if (config->swipe_angle != -1) {
        double angle_rad = config->swipe_angle * 3.141592653589793 / 180.0;
        uint8_t reg_val = (uint8_t)(64.0 * tan(angle_rad));
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_SWIPE_ANGLE, reg_val);
        if (ret != 0) {
            LOG_WRN("Swipe angle write error: %d", ret);
            return ret;
        }
        LOG_INF("Swipe angle set: %d deg (reg: 0x%02X)", config->swipe_angle, reg_val);
    }

    if (config->swipe_consecutive_distance != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_SWIPE_CONSECUTIVE_DISTANCE,
                                    (uint16_t)config->swipe_consecutive_distance);
        if (ret != 0) {
            LOG_WRN("Swipe consecutive distance write error: %d", ret);
            return ret;
        }
        LOG_INF("Swipe consecutive distance set: %u px", (uint16_t)config->swipe_consecutive_distance);
    }

    if (config->swipe_consecutive_time != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_SWIPE_CONSECUTIVE_TIME,
                                    (uint16_t)config->swipe_consecutive_time);
        if (ret != 0) {
            LOG_WRN("Swipe consecutive time write error: %d", ret);
            return ret;
        }
        LOG_INF("Swipe consecutive time set: %u ms", (uint16_t)config->swipe_consecutive_time);
    }

    // scroll configuration (only if set in DT)
    if (config->scroll_initial_distance != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_SCROLL_INITIAL_DISTANCE,
                                    (uint16_t)config->scroll_initial_distance);
        if (ret != 0) {
            LOG_WRN("Scroll initial distance write error: %d", ret);
            return ret;
        }
        LOG_INF("Scroll initial distance set: %u px", (uint16_t)config->scroll_initial_distance);
    }

    if (config->scroll_angle != -1) {
        double angle_rad = config->scroll_angle * 3.141592653589793 / 180.0;
        uint8_t reg_val = (uint8_t)(64.0 * tan(angle_rad));
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_SCROLL_ANGLE, reg_val);
        if (ret != 0) {
            LOG_WRN("Scroll angle write error: %d", ret);
            return ret;
        }
        LOG_INF("Scroll angle set: %d deg (reg: 0x%02X)", config->scroll_angle, reg_val);
    }

    // zoom configuration (only if set in DT)
    if (config->zoom_initial_distance != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_ZOOM_INITIAL_DISTANCE,
                                    (uint16_t)config->zoom_initial_distance);
        if (ret != 0) {
            LOG_WRN("Zoom initial distance write error: %d", ret);
            return ret;
        }
        LOG_INF("Zoom initial distance set: %u px", (uint16_t)config->zoom_initial_distance);
    }

    if (config->zoom_consecutive_distance != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_ZOOM_CONSECUTIVE_DISTANCE,
                                    (uint16_t)config->zoom_consecutive_distance);
        if (ret != 0) {
            LOG_WRN("Zoom consecutive distance write error: %d", ret);
            return ret;
        }
        LOG_INF("Zoom consecutive distance set: %u px", (uint16_t)config->zoom_consecutive_distance);
    }

    // tap/hold configuration (only if set in DT)
    if (config->tap_time != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_TAP_TIME,
                                    (uint16_t)config->tap_time);
        if (ret != 0) {
            LOG_WRN("Tap time write error: %d", ret);
            return ret;
        }
        LOG_INF("Tap time set: %u ms", (uint16_t)config->tap_time);
    }

    if (config->tap_distance != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_TAP_DISTANCE,
                                    (uint16_t)config->tap_distance);
        if (ret != 0) {
            LOG_WRN("Tap distance write error: %d", ret);
            return ret;
        }
        LOG_INF("Tap distance set: %u px", (uint16_t)config->tap_distance);
    }

    if (config->hold_time != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_HOLD_TIME,
                                    (uint16_t)config->hold_time);
        if (ret != 0) {
            LOG_WRN("Hold time write error: %d", ret);
            return ret;
        }
        LOG_INF("Hold time set: %u ms", (uint16_t)config->hold_time);
    }

    // ATI configuration (only if set in DT)
    if (config->ati_target != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_ATI_TARGET,
                                    (uint16_t)config->ati_target);
        if (ret != 0) {
            LOG_WRN("ATI target write error: %d", ret);
            return ret;
        }
        LOG_INF("ATI target set: %u", (uint16_t)config->ati_target);
    }

    if (config->ref_drift_limit != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_REF_DRIFT_LIMIT,
                                   (uint8_t)config->ref_drift_limit);
        if (ret != 0) {
            LOG_WRN("Ref drift limit write error: %d", ret);
            return ret;
        }
        LOG_INF("Ref drift limit set: %u", (uint8_t)config->ref_drift_limit);
    }

    if (config->reati_lower_limit != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_REATI_LOWER_LIMIT,
                                   (uint8_t)config->reati_lower_limit);
        if (ret != 0) {
            LOG_WRN("REATI lower limit write error: %d", ret);
            return ret;
        }
        LOG_INF("REATI lower limit set: %u", (uint8_t)config->reati_lower_limit);
    }

    if (config->reati_upper_limit != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_REATI_UPPER_LIMIT,
                                   (uint8_t)config->reati_upper_limit);
        if (ret != 0) {
            LOG_WRN("REATI upper limit write error: %d", ret);
            return ret;
        }
        LOG_INF("REATI upper limit set: %u", (uint8_t)config->reati_upper_limit);
    }

    if (config->max_count_limit != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_MAX_COUNT_LIMIT,
                                    (uint16_t)config->max_count_limit);
        if (ret != 0) {
            LOG_WRN("Max count limit write error: %d", ret);
            return ret;
        }
        LOG_INF("Max count limit set: %u", (uint16_t)config->max_count_limit);
    }

    if (config->ati_retry_time != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_ATI_RETRY_TIME,
                                   (uint8_t)config->ati_retry_time);
        if (ret != 0) {
            LOG_WRN("ATI retry time write error: %d", ret);
            return ret;
        }
        LOG_INF("ATI retry time set: %u s", (uint8_t)config->ati_retry_time);
    }

    // Report rate configuration (only if set in DT)
    if (config->report_rate_active != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_REPORT_RATE_ACTIVE,
                                    (uint16_t)config->report_rate_active);
        if (ret != 0) {
            LOG_WRN("Report rate active write error: %d", ret);
            return ret;
        }
        LOG_INF("Report rate active set: %u ms", (uint16_t)config->report_rate_active);
    }

    if (config->report_rate_idle_touch != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_REPORT_RATE_IDLE_TOUCH,
                                    (uint16_t)config->report_rate_idle_touch);
        if (ret != 0) {
            LOG_WRN("Report rate idle touch write error: %d", ret);
            return ret;
        }
        LOG_INF("Report rate idle touch set: %u ms", (uint16_t)config->report_rate_idle_touch);
    }

    if (config->report_rate_idle != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_REPORT_RATE_IDLE,
                                    (uint16_t)config->report_rate_idle);
        if (ret != 0) {
            LOG_WRN("Report rate idle write error: %d", ret);
            return ret;
        }
        LOG_INF("Report rate idle set: %u ms", (uint16_t)config->report_rate_idle);
    }

    if (config->report_rate_lp1 != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_REPORT_RATE_LP1,
                                    (uint16_t)config->report_rate_lp1);
        if (ret != 0) {
            LOG_WRN("Report rate LP1 write error: %d", ret);
            return ret;
        }
        LOG_INF("Report rate LP1 set: %u ms", (uint16_t)config->report_rate_lp1);
    }

    if (config->report_rate_lp2 != -1) {
        ret = tps43_i2c_write_reg16(dev, TPS43_REG_REPORT_RATE_LP2,
                                    (uint16_t)config->report_rate_lp2);
        if (ret != 0) {
            LOG_WRN("Report rate LP2 write error: %d", ret);
            return ret;
        }
        LOG_INF("Report rate LP2 set: %u ms", (uint16_t)config->report_rate_lp2);
    }

    // Timeout configuration (only if set in DT)
    if (config->timeout_active != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_TIMEOUT_ACTIVE,
                                   (uint8_t)config->timeout_active);
        if (ret != 0) {
            LOG_WRN("Timeout active write error: %d", ret);
            return ret;
        }
        LOG_INF("Timeout active set: %u s", (uint8_t)config->timeout_active);
    }

    if (config->timeout_idle_touch != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_TIMEOUT_IDLE_TOUCH,
                                   (uint8_t)config->timeout_idle_touch);
        if (ret != 0) {
            LOG_WRN("Timeout idle touch write error: %d", ret);
            return ret;
        }
        LOG_INF("Timeout idle touch set: %u s", (uint8_t)config->timeout_idle_touch);
    }

    if (config->timeout_idle != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_TIMEOUT_IDLE,
                                   (uint8_t)config->timeout_idle);
        if (ret != 0) {
            LOG_WRN("Timeout idle write error: %d", ret);
            return ret;
        }
        LOG_INF("Timeout idle set: %u s", (uint8_t)config->timeout_idle);
    }

    if (config->timeout_lp1 != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_TIMEOUT_LP1,
                                   (uint8_t)config->timeout_lp1);
        if (ret != 0) {
            LOG_WRN("Timeout LP1 write error: %d", ret);
            return ret;
        }
        LOG_INF("Timeout LP1 set: %u s", (uint8_t)config->timeout_lp1);
    }

    if (config->ref_update_time != -1) {
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_REF_UPDATE_TIME,
                                   (uint8_t)config->ref_update_time);
        if (ret != 0) {
            LOG_WRN("Ref update time write error: %d", ret);
            return ret;
        }
        LOG_INF("Ref update time set: %u s", (uint8_t)config->ref_update_time);
    }

    // set configuration complete flag
    ret = tps43_i2c_write_reg8(dev, TPS43_REG_SYSTEM_CONFIG_0, TPS43_SETUP_COMPLETE | TPS43_WDT_ENABLE | TPS43_REATI);
    if (ret != 0) {
        LOG_WRN("Setup complete flag write error: %d", ret);
        return ret;
    }

    return 0;
}

/**
 * @brief Checks device reset state and performs reconfiguration
 *
 * Waits for device readiness after reset, checks SHOW_RESET flag
 * and sends reset acknowledgment (ACK_RESET) when necessary.
 * Then performs full device configuration.
 *
 * @param dev Pointer to trackpad device
 * @return 0 on success, negative error code on failure
 */
static int check_reset_and_reconfigure(const struct device *dev) {
    int ret;
    uint8_t sys_info = 0;
    uint8_t wait_count = 0;
    const uint8_t max_wait_count = 15;

    // Wait for device readiness (the first few reads may fail until device is up)
    do {
        ret = tps43_i2c_read_reg8_w_err(dev, TPS43_REG_SYSTEM_INFO_0, &sys_info, false);
        if (ret < 0) {
            k_sleep(K_MSEC(100));
            wait_count++;
            if (wait_count >= max_wait_count) {
                LOG_DBG("No TPS43 response after %d ms", wait_count * 100);
                return -ETIMEDOUT;
            }
        }
    } while (ret < 0);

    LOG_INF("Device ready after %d ms", wait_count * 100);

    // after reset, set flag to acknowledge that reset was performed
    if (sys_info & TPS43_SHOW_RESET) {
        LOG_INF("SHOW_RESET detected, sending ACK_RESET and enable ATI");
        ret = tps43_i2c_write_reg8(dev, TPS43_REG_SYSTEM_CONTROL_0, TPS43_ACK_RESET | TPS43_AUTO_ATI);
        if (ret != 0) {
            LOG_ERR("ACK_RESET send error: %d", ret);
            return ret;
        }
        k_sleep(K_MSEC(10));
    }

    ret = tps43_configure_device(dev);
    if (ret != 0) {
        LOG_ERR("Device configuration error: %d", ret);
        return ret;
    }

    return 0;
}

/* Called on the private touchpad queue with the device lock held. */
static int tps43_recover(const struct device *dev) {
    struct tps43_drv_data *data = dev->data;
    const struct tps43_config *config = dev->config;
    data->device_ready = false;
    data->hold_inhibited = true;
    if (tps43_release_buttons(dev) != 0) return -EAGAIN;

    if (config->rdy_gpio.port) {
        gpio_pin_interrupt_configure_dt(&config->rdy_gpio, GPIO_INT_DISABLE);
    }
    /* nRF TWIM supports bus recovery; use hardware RST only where it is wired. */
    int bus_ret = i2c_recover_bus(config->i2c_bus.bus);
    if (bus_ret && bus_ret != -ENOSYS && bus_ret != -ENOTSUP) {
        LOG_WRN("I2C bus recovery returned: %d", bus_ret);
    }
    int ret = 0;
    if (config->rst_gpio.port) {
        ret = gpio_pin_set_dt(&config->rst_gpio, 0);
        if (ret == 0) {
            k_sleep(K_MSEC(10));
            ret = gpio_pin_set_dt(&config->rst_gpio, 1);
            k_sleep(K_MSEC(610));
        }
    }
    if (ret == 0) ret = check_reset_and_reconfigure(dev);
    tps43_end_communication_window(dev);
    if (config->rdy_gpio.port) {
        int irq_ret = gpio_pin_interrupt_configure_dt(&config->rdy_gpio, GPIO_INT_EDGE_TO_ACTIVE);
        if (ret == 0) ret = irq_ret;
    }
    if (ret == 0) {
        data->device_ready = true;
        data->io_errors = 0;
        data->recovery_attempts = 0;
        data->recovery_not_before = 0;
        LOG_INF("TPS43 communication recovered");
    } else {
        data->device_ready = false;
        if (data->recovery_attempts < 4) data->recovery_attempts++;
        data->recovery_not_before = k_uptime_get() + (250 << data->recovery_attempts);
        LOG_WRN("TPS43 recovery failed: %d; retry with backoff", ret);
    }
    return ret;
}

/**
 * @brief Public function to put trackpad into suspend/resume
 *
 * @param dev Pointer to trackpad device
 * @param suspend true - enter suspend, false - exit suspend
 * @return 0 on success, negative error code on failure
 */
static int tps43_set_suspend(const struct device *dev, bool suspend) {
    return tps43_set_suspend_internal(dev, suspend, false);
}

/* The full build can probe an unpopulated connector without holding boot. */
static int tps43_start(const struct device *dev) {
    struct tps43_drv_data *drv_data = dev->data;
    const struct tps43_config *config = dev->config;
    int ret;

    // GPIO reset via hardware RST
    if (config->rst_gpio.port) {
        ret = gpio_pin_configure_dt(&config->rst_gpio, GPIO_OUTPUT_INACTIVE);
        if (ret != 0) {
            LOG_ERR("RST GPIO configuration error: %d", ret);
            return ret;
        }

        gpio_pin_set_dt(&config->rst_gpio, 0);
        k_sleep(K_MSEC(10));
        gpio_pin_set_dt(&config->rst_gpio, 1);
        k_sleep(K_MSEC(610));

        LOG_INF("Hardware reset completed");
    }

    // check SHOW_RESET and configure
    ret = check_reset_and_reconfigure(dev);
    if (ret != 0) {
        if (ret != -ETIMEDOUT) {
            LOG_ERR("TPS43 startup failed: %d", ret);
        }
        return ret;
    }

    if (config->rdy_gpio.port != NULL) {
        ret = gpio_pin_configure_dt(&config->rdy_gpio, GPIO_INPUT);
        if (ret != 0) {
            LOG_ERR("RDY GPIO configuration error: %d", ret);
            return ret;
        }

        gpio_init_callback(&drv_data->rdy_cb, tps43_rdy_callback, BIT(config->rdy_gpio.pin));
        ret = gpio_add_callback(config->rdy_gpio.port, &drv_data->rdy_cb);
        if (ret != 0) {
            LOG_ERR("RDY callback add error: %d", ret);
            return ret;
        }

        ret = gpio_pin_interrupt_configure_dt(&config->rdy_gpio, GPIO_INT_EDGE_TO_ACTIVE);
        if (ret != 0) {
            gpio_remove_callback(config->rdy_gpio.port, &drv_data->rdy_cb);
            LOG_ERR("RDY interrupt configuration error: %d", ret);
            return ret;
        }
    }

    /* Run a first sample even if the initial RDY edge preceded setup. */
    drv_data->device_ready = true;
    atomic_set(&drv_data->initialized, 1);
    k_work_submit_to_queue(&tps43_queue, &drv_data->work);
    LOG_INF("TPS43 driver successfully initialized");
    return 0;
}

static void tps43_start_work(struct k_work *work) {
    struct tps43_drv_data *data = CONTAINER_OF(work, struct tps43_drv_data, startup);
    tps43_start(data->dev);
}

static int tps43_init(const struct device *dev) {
    const struct tps43_config *config = dev->config;
    struct tps43_drv_data *data = dev->data;
    if (!i2c_is_ready_dt(&config->i2c_bus)) {
        return -ENODEV;
    }

    data->dev = dev;
    k_sem_init(&data->lock, 1, 1);
    k_work_init(&data->work, tps43_work_handler);
    k_work_init(&data->startup, tps43_start_work);
    k_work_init_delayable(&data->watchdog, tps43_watchdog_handler);
    if (!tps43_queue_started) {
        k_work_queue_init(&tps43_queue);
        k_work_queue_start(&tps43_queue, tps43_stack, K_THREAD_STACK_SIZEOF(tps43_stack),
                           K_PRIO_PREEMPT(8), NULL);
        tps43_queue_started = true;
    }
    const int ret = k_work_submit_to_queue(&tps43_queue, &data->startup);
    return ret < 0 ? ret : 0;
}


#define TPS43_INIT(inst)                                                                             \
    static struct tps43_drv_data tps43_##inst##_drvdata;                                               \
                                                                                                     \
    static const struct tps43_config tps43_##inst##_config = {                                       \
        .i2c_bus = I2C_DT_SPEC_INST_GET(inst),                                                       \
        .rdy_gpio = GPIO_DT_SPEC_INST_GET_OR(inst, rdy_gpios, {0}),                                  \
        .rst_gpio = GPIO_DT_SPEC_INST_GET_OR(inst, rst_gpios, {0}),                                  \
        .single_tap = DT_INST_PROP(inst, single_tap),                                                \
        .press_and_hold = DT_INST_PROP(inst, press_and_hold),                                        \
        .two_finger_tap = DT_INST_PROP(inst, two_finger_tap),                                        \
        .scroll = DT_INST_PROP(inst, scroll),                                                        \
        .zoom = DT_INST_PROP(inst, zoom),                                                            \
        .swipes = DT_INST_PROP(inst, swipes),                                                        \
        .three_finger_swipe = DT_INST_PROP(inst, three_finger_swipe),                                \
        .three_finger_swipe_throttle_ms = DT_INST_PROP_OR(inst, three_finger_swipe_throttle_ms, 300),\
        .invert_x = DT_INST_PROP(inst, invert_x),                                                    \
        .invert_y = DT_INST_PROP(inst, invert_y),                                                    \
        .switch_xy = DT_INST_PROP(inst, switch_xy),                                                  \
        .invert_scroll_x = DT_INST_PROP(inst, invert_scroll_x),                                      \
        .invert_scroll_y = DT_INST_PROP(inst, invert_scroll_y),                                      \
        .sensitivity = DT_INST_PROP_OR(inst, sensitivity, 100),                                      \
        .scroll_sensitivity = DT_INST_PROP_OR(inst, scroll_sensitivity, 100),                        \
        .zoom_sensitivity = DT_INST_PROP_OR(inst, zoom_sensitivity, 100),                            \
        .enable_power_management = DT_INST_PROP_OR(inst, enable_power_management, true),             \
        .idle_sleep = DT_INST_PROP_OR(inst, idle_sleep, false),                                      \
        .filter_settings = DT_INST_PROP_OR(inst, filter_settings, 0x0F),                             \
        .filter_dynamic_bottom = DT_INST_PROP_OR(inst, filter_dynamic_bottom, -1),                    \
        .filter_dynamic_lower = DT_INST_PROP_OR(inst, filter_dynamic_lower, -1),                     \
        .filter_dynamic_upper = DT_INST_PROP_OR(inst, filter_dynamic_upper, -1),                     \
        .x_resolution = DT_INST_PROP_OR(inst, x_resolution, -1),                                     \
        .y_resolution = DT_INST_PROP_OR(inst, y_resolution, -1),                                     \
        .swipe_initial_distance = DT_INST_PROP_OR(inst, swipe_initial_distance, -1),                 \
        .swipe_initial_time = DT_INST_PROP_OR(inst, swipe_initial_time, -1),                         \
        .swipe_angle = DT_INST_PROP_OR(inst, swipe_angle, -1),                                       \
        .swipe_consecutive_distance = DT_INST_PROP_OR(inst, swipe_consecutive_distance, -1),         \
        .swipe_consecutive_time = DT_INST_PROP_OR(inst, swipe_consecutive_time, -1),                 \
        .scroll_initial_distance = DT_INST_PROP_OR(inst, scroll_initial_distance, -1),               \
        .scroll_angle = DT_INST_PROP_OR(inst, scroll_angle, -1),                                     \
        .zoom_initial_distance = DT_INST_PROP_OR(inst, zoom_initial_distance, -1),                   \
        .zoom_consecutive_distance = DT_INST_PROP_OR(inst, zoom_consecutive_distance, -1),           \
        .ati_target = DT_INST_PROP_OR(inst, ati_target, -1),                                         \
        .ref_drift_limit = DT_INST_PROP_OR(inst, ref_drift_limit, -1),                               \
        .reati_lower_limit = DT_INST_PROP_OR(inst, reati_lower_limit, -1),                           \
        .reati_upper_limit = DT_INST_PROP_OR(inst, reati_upper_limit, -1),                           \
        .max_count_limit = DT_INST_PROP_OR(inst, max_count_limit, -1),                               \
        .ati_retry_time = DT_INST_PROP_OR(inst, ati_retry_time, -1),                                 \
        .report_rate_active = DT_INST_PROP_OR(inst, report_rate_active, -1),                         \
        .report_rate_idle_touch = DT_INST_PROP_OR(inst, report_rate_idle_touch, -1),                 \
        .report_rate_idle = DT_INST_PROP_OR(inst, report_rate_idle, -1),                             \
        .report_rate_lp1 = DT_INST_PROP_OR(inst, report_rate_lp1, -1),                               \
        .report_rate_lp2 = DT_INST_PROP_OR(inst, report_rate_lp2, -1),                               \
        .timeout_active = DT_INST_PROP_OR(inst, timeout_active, -1),                                 \
        .timeout_idle_touch = DT_INST_PROP_OR(inst, timeout_idle_touch, -1),                         \
        .timeout_idle = DT_INST_PROP_OR(inst, timeout_idle, -1),                                     \
        .timeout_lp1 = DT_INST_PROP_OR(inst, timeout_lp1, -1),                                       \
        .ref_update_time = DT_INST_PROP_OR(inst, ref_update_time, -1),                               \
        .tap_time = DT_INST_PROP_OR(inst, tap_time, -1),                                             \
        .tap_distance = DT_INST_PROP_OR(inst, tap_distance, -1),                                     \
        .hold_time = DT_INST_PROP_OR(inst, hold_time, -1),                                           \
    };                                                                                               \
                                                                                                     \
    DEVICE_DT_INST_DEFINE(inst, tps43_init, NULL, &tps43_##inst##_drvdata, &tps43_##inst##_config,   \
                        POST_KERNEL, CONFIG_INPUT_INIT_PRIORITY, NULL);                              \
    BUILD_ASSERT(DT_INST_REG_ADDR(inst) == TPS43_I2C_ADDR, "I2C address mismatch");


DT_INST_FOREACH_STATUS_OKAY(TPS43_INIT)

/**
 * @brief Public function to manage trackpad sleep mode
 *
 * This function is used by ZMK power management system (via tps43_idle_sleeper)
 * to put trackpad into sleep mode when keyboard transitions to idle/sleep state.
 *
 * @param dev Pointer to trackpad device
 * @param sleep true - enter sleep mode, false - wake up
 * @return 0 on success, negative error code on failure
 */
int tps43_set_sleep(const struct device *dev, bool sleep) {
    if (dev == NULL) {
        return -EINVAL;
    }
    const struct tps43_drv_data *drv_data = dev->data;
    if (!device_is_ready(dev) || !atomic_get(&drv_data->initialized)) {
        return 0;
    }

    return tps43_set_suspend(dev, sleep);
}
