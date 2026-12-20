/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * The Wi-Fi QR payload of the setup screen: format, escaping and buffer limits.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "net/wifi_qr.h"

static void expect(const char *ssid, const char *password, const char *payload)
{
    char out[WIFI_QR_PAYLOAD_MAX_LEN];
    size_t len = wifi_qr_payload(out, sizeof(out), ssid, password);
    assert(strcmp(out, payload) == 0);
    assert(len == strlen(payload));
}

int main(void)
{
    expect("BETTA-Setup-1A2B", "maple-river-42", "WIFI:T:WPA;S:BETTA-Setup-1A2B;P:maple-river-42;;");
    expect("a;b,c:d\"e\\f", "p;,:\"\\q", "WIFI:T:WPA;S:a\\;b\\,c\\:d\\\"e\\\\f;P:p\\;\\,\\:\\\"\\\\q;;");
    expect("Open net", "", "WIFI:T:nopass;S:Open net;;");
    expect("", "secret", "");
    expect(NULL, "secret", "");

    char longest_ssid[33], longest_password[64], out[WIFI_QR_PAYLOAD_MAX_LEN];
    memset(longest_ssid, ';', sizeof(longest_ssid) - 1U);
    memset(longest_password, ';', sizeof(longest_password) - 1U);
    longest_ssid[32] = longest_password[63] = '\0';
    assert(wifi_qr_payload(out, sizeof(out), longest_ssid, longest_password) > 0U);

    const char *exact = "WIFI:T:WPA;S:a;P:b;;";
    char tight[21];
    assert(sizeof(tight) == strlen(exact) + 1U);
    assert(wifi_qr_payload(tight, sizeof(tight), "a", "b") == strlen(exact));
    assert(wifi_qr_payload(tight, sizeof(tight) - 1U, "a", "b") == 0U && tight[0] == '\0');
    assert(wifi_qr_payload(tight, 0U, "a", "b") == 0U);
    puts("test_wifi_qr OK");
    return 0;
}
