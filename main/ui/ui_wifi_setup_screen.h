/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * The Wi-Fi setup screen on the boot splash, shared by the firmware and the simulator.
 */
#pragma once

#include <stdbool.h>

/* saved_ssid: the stored network that does not answer, or NULL/empty on a panel without credentials.
 * With ap_active the screen adds the QR code that joins the setup access point. */
void ui_wifi_setup_screen_show(const char *saved_ssid, const char *ap_ssid, const char *ap_password, const char *ap_ip,
                               bool ap_active);
