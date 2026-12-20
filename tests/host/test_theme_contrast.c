/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * Contrast of every built-in theme: the text roles reach 4.5:1 on the surfaces they are drawn on, and a state colour
 * (green, amber, red) used as text reaches it through ui_color_readable_on(). The state colours themselves are fill
 * and outline colours and are not required to; the Light theme's amber is 2.1:1 on white.
 */
#include <stdio.h>

#include "ui/theme/color_contrast.h"
#include "ui/theme/theme_palette.h"

static int failures;

#define CHECK(cond, ...) \
    do { \
        if (!(cond)) { \
            failures++; \
            printf("FAIL %s:%d: ", __FILE__, __LINE__); \
            printf(__VA_ARGS__); \
            printf("\n"); \
        } \
    } while (0)

static void test_arithmetic(void)
{
    CHECK(ui_color_contrast_x100(0x000000, 0xFFFFFF) == 2100, "black on white is 21:1");
    CHECK(ui_color_contrast_x100(0x777777, 0x777777) == 100, "equal colours are 1:1");
    CHECK(ui_color_contrast_x100(0xFFFFFF, 0x000000) == ui_color_contrast_x100(0x000000, 0xFFFFFF), "symmetric");
    CHECK(ui_color_blend(0xFF0000, 0x0000FF, 0) == 0x0000FF && ui_color_blend(0xFF0000, 0x0000FF, 255) == 0xFF0000, "blend ends");
    CHECK(ui_color_readable_on(0x1A2330, 0xFFFFFF, UI_CONTRAST_TEXT_X100) == 0x1A2330, "a readable colour is kept");
    const uint32_t amber = ui_color_readable_on(0xE6A600, 0xFFFFFF, UI_CONTRAST_TEXT_X100);
    CHECK(amber != 0xE6A600 && ui_color_contrast_x100(amber, 0xFFFFFF) >= UI_CONTRAST_TEXT_X100,
          "amber on white is darkened to %06X", (unsigned)amber);
    const uint32_t red = ui_color_readable_on(0x802020, 0x101010, UI_CONTRAST_TEXT_X100);
    CHECK(ui_color_contrast_x100(red, 0x101010) >= UI_CONTRAST_TEXT_X100, "dark red on near black is lightened");
}

static void test_theme(const theme_entry_t *entry)
{
    const theme_palette_t *p = &entry->palette;
    const uint32_t surfaces[] = {p->card_bg_off, p->card_bg_on, p->content_bg};
    const char *surface_name[] = {"card_bg_off", "card_bg_on", "content_bg"};
    const struct { const char *name; uint32_t color; } text[] = {
        {"text_primary", p->text_primary}, {"text_muted", p->text_muted}, {"text_soft", p->text_soft}};
    const struct { const char *name; uint32_t color; } state[] = {
        {"ok", p->ok}, {"error", p->error}, {"light_icon_on", p->light_icon_on}, {"card_icon_on", p->card_icon_on},
        {"heat_icon_on", p->heat_icon_on}, {"matte_accent", p->matte_accent}};
    for (size_t s = 0; s < 3; s++) {
        for (size_t t = 0; t < sizeof(text) / sizeof(text[0]); t++) {
            CHECK(ui_color_contrast_x100(text[t].color, surfaces[s]) >= UI_CONTRAST_TEXT_X100,
                  "%s: %s on %s is %u/100", entry->id, text[t].name, surface_name[s],
                  (unsigned)ui_color_contrast_x100(text[t].color, surfaces[s]));
        }
        for (size_t t = 0; t < sizeof(state) / sizeof(state[0]); t++) {
            const uint32_t readable = ui_color_readable_on(state[t].color, surfaces[s], UI_CONTRAST_TEXT_X100);
            CHECK(ui_color_contrast_x100(readable, surfaces[s]) >= UI_CONTRAST_TEXT_X100,
                  "%s: %s as text on %s is %u/100 after adjusting", entry->id, state[t].name, surface_name[s],
                  (unsigned)ui_color_contrast_x100(readable, surfaces[s]));
        }
    }
    CHECK(ui_color_contrast_x100(p->state_off, p->card_bg_off) >= UI_CONTRAST_TEXT_X100,
          "%s: state_off on card_bg_off is %u/100", entry->id, (unsigned)ui_color_contrast_x100(p->state_off, p->card_bg_off));
    CHECK(ui_color_contrast_x100(p->state_on, p->card_bg_on) >= UI_CONTRAST_TEXT_X100,
          "%s: state_on on card_bg_on is %u/100", entry->id, (unsigned)ui_color_contrast_x100(p->state_on, p->card_bg_on));
}

int main(void)
{
    test_arithmetic();
    const theme_entry_t *list[16];
    const size_t count = theme_palette_builtin_list(list);
    CHECK(count >= 6, "built-in themes: %zu", count);
    for (size_t i = 0; i < count; i++) {
        test_theme(list[i]);
    }
    printf("theme contrast: %s (%zu themes)\n", failures == 0 ? "ok" : "FAILED", count);
    return failures == 0 ? 0 : 1;
}
