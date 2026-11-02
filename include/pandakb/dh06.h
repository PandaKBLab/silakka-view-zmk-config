/* SPDX-License-Identifier: MIT */
#pragma once
#include <zephyr/device.h>
#include <stddef.h>
#include <stdint.h>
int sm_dh06_write_indexed(const struct device *dev,const uint8_t *pixels,size_t len);
