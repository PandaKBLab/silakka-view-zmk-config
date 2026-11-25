#ifndef DH06_ICONS_H
#define DH06_ICONS_H
#include <stddef.h>
#include <stdint.h>
typedef struct { const char *name; uint8_t width, height; const uint32_t *rows; } dh06_icon_t;
extern const dh06_icon_t dh06_icons[];
extern const size_t dh06_icon_count;
/* Opaque backgrounds and foreground colors are assigned by ui_spec.json. */
#endif
