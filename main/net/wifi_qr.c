/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "net/wifi_qr.h"

#include <stdbool.h>
#include <string.h>

static bool append(char *out, size_t out_len, size_t *used, const char *text, bool escape)
{
    for (; *text != '\0'; ++text) {
        bool special = escape && strchr("\\;,:\"", *text) != NULL;
        if (*used + (special ? 2U : 1U) >= out_len) {
            return false;
        }
        if (special) {
            out[(*used)++] = '\\';
        }
        out[(*used)++] = *text;
    }
    out[*used] = '\0';
    return true;
}

size_t wifi_qr_payload(char *out, size_t out_len, const char *ssid, const char *password)
{
    if (out == NULL || out_len == 0U) {
        return 0U;
    }
    out[0] = '\0';
    if (ssid == NULL || ssid[0] == '\0') {
        return 0U;
    }
    bool open = password == NULL || password[0] == '\0';
    size_t used = 0U;
    bool ok = append(out, out_len, &used, open ? "WIFI:T:nopass;S:" : "WIFI:T:WPA;S:", false)
              && append(out, out_len, &used, ssid, true)
              && (open || (append(out, out_len, &used, ";P:", false) && append(out, out_len, &used, password, true)))
              && append(out, out_len, &used, ";;", false);
    if (!ok) {
        out[0] = '\0';
        return 0U;
    }
    return used;
}
