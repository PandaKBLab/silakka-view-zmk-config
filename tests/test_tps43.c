/* SPDX-License-Identifier: MIT
 * Fault-inject the production driver, not a copy of its release policy.
 */
#define SV_TPS43_TEST
#include "../drivers/tps43/tps43.c"

static struct device bus = {.name = "mock-i2c"};
static struct tps43_drv_data data;
static struct tps43_config config;
static struct device pad = {.name = "TPS43", .data = &data, .config = &config};

static void fixture(void) {
    memset(&data, 0, sizeof(data)); memset(&config, 0, sizeof(config));
    memset(mock_frame, 0, sizeof(mock_frame));
    mock_touch_ret = mock_setup_ret = 0; mock_rdy = 0; mock_system_info = 0; mock_irq = GPIO_INT_DISABLE;
    mock_left = mock_right = mock_touch = false; mock_event_count = 0;
    mock_right_release_failures = 0;
    mock_left_release_failures = mock_left_press_failures = 0;
    mock_bus_recoveries = mock_reset_pulses = mock_force_reads = 0; mock_now = 0;
    config.i2c_bus.bus = &bus; config.i2c_bus.addr = 0x74;
    config.rdy_gpio.port = &bus; config.rdy_gpio.pin = 31;
    config.rst_gpio.port = &bus; config.rst_gpio.pin = 14;
    config.single_tap = config.press_and_hold = config.two_finger_tap = config.scroll = true;
    config.sensitivity = config.scroll_sensitivity = config.zoom_sensitivity = 100;
    data.dev = &pad; data.initialized = data.device_ready = true;
    k_sem_init(&data.lock, 1, 1);
    k_work_init(&data.work, tps43_work_handler);
    k_work_init_delayable(&data.watchdog, tps43_watchdog_handler);
    tps43_queue.started = true;
}
static void frame(unsigned fingers, unsigned single, unsigned multi) {
    memset(mock_frame, 0, sizeof(mock_frame));
    mock_frame[0] = single; mock_frame[1] = multi; mock_frame[4] = fingers;
}
static void run(void) {
    data.work.pending = false;
    tps43_work_handler(&data.work);
    assert(data.lock.count == 1);
}
static void drag(void) {
    frame(1, 0, 0); run();
    assert(mock_touch && !mock_left);
    mock_now += 550;
    frame(1, TPS43_PRESS_AND_HOLD, 0); run();
    assert(mock_left && mock_touch && data.drag_active);
}
static void tick(void) {
    assert(data.watchdog.scheduled);
    mock_now += data.watchdog.delay; data.watchdog.scheduled = false;
    tps43_watchdog_handler(&data.watchdog.work);
    assert(data.work.pending); run();
}
static void released(void) {
    assert(!mock_left && !mock_right && !mock_touch && !data.drag_active && !data.release_pending);
}
static size_t event_count(unsigned code, bool relative) {
    size_t count = 0;
    for (size_t i = 0; i < mock_event_count; i++) {
        if (mock_events[i].code == code && mock_events[i].relative == relative) count++;
    }
    return count;
}

static void test_pointer_gestures(void) {
    fixture();
    config.tap_distance = 25;

    /* A stationary finger must wake activity without pressing a host mouse button. */
    frame(1, 0, 0); run();
    assert(mock_touch && !mock_left && !mock_right);
    frame(0, 0, 0); run(); released();

    /* The chip can report a stale hold bit or a tap after a fast, out-and-back swipe. */
    frame(1, TPS43_PRESS_AND_HOLD, 0); mock_frame[6] = 16; run();
    assert(mock_touch && !mock_left);
    frame(1, TPS43_PRESS_AND_HOLD, 0); mock_frame[5] = 0xff; mock_frame[6] = 0xf0; run();
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_REL_X, true) == 2);
    assert(event_count(INPUT_BTN_0, false) == 0);

    frame(1, 0, 0); run();
    mock_now += 1000;
    frame(1, TPS43_PRESS_AND_HOLD, 0); mock_frame[8] = 40; run();
    frame(0, 0, 0); run(); released();
    assert(event_count(INPUT_REL_Y, true) == 1);
    assert(event_count(INPUT_BTN_0, false) == 0);

    frame(1, TPS43_SINGLE_TAP, 0); run();
    assert(!mock_left && event_count(INPUT_BTN_0, false) == 0);
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 2);
    frame(1, 0, 0); mock_frame[6] = 40; run();
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 2);

    frame(2, 0, TPS43_SCROLL); mock_frame[6] = 10; mock_frame[8] = 1; run();
    frame(2, 0, TPS43_SCROLL); mock_frame[6] = 1; mock_frame[8] = 10; run();
    assert(event_count(INPUT_REL_HWHEEL, true) == 2);
    assert(event_count(INPUT_REL_WHEEL, true) == 0);
    frame(1, 0, 0); mock_frame[8] = 40; run();
    assert(event_count(INPUT_REL_Y, true) == 1);
    frame(0, TPS43_SINGLE_TAP, TPS43_TWO_FINGER_TAP); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 2);
    assert(event_count(INPUT_BTN_1, false) == 0);

    frame(2, 0, 0); run();
    frame(0, 0, TPS43_TWO_FINGER_TAP); run(); released();
    assert(event_count(INPUT_BTN_1, false) == 2);

    mock_now += TPS43_TAP_DEBOUNCE_MS;
    frame(1, 0, 0); run();
    mock_left_release_failures = 2;
    frame(0, TPS43_SINGLE_TAP, 0); run();
    assert(mock_left && data.release_pending);
    frame(1, 0, 0); mock_frame[6] = 40; tick();
    assert(!mock_left && !data.release_pending && data.hold_inhibited);
    assert(event_count(INPUT_REL_X, true) == 3);
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 4);

    frame(2, 0, 0); run();
    mock_right_release_failures = 2;
    frame(0, 0, TPS43_TWO_FINGER_TAP); run();
    assert(mock_right && data.release_pending);
    tick(); released();
    assert(event_count(INPUT_BTN_1, false) == 4);
}

