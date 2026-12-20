/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* DNS header, longest encoded name, question fields and one IPv4 answer. */
#define SETUP_PORTAL_DNS_PACKET_SIZE (12U + 255U + 4U + 16U)

size_t setup_portal_dns_reply(uint8_t *packet, size_t query_len, size_t capacity, uint32_t ipv4_be);
bool setup_portal_is_probe(const char *uri);
