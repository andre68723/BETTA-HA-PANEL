/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#pragma once

#include "esp_netif.h"

esp_err_t setup_portal_dns_start(esp_netif_t *ap);
esp_err_t setup_portal_dns_stop(void);
