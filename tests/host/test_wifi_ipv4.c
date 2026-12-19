/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "net/wifi_ipv4.h"
#include "settings/settings_restart.h"

static bool parse_config(const char *ip, const char *mask, const char *gateway, const char *dns, wifi_ipv4_t *out)
{
    cJSON *item = cJSON_CreateObject();
    assert(item != NULL);
    assert(cJSON_AddStringToObject(item, "ip", ip));
    assert(cJSON_AddStringToObject(item, "netmask", mask));
    assert(cJSON_AddStringToObject(item, "gateway", gateway));
    assert(cJSON_AddStringToObject(item, "dns", dns));
    bool valid = wifi_ipv4_from_json(item, out);
    cJSON_Delete(item);
    return valid;
}

int main(void)
{
    wifi_ipv4_t config = {0};
    assert(parse_config("192.168.10.32", "255.255.255.0", "192.168.10.1", "1.1.1.1", &config));
    assert(config.ip == UINT32_C(0xc0a80a20));
    const wifi_ipv4_t original = config;
    assert(!parse_config("192.168.10.256", "255.255.255.0", "192.168.10.1", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.032", "255.255.255.0", "192.168.10.1", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.32 ", "255.255.255.0", "192.168.10.1", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.32", "255.255.250.0", "192.168.10.1", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.32", "255.255.255.254", "192.168.10.33", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.32", "0.0.0.0", "192.168.10.1", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.32", "255.255.255.0", "192.168.11.1", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.32", "255.255.255.0", "192.168.10.32", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.0", "255.255.255.0", "192.168.10.1", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.32", "255.255.255.0", "192.168.10.255", "1.1.1.1", &config));
    assert(!parse_config("192.168.10.32", "255.255.255.0", "192.168.10.1", "192.168.10.255", &config));
    assert(!parse_config("192.168.10.32", "255.255.255.0", "192.168.10.1", "127.0.0.1", &config));
    assert(!parse_config("239.0.0.2", "255.255.255.0", "239.0.0.1", "1.1.1.1", &config));
    assert(wifi_ipv4_equal(&config, &original)); /* Rejected requests leave the old value intact. */
    assert(parse_config("10.0.0.2", "255.255.255.252", "10.0.0.1", "10.0.0.1", &config));

    cJSON *json = cJSON_CreateObject();
    assert(wifi_ipv4_add_json(json, "static_ipv4", &original));
    const cJSON *static_ip = cJSON_GetObjectItemCaseSensitive(json, "static_ipv4");
    assert(strcmp(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(static_ip, "ip")), "192.168.10.32") == 0);
    assert(wifi_ipv4_from_json(static_ip, &config));
    assert(wifi_ipv4_equal(&config, &original));
    cJSON *invalid = cJSON_CreateObject();
    assert(!wifi_ipv4_from_json(invalid, &config)); /* Missing fields are invalid, not a DHCP request. */
    cJSON_Delete(invalid);
    cJSON_Delete(json);

    runtime_settings_t before = {.wifi_ipv4 = config};
    runtime_settings_t after = before;
    assert(!settings_need_restart(&before, &after));
    after.wifi_ipv4.dns++;
    assert(settings_need_restart(&before, &after));
    after = before;
    strcpy(after.wifi_ssid, "new network");
    assert(settings_wifi_need_restart(&before, &after));
    cJSON *dhcp = cJSON_CreateNull();
    assert(wifi_ipv4_from_json(dhcp, &after.wifi_ipv4));
    assert(after.wifi_ipv4.ip == 0 && after.wifi_ipv4.dns == 0);
    assert(settings_need_restart(&before, &after));
    cJSON_Delete(dhcp);

    puts("Static IPv4 tests passed");
    return 0;
}