static void test_hold_drag(void) {
    fixture();
    drag();
    frame(1, 0, 0); mock_frame[6] = 40; run();
    assert(mock_left && event_count(INPUT_REL_X, true) == 1);
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 2); /* one drag, no extra click */
    frame(1, 0, 0); mock_frame[6] = 40; run();
    assert(!mock_left && event_count(INPUT_REL_X, true) == 2);
    frame(0, 0, 0); run(); released();

    fixture();
    drag();
    frame(2, 0, 0); run();
    assert(!mock_left);
    frame(1, TPS43_PRESS_AND_HOLD, 0); mock_frame[6] = 10; run();
    assert(!mock_left && event_count(INPUT_REL_X, true) == 0);
    frame(0, 0, TPS43_TWO_FINGER_TAP); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 2 && event_count(INPUT_BTN_1, false) == 0);
}

static void test_slow_scroll_preserves_small_deltas(void) {
    fixture();
    config.scroll_sensitivity = 60;
    for (int i = 0; i < 5; i++) {
        frame(2, 0, TPS43_SCROLL); mock_frame[8] = 1; run();
    }
    assert(event_count(INPUT_REL_WHEEL, true) == 3);
    frame(2, 0, TPS43_SCROLL); mock_frame[8] = 1; run();
    assert(data.scroll_remainder == 60);
    frame(0, 0, 0); run(); released();
    assert(data.scroll_remainder == 0);
    frame(2, 0, TPS43_SCROLL); mock_frame[7] = 0xff; mock_frame[8] = 0xff; run();
    assert(event_count(INPUT_REL_WHEEL, true) == 3);
    frame(2, 0, TPS43_SCROLL); mock_frame[7] = 0xff; mock_frame[8] = 0xff; run();
    assert(mock_events[mock_event_count - 1].value == -1);
}

static void test_single_tap_debounce(void) {
    fixture();
    frame(1, 0, 0); run();
    mock_now += 40;
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 2);

    mock_now += 5;
    frame(1, 0, 0); run();
    mock_now += 8;
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 2);

    /* A second distinct tap is still reported, even with a fast re-contact. */
    frame(1, 0, 0); run();
    mock_now += 35;
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 4);

    mock_now += TPS43_TAP_DEBOUNCE_MS;
    frame(1, 0, 0); run();
    mock_now += 8;
    frame(0, TPS43_SINGLE_TAP, 0); run(); released();
    assert(event_count(INPUT_BTN_0, false) == 6);

    mock_now += 5;
    drag();
    frame(1, 0, 0); mock_frame[6] = 40; run();
    assert(mock_left && event_count(INPUT_REL_X, true) == 1);
    frame(0, 0, 0); run(); released();
}

