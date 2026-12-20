/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "net/wifi_scan_merge.h"

#include <string.h>

void wifi_scan_merge_add(wifi_mgr_scan_result_t *results, size_t *count, size_t max, const wifi_mgr_scan_result_t *ap)
{
    if (results == NULL || count == NULL || ap == NULL || max == 0 || ap->ssid[0] == '\0') {
        return;
    }
    wifi_mgr_scan_result_t entry = *ap;
    size_t at = 0;
    while (at < *count && strcmp(results[at].ssid, entry.ssid) != 0) {
        at++;
    }
    if (at < *count) {
        const bool connected = entry.connected || results[at].connected;
        if (entry.rssi <= results[at].rssi) {
            results[at].connected = connected;
            return;
        }
        entry.connected = connected;
    } else if (*count < max) {
        (*count)++;
    } else {
        at = max - 1; /* weakest */
        if (entry.rssi <= results[at].rssi) {
            return;
        }
    }
    while (at > 0 && results[at - 1].rssi < entry.rssi) {
        results[at] = results[at - 1];
        at--;
    }
    results[at] = entry;
}
