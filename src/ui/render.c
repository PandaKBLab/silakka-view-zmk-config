/* SPDX-License-Identifier: MIT
 * Color View Studio paired themes. Coordinates are logical, before R2 mount compensation.
 */
#include "render.h"
#include <stdio.h>
#include <string.h>
#include "assets/dh06_fonts.h"
#include <sv_animation.inc>
#include "assets/meter_arc.inc"

enum { BLACK, RED, GREEN, YELLOW, BLUE, MAGENTA, CYAN, WHITE };
enum { SCENE_TOP = 16, SCENE_HEIGHT = 96 };
enum { SV_BANK_INDEX = 2 * SV_BANK_FRAMES * SCENE_HEIGHT };
_Static_assert(SV_FRAME_COUNT % SV_BANK_FRAMES == 0, "Incomplete animation bank");
_Static_assert(sizeof(bank_offsets) / sizeof(bank_offsets[0]) ==
               (SV_THEME_COUNT - 1) * (SV_FRAME_COUNT / SV_BANK_FRAMES) + 1, "Missing animation banks");

/* Only the display work queue renders. No allocation on the key or SPI paths. */
static uint8_t bank[SV_BANK_CAPACITY];
static size_t bank_used;
static int cached_bank = -1;

static unsigned read_le16(const uint8_t *p) {
    return p[0] | ((unsigned)p[1] << 8);
}

static bool load_bank(unsigned id) {
    if (cached_bank == (int)id) return true;
    const size_t end = bank_offsets[id + 1];
    size_t src = bank_offsets[id], dst = 0;
    cached_bank = -1;
    if (src >= end || end > sizeof(bank_bytes)) return false;
    while (src < end) {
        unsigned flags = bank_bytes[src++];
        for (unsigned bit = 0; bit < 8 && src < end; ++bit, flags >>= 1) {
            if (flags & 1u) {
                if (end - src < 2) return false;
                unsigned pair = read_le16(&bank_bytes[src]);
                src += 2;
                unsigned distance = pair & 4095u;
                unsigned count = (pair >> 12) + 3;
                if (!distance || distance > dst || count > sizeof(bank) - dst) return false;
                /* LZSS matches can overlap the data being written. */
                while (count--) {
                    bank[dst] = bank[dst - distance];
                    ++dst;
                }
            } else {
                if (dst == sizeof(bank)) return false;
                bank[dst++] = bank_bytes[src++];
            }
        }
    }
    if (dst <= SV_BANK_INDEX) return false;
    bank_used = dst;
    cached_bank = (int)id;
    return true;
}

static void rect(uint8_t *p, int x, int y, int w, int h, uint8_t color) {
    for (int row = 0; row < h; row++) {
        memset(p + (y + row) * SV_SCREEN_SIZE + x, color, w);
    }
}

static void symbol(uint8_t *p, int x, int y, const uint32_t *rows,
                   int width, int height, uint8_t color) {
    for (int r = 0; r < height; r++) {
        for (int c = 0; c < width; c++) {
            if (rows[r] & (1u << (width - 1 - c))) {
                p[(y + r) * SV_SCREEN_SIZE + x + c] = color;
            }
        }
    }
}

static void label(uint8_t *p, const char *s, int x, int y, int w, int h, uint8_t color) {
    size_t len = strlen(s);
    const bool large = (int)len * 6 - 1 <= w;
    const int step = large ? 6 : 4;
    const dh06_glyph_t *font = large ? dh06_font5 : dh06_font3;
    const size_t count = large ? dh06_font5_count : dh06_font3_count;
    if ((int)len * step > w + 1) len = (w + 1) / step;
    x += (w + 1 - (int)len * step) / 2;
    y += (h - (large ? 7 : 5)) / 2;
    for (size_t i = 0; i < len; i++, x += step) {
        const unsigned char ch = s[i] >= 'a' && s[i] <= 'z' ? s[i] - 'a' + 'A' : s[i];
        for (size_t j = 0; j < count; j++) {
            if (font[j].codepoint != ch) continue;
            for (unsigned r = 0; r < font[j].height; r++) {
                for (unsigned c = 0; c < font[j].width; c++) {
                    if (font[j].rows[r] & (1u << (font[j].width - 1 - c))) {
                        p[(y + r) * SV_SCREEN_SIZE + x + c] = color;
                    }
                }
            }
            break;
        }
    }
}

