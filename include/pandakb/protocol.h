/* SPDX-License-Identifier: MIT */
#ifndef PANDAKB_PROTOCOL_H
#define PANDAKB_PROTOCOL_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#define SC_LCD_WIDTH 128u
#define SC_LCD_HEIGHT 128u
#define SC_LCD_ROW_BYTES 48u
#define SC_LCD_FRAME_BYTES 6144u
#define SC_LCD_PACKET_BYTES 6402u

static inline uint8_t sc_reverse8(uint8_t v) {
    v = (uint8_t)(((v & 0x55u) << 1) | ((v >> 1) & 0x55u));
    v = (uint8_t)(((v & 0x33u) << 2) | ((v >> 2) & 0x33u));
    return (uint8_t)((v << 4) | (v >> 4));
}
/* Stored least-significant-bit first: R,G,B for each pixel. */
static inline void sc_set_pixel(uint8_t row[SC_LCD_ROW_BYTES], unsigned x, uint16_t rgb565) {
    const bool color[3] = {(rgb565 & 0x8000u) != 0, (rgb565 & 0x0400u) != 0,
                           (rgb565 & 0x0010u) != 0};
    for (unsigned c = 0; c < 3; c++) {
        unsigned bit = x * 3u + c;
        uint8_t mask = (uint8_t)(1u << (bit % 8u));
        if (color[c]) row[bit / 8u] |= mask;
        else row[bit / 8u] &= (uint8_t)~mask;
    }
}
/* SPI is deliberately MSB first. Reverse once here, never in the SPI driver. */
static inline size_t sc_pack_rows(uint8_t *out, const uint8_t *frame, const bool *dirty,
                                  bool vcom) {
    size_t n = 0;
    out[n++] = sc_reverse8((uint8_t)(0x01u | (vcom ? 0x02u : 0u)));
    for (unsigned y = 0; y < SC_LCD_HEIGHT; y++) {
        if (!dirty[y]) continue;
        out[n++] = sc_reverse8((uint8_t)(y + 1u));
        for (unsigned x = 0; x < SC_LCD_ROW_BYTES; x++)
            out[n++] = sc_reverse8(frame[y * SC_LCD_ROW_BYTES + x]);
        out[n++] = 0;
    }
    out[n++] = 0;
    return n;
}
/* Estimate only: 1mA idle per LED plus 12mA per fully-driven color channel.
 * This limits estimated average demand, not PWM peak current or upstream faults. */
static inline uint32_t sc_rgb_allowed_sum(size_t count, unsigned budget_ma) {
    return budget_ma <= count ? 0u : (uint32_t)(budget_ma - count) * 255u / 12u;
}
static inline uint8_t sc_rgb_scale(uint8_t value, uint32_t total, uint32_t allowed) {
    return total > allowed ? (uint8_t)((uint32_t)value * allowed / total) : value;
}
#endif
