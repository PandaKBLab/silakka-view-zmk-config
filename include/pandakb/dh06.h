/* SPDX-License-Identifier: MIT */
#pragma once
#include <zephyr/device.h>
#include <stddef.h>
#include <stdint.h>
int sm_dh06_write_indexed(const struct device *dev,const uint8_t *pixels,size_t len);
int sm_dh06_prepare_sleep(const struct device *dev);
void sm_dh06_abort_sleep(const struct device *dev);