static void header(uint8_t *p, const struct sv_screen_state *s) {
    static const uint32_t bluetooth[] = {24,28,22,403,214,120,120,214,403,22,28,24};
    static const uint32_t usb[] = {896,1984,8128,15236,487430,1048575,1048575,461830,1780,1008,240,240};
    static const uint32_t plug[] = {10,10,31,17,14,4,4};
    static const uint32_t off[] = {51,30,12,30,51};
    static const uint32_t profiles[][7] = {
        {12,28,12,12,12,12,30}, {14,27,3,6,12,24,31}, {30,3,3,14,3,3,30},
        {11,27,27,27,31,3,3}, {31,24,24,30,3,3,30},
    };
    const char *link = "OFF";
    char profile[] = "BT1";
    if (s->profile < 5) profile[2] += s->profile;
    if (s->endpoint == SV_USB) {
        symbol(p, 5, 2, usb, 20, 12, GREEN);
        link = "USB";
    } else if (s->endpoint == SV_BLE && s->profile < 5) {
        symbol(p, 5, 2, bluetooth, 9, 12, BLUE);
        symbol(p, 16, 7, profiles[s->profile], 5, 7, BLUE);
        link = profile;
    } else if (s->endpoint == SV_SPLIT) {
        symbol(p, 5, 2, bluetooth, 9, 12, CYAN);
        link = "LNK";
    } else {
        symbol(p, 7, 5, off, 6, 5, RED);
        rect(p, 4, 15, 120, 1, WHITE);
    }
    label(p, link, 27, 0, 17, 16, s->endpoint == SV_BLE ? GREEN : WHITE);
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    /* Keep the USB/OFF label and the power plug. The selected slot occupies
     * columns 58..74 before the battery at 79. BLE already shows BTn. */
    if ((s->endpoint == SV_USB || s->endpoint == SV_OFF) && s->profile < 5) {
        uint8_t color = s->profile_state == SV_PROFILE_CONNECTED ? GREEN :
                        s->profile_state == SV_PROFILE_OFFLINE ? YELLOW : CYAN;
        label(p, profile, 58, 0, 17, 16, color);
    }
#endif
    if (s->usb_power) symbol(p, 49, 4, plug, 5, 7, WHITE);

    /* R2 exposes USB power, but no charger status signal. */
    const uint8_t edge = s->battery == 0 ? RED : WHITE;
    rect(p, 80, 2, 13, 1, edge);
    rect(p, 80, 13, 13, 1, edge);
    rect(p, 79, 3, 1, 10, edge);
    rect(p, 93, 3, 1, 10, edge);
    rect(p, 94, 6, 2, 4, edge);
    rect(p, 96, 7, 1, 2, edge);
    if (s->battery <= 100) {
        const int bars = (s->battery + 24) / 25;
        const uint8_t fill = bars < 2 ? RED : bars == 2 ? YELLOW : GREEN;
        for (int i = 0; i < bars; i++) rect(p, 81 + 3 * i, 4, 2, 8, fill);
    } else {
        rect(p, 84, 7, 5, 1, WHITE);
    }
}

