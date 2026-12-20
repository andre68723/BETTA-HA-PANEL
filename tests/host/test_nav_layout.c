/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * Navigation bar in compact mode: the shown tab keeps its whole title while the bar has room.
 */
#include <stdio.h>

#include "ui/nav_layout.h"

int main(void)
{
    int failures = 0;
#define CHECK(c) do { if (!(c)) { failures++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
    nav_layout_t l;
    int wt[NAV_MAX_TABS];
    for (int i = 0; i < NAV_MAX_TABS; i++) wt[i] = 130; /* "Bedienen" */
    /* seven pages on the 4-inch panel: compact, the shown tab as wide as its title needs, all tabs inside the bar */
    nav_layout_compute(&l, 720, 7, 0, wt);
    CHECK(l.compact && l.tab[0].show_title && l.tab[0].w >= NAV_TAB_OVERHEAD + 130);
    for (int i = 0; i < 7; i++) {
        CHECK(l.tab[i].w >= NAV_COMPACT_MIN_W && l.tab[i].x >= NAV_MARGIN && l.tab[i].x + l.tab[i].w <= 720 - NAV_MARGIN);
        if (i > 0) CHECK(l.tab[i].x >= l.tab[i - 1].x + l.tab[i - 1].w + NAV_GAP);
    }
    /* never more than half of the bar, and the page limit still fits */
    wt[0] = 900;
    nav_layout_compute(&l, 720, 7, 0, wt);
    CHECK(l.tab[0].w <= 720 / 2);
    const int max4 = nav_layout_max_pages(720);
    for (int i = 0; i < NAV_MAX_TABS; i++) wt[i] = 400;
    for (int shown = 0; shown < max4; shown++) {
        nav_layout_compute(&l, 720, max4, shown, wt);
        CHECK(l.tab[max4 - 1].x + l.tab[max4 - 1].w <= 720 - NAV_MARGIN);
    }
    printf("nav layout: %s\n", failures == 0 ? "ok" : "FAILED");
    return failures == 0 ? 0 : 1;
}
