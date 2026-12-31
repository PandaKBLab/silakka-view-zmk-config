/* SPDX-License-Identifier: MIT */
#include <zephyr/devicetree.h>
#include <zephyr/devicetree/gpio.h>
#include <zephyr/sys/util.h>
#include <pandakb/theme.h>
#include <pandakb/factory.h>
#include <dt-bindings/zmk/bt.h>
#include <dt-bindings/zmk/outputs.h>
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
#include <zmk/ble.h>
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_USB) && IS_ENABLED(CONFIG_ZMK_BLE),
             "USB priority requires both wired HID and Bluetooth fallback");
BUILD_ASSERT(ZMK_BLE_PROFILE_COUNT == 5, "Five host profiles in addition to the left half");
#endif

#include <dt-bindings/zmk/keys.h>
#define TEST_COMBO DT_PATH(combos, matrix_test)
#define TEST_KEY(i) BIT64(DT_PROP_BY_IDX(TEST_COMBO, key_positions, i))
BUILD_ASSERT(DT_PROP_LEN(TEST_COMBO, key_positions) == 4 &&
             (TEST_KEY(0) | TEST_KEY(1) | TEST_KEY(2) | TEST_KEY(3)) == SV_FACTORY_CHORD &&
             DT_PROP(TEST_COMBO, require_prior_idle_ms) == 100 && DT_PROP(TEST_COMBO, slow_release) &&
             DT_PROP(TEST_COMBO, timeout_ms) == SV_FACTORY_MS,
             "The production chord must release all four switches before entry");
BUILD_ASSERT(DT_SAME_NODE(DT_PHANDLE_BY_IDX(TEST_COMBO, bindings, 0), DT_NODELABEL(sv_matrix_test)),
             "Bind the test to Esc + Space + Enter + Backspace");
/* Check the actual compiled bindings, including both parameters of BT_SEL. */
#define SV_BASE DT_PATH(keymap, base)
#define SV_ADJUST DT_PATH(keymap, adjust)
#define SV_BINDING(node, pos, label) \
    DT_SAME_NODE(DT_PHANDLE_BY_IDX(node, bindings, pos), DT_NODELABEL(label))
#define SV_ARG(node, pos, cell) DT_PHA_BY_IDX(node, bindings, pos, cell)
BUILD_ASSERT(!DT_NODE_EXISTS(DT_PATH(conditional_layers, adjust)),
             "Do not let the old tri-layer rule cancel direct MO(3)");
BUILD_ASSERT(SV_BINDING(SV_BASE, 52, mo) && SV_ARG(SV_BASE, 52, param1) == 3,
             "Right middle thumb must enter Adjust on its own");
BUILD_ASSERT(SV_BINDING(SV_BASE, 50, lt) && SV_ARG(SV_BASE, 50, param1) == 1 &&
             SV_ARG(SV_BASE, 50, param2) == SPACE &&
             SV_BINDING(SV_BASE, 51, lt) && SV_ARG(SV_BASE, 51, param1) == 2 &&
             SV_ARG(SV_BASE, 51, param2) == RET, "Space and Enter double as Lower and Raise");
BUILD_ASSERT(SV_BINDING(SV_BASE, 53, kp) && SV_ARG(SV_BASE, 53, param1) == DEL,
             "Right outer thumb defaults to Delete");
#define SV_CHECK_PROFILE(key, slot) \
    BUILD_ASSERT(SV_BINDING(SV_ADJUST, key, bt) && \
                 SV_ARG(SV_ADJUST, key, param1) == BT_SEL_CMD && \
                 SV_ARG(SV_ADJUST, key, param2) == slot, "Wrong Bluetooth profile")
SV_CHECK_PROFILE(1, 0);
SV_CHECK_PROFILE(2, 1);
SV_CHECK_PROFILE(3, 2);
SV_CHECK_PROFILE(4, 3);
SV_CHECK_PROFILE(5, 4);
BUILD_ASSERT(SV_BINDING(SV_ADJUST, 6, out) && SV_ARG(SV_ADJUST, 6, param1) == OUT_USB &&
             SV_BINDING(SV_ADJUST, 7, out) && SV_ARG(SV_ADJUST, 7, param1) == OUT_BLE,
             "Output selection must remain separate from host selection");
BUILD_ASSERT(SV_BINDING(SV_ADJUST, 11, bt) && SV_ARG(SV_ADJUST, 11, param1) == BT_CLR_CMD,
             "Only the selected profile should be cleared by Adjust + Backspace");
#define THEME_COMBO DT_PATH(combos, theme_select)
BUILD_ASSERT(DT_PROP_LEN(THEME_COMBO, key_positions) == 2 &&
             DT_PROP_BY_IDX(THEME_COMBO, key_positions, 0) == 50 &&
             DT_PROP_BY_IDX(THEME_COMBO, key_positions, 1) == 51,
             "Use the two thumb switches for Space + Enter");
BUILD_ASSERT(DT_SAME_NODE(DT_PHANDLE_BY_IDX(THEME_COMBO, bindings, 0), DT_NODELABEL(sv_theme_hold)),
             "The thumb combo must hold the theme selector");
