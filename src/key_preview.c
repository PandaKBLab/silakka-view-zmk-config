/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <dt-bindings/zmk/keys.h>
#include <dt-bindings/zmk/bt.h>
#include <dt-bindings/zmk/outputs.h>
#include <dt-bindings/zmk/rgb.h>
#include <zmk/keymap.h>
#include <pandakb/key_preview.h>

#define BASE_NODE DT_CHILD(DT_PATH(keymap), base)

#if !IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
static const struct zmk_behavior_binding base_bindings[] = {
    LISTIFY(DT_PROP_LEN(BASE_NODE, bindings), ZMK_KEYMAP_EXTRACT_BINDING, (,), BASE_NODE)
};
#endif

static bool is_behavior(const struct zmk_behavior_binding *binding, const char *name) {
    return binding && binding->behavior_dev && !strcmp(binding->behavior_dev, name);
}

#define IS_BEHAVIOR(binding, node) is_behavior(binding, DEVICE_DT_NAME(DT_NODELABEL(node)))

static const struct {
    uint32_t code;
    char label[4];
} key_names[] = {
    {ESC, "Esc"}, {BSPC, "Bk"}, {TAB, "Tab"}, {RET, "Ent"}, {DEL, "Del"},
    {CAPS, "Cap"}, {INS, "Ins"}, {HOME, "Hom"}, {END, "End"},
    {PG_UP, "PgU"}, {PG_DN, "PgD"}, {PSCRN, "Prt"}, {SPACE, "Spc"},
    {UP, "Up"}, {DOWN, "Dn"}, {LEFT, "<"}, {RIGHT, ">"},
    {LCTRL, "Ctl"}, {RCTRL, "Ctl"}, {LSHFT, "Sft"}, {RSHFT, "Sft"},
    {LALT, "Alt"}, {RALT, "Alt"}, {LGUI, "Gui"}, {RGUI, "Gui"},
    {MINUS, "-"}, {EQUAL, "="}, {LBKT, "["}, {RBKT, "]"},
    {BSLH, "\\"}, {SEMI, ";"}, {SQT, "'"}, {GRAVE, "`"}, {COMMA, ","},
    {DOT, "."}, {FSLH, "/"}, {KP_NUM, "Num"}, {KP_DIVIDE, "K/"},
    {KP_MULTIPLY, "K*"}, {KP_MINUS, "K-"}, {KP_PLUS, "K+"},
    {KP_ENTER, "KEn"}, {KP_DOT, "K."}, {KP_N0, "K0"},
    {C_MUTE, "Mut"}, {C_VOL_UP, "V+"}, {C_VOL_DN, "V-"}, {C_PP, "P/P"},
    {C_PREV, "|<"}, {C_NEXT, ">|"}, {C_STOP, "Stp"}, {C_EJECT, "Ej"},
    {C_BRI_UP, "B+"}, {C_BRI_DN, "B-"},
};

static void key_label(uint32_t code, char label[4]) {
    unsigned usage = code & 0xffffu;
    unsigned page = (code >> 16) & 0xffu;

    if (page == HID_USAGE_KEY) {
        if (usage >= 4 && usage <= 29) {
            label[0] = 'A' + usage - 4;
            return;
        }
        if (usage >= 30 && usage <= 39) {
            label[0] = usage == 39 ? '0' : '1' + usage - 30;
            return;
        }
        if (usage >= 58 && usage <= 69) {
            snprintf(label, 4, "F%u", usage - 57);
            return;
        }
        if (usage >= 104 && usage <= 115) {
            snprintf(label, 4, "F%u", usage - 91);
            return;
        }
        if (usage >= 89 && usage <= 97) {
            label[0] = 'K';
            label[1] = '1' + usage - 89;
            return;
        }
    }

    for (size_t i = 0; i < ARRAY_SIZE(key_names); ++i) {
        if (key_names[i].code == code) {
            memcpy(label, key_names[i].label, 4);
            return;
        }
    }
    strcpy(label, "?");
}

static bool shifted_symbol(char base, char *symbol) {
    static const char normal[] = "1234567890-=[]\\;',./`";
    static const char shifted[] = "!@#$%^&*()_+{}|:\"<>?~";
    const char *match = base ? strchr(normal, base) : NULL;
    if (!match) {
        return false;
    }
    *symbol = shifted[match - normal];
    return true;
}

static void format_keypress(uint32_t code, char label[4]) {
    const uint8_t mods = SELECT_MODS(code);
    char key[4] = {0};
    key_label(STRIP_MODS(code), key);
    const bool shift = mods & (MOD_LSFT | MOD_RSFT);
    if (mods == 0 || ((mods & ~(MOD_LSFT | MOD_RSFT)) == 0 && key[1] == 0 &&
                      shifted_symbol(key[0], &key[0]))) {
        memcpy(label, key, sizeof(key));
        return;
    }

    size_t n = 0;
    if (mods & (MOD_LCTL | MOD_RCTL)) {
        label[n++] = 'C';
    }
    if (mods & (MOD_LALT | MOD_RALT)) {
        label[n++] = 'A';
    }
    if (mods & (MOD_LGUI | MOD_RGUI) && n < 2) {
        label[n++] = 'G';
    }
    if (shift && n < 2) {
        label[n++] = 'S';
    }
    memcpy(label + n, key, strnlen(key, 3 - n));
}

