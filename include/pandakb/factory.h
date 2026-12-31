/* SPDX-License-Identifier: MIT */
#pragma once
#include <stdbool.h>
#include <stdint.h>

/* Masks use local screen order. Left has 27 keys + 5 contacts, right has
 * 27 keys, push and two separate encoder directions. */
struct sv_factory_view {
    uint32_t down, seen, flash;
};

enum { SV_FACTORY_MS = 160, SV_FACTORY_FLASH_MS = 230 };
#define SV_FACTORY_CHORD (UINT64_C(1) | (UINT64_C(1) << 11) | \
                          (UINT64_C(1) << 50) | (UINT64_C(1) << 51))

bool sv_factory_snapshot(bool left, struct sv_factory_view *view);
void sv_factory_follow(const struct sv_factory_view *view);
void sv_factory_unlink(void);
