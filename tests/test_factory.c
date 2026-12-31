/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <pandakb/factory_state.h>

static void contacts(void) {
    struct sv_factory_state s = {0};
    assert(!sv_factory_key(&s, 24, true, 1) && !sv_factory_begin(&s));
    assert(!sv_factory_key(&s, 24, false, 5));
    assert(!sv_factory_rotation(&s, 12, 0, 30, 6));
    assert(sv_factory_begin(&s));
    for (unsigned i = 0; i < 60; ++i) {
        bool left;
        int index = sv_contact(i, &left);
        struct sv_factory_panel *panel = left ? &s.left : &s.right;
        assert(index >= 0 && index < (left ? 32 : 28));
        uint32_t bit = UINT32_C(1) << index;
        assert(!(panel->view.seen & bit));
        assert(sv_factory_key(&s, i, true, 100));
        assert(panel->view.down == bit);
        assert(sv_factory_key(&s, i, false, 110));
        assert(!panel->view.down && (panel->view.seen & bit));
    }
    assert(s.left.view.seen == UINT32_MAX && s.right.view.seen == 0x0fffffff);
    assert(sv_panel_read(&s.left, 200).flash == UINT32_MAX);
    assert(!sv_panel_read(&s.left, 350).flash);
    assert(!sv_factory_key(&s, 60, true, 400));
    assert(sv_factory_rotation(&s, -6, 0, 30, 401));
    assert(sv_factory_rotation(&s, 6, 0, 30, 402));
    assert(s.right.view.seen == 0x0fffffff);
    assert(sv_factory_rotation(&s, -6, 0, 30, 405));
    assert(sv_factory_rotation(&s, -6, 0, 30, 410));
    assert(s.right.view.seen == 0x1fffffff);
    assert(sv_factory_rotation(&s, 12, 0, 30, 420));
    assert(s.right.view.seen == 0x3fffffff);
    assert(sv_panel_read(&s.right, 430).flash == 0x30000000);
    assert(!sv_panel_read(&s.right, 650).flash);
    assert(sv_factory_rotation(&s, 0, 0, 30, 660));
    assert(!s.right.view.flash);
    assert(sv_factory_rotation(&s, 24, 0, 30, 670));
    assert(s.right.view.flash == 0x20000000);
}

static void chord(void) {
    const unsigned keys[] = {0, 50, 51, 11};
    for (unsigned i = 0; i < 256; ++i) {
        struct sv_factory_state s = {0};
        unsigned order[4];
        for (unsigned k = 0; k < 4; ++k) {
            order[k] = keys[(i >> (2 * k)) & 3];
            assert(!sv_factory_key(&s, order[k], true, k));
        }
        if (s.held != SV_FACTORY_CHORD) continue;
        for (unsigned k = 0; k < 4; ++k) assert(!sv_factory_key(&s, order[k], false, 10 + k));
        assert(sv_factory_begin(&s));
        assert(!s.left.view.seen && !s.right.view.seen);
        for (unsigned k = 0; k < 4; ++k) assert(sv_factory_key(&s, order[k], true, 200*k));
        for (unsigned k = 0; k < 4; ++k) assert(sv_factory_key(&s, order[k], false, 800+k));
        assert(s.active && !s.exiting);
        for (unsigned k = 0; k < 4; ++k)
            assert(sv_factory_key(&s, order[k], true, UINT32_MAX - 40 + k*40));
        assert(s.active && s.exiting);
        for (unsigned k = 0; k < 4; ++k) {
            assert(s.active);
            assert(sv_factory_key(&s, order[3-k], false, 100+k));
        }
        assert(!s.active && !s.held);
        assert(!sv_factory_key(&s, 51, true, 130));
        assert(!sv_factory_key(&s, 51, false, 140));
        assert(sv_factory_begin(&s) && !s.left.view.seen && !s.right.view.seen);
    }
}

int main(void) {
    contacts();
    chord();
    puts("PASS: 60 distinct contacts, encoder detents in both directions, exit timing and normal input");
    return 0;
}
