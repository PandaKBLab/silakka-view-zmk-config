/* SPDX-License-Identifier: MIT
 * RGB3 renderer adapted from PandaKBLab/sofle-mod-zmk-config at 461ce032.
 */
#include "render.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "assets/dh06_assets.h"
#include "assets/dh06_fonts.h"
#include "assets/dh06_icons.h"

enum { K=DH06_BLACK, G=DH06_GREEN, Y=DH06_YELLOW, B=DH06_BLUE, W=DH06_WHITE };
static void pixel(uint8_t *p,int x,int y,int ink) {
    if (x>=0 && x<128 && y>=0 && y<128) p[y*128+x]=(uint8_t)ink;
}
static void box(uint8_t *p,int x,int y,int w,int h,int ink,bool outline,bool round) {
    for (int yy=0;yy<h;yy++) for(int xx=0;xx<w;xx++) {
        if(round && (xx==0 || xx==w-1) && (yy==0 || yy==h-1)) continue;
        if(!outline || xx==0 || yy==0 || xx==w-1 || yy==h-1) pixel(p,x+xx,y+yy,ink);
    }
}
static void text(uint8_t *p,int x,int y,const char *s,int ink,bool large) {
    const dh06_glyph_t *font=large?dh06_font5:dh06_font3;
    size_t count=large?dh06_font5_count:dh06_font3_count;
    for (; *s; s++, x += large ? 6 : 4) {
        const unsigned char ch = *s >= 'a' && *s <= 'z' ? *s - 'a' + 'A' : *s;
        for (size_t i = 0; i < count; i++) {
            if (font[i].codepoint != ch) {
                continue;
            }
            for (unsigned yy = 0; yy < font[i].height; yy++) {
                for (unsigned xx = 0; xx < font[i].width; xx++) {
                    if (font[i].rows[yy] & (1u << (font[i].width - 1 - xx))) {
                        pixel(p, x + (int)xx, y + (int)yy, ink);
                    }
                }
            }
            break;
        }
    }
}
static const dh06_icon_t *find_icon(const char *name) {
    for(size_t i=0;i<dh06_icon_count;i++) if(!strcmp(dh06_icons[i].name,name)) return &dh06_icons[i];
    return NULL;
}
static void icon(uint8_t *p,int x,int y,const char *name,int ink) {
    const dh06_icon_t *i=find_icon(name); if(!i) return;
    for(unsigned yy=0;yy<i->height;yy++) for(unsigned xx=0;xx<i->width;xx++)
        if(i->rows[yy] & (1u<<(i->width-1-xx))) pixel(p,x+(int)xx,y+(int)yy,ink);
}

static void draw_header(const struct sv_display_status *status, bool right, uint8_t *p) {
    text(p, 2, 4, right ? "SILAKKA R" : "SILAKKA L", W, false);
    if (!right) {
        text(p, 55, 4, status->linked ? "LINK+" : "LINK-", status->linked ? G : W, false);
    } else if (status->endpoint == SV_ENDPOINT_USB) {
        box(p, 55, 1, 23, 11, B, false, true);
        text(p, 58, 3, "USB", W, true);
    } else if (status->endpoint == SV_ENDPOINT_BLE) {
        char name[6];
        snprintf(name, sizeof(name), "BT%u", (unsigned)(status->profile < 9 ? status->profile + 1 : 9));
        icon(p, 55, 1, "bt_blue_background", B);
        icon(p, 55, 1, "bluetooth", W);
        text(p, 68, 4, name, W, false);
    } else {
        text(p, 55, 4, "OFF", W, false);
    }

    /* Helix-style local battery: fill and percentage refer to the same half. */
    box(p, 109, 3, 16, 8, W, true, false);
    box(p, 125, 5, 2, 4, W, false, false);
    if (status->battery <= 100) {
        char percent[5];
        snprintf(percent, sizeof(percent), "%u%%", (unsigned)status->battery);
        text(p, 106 - (int)strlen(percent) * 4, 4, percent, W, false);
        box(p, 111, 5, status->battery * 12 / 100, 4, status->battery <= 25 ? Y : G,
            false, false);
    } else {
        text(p, 98, 4, "--", W, false);
    }

    box(p, 0, 13, 128, 1, W, false, false);
}

static bool is_pressed(const struct sv_screen_state *state, unsigned slot) {
    return (state->pressed & (UINT32_C(1) << slot)) != 0;
}

static void draw_key(const struct sv_screen_state *state, unsigned slot, uint8_t *p,
                     int cx, int cy, int angle) {
    bool down = is_pressed(state, slot);
    if (angle == 0) {
        box(p, cx - 8, cy - 3, 17, 7, down ? Y : W, !down, false);
    } else {
        /* Rotate the Silakka thumb outlines, leaving text upright. */
        const int cosine = abs(angle) == 1500 ? 97 : 87;
        const int sine = (abs(angle) == 1500 ? 26 : 50) * (angle < 0 ? -1 : 1);
        for (int y = -7; y <= 7; y++) {
            for (int x = -9; x <= 9; x++) {
                const int vx = abs(x * cosine + y * sine);
                const int vy = abs(-x * sine + y * cosine);
                if (vx <= 800 && vy <= 300 && (down || vx > 680 || vy > 185)) {
                    pixel(p, cx + x, cy + y, down ? Y : W);
                }
            }
        }
    }
    char label[SV_PREVIEW_LABEL_SIZE + 1] = {0};
    size_t max_len = angle == 0 ? SV_PREVIEW_LABEL_SIZE : 2;
    memcpy(label, state->preview.labels[slot], max_len);
    const int span = (int)strlen(label) * 4 - 1;
    text(p, cx - span / 2, cy - 2, label, down ? K : W, false);
}

