/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <pandakb/theme.h>
int main(void) {
    uint8_t theme = SV_PANDA;
    struct sv_theme_gesture g = {0};
    assert(!sv_theme_turn(&g,&theme,1) && theme == SV_PANDA);
    sv_theme_hold(&g);
    assert(sv_theme_release(&g));
    sv_theme_hold(&g);
    assert(sv_theme_turn(&g,&theme,1) && theme == SV_ORBIT);
    assert(sv_theme_turn(&g,&theme,-2) && theme == SV_METER);
    assert(sv_theme_turn(&g,&theme,1) && theme == SV_PANDA);
    assert(!sv_theme_release(&g));
    sv_theme_hold(&g);
    assert(sv_theme_turn(&g,&theme,12) && theme == SV_PANDA);
    assert(!sv_theme_release(&g));
    assert(!sv_theme_release(&g));
    for (int i=0;i<6;i++) assert(sv_theme_step(i,-1)==(i+5)%6);
    puts("PASS: Enter taps, clockwise/counterclockwise wrap and no Enter on theme change");
}