int main(void) {
    test_single_tap_debounce();
    test_slow_scroll_preserves_small_deltas();
    test_pointer_gestures();
    test_hold_drag();
    fixture(); drag();
    frame(0, TPS43_PRESS_AND_HOLD, 0); run(); released();
    assert(!data.watchdog.scheduled); /* stale hold bit cannot latch left */

    fixture(); drag();
    frame(1, 0, 0); mock_now += 60000; run();
    assert(mock_left && data.watchdog.delay == TPS43_VERIFY_MS); /* stationary drag */
    frame(0, 0, 0); tick(); released(); /* missing final RDY edge */
    assert(mock_force_reads > 0);

    fixture(); drag(); frame(2, 0, TPS43_SCROLL);
    mock_frame[6] = 30; mock_frame[8] = 5; run();
    assert(!mock_left && data.touching);
    assert(mock_events[mock_event_count-1].relative &&
           mock_events[mock_event_count-1].code == INPUT_REL_HWHEEL);

    fixture(); drag(); mock_left_release_failures = 2; frame(0, 0, 0); run();
    assert(mock_left && data.drag_active && data.release_pending);
    tick(); assert(data.release_pending && mock_left);
    tick(); released(); /* input queue congestion must not forget pending UP */

    fixture(); drag(); mock_touch_ret = -EIO; run(); released();
    assert(data.io_errors == 1 && data.hold_inhibited && data.watchdog.scheduled);
    mock_touch_ret = 0; frame(1, TPS43_PRESS_AND_HOLD, 0); tick();
    assert(!mock_left && data.hold_inhibited); /* no surprise re-drag after error */
    frame(0, 0, 0); run(); assert(!data.hold_inhibited); drag();

    fixture(); drag(); mock_touch_ret = -ETIMEDOUT;
    run(); run(); run(); released();
    assert(data.io_errors == TPS43_ERROR_LIMIT);
    mock_touch_ret = 0; tick();
    assert(mock_bus_recoveries == 1 && mock_reset_pulses == 1);
    assert(data.device_ready && data.io_errors == 0 && mock_irq == GPIO_INT_EDGE_TO_ACTIVE);
    frame(0, 0, 0); run(); released(); drag(); /* resume without rebooting keyboard */

    fixture(); drag(); mock_touch_ret = -EIO; run(); run(); run();
    mock_setup_ret = -ENXIO; tick();
    assert(!data.device_ready && data.recovery_attempts == 1);
    assert(data.watchdog.delay == 500);
    int recoveries = mock_bus_recoveries;
    run(); assert(mock_bus_recoveries == recoveries); /* obey backoff */
    tick(); assert(data.recovery_attempts == 2 && data.watchdog.delay == 1000);
    tick(); assert(data.recovery_attempts == 3 && data.watchdog.delay == 2000);
    tick(); assert(data.recovery_attempts == 4 && data.watchdog.delay == 4000);
    tick(); assert(data.recovery_attempts == 4 && data.watchdog.delay == 4000);
    mock_setup_ret = mock_touch_ret = 0; tick();
    assert(data.device_ready && !data.io_errors && !data.recovery_attempts);
    frame(0, 0, 0); run(); released();

    fixture(); drag(); frame(1, TPS43_PRESS_AND_HOLD, 0);
    mock_frame[2] = TPS43_SHOW_RESET; run(); released();
    assert(!data.device_ready); mock_frame[2] = 0; tick();
    assert(data.device_ready && mock_bus_recoveries == 1);

    fixture(); frame(1, 0, 0); run();
    frame(1, TPS43_PRESS_AND_HOLD, 0); mock_left_press_failures = 1; run();
    released(); assert(data.hold_inhibited);

    fixture(); config.enable_power_management = true; drag();
    assert(tps43_set_sleep(&pad, true) == 0); released();
    assert(data.suspended && !data.watchdog.scheduled);
    assert(tps43_set_sleep(&pad, false) == 0);
    assert(!data.suspended && data.watchdog.scheduled);

    fixture(); data.initialized = false; mock_work_initialized = mock_sem_initialized = false;
    assert(tps43_init(&pad) == 0);
    assert(!data.initialized && data.startup.pending && mock_now == 0);
    assert(mock_irq == GPIO_INT_DISABLE);
    data.startup.handler(&data.startup);
    assert(data.initialized && data.work.pending && tps43_queue_started);
    assert(mock_irq == GPIO_INT_EDGE_TO_ACTIVE);

    /* Silakka has no reset line. A missing pad must not block boot or arm RDY. */
    fixture(); data.initialized = false;
    config.rst_gpio.port = NULL;
    mock_setup_ret = -ENXIO;
    assert(tps43_init(&pad) == 0);
    assert(data.startup.pending && mock_now == 0);
    data.startup.handler(&data.startup);
    assert(!data.initialized && !data.work.pending && !data.watchdog.scheduled);
    assert(mock_irq == GPIO_INT_DISABLE && mock_reset_pulses == 0);

    fixture(); drag(); mock_touch_ret = -EIO;
    config.rst_gpio.port = NULL;
    run(); run(); run(); released();
    mock_touch_ret = 0; tick();
    assert(data.device_ready && mock_bus_recoveries == 1 && mock_reset_pulses == 0);
    puts("PASS: TPS43 contact wakes without mouse-down, lift/stale flags, missed IRQ, intentional hold-drag, swipes/taps/scroll without unintended drag, queue failures, NACK/timeout, reset/backoff, asynchronous startup and absent/unwired reset");
    return 0;
}
