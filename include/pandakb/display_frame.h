/* SPDX-License-Identifier: MIT */
#ifndef PANDAKB_DISPLAY_FRAME_H
#define PANDAKB_DISPLAY_FRAME_H
#include <string.h>
#include <pandakb/protocol.h>

/* Logical UI coordinates stay upright. Compensate the panel's physical mounting
 * below both the RGB565 display API and the direct indexed-color UI API.
 */
static inline void sc_lcd_write_pixel(uint8_t frame[SC_LCD_FRAME_BYTES],
                                      bool dirty[SC_LCD_HEIGHT], unsigned x, unsigned y,
                                      uint16_t rgb565, bool rotate180) {
    unsigned px = rotate180 ? SC_LCD_WIDTH - 1u - x : x;
    unsigned py = rotate180 ? SC_LCD_HEIGHT - 1u - y : y;
    sc_set_pixel(frame + py * SC_LCD_ROW_BYTES, px, rgb565);
    dirty[py] = true;
}

static inline void sc_lcd_make_indexed_row(uint8_t row[SC_LCD_ROW_BYTES],
                                          const uint8_t *pixels, unsigned physical_y,
                                          bool rotate180) {
    unsigned source_y = rotate180 ? SC_LCD_HEIGHT - 1u - physical_y : physical_y;
    memset(row, 0, SC_LCD_ROW_BYTES);
    for (unsigned x = 0; x < SC_LCD_WIDTH; x++) {
        unsigned source_x = rotate180 ? SC_LCD_WIDTH - 1u - x : x;
        uint8_t idx = pixels[source_y * SC_LCD_WIDTH + source_x] & 7u;
        /* Index bits R/G/B stay in that order: reverse pixels, never color channels. */
        uint16_t rgb = ((idx & 1u) ? 0xf800 : 0) |
                       ((idx & 2u) ? 0x07e0 : 0) |
                       ((idx & 4u) ? 0x001f : 0);
        sc_set_pixel(row, x, rgb);
    }
}
#endif
