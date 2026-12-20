/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "net/wifi_ipv4.h"

#include <stdio.h>
#include <string.h>

#include "cJSON.h"

static bool parse_address(const cJSON *object, const char *key, uint32_t *out)
{
    const char *text = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(object, key));
    if (text == NULL) return false;

    uint32_t address = 0;
    for (unsigned part = 0; part < 4; part++) {
        const char *start = text;
        unsigned octet = 0;
        while (*text >= '0' && *text <= '9' && text - start < 3) {
            octet = octet * 10U + (unsigned)(*text++ - '0');
        }
        if (text == start || octet > 255U || (*start == '0' && text - start > 1) ||
            *text != (part < 3 ? '.' : '\0')) {
            return false;
        }
        address = (address << 8) | octet;
        if (part < 3) text++;
    }
    *out = address;
    return true;
}

static bool is_unicast(uint32_t address)
{
    unsigned first = address >> 24;
    return first > 0 && first != 127 && first < 224;
}

static bool is_subnet_host(uint32_t address, uint32_t host_mask)
{
    uint32_t host = address & host_mask;
    return host != 0 && host != host_mask;
}

bool wifi_ipv4_equal(const wifi_ipv4_t *first, const wifi_ipv4_t *second)
{
    return first->ip == second->ip && first->netmask == second->netmask &&
        first->gateway == second->gateway && first->dns == second->dns;
}

bool wifi_ipv4_from_json(const cJSON *item, wifi_ipv4_t *out)
{
    if (cJSON_IsNull(item)) {
        *out = (wifi_ipv4_t){0};
        return true;
    }

    wifi_ipv4_t config = {0};
    if (!cJSON_IsObject(item) ||
        !parse_address(item, "ip", &config.ip) || !parse_address(item, "netmask", &config.netmask) ||
        !parse_address(item, "gateway", &config.gateway) || !parse_address(item, "dns", &config.dns)) {
        return false;
    }

    uint32_t host_mask = ~config.netmask;
    /* Require a contiguous /1 ... /30 mask and two distinct hosts on the same subnet. */
    if (config.netmask == 0 || host_mask < 3 || (host_mask & (host_mask + 1U)) != 0 ||
        !is_unicast(config.ip) || !is_unicast(config.gateway) || !is_unicast(config.dns) ||
        !is_subnet_host(config.ip, host_mask) || !is_subnet_host(config.gateway, host_mask) ||
        ((config.ip ^ config.gateway) & config.netmask) != 0 || config.ip == config.gateway) {
        return false;
    }
    if (((config.ip ^ config.dns) & config.netmask) == 0 && !is_subnet_host(config.dns, host_mask)) {
        return false;
    }
    *out = config;
    return true;
}

void wifi_ipv4_format(uint32_t address, char out[WIFI_IPV4_TEXT_LEN])
{
    snprintf(out, WIFI_IPV4_TEXT_LEN, "%u.%u.%u.%u",
        (unsigned)(address >> 24), (unsigned)((address >> 16) & 255U),
        (unsigned)((address >> 8) & 255U), (unsigned)(address & 255U));
}

static bool add_address(cJSON *object, const char *key, uint32_t address)
{
    char text[WIFI_IPV4_TEXT_LEN];
    wifi_ipv4_format(address, text);
    return cJSON_AddStringToObject(object, key, text) != NULL;
}

bool wifi_ipv4_add_json(cJSON *parent, const char *key, const wifi_ipv4_t *config)
{
    if (config->ip == 0) return cJSON_AddNullToObject(parent, key) != NULL;
    cJSON *object = cJSON_AddObjectToObject(parent, key);
    return object != NULL && add_address(object, "ip", config->ip) &&
        add_address(object, "netmask", config->netmask) &&
        add_address(object, "gateway", config->gateway) && add_address(object, "dns", config->dns);
}
