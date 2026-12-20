/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#define WIFI_IPV4_TEXT_LEN 16

struct cJSON;

typedef struct {
    /* Octets in display order, with the first in the most significant byte. Zero IP means DHCP. */
    uint32_t ip;
    uint32_t netmask;
    uint32_t gateway;
    uint32_t dns;
} wifi_ipv4_t;

bool wifi_ipv4_equal(const wifi_ipv4_t *first, const wifi_ipv4_t *second);
void wifi_ipv4_format(uint32_t address, char out[WIFI_IPV4_TEXT_LEN]);
/* NULL (missing) is handled by the caller. A JSON null explicitly selects DHCP. */
bool wifi_ipv4_from_json(const struct cJSON *item, wifi_ipv4_t *out);
bool wifi_ipv4_add_json(struct cJSON *parent, const char *key, const wifi_ipv4_t *config);