static void panda_readout(uint8_t *p, const struct sv_screen_state *s) {
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    static const uint32_t bolt[] = {4,12,24,62,12,24,16};
    char speed[4];
    snprintf(speed, sizeof(speed), "%u", (unsigned)s->wpm);
    for (int i = 0; i < 4; i++) {
        rect(p, 12 + 4 * i, 121 - 2 * i, 3, 2 + 2 * i, s->wpm > i * 30 ? YELLOW : WHITE);
    }
    label(p, speed, 33, 112, 28, 16, WHITE);
    label(p, "WPM", 67, 112, 23, 16, WHITE);
    symbol(p, 109, 116, bolt, 7, 7, YELLOW);
#else
    static const uint32_t bamboo[] = {18,28,73,107,62,8,8};
    char tag[5];
    snprintf(tag, sizeof(tag), "L%u", (unsigned)s->layer.index);
    const char *name = s->layer.name[0] ? s->layer.name : tag;
    const int width = (int)strlen(name) * 6 + 5;
    const int span = width > 74 ? 74 : width;
    const int x = (96 - span) / 2;
    rect(p, x + 1, 114, 20, 11, CYAN);
    rect(p, x, 115, 22, 9, CYAN);
    label(p, tag, x, 114, 22, 11, BLACK);
    label(p, name, x + 31, 112, span, 16, WHITE);
    if (span < 54) symbol(p, 109, 116, bamboo, 7, 7, GREEN);
#endif
}


