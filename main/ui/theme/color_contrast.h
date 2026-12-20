/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * WCAG contrast arithmetic on 0xRRGGBB colours. Pure functions, no LVGL: the host tests and the widgets share them.
 */
#pragma once

#include <stdint.h>

/* Minimum contrast of text (WCAG AA), in hundredths. */
#define UI_CONTRAST_TEXT_X100 450
/* Minimum contrast of a disabled control's label: not required by WCAG, kept legible from a distance. */
#define UI_CONTRAST_DISABLED_X100 300

/* Contrast ratio of two colours in hundredths (21:1 -> 2100). */
uint32_t ui_color_contrast_x100(uint32_t a, uint32_t b);

/* fg mixed with bg; alpha 0 gives bg, 255 gives fg. */
uint32_t ui_color_blend(uint32_t fg, uint32_t bg, uint8_t alpha);

/* fg moved toward black or white, whichever reaches min_x100 against bg with the smaller change, keeping its hue as
 * far as possible. fg itself when it already reaches it. Black or white when neither does. */
uint32_t ui_color_readable_on(uint32_t fg, uint32_t bg, uint32_t min_x100);
