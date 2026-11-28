/* SPDX-License-Identifier: MIT
 * Finish the current stroke before showing a recent pending hit, as in Helix View.
 */
#include "cat.h"

unsigned sv_cat_tick(struct sv_cat *cat, uint32_t now, uint32_t local_presses,
                     bool remote_ready, uint8_t remote_presses) {
    static const uint8_t frames[2][7] = {
        {0, 6, 7, 8, 9, 10, 0},
        {0, 14, 15, 16, 17, 18, 0},
    };
    const uint32_t duration = sizeof(frames[0]) * SV_CAT_FRAME_MS;
    const bool remote_hit = remote_ready && cat->remote_ready &&
                            cat->remote_presses != remote_presses;
    const bool local_hit = cat->local_presses != local_presses;
    cat->remote_ready = remote_ready;
    cat->remote_presses = remote_presses;
    cat->local_presses = local_presses;

    /* Drop queued remote activity when the split disconnects. */
    if (cat->pending_right && !remote_ready) {
        cat->pending = false;
    }
    if (cat->active && now - cat->started >= duration) {
        cat->active = cat->pending && now - cat->pending_at <= 120;
        if (cat->active) {
            cat->right = cat->pending_right;
            cat->started = now;
        }
        cat->pending = false;
    }
    if (local_hit || remote_hit) {
        if (cat->active) {
            cat->pending = true;
            cat->pending_right = remote_hit;
            cat->pending_at = now;
        } else {
            cat->active = true;
            cat->right = remote_hit;
            cat->started = now;
        }
    }

    return cat->active ? frames[cat->right][(now - cat->started) / SV_CAT_FRAME_MS] : 0;
}