static void fitted(uint8_t *p, const char *s, int x, int y, int w, int h,
                   uint8_t color, int max_scale) {
    int len = (int)strlen(s), scale = max_scale;
    if (!len) return;
    while (scale > 1 && ((len*6-1)*scale > w || 7*scale > h)) scale--;
    if ((len*6-1)*scale > w || 7*scale > h) {
        label(p,s,x,y,w,h,color);
        return;
    }
    x += (w-(len*6-1)*scale)/2;
    y += (h-7*scale)/2;
    for (int i=0;i<len;i++,x+=6*scale) {
        const unsigned char ch = s[i]>='a' && s[i]<='z' ? s[i]-'a'+'A' : s[i];
        for (size_t j=0;j<dh06_font5_count;j++) {
            if (dh06_font5[j].codepoint != ch) continue;
            for (unsigned r=0;r<dh06_font5[j].height;r++)
                for (unsigned c=0;c<dh06_font5[j].width;c++)
                    if (dh06_font5[j].rows[r] & (1u<<(dh06_font5[j].width-1-c)))
                        rect(p,x+c*scale,y+r*scale,scale,scale,color);
            break;
        }
    }
}
static void tag(uint8_t *p,const char *s,int x,int y,int w,uint8_t c) {
    rect(p,x+1,y,w-2,11,c); rect(p,x,y+1,w,9,c);
    fitted(p,s,x,y,w,11,BLACK,1);
}
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
static void graph(uint8_t *p,const struct sv_screen_state *s,int x,int bottom,int count,uint8_t c) {
    int peak=1;
    for (int i=19-count;i<19;i++) if(s->history[i]>peak) peak=s->history[i];
    for (int i=0;i<count;i++) {
        int h=1+(8*s->history[19-count+i]+peak/2)/peak;
        rect(p,x+4*i,bottom-h,3,h,c);
    }
}
#else
static void ticks(uint8_t *p,int x,int y,int count,uint8_t c) {
    for(int i=0;i<4;i++) rect(p,x+4*i,y-2*i,3,2+i*2,i<count?c:WHITE);
}
#endif
static void values(const struct sv_screen_state *s,char number[8],const char **name) {
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    snprintf(number,8,"%u",(unsigned)s->wpm); *name="WPM";
#else
    snprintf(number,8,"L%u",(unsigned)s->layer.index);
    *name=s->layer.name[0]?s->layer.name:number;
#endif
}
static void themed_readout(uint8_t *p,const struct sv_screen_state *s) {
    char number[8]; const char *name;
    values(s,number,&name);
    switch(s->theme) {
    case SV_ORBIT:
        for(int side=0;side<2;side++){
            int x=side?117:6; rect(p,x,116,5,1,CYAN); rect(p,x,122,5,1,CYAN);
            rect(p,side?121:6,116,1,7,CYAN);
        }
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
        graph(p,s,15,124,11,CYAN); fitted(p,number,61,112,28,16,WHITE,1);
        fitted(p,name,89,112,24,16,CYAN,1);
#else
        fitted(p,number,13,112,22,16,CYAN,1); fitted(p,name,35,112,54,16,WHITE,1);
        for(int i=0;i<6;i++) rect(p,91+4*i,118,3,3,i==s->layer.index%6?CYAN:WHITE);
#endif
        break;
    case SV_ANALOG:
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
        tag(p,"B",9,114,13,CYAN); fitted(p,number,24,112,25,16,WHITE,1);
        fitted(p,name,50,112,48,16,MAGENTA,1);
        for(int x=100;x<=111;x+=11) for(int i=-3;i<=3;i++)
            rect(p,x,119+i,6-(i<0?-i:i),1,CYAN);
#else
        tag(p,"A",9,114,13,MAGENTA); fitted(p,number,24,112,25,16,CYAN,1);
        fitted(p,name,50,112,48,16,WHITE,1); ticks(p,102,121,3,MAGENTA);
#endif
        break;
    case SV_EYES: {
        static const char *mods[]={"CTRL","ALT","SFT","GUI"};
        static const unsigned masks[]={0x11,0x44,0x22,0x88};
        int x=4;
        for(unsigned i=0;i<4;i++) {
            int w=i==0?31:25;
            if(s->mods&masks[i]) rect(p,x,113,w,13,YELLOW);
            else { rect(p,x,113,w,1,WHITE); rect(p,x,125,w,1,WHITE);
                   rect(p,x,113,1,13,WHITE);rect(p,x+w-1,113,1,13,WHITE); }
            fitted(p,mods[i],x,113,w,13,s->mods&masks[i]?BLACK:WHITE,1);
            x+=w+4;
        }
        break;
    }
    case SV_QUEST:
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
        { static const uint32_t coin[]={31,51,45,45,51,31};
          static const int thresholds[]={10,12,15,18,21,23};
          char coins[4]; unsigned count=0;
          if(s->frame<56) for(unsigned i=0;i<6;i++) if(s->frame>=thresholds[i]) count++;
          snprintf(coins,sizeof(coins),"0%u",count);
          symbol(p,8,116,coin,7,6,YELLOW); fitted(p,"X",18,112,8,16,WHITE,1);
          fitted(p,coins,26,112,14,16,YELLOW,1); }
#else
        { static const uint32_t heart[]={54,127,127,62,28,8};
          for(int x=7;x<=27;x+=10) symbol(p,x,117,heart,7,6,RED); }
#endif
        fitted(p,number,41,112,25,16,YELLOW,1); fitted(p,name,67,112,49,16,WHITE,1);
        rect(p,120,118,2,3,GREEN);
        break;
    case SV_METER:
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
        graph(p,s,26,124,19,CYAN);
#else
        { unsigned start=s->layer.index>=4?1:0;
          for(unsigned i=0;i<7;i++) {
              char id[2]={(char)('0'+start+i),0}; int x=5+i*17;
              if(start+i==s->layer.index) tag(p,id,x,114,15,CYAN);
              else fitted(p,id,x,114,15,11,WHITE,1);
          } }
#endif
        break;
    case SV_RALLY: {
        static const uint32_t flag[] = {408,408,102,102,408,408,256,256,256};
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
        symbol(p,5,116,flag,9,9,CYAN);
        fitted(p,number,17,112,27,16,WHITE,1);
        fitted(p,name,45,112,24,16,CYAN,1);
        graph(p,s,76,124,12,CYAN);
#else
        symbol(p,5,116,flag,9,9,MAGENTA);
        tag(p,number,20,114,25,MAGENTA);
        fitted(p,name,48,112,77,16,WHITE,1);
#endif
        break;
    }
    default: panda_readout(p,s); break;
    }
}

