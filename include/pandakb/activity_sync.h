/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>
#include <stdint.h>

uint32_t sv_local_idle_ms(void);
uint32_t sv_adjust_idle_ms(uint32_t local_idle_ms);
bool sv_can_deep_sleep(void);

void sv_check_activity(void);
