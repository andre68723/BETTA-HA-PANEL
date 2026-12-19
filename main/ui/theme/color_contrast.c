/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "ui/theme/color_contrast.h"

#include <math.h>

/* Relative luminance in 1/10000 (sRGB, WCAG 2.x). */
static uint32_t luminance_x10000(uint32_t rgb)
{
    double lum = 0.0;
    const double weight[3] = {0.2126, 0.7152, 0.0722};
    for (int i = 0; i < 3; i++) {
        double c = ((rgb >> (16 - 8 * i)) & 0xFF) / 255.0;
        lum += weight[i] * (c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4));
    }
    return (uint32_t)(lum * 10000.0 + 0.5);
}

uint32_t ui_color_contrast_x100(uint32_t a, uint32_t b)
{
    uint32_t la = luminance_x10000(a), lb = luminance_x10000(b);
    if (la < lb) {
        uint32_t t = la;
        la = lb;
        lb = t;
    }
    return ((la + 500) * 100) / (lb + 500);
}

uint32_t ui_color_blend(uint32_t fg, uint32_t bg, uint8_t alpha)
{
    uint32_t out = 0;
    for (int shift = 16; shift >= 0; shift -= 8) {
        uint32_t f = (fg >> shift) & 0xFF, b = (bg >> shift) & 0xFF;
        out |= ((f * alpha + b * (255 - alpha) + 127) / 255) << shift;
    }
    return out;
}

uint32_t ui_color_readable_on(uint32_t fg, uint32_t bg, uint32_t min_x100)
{
    if (ui_color_contrast_x100(fg, bg) >= min_x100) {
        return fg;
    }
    const uint32_t toward[2] = {0x000000, 0xFFFFFF};
    for (int step = 1; step <= 20; step++) {
        /* try darkening and lightening by the same amount; the smaller change that works wins */
        for (int i = 0; i < 2; i++) {
            uint32_t candidate = ui_color_blend(toward[i], fg, (uint8_t)(step * 255 / 20));
            if (ui_color_contrast_x100(candidate, bg) >= min_x100) {
                return candidate;
            }
        }
    }
    return ui_color_contrast_x100(0x000000, bg) >= ui_color_contrast_x100(0xFFFFFF, bg) ? 0x000000 : 0xFFFFFF;
}
