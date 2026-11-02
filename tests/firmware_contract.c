/* SPDX-License-Identifier: MIT */
#include <zephyr/devicetree.h>
#include <zephyr/sys/util.h>
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(sv_transform), map) == 60, "Expected 60 physical contacts");
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(sv_layout), keys) == 60, "Studio geometry must cover every contact");
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_transform), rows) == 5, "PCB has 5 matrix rows");
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_transform), columns) == 14, "PCB has 7 columns per half");
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(kscan0), row_gpios) == 5, "Wrong PCB row pin count");
BUILD_ASSERT(DT_PROP_LEN(DT_NODELABEL(kscan0), col_gpios) == 7, "Wrong PCB column pin count");
BUILD_ASSERT(DT_CHILD_NUM(DT_PATH(keymap)) == 8, "Eight useful default layers required");
#define CHECK_LAYER(n) BUILD_ASSERT(DT_PROP_LEN(n, bindings) == 60, "Layer is missing physical contacts");
DT_FOREACH_CHILD(DT_PATH(keymap), CHECK_LAYER)
#if DT_NODE_HAS_STATUS(DT_NODELABEL(sv_strip), okay)
BUILD_ASSERT(DT_PROP(DT_NODELABEL(sv_strip), chain_length) == 27, "27 LEDs per half");
#endif