static void binding_label(const struct zmk_behavior_binding *binding, char label[4]) {
    if (!binding || !binding->behavior_dev || IS_BEHAVIOR(binding, none)) {
        strcpy(label, "-");
    } else if (IS_BEHAVIOR(binding, kp)) {
        format_keypress(binding->param1, label);
    } else if (IS_BEHAVIOR(binding, mo) || IS_BEHAVIOR(binding, to) ||
               IS_BEHAVIOR(binding, tog)) {
        snprintf(label, 4, "%c%u", IS_BEHAVIOR(binding, mo) ? 'L' : 'T',
                 (unsigned)(binding->param1 % 100));
    } else if (IS_BEHAVIOR(binding, bt)) {
        if (binding->param1 == BT_SEL_CMD) {
            snprintf(label, 4, "B%u", (unsigned)(binding->param2 % 99) + 1);
        } else {
            strcpy(label, binding->param1 == BT_CLR_CMD ? "Clr" : "BT");
        }
    } else if (IS_BEHAVIOR(binding, out)) {
        strcpy(label, binding->param1 == OUT_USB ? "USB" : binding->param1 == OUT_BLE ? "BLE" : "Out");
#if DT_NODE_EXISTS(DT_NODELABEL(rgb_ug))
    } else if (IS_BEHAVIOR(binding, rgb_ug)) {
        switch (binding->param1) {
        case RGB_BRI_CMD: strcpy(label, "R+"); break;
        case RGB_BRD_CMD: strcpy(label, "R-"); break;
        case RGB_EFF_CMD: strcpy(label, "Eff"); break;
        case RGB_HUD_CMD: strcpy(label, "H-"); break;
        case RGB_HUI_CMD: strcpy(label, "H+"); break;
        default: strcpy(label, "RGB"); break;
        }
#endif
    } else if (IS_BEHAVIOR(binding, sys_reset)) {
        strcpy(label, "Rst");
    } else if (IS_BEHAVIOR(binding, bootloader)) {
        strcpy(label, "DFU");
    } else {
        memcpy(label, binding->behavior_dev, strnlen(binding->behavior_dev, 3));
    }
}

static unsigned key_position(unsigned index, bool right) {
    if (index < 24) {
        return (index / 6) * 12 + (right ? 6 : 0) + index % 6;
    }
    if (index < SV_PREVIEW_GRID_KEYS) {
        return (right ? 51 : 48) + index - 24;
    }
    return right ? 59 : 54 + index - SV_PREVIEW_GRID_KEYS;
}

#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
static const struct zmk_behavior_binding *effective_binding(unsigned position,
                                                               const uint8_t *layers,
                                                               unsigned count) {
    for (unsigned i = 0; i < count; ++i) {
        const struct zmk_behavior_binding *binding =
            zmk_keymap_get_layer_binding_at_idx(layers[i], position);
        if (binding && !IS_BEHAVIOR(binding, trans)) {
            return binding;
        }
    }
    return NULL;
}
#endif

void sv_preview_build(struct sv_key_preview *preview, bool right) {
    memset(preview, 0, sizeof(*preview));
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    uint8_t layers[ZMK_KEYMAP_LAYERS_LEN];
    unsigned active = 0;
    for (int i = ZMK_KEYMAP_LAYERS_LEN - 1; i >= 0; --i) {
        const uint8_t id = zmk_keymap_layer_index_to_id(i);
        if (id != ZMK_KEYMAP_LAYER_ID_INVAL && zmk_keymap_layer_active(id)) {
            layers[active++] = id;
        }
    }
    const uint8_t id = zmk_keymap_layer_index_to_id(zmk_keymap_highest_layer_active());
    const char *name = zmk_keymap_layer_name(id);
    if (name) {
        memcpy(preview->layer, name, strnlen(name, sizeof(preview->layer)));
    }
#else
    const char *base_name = DT_PROP(BASE_NODE, display_name);
    memcpy(preview->layer, base_name, strnlen(base_name, sizeof(preview->layer)));
#endif

    const unsigned key_count = right ? SV_PREVIEW_GRID_KEYS + 1 : SV_PREVIEW_KEYS;
    for (unsigned i = 0; i < key_count; ++i) {
        const unsigned position = key_position(i, right);
#if IS_ENABLED(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
        const struct zmk_behavior_binding *binding = effective_binding(position, layers, active);
#else
        const struct zmk_behavior_binding *binding = &base_bindings[position];
#endif
        char label[4] = {0};
        binding_label(binding, label);
        memcpy(preview->labels[i], label, SV_PREVIEW_LABEL_SIZE);
    }
}
