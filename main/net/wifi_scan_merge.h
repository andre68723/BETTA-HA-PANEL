/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * Scan result list with one entry per network name (mesh, several access points).
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "app_config.h"

typedef struct {
    char ssid[APP_WIFI_SSID_MAX_LEN];
    int8_t rssi;
    uint8_t authmode;
    uint8_t channel;
    uint8_t bssid[6];
    bool connected;
} wifi_mgr_scan_result_t;

/* Adds one access point. Hidden networks (empty name) are skipped; for a known name the strongest access point wins and
 * `connected` is kept. A full list drops its weakest entry for a stronger one. The list stays sorted by signal. */
void wifi_scan_merge_add(wifi_mgr_scan_result_t *results, size_t *count, size_t max, const wifi_mgr_scan_result_t *ap);
