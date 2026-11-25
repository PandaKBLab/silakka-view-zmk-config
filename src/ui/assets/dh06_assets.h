/* Generated visual assets; no board or display driver dependencies. */
#ifndef DH06_ASSETS_H
#define DH06_ASSETS_H
#include <stddef.h>
#include <stdint.h>
enum { DH06_BLACK, DH06_RED, DH06_GREEN, DH06_YELLOW,
       DH06_BLUE, DH06_MAGENTA, DH06_CYAN, DH06_WHITE };
enum { DH06_CAT_WIDTH = 128, DH06_CAT_HEIGHT = 48, DH06_CAT_PIXELS = 6144,
       DH06_CAT_TIMELINE_COUNT = 80, DH06_CAT_UNIQUE_COUNT = 7 };
typedef struct { uint32_t offset, length; } dh06_asset_span_t;
extern const uint8_t dh06_palette_rgb888[8][3];
extern const uint16_t dh06_palette_rgb565[8];
extern const uint8_t dh06_cat_rle[];
extern const size_t dh06_cat_rle_length;
extern const dh06_asset_span_t dh06_cat_spans[DH06_CAT_UNIQUE_COUNT];
extern const uint8_t dh06_cat_timeline[DH06_CAT_TIMELINE_COUNT];
extern const uint16_t dh06_cat_durations_ms[DH06_CAT_TIMELINE_COUNT];
/* 0 success; -1 invalid arguments/index; -2 malformed input. dst is idx8. */
int dh06_rle_decode(const uint8_t *src, size_t src_len, uint8_t *dst,
                    size_t dst_len, size_t expected_pixels);
int dh06_cat_decode_unique(size_t id, uint8_t *dst, size_t dst_len);
int dh06_cat_decode_timeline(size_t frame, uint8_t *dst, size_t dst_len);
#endif
