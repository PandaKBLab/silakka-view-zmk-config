#include "dh06_assets.h"
#include <string.h>

int dh06_rle_decode(const uint8_t *src, size_t src_len, uint8_t *dst,
                    size_t dst_len, size_t expected_pixels) {
    if (!src || !dst || !expected_pixels || dst_len < expected_pixels) return -1;
    size_t at = 0;
    for (size_t i = 0; i < src_len; ++i) {
        const size_t run = (size_t)(src[i] >> 3) + 1U;
        if (run > expected_pixels - at) return -2;
        memset(dst + at, src[i] & 7U, run);
        at += run;
    }
    return at == expected_pixels ? 0 : -2;
}
int dh06_cat_decode_unique(size_t id, uint8_t *dst, size_t dst_len) {
    if (id >= DH06_CAT_UNIQUE_COUNT) return -1;
    const dh06_asset_span_t span = dh06_cat_spans[id];
    if (span.offset > dh06_cat_rle_length || span.length > dh06_cat_rle_length - span.offset)
        return -2;
    return dh06_rle_decode(dh06_cat_rle + span.offset, span.length, dst, dst_len, DH06_CAT_PIXELS);
}
int dh06_cat_decode_timeline(size_t frame, uint8_t *dst, size_t dst_len) {
    if (frame >= DH06_CAT_TIMELINE_COUNT) return -1;
    return dh06_cat_decode_unique(dh06_cat_timeline[frame], dst, dst_len);
}
