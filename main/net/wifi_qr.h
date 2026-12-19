/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * Text of the "join this Wi-Fi" QR code that phone cameras understand: WIFI:T:WPA;S:<ssid>;P:<password>;;
 */
#pragma once

#include <stddef.h>

/* Room for a 32-byte SSID and a 63-byte password with every character escaped. */
#define WIFI_QR_PAYLOAD_MAX_LEN 224U

/* Writes the payload with \ ; , : and " escaped by a backslash; an empty password means an open network.
 * Returns the length, or 0 (and an empty string) without an SSID or if the buffer is too small.
 * The result contains the password: do not log it. */
size_t wifi_qr_payload(char *out, size_t out_len, const char *ssid, const char *password);