BUILD_ASSERT(SV_ARROW_LEFT_POS == 56 && SV_ARROW_RIGHT_POS == 57,
             "Use the left and right positions of the five-way switch");
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_SPLIT) && IS_ENABLED(CONFIG_ZMK_SPLIT_BLE), "Both halves must use the BLE split transport");
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_SLEEP), "Silakka builds support deep sleep");
BUILD_ASSERT(CONFIG_ZMK_IDLE_TIMEOUT == 30000 && CONFIG_ZMK_IDLE_SLEEP_TIMEOUT == 10800000,
             "Idle and deep sleep use 30 seconds and 3 hours");
BUILD_ASSERT(DT_PROP(DT_NODELABEL(kscan0), wakeup_source), "Local keys wake each half");
BUILD_ASSERT(DT_GPIO_PIN(DT_NODELABEL(sv_aux_control), enable_gpios) == 13 &&
                 DT_SAME_NODE(DT_GPIO_CTLR(DT_NODELABEL(sv_aux_control), enable_gpios),
                              DT_NODELABEL(gpio0)),
             "AUX power uses P0.13");
BUILD_ASSERT(!IS_ENABLED(CONFIG_ZMK_EXT_POWER), "The sleep path owns AUX power");
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(sv_transform), map) == 60, "Expected 60 physical contacts");
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(sv_layout), keys) == 60, "Studio geometry must cover every contact");
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_transform), rows) == 5, "PCB has 5 matrix rows");
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_transform), columns) == 14, "Shared transform reserves 7 columns per half");
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(kscan0), row_gpios) == 5, "Wrong PCB row pin count");
#if IS_ENABLED(CONFIG_SHIELD_SILAKKA_VIEW_RIGHT)
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL), "Right must be central");
BUILD_ASSERT(CONFIG_ZMK_SPLIT_BLE_CENTRAL_PERIPHERALS == 1, "One left peripheral");
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(kscan0), col_gpios) == 6, "Right has six columns; P0.29 is encoder A");
BUILD_ASSERT(DT_GPIO_PIN(DT_NODELABEL(right_encoder), a_gpios) == 29, "Encoder A is P0.29");
BUILD_ASSERT(DT_GPIO_PIN(DT_NODELABEL(right_encoder), b_gpios) == 7, "Encoder B is P1.07");
#if !IS_ENABLED(CONFIG_ZMK_USB_LOGGING)
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_STUDIO) && IS_ENABLED(CONFIG_ZMK_STUDIO_RPC) &&
             IS_ENABLED(CONFIG_ZMK_STUDIO_TRANSPORT_UART) && IS_ENABLED(CONFIG_ZMK_STUDIO_TRANSPORT_BLE),
             "Keep Studio serial and BLE transports on the right");
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_KEYMAP_SETTINGS_STORAGE) && IS_ENABLED(CONFIG_ZMK_KEYMAP_LAYER_REORDERING) &&
             IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA) && IS_ENABLED(CONFIG_ZMK_BEHAVIOR_LOCAL_ID_TYPE_SETTINGS_TABLE),
             "Keep Studio editing, persistence and saved behavior IDs");
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_CUSTOM_SETTINGS_STUDIO_RPC) &&
             IS_ENABLED(CONFIG_ZMK_RUNTIME_COMBO_STUDIO_RPC) &&
             IS_ENABLED(CONFIG_ZMK_RUNTIME_MACRO_STUDIO_RPC) &&
             IS_ENABLED(CONFIG_ZMK_RUNTIME_TAPDANCE_STUDIO_RPC) &&
             IS_ENABLED(CONFIG_ZMK_RUNTIME_SENSOR_ROTATE_STUDIO_RPC),
             "All five DYA services must be available on every standard right build");
BUILD_ASSERT(CONFIG_ZMK_RUNTIME_COMBO_MAX_COMBOS == 8 && CONFIG_ZMK_RUNTIME_MACRO_COUNT == 8 &&
             CONFIG_ZMK_RUNTIME_TAPDANCE_MAX_TAPDANCES == 16, "Keep advertised DYA editor capacities");
BUILD_ASSERT(CONFIG_ZMK_RUNTIME_MACRO_POOL_BYTES >= CONFIG_ZMK_RUNTIME_MACRO_COUNT *
             (CONFIG_ZMK_RUNTIME_MACRO_MAX_BYTES + sizeof("macro/") + CONFIG_ZMK_RUNTIME_MACRO_NAME_MAX_LEN),
             "Reserve space for all named macros");
#define CHECK_KNOB(n) BUILD_ASSERT(DT_NODE_HAS_COMPAT(DT_PHANDLE_BY_IDX(n, sensor_bindings, 0), \
                                    zmk_behavior_runtime_sensor_rotate), "Every layer needs a runtime knob");
