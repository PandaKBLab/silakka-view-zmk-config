/* SPDX-License-Identifier: MIT */
#pragma once

#include <stdbool.h>

/* Physical strip output, including settings readiness and idle blanking. */
bool sv_rgb_output_enabled(void);
int sv_rgb_prepare_sleep(void);
void sv_rgb_abort_sleep(void);