static void eye_data(uint8_t *p,const struct sv_screen_state *s) {
    char number[8]; const char *name; values(s,number,&name);
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    char data[16]; snprintf(data,sizeof(data),"%s WPM",number);
    fitted(p,data,4,86,120,22,WHITE,2);
#else
    tag(p,number,5,92,24,YELLOW);
    fitted(p,name,32,86,92,22,WHITE,2);
#endif
}
static void gauge(uint8_t *p,const struct sv_screen_state *s) {
    char number[8]; const char *name; values(s,number,&name);
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    const unsigned max=120, amount=s->wpm;
#else
    const unsigned max=7, amount=s->layer.index;
#endif
    const unsigned stop=amount>=max?40:(40*amount+max/2)/max;
    for (unsigned i=0;i<sizeof(meter_arc)/sizeof(*meter_arc);i++) {
        const uint8_t *point=meter_arc[i];
        if(point[2]<=stop || point[3]) p[point[1]*128+point[0]]=point[2]<=stop?CYAN:WHITE;
    }
    for(unsigned i=0;i<16;i++) {
        unsigned x=meter_pointer[stop][i][0], y=meter_pointer[stop][i][1];
        if(x<128 && y>=16 && y<112) p[y*128+x]=WHITE;
    }
#ifndef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    for(int i=0;i<3;i++) for(int dx=-7;dx<=7;dx++)
        rect(p,64+dx,40+3*i+(7-(dx<0?-dx:dx))/2,1,2,CYAN);
#else
    for(int i=0;i<3;i++) for(int n=-4;n<=4;n++)
        rect(p,58+7*i-(n<0?-n:n),44+n,3,1,(int)(s->frame/2)%3==i?WHITE:CYAN);
#endif
    fitted(p,number,17,53,94,31,WHITE,4);
    fitted(p,name,19,86,90,13,CYAN,1);
    fitted(p,"0",15,105,18,7,WHITE,1);
#ifdef CONFIG_ZMK_SPLIT_ROLE_CENTRAL
    fitted(p,"120",88,105,26,7,WHITE,1);
#else
    fitted(p,"7",98,105,16,7,WHITE,1);
#endif
}

void sv_render_bars(const struct sv_screen_state *s, uint8_t p[SV_SCREEN_PIXELS]) {
    memset(p, BLACK, SCENE_TOP * SV_SCREEN_SIZE);
    memset(p + 112 * SV_SCREEN_SIZE, BLACK, 16 * SV_SCREEN_SIZE);
    header(p, s);
    themed_readout(p, s);
}

/* Deduplicated rows; each byte stores (length - 1) in the top five bits. */
static void decode_row(uint8_t *dst, const uint8_t *runs, size_t size, size_t pos) {
    unsigned x=0;
    while(x<SV_SCREEN_SIZE && pos<size) {
        const unsigned run=runs[pos++];
        unsigned len=(run>>3)+1;
        if(len>SV_SCREEN_SIZE-x) len=SV_SCREEN_SIZE-x;
        memset(dst+x,run&7u,len); x+=len;
    }
    if(x<SV_SCREEN_SIZE) memset(dst+x,BLACK,SV_SCREEN_SIZE-x);
}
void sv_render_artwork(const struct sv_screen_state *s, uint8_t p[SV_SCREEN_PIXELS]) {
    const unsigned frame = s->frame % SV_FRAME_COUNT;
    const unsigned first = (frame % SV_BANK_FRAMES) * SCENE_HEIGHT;
    const unsigned theme = s->theme < SV_THEME_COUNT ? s->theme : SV_THEME_DEFAULT;
    /* Meter is drawn procedurally and has no entry in the animation banks. */
    const unsigned animation = theme > SV_METER ? theme - 1 : theme;
    uint8_t *scene = p + SCENE_TOP * SV_SCREEN_SIZE;
    if (theme == SV_METER || !load_bank((animation * SV_FRAME_COUNT + frame) / SV_BANK_FRAMES)) {
        memset(scene, BLACK, SCENE_HEIGHT * SV_SCREEN_SIZE);
        return;
    }
    for (unsigned y = 0; y < SCENE_HEIGHT; ++y) {
        size_t offset = read_le16(&bank[2 * (first + y)]);
        decode_row(scene + y * SV_SCREEN_SIZE, bank, bank_used, SV_BANK_INDEX + offset);
    }
}
void sv_render_screen(const struct sv_screen_state *s, uint8_t p[SV_SCREEN_PIXELS]) {
    sv_render_artwork(s,p);
    if(s->theme==SV_EYES) eye_data(p,s);
    else if(s->theme==SV_METER) gauge(p,s);
    sv_render_bars(s,p);
}
