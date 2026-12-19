/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * Wi-Fi scan list: one entry per SSID, strongest access point.
 */
#include <stdio.h>
#include <string.h>

#include "net/wifi_scan_merge.h"

static wifi_mgr_scan_result_t ap(const char *ssid, int rssi, int channel, bool connected)
{
    wifi_mgr_scan_result_t r = { .rssi = (int8_t)rssi, .channel = (uint8_t)channel, .connected = connected };
    snprintf(r.ssid, sizeof(r.ssid), "%s", ssid);
    return r;
}

int main(void)
{
    int failures = 0;
#define CHECK(c) do { if (!(c)) { failures++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)
    wifi_mgr_scan_result_t list[3];
    size_t count = 0;
    const wifi_mgr_scan_result_t in[] = {
        ap("mesh", -70, 1, true), ap("", -30, 6, false), ap("other", -60, 6, false),
        ap("mesh", -45, 11, false), ap("mesh", -80, 3, false),
    };
    for (size_t i = 0; i < sizeof(in) / sizeof(in[0]); i++) {
        wifi_scan_merge_add(list, &count, 3, &in[i]);
    }
    CHECK(count == 2);
    CHECK(strcmp(list[0].ssid, "mesh") == 0 && list[0].rssi == -45 && list[0].channel == 11 && list[0].connected);
    CHECK(strcmp(list[1].ssid, "other") == 0 && !list[1].connected);

    /* full list: a weaker network is dropped, a stronger one replaces the weakest */
    const wifi_mgr_scan_result_t more[] = { ap("c", -65, 1, false), ap("weak", -90, 1, false), ap("strong", -20, 1, false) };
    for (size_t i = 0; i < 3; i++) {
        wifi_scan_merge_add(list, &count, 3, &more[i]);
    }
    CHECK(count == 3);
    CHECK(strcmp(list[0].ssid, "strong") == 0);
    CHECK(strcmp(list[1].ssid, "mesh") == 0);
    CHECK(strcmp(list[2].ssid, "other") == 0);

    if (failures == 0) {
        printf("wifi scan merge: ok\n");
    }
    return failures != 0;
}
