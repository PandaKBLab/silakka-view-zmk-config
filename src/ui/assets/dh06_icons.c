#include "dh06_icons.h"
static const uint32_t icon_modifier_CTRL[] = {0, 8, 20, 34, 65, 0, 0};
static const uint32_t icon_modifier_SHIFT[] = {8, 20, 34, 119, 20, 20, 28};
static const uint32_t icon_modifier_ALT[] = {103, 32, 16, 8, 4, 2, 3};
static const uint32_t icon_modifier_GUI[] = {198, 297, 297, 254, 297, 297, 198};
static const uint32_t icon_knob[] = {56, 198, 130, 257, 273, 257, 130, 198, 56};
static const uint32_t icon_bluetooth[] = {32, 56, 292, 168, 112, 32, 112, 168, 292, 56, 32};
static const uint32_t icon_bt_blue_background[] = {990, 1991, 1755, 1879, 1935, 2015, 1935, 1879, 1755, 1991, 990};
static const uint32_t icon_usb[] = {32, 112, 551, 1831, 551, 546, 428, 112, 32, 112, 32};
static const uint32_t icon_chevron_left[] = {1, 2, 4, 2, 1};
static const uint32_t icon_push[] = {0, 2, 0};
static const uint32_t icon_chevron_right[] = {4, 2, 1, 2, 4};
const dh06_icon_t dh06_icons[] = {
    {"modifier_CTRL", 7, 7, icon_modifier_CTRL},
    {"modifier_SHIFT", 7, 7, icon_modifier_SHIFT},
    {"modifier_ALT", 7, 7, icon_modifier_ALT},
    {"modifier_GUI", 9, 7, icon_modifier_GUI},
    {"knob", 9, 9, icon_knob},
    {"bluetooth", 11, 11, icon_bluetooth},
    {"bt_blue_background", 11, 11, icon_bt_blue_background},
    {"usb", 11, 11, icon_usb},
    {"chevron_left", 3, 5, icon_chevron_left},
    {"push", 3, 3, icon_push},
    {"chevron_right", 3, 5, icon_chevron_right},
};
const size_t dh06_icon_count = sizeof(dh06_icons) / sizeof(dh06_icons[0]);