DT_FOREACH_CHILD(DT_PATH(keymap), CHECK_KNOB)
#endif
BUILD_ASSERT(!IS_ENABLED(CONFIG_ZMK_STUDIO_LOCKING), "Studio must remain unlocked");
#else
BUILD_ASSERT(!IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL), "Left must be peripheral");
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(kscan0), col_gpios) == 7, "Left needs seven columns");
#endif
#if !IS_ENABLED(CONFIG_SHIELD_SV_DYA)
BUILD_ASSERT(!IS_ENABLED(CONFIG_ZMK_STUDIO_RPC) && !IS_ENABLED(CONFIG_ZMK_CUSTOM_SETTINGS),
             "Keep Studio services off the left and diagnostic builds");
#endif
BUILD_ASSERT(DT_CHILD_NUM(DT_PATH(keymap)) == 8, "Keep four active and four reserved layers");
#define CHECK_LAYER(n) BUILD_ASSERT(DT_PROP_LEN(n, bindings) == 60, "Layer is missing physical contacts");
DT_FOREACH_CHILD(DT_PATH(keymap), CHECK_LAYER)
#if DT_NODE_HAS_STATUS(DT_NODELABEL(sv_strip), okay)
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_strip), chain_length) == 27, "27 LEDs per half");
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_strip), spi_max_frequency) == 4000000 &&
                 DT_PROP(DT_NODELABEL(sv_strip), spi_zero_frame) == 0x40 &&
                 DT_PROP(DT_NODELABEL(sv_strip), spi_one_frame) == 0x70 &&
                 DT_PROP(DT_NODELABEL(sv_strip), reset_delay) >= 100,
             "Preserve SK6812MINI-E symbol and latch timing");
#endif

#if DT_NODE_HAS_STATUS(DT_NODELABEL(sv_rgb_power), okay)
BUILD_ASSERT(DT_GPIO_PIN(DT_NODELABEL(sv_rgb_power), enable_gpios) == 2, "RGB gate is P1.02");
BUILD_ASSERT(DT_SAME_NODE(DT_GPIO_CTLR(DT_NODELABEL(sv_rgb_power), enable_gpios), DT_NODELABEL(gpio1)), "RGB gate uses port 1");
BUILD_ASSERT(!IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_EXT_POWER), "RGB must not cut AUX");
BUILD_ASSERT(IS_ENABLED(CONFIG_SETTINGS), "RGB power preference must survive power cycling");
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_ON_START), "Enable RGB on a fresh setup");
BUILD_ASSERT(CONFIG_ZMK_RGB_UNDERGLOW_EFF_START == 3, "Fresh settings must select Swirl");
BUILD_ASSERT(CONFIG_ZMK_RGB_UNDERGLOW_BRT_START == 18, "PandaKB default RGB brightness is 18%");
BUILD_ASSERT(CONFIG_ZMK_RGB_UNDERGLOW_BRT_MIN <= CONFIG_ZMK_RGB_UNDERGLOW_BRT_START &&
                 CONFIG_ZMK_RGB_UNDERGLOW_BRT_START <= CONFIG_ZMK_RGB_UNDERGLOW_BRT_MAX,
             "RGB default output must be inside the supported range");
BUILD_ASSERT(CONFIG_ZMK_RGB_UNDERGLOW_BRT_MIN > 0,
             "On must remain visible with old or minimum saved brightness");
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_IDLE), "Keep idle blanking");
#endif
#if DT_NODE_HAS_STATUS(DT_NODELABEL(sv_display), okay)
BUILD_ASSERT(DT_GPIO_PIN(DT_NODELABEL(spi2), cs_gpios) == 1, "LCD CS is P1.01");
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_display), mount_rotation) == 180, "Rotate both Color View screens");
BUILD_ASSERT(IS_ENABLED(CONFIG_PANDAKB_DH06), "Color View needs its LCD/VCOM driver");
BUILD_ASSERT(!IS_ENABLED(CONFIG_ZMK_DISPLAY), "Use the dedicated indexed Color View renderer");
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
BUILD_ASSERT(IS_ENABLED(CONFIG_ZMK_WPM), "The right readout requires real WPM");
#endif
#endif
#if DT_NODE_HAS_STATUS(DT_NODELABEL(sv_tps), okay)
BUILD_ASSERT(DT_GPIO_PIN(DT_NODELABEL(sv_tps), rdy_gpios) == 31, "TPS RDY is P0.31");
BUILD_ASSERT(IS_ENABLED(CONFIG_INPUT_TPS43), "TPS builds must include the local TPS43 driver");
BUILD_ASSERT(!DT_NODE_HAS_PROP(DT_NODELABEL(sv_tps), rst_gpios), "TPS NRST is NC");
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_tps), invert_x) ==
                 IS_ENABLED(CONFIG_SHIELD_SILAKKA_VIEW_RIGHT),
             "Only the right TPS43 needs X inversion");
BUILD_ASSERT(!DT_PROP(DT_NODELABEL(sv_tps), invert_y) &&
                 !DT_PROP(DT_NODELABEL(sv_tps), switch_xy),
             "Keep TPS43 Y polarity and axis order");
#endif
