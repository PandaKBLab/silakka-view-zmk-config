/* SPDX-License-Identifier: MIT */
#include <assert.h>
#include <stdio.h>
#include <pandakb/theme.h>
int main(void) {
    assert(SV_THEME_DEFAULT == SV_RALLY && SV_THEME_COUNT == 7);
    assert(sv_theme_step(SV_THEME_DEFAULT, -1) == SV_METER);
    assert(sv_theme_step(SV_THEME_DEFAULT, 1) == SV_PANDA);
    uint8_t theme = SV_PANDA;
    struct sv_theme_gesture g = {0};
    assert(!sv_theme_direction(&g,&theme,57,true));
    g.held = true;
    assert(!sv_theme_direction(&g,&theme,57,false)); /* previously pressed ordinary arrow */
    assert(!sv_theme_direction(&g,&theme,55,true)); /* other direction unaffected */
    assert(sv_theme_direction(&g,&theme,57,true) && theme == SV_ORBIT);
    assert(sv_theme_direction(&g,&theme,57,true) && theme == SV_ORBIT); /* repeat */
    assert(sv_theme_direction(&g,&theme,57,false));
    assert(sv_theme_direction(&g,&theme,56,true) && theme == SV_PANDA);
    assert(sv_theme_direction(&g,&theme,56,false));
    assert(sv_theme_direction(&g,&theme,56,true) && theme == SV_RALLY);
    g.held = false; /* combo released before captured arrow */
    assert(sv_theme_direction(&g,&theme,56,false));
    assert(!sv_theme_direction(&g,&theme,56,true));
    assert(!sv_theme_direction(&g,&theme,56,false));
    g.held = true;
    assert(sv_theme_direction(&g,&theme,57,true) && theme == SV_PANDA);
    assert(sv_theme_direction(&g,&theme,57,false));
    /* Holding the thumbs across several taps should not require re-arming. */
    for (unsigned i = 0; i < 2 * SV_THEME_COUNT; ++i) {
        assert(!sv_theme_direction(&g, &theme, 50, true));
        assert(!sv_theme_direction(&g, &theme, 51, true));
        assert(!sv_theme_direction(&g, &theme, 59, true));
        assert(sv_theme_direction(&g, &theme, SV_ARROW_RIGHT_POS, true));
        assert(sv_theme_direction(&g, &theme, SV_ARROW_RIGHT_POS, false));
        assert(theme == (i + 1) % SV_THEME_COUNT);
    }
    assert(!g.captured);
    for (int i = 0; i < SV_THEME_COUNT; ++i) {
        assert(sv_theme_step(i, -1) == (i + SV_THEME_COUNT - 1) % SV_THEME_COUNT);
    }
    puts("PASS: Space+Enter combo direction selection, wrap, swallowed matching release, ordinary arrow passthrough");
}
