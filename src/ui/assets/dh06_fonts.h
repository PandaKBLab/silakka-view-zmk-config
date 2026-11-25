#ifndef DH06_FONTS_H
#define DH06_FONTS_H
#include <stddef.h>
#include <stdint.h>
typedef struct { uint32_t codepoint; uint8_t width, height, rows[7]; } dh06_glyph_t;
extern const dh06_glyph_t dh06_font3[];
extern const size_t dh06_font3_count;
extern const dh06_glyph_t dh06_font5[];
extern const size_t dh06_font5_count;
/* Pixel x is set iff rows[y] & (1U << (width - 1U - x)). */
#endif
