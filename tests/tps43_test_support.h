/* SPDX-License-Identifier: MIT
 * Minimal host-side Zephyr mocks; tests include the actual vendored driver.
 */
#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <math.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define __maybe_unused __attribute__((unused))
#define BIT(n) (1u << (n))
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define CONTAINER_OF(p,t,m) ((t *)((char *)(p) - offsetof(t,m)))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define CLAMP(x,a,b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
#define LOG_MODULE_REGISTER(...)
#define LOG_DBG(...) do {} while (0)
#define LOG_INF(...) do {} while (0)
#define LOG_WRN(...) do {} while (0)
#define LOG_ERR(...) do {} while (0)
#define DT_INST_FOREACH_STATUS_OKAY(fn)
#define BUILD_ASSERT(c,...) _Static_assert(c, "build assertion")
#define K_MSEC(n) ((int64_t)(n))
#define K_FOREVER (-1)
#define K_NO_WAIT 0
#define K_PRIO_PREEMPT(n) (n)
#define K_THREAD_STACK_DEFINE(n,s) static unsigned char n[s]
#define K_THREAD_STACK_SIZEOF(n) sizeof(n)
#define GPIO_INT_DISABLE 0
#define GPIO_INT_EDGE_TO_ACTIVE 1
#define GPIO_INPUT 2
#define GPIO_OUTPUT_INACTIVE 3
#define INPUT_BTN_0 0x110
#define INPUT_BTN_1 0x111
#define INPUT_BTN_TOUCH 0x14a
#define INPUT_EV_DEVICE 0xef
#define INPUT_BTN_WEST 0x134
#define INPUT_BTN_EAST 0x135
#define INPUT_BTN_NORTH 0x133
#define INPUT_BTN_SOUTH 0x130
#define INPUT_REL_X 0
#define INPUT_REL_Y 1
#define INPUT_REL_HWHEEL 6
#define INPUT_REL_WHEEL 8
#define INPUT_REL_MISC 9
typedef int atomic_t;
static inline int atomic_get(const atomic_t *value) { return *value; }
static inline void atomic_set(atomic_t *value, int next) { *value = next; }
struct device { const char *name; void *data; const void *config; };
struct i2c_dt_spec { const struct device *bus; uint16_t addr; };
struct gpio_dt_spec { const struct device *port; unsigned pin; unsigned dt_flags; };
struct gpio_callback { unsigned pins; };
struct k_sem { int count; };
struct k_work { void (*handler)(struct k_work *); bool pending; };
struct k_work_delayable { struct k_work work; int64_t delay; bool scheduled; };
struct k_work_q { bool started; };
static int64_t mock_now;
static int mock_rdy, mock_touch_ret, mock_setup_ret, mock_bus_recoveries;
static int mock_reset_pulses, mock_irq, mock_left_release_failures, mock_left_press_failures;
static int mock_force_reads;
static bool mock_left, mock_right, mock_touch, mock_work_initialized, mock_sem_initialized;
static int mock_right_release_failures;
static uint8_t mock_frame[9], mock_system_info;
struct mock_event { unsigned code; int value; bool relative; };
static struct mock_event mock_events[256];
static size_t mock_event_count;
static inline int64_t k_uptime_get(void) { return mock_now; }
static inline void k_sleep(int64_t delay) { assert(delay >= 0); mock_now += delay; }
static inline void k_sem_init(struct k_sem *s, unsigned initial, unsigned max) {
    (void)max; s->count = (int)initial; mock_sem_initialized = true;
}
static inline int k_sem_take(struct k_sem *s, int64_t timeout) {
    (void)timeout; if (!s->count) return -EAGAIN; s->count--; return 0;
}
static inline void k_sem_give(struct k_sem *s) { assert(s->count == 0); s->count++; }
static inline void k_work_init(struct k_work *w, void (*fn)(struct k_work *)) {
    w->handler = fn; w->pending = false; mock_work_initialized = true;
}
static inline void k_work_init_delayable(struct k_work_delayable *w, void (*fn)(struct k_work *)) {
    k_work_init(&w->work, fn); w->scheduled = false;
}
static inline struct k_work_delayable *k_work_delayable_from_work(struct k_work *w) {
    return CONTAINER_OF(w, struct k_work_delayable, work);
}
static inline void k_work_queue_init(struct k_work_q *q) { q->started = false; }
static inline void k_work_queue_start(struct k_work_q *q, void *stack, size_t size,
                                     int priority, const void *cfg) {
    (void)stack; (void)size; (void)priority; (void)cfg; q->started = true;
}
static inline int k_work_submit_to_queue(struct k_work_q *q, struct k_work *w) {
    assert(q->started && w->handler); w->pending = true; return 1;
}
static inline int k_work_reschedule_for_queue(struct k_work_q *q,
                                             struct k_work_delayable *w, int64_t delay) {
    assert(q->started && w->work.handler && delay >= 0);
    w->delay = delay; w->scheduled = true; return 1;
}
static inline int k_work_cancel_delayable(struct k_work_delayable *w) {
    w->scheduled = false; return 0;
}
static inline bool device_is_ready(const struct device *d) { return d != NULL; }
static inline bool i2c_is_ready_dt(const struct i2c_dt_spec *s) {
    return device_is_ready(s->bus);
}
static inline int gpio_pin_get_dt(const struct gpio_dt_spec *s) { (void)s; return mock_rdy; }
static inline int gpio_pin_configure_dt(const struct gpio_dt_spec *s, int flags) {
    (void)s; (void)flags; return 0;
}
static inline int gpio_pin_set_dt(const struct gpio_dt_spec *s, int value) {
    (void)s; if (!value) { mock_reset_pulses++; mock_system_info = 1; } return 0;
}
static inline int gpio_pin_interrupt_configure_dt(const struct gpio_dt_spec *s, int flags) {
    (void)s;
    if (flags == GPIO_INT_EDGE_TO_ACTIVE) assert(mock_work_initialized && mock_sem_initialized);
    mock_irq = flags; return 0;
}
static inline void gpio_init_callback(struct gpio_callback *cb,
    void (*fn)(const struct device *, struct gpio_callback *, uint32_t), unsigned pins) {
    (void)fn; cb->pins = pins;
}
static inline int gpio_add_callback(const struct device *d, struct gpio_callback *cb) {
    (void)d; (void)cb; return 0;
}
static inline int gpio_remove_callback(const struct device *d, struct gpio_callback *cb) {
    (void)d; (void)cb; return 0;
}
static inline void sys_put_be16(uint16_t val, uint8_t *buf) {
    buf[0] = val >> 8; buf[1] = val & 255;
}
static inline int i2c_write_read_dt(const struct i2c_dt_spec *s, const void *out,
                                    size_t out_len, void *in, size_t in_len) {
    (void)s; assert(out_len == 2);
    const uint8_t *p = out; unsigned reg = (p[0] << 8) | p[1];
    if (reg == 0x000d) {
        assert(in_len == sizeof(mock_frame));
        if (mock_touch_ret) return mock_touch_ret;
        memcpy(in, mock_frame, in_len); return 0;
    }
    if (reg == 0x0432) mock_force_reads++;
    if (mock_setup_ret) return mock_setup_ret;
    memset(in, 0, in_len);
    if (reg == 0x000f && in_len) ((uint8_t *)in)[0] = mock_system_info;
    return 0;
}
static inline int i2c_write_dt(const struct i2c_dt_spec *s, const void *out, size_t len) {
    (void)s; const uint8_t *p = out; assert(len >= 2);
    unsigned reg = (p[0] << 8) | p[1];
    if (reg == 0xeeee) return -EIO; /* protocol's expected NACK */
    if (mock_setup_ret) return mock_setup_ret;
    if (reg == 0x0431 && len > 2 && (p[2] & 0x80)) mock_system_info = 0;
    return 0;
}
static inline int i2c_recover_bus(const struct device *d) {
    (void)d; mock_bus_recoveries++; return 0;
}
static inline int input_report(const struct device *d, uint8_t type, uint16_t code,
                               int32_t value, bool sync, int64_t timeout) {
    (void)d; (void)timeout;
    assert(type == INPUT_EV_DEVICE && code == 0 && !sync);
    mock_touch = value;
    return 0;
}
static inline int input_report_key(const struct device *d, unsigned code, int value,
                                    bool sync, int64_t timeout) {
    (void)d; (void)sync; (void)timeout;
    if (code == INPUT_BTN_0 && !value && mock_left_release_failures) {
        mock_left_release_failures--; return -EAGAIN;
    }
    if (code == INPUT_BTN_1 && !value && mock_right_release_failures) {
        mock_right_release_failures--; return -EAGAIN;
    }
    if (code == INPUT_BTN_0 && value && mock_left_press_failures) {
        mock_left_press_failures--; return -EAGAIN;
    }
    assert(mock_event_count < ARRAY_SIZE(mock_events));
    mock_events[mock_event_count++] = (struct mock_event){code, value, false};
    /* The pinned ZMK input listener also maps touchscreen touch to mouse button 0. */
    if (code == INPUT_BTN_0 || code == INPUT_BTN_TOUCH) mock_left = value;
    if (code == INPUT_BTN_1) mock_right = value;
    return 0;
}
static inline int input_report_rel(const struct device *d, unsigned code, int value,
                                    bool sync, int64_t timeout) {
    (void)d; (void)sync; (void)timeout;
    assert(mock_event_count < ARRAY_SIZE(mock_events));
    mock_events[mock_event_count++] = (struct mock_event){code, value, true};
    return 0;
}
