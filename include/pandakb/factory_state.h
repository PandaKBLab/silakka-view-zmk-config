/* SPDX-License-Identifier: MIT */
#pragma once
#include <pandakb/factory.h>

struct sv_factory_panel {
    struct sv_factory_view view;
    uint32_t last[32];
};

struct sv_factory_state {
    struct sv_factory_panel left, right;
    uint64_t held;
    uint32_t first;
    int32_t remainder;
    bool active, exiting;
};

/* Physical positions are stable across layer changes and Studio edits. */
static inline int sv_contact(unsigned pos, bool *left) {
    if (pos < 48) {
        *left = pos % 12 < 6;
        return (int)(6 * (pos / 12) + pos % 6);
    }
    if (pos < 54) {
        *left = pos < 51;
        return 24 + (int)((pos - 48) % 3);
    }
    if (pos < 60) {
        *left = pos != 59;
        return *left ? (int)pos - 27 : 27;
    }
    return -1;
}

static inline void sv_panel_press(struct sv_factory_panel *p, unsigned index, uint32_t now) {
    uint32_t bit = UINT32_C(1) << index;
    p->view.seen |= bit;
    p->view.flash |= bit;
    p->last[index] = now;
}

static inline struct sv_factory_view sv_panel_read(struct sv_factory_panel *p, uint32_t now) {
    for (unsigned i = 0; i < 32; ++i) {
        if (now - p->last[i] >= SV_FACTORY_FLASH_MS) p->view.flash &= ~(UINT32_C(1) << i);
    }
    return p->view;
}

/* Called by the native slow-release combo after all four releases reached
 * ZMK. Do not steal the release of an unrelated key already down on the host. */
static inline bool sv_factory_begin(struct sv_factory_state *s) {
    if (s->held || s->active) return false;
    *s = (struct sv_factory_state){.active = true};
    return true;
}

/* Return true for every consumed event, including the last exit release. */
static inline bool sv_factory_key(struct sv_factory_state *s, unsigned pos, bool down,
                                  uint32_t now) {
    bool left;
    int index = sv_contact(pos, &left);
    if (index < 0) return false;
    uint64_t key = UINT64_C(1) << pos;
    if (down) {
        if (!s->held) s->first = now;
        s->held |= key;
    } else {
        s->held &= ~key;
    }
    if (!s->active) return false;
    if (down && s->held == SV_FACTORY_CHORD && now - s->first <= SV_FACTORY_MS) {
        s->exiting = true;
    }
    struct sv_factory_panel *panel = left ? &s->left : &s->right;
    uint32_t bit = UINT32_C(1) << index;
    if (down) {
        panel->view.down |= bit;
        sv_panel_press(panel, index, now);
    } else {
        panel->view.down &= ~bit;
    }
    if (s->exiting && !s->held) s->active = false;
    return true;
}

/* EC11 reports degrees and signed microdegrees. Ignore sub-detent jitter. */
static inline bool sv_factory_rotation(struct sv_factory_state *s, int32_t degrees,
                                       int32_t micro, unsigned triggers, uint32_t now) {
    if (!s->active) return false;
    if (!triggers) return true;
    int32_t step = (int32_t)(360000000u / triggers);
    if (!step) return true;
    int64_t amount = (int64_t)degrees * 1000000 + micro + s->remainder;
    if (amount >= step || amount <= -step) {
        sv_panel_press(&s->right, amount > 0 ? 29 : 28, now);
        amount %= step;
    }
    s->remainder = (int32_t)amount;
    return true;
}
