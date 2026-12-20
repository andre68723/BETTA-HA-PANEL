/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#pragma once

#include "esp_err.h"
#include "net/wifi_ipv4.h"

#define WIFI_IPV4_TRIAL_SECONDS 120

/* A running trial exposes its candidate until confirmed or the panel reboots. */
esp_err_t wifi_ipv4_trial_start(const wifi_ipv4_t *config);
const wifi_ipv4_t *wifi_ipv4_trial_candidate(void);
esp_err_t wifi_ipv4_trial_confirm(uint32_t local_address);