static void draw_keys(const struct sv_screen_state *state, const struct sv_screen_key *keys,
                      uint8_t *p) {
    int min_x = keys[0].x, max_x = keys[0].x, min_y = keys[0].y;
    for (unsigned i = 1; i < SV_PREVIEW_GRID_KEYS; i++) {
        if (keys[i].x < min_x) min_x = keys[i].x;
        if (keys[i].x > max_x) max_x = keys[i].x;
        if (keys[i].y < min_y) min_y = keys[i].y;
    }
    for (unsigned i = 0; i < SV_PREVIEW_GRID_KEYS; i++) {
        const int x = 10 + 108 * (keys[i].x - min_x) / (max_x - min_x);
        const int y = 75 + (keys[i].y - min_y) / 13;
        draw_key(state, i, p, x, y, keys[i].angle);
    }
}

static void draw_controls(const struct sv_screen_state *state, bool right, uint8_t *p) {
    box(p, 0, 119, 128, 1, W, false, false);
    char side[] = {right ? 'R' : 'L', 0};
    text(p, 1, 122, side, W, false);
    char layer[SV_PREVIEW_LAYER_SIZE + 1] = {0};
    memcpy(layer, state->preview.layer, 9);
    const int span = (int)strlen(layer) * 4;
    box(p, 127 - span - 2, 121, span + 2, 7, G, false, true);
    text(p, 127 - span - 1, 122, layer, K, false);

    if (right) {
        const bool down = is_pressed(state, SV_PREVIEW_GRID_KEYS);
        char label[SV_PREVIEW_LABEL_SIZE + 1] = {0};
        memcpy(label, state->preview.labels[SV_PREVIEW_GRID_KEYS], SV_PREVIEW_LABEL_SIZE);
        if (state->encoder < 0) box(p, 10, 121, 11, 7, Y, false, true);
        icon(p, 14, 122, "chevron_left", state->encoder < 0 ? K : W);
        if (down) box(p, 25, 121, 22, 7, Y, false, true);
        icon(p, 26, 123, "push", down ? K : W);
        text(p, 32, 122, label, down ? K : W, false);
        if (state->encoder > 0) box(p, 51, 121, 11, 7, Y, false, true);
        icon(p, 55, 122, "chevron_right", state->encoder > 0 ? K : W);
        return;
    }

    static const char directions[] = "UDLRC";
    for (unsigned i = 0; i < 5; i++) {
        const unsigned slot = SV_PREVIEW_GRID_KEYS + i;
        const bool down = is_pressed(state, slot);
        const int x = 7 + i * 16;
        char label[SV_PREVIEW_LABEL_SIZE + 2] = {directions[i]};
        memcpy(label + 1, state->preview.labels[slot], SV_PREVIEW_LABEL_SIZE);
        if (down) box(p, x - 1, 121, 16, 7, Y, false, true);
        text(p, x, 122, label, down ? K : W, false);
    }
}

void sv_render_screen(const struct sv_screen_state *s,
                      const struct sv_screen_key keys[SV_PREVIEW_GRID_KEYS], bool right,
                      uint8_t p[SV_SCREEN_PIXELS]) {
    memset(p, 0, SV_SCREEN_PIXELS);
    draw_header(&s->status, right, p);
#if defined(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
    uint8_t bee[SV_BEE_PIXELS];
    if (right && !sv_ui_bee_decode(s->animation_frame, bee)) {
        for (unsigned y = 0; y < SV_BEE_HEIGHT; y++) {
            memcpy(p + (14 + y) * SV_SCREEN_SIZE + (SV_SCREEN_SIZE - SV_BEE_WIDTH) / 2,
                   bee + y * SV_BEE_WIDTH, SV_BEE_WIDTH);
        }
    }
#else
    dh06_cat_decode_timeline(s->animation_frame, p + 14 * SV_SCREEN_SIZE, DH06_CAT_PIXELS);
#endif
    static const char *mods[]={"modifier_CTRL","modifier_SHIFT","modifier_ALT","modifier_GUI"};
    for(unsigned i=0;i<4;i++) {
        bool on=(s->status.modifiers & (1u<<i))!=0;
        if(on) box(p,(int)i*14,63,12,8,Y,false,true);
        const dh06_icon_t *ic=find_icon(mods[i]);
        if(ic) icon(p,(int)i*14+(12-ic->width)/2,64,mods[i],on?K:W);
    }
    box(p,58,65,1,4,W,false,false);
    const int lx[]={64,87,106};
    const char *lt[]={"CAPS","NUM","SCRL"};
    const uint8_t lm[]={2,1,4};
    for(unsigned i=0;i<3;i++) {
        bool on=(s->status.locks & lm[i])!=0;
        box(p,lx[i]+1,65,3,3,on?G:W,!on,false);
        text(p,lx[i]+5,64,lt[i],on?G:W,false);
    }

    draw_keys(s, keys, p);
    draw_controls(s, right, p);
}
