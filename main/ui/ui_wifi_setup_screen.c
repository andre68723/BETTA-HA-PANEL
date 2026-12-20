/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "ui/ui_wifi_setup_screen.h"

#include <stdio.h>

#include "net/wifi_qr.h"
#include "ui/ui_boot_splash.h"
#include "ui/ui_i18n.h"

void ui_wifi_setup_screen_show(const char *saved_ssid, const char *ap_ssid, const char *ap_password, const char *ap_ip,
                               bool ap_active)
{
    char ssid_line[64] = {0};
    char password_line[64] = {0};
    char url_line[64] = {0};
    snprintf(ssid_line, sizeof(ssid_line), "%s: %s", ui_i18n_get("topbar.ap", "AP"), ap_ssid);
    snprintf(password_line, sizeof(password_line), "%s: %s", ui_i18n_get("boot.setup_ap_password", "Password"), ap_password);
    snprintf(url_line, sizeof(url_line), "http://%s", ap_ip);

    ui_boot_splash_set_title(ui_i18n_get("boot.wifi_setup_title", "Wi-Fi Setup"));
    ui_boot_splash_set_status_layout(true, 520, 0);
    ui_boot_splash_clear_status();
    ui_boot_splash_set_progress(100);
    char qr_payload[WIFI_QR_PAYLOAD_MAX_LEN] = {0};
    if (ap_active && wifi_qr_payload(qr_payload, sizeof(qr_payload), ap_ssid, ap_password) > 0U) {
        ui_boot_splash_set_wifi_qr(qr_payload, ui_i18n_get("boot.wifi_qr_hint", "Scan with your phone camera to join"));
    }
    if (saved_ssid != NULL && saved_ssid[0] != '\0') {
        /* A saved network that does not answer: say so, and name both ways out (the panel keeps trying by itself). */
        char saved_line[64] = {0};
        char setup_line[64] = {0};
        snprintf(saved_line, sizeof(saved_line), "%s: %s", ui_i18n_get("boot.wifi_unreachable", "Wi-Fi not reachable"), saved_ssid);
        snprintf(setup_line, sizeof(setup_line), "%s %s", ui_i18n_get("boot.wifi_or_setup", "Or set up again, AP:"), ap_ssid);
        ui_boot_splash_set_status(saved_line);
        ui_boot_splash_set_status(ui_i18n_get("boot.wifi_auto_reconnect", "Reconnects automatically when it is back"));
        ui_boot_splash_set_status(setup_line);
        ui_boot_splash_set_status(password_line);
        ui_boot_splash_set_status(url_line);
        return;
    }
    ui_boot_splash_set_status(ui_i18n_get("boot.wifi_credentials_missing", "Wi-Fi credentials missing"));
    ui_boot_splash_set_status(ssid_line);
    ui_boot_splash_set_status(password_line);
    ui_boot_splash_set_status(ui_i18n_get("boot.open_editor", "Open BETTA Editor:"));
    ui_boot_splash_set_status(url_line);
}
