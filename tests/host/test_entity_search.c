/* SPDX-License-Identifier: LicenseRef-FNCL-1.1 | Copyright (c) 2026 andre68723 */
#include "ha/ha_entity_source.h"
#include "ha/ha_discovery_domains.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void vacuum_batches(void)
{
    ha_discovered_entity_t items[9] = {
        {.id = "image.etage", .device_id = "linked"},
        {.id = "select.mode", .device_id = "robot"},
        {.id = "image.foreign", .device_id = "robot"},
        {.id = "sensor.removed", .device_id = "robot", .device_class = "battery"},
        {.id = "sensor.battery", .device_id = "robot", .device_class = "battery"},
        {.id = "image.one"}, {.id = "image.two"}, {.id = "image.three"},
        {.id = "image.last", .device_id = "robot"},
    };
    cJSON *request = cJSON_CreateObject();
    assert(ha_entity_source_add_vacuum_batch(request, items, 9, 0));
    assert(cJSON_GetArraySize(cJSON_GetObjectItemCaseSensitive(request, "entity_ids")) == 8);
    cJSON_Delete(request);
    cJSON *reply = cJSON_Parse("{"
        "\"image.etage\":{\"device_id\":\"linked\",\"translation_key\":\"map\"},"
        "\"select.mode\":{\"device_id\":\"robot\",\"translation_key\":\"cleaning_mode\"},"
        "\"image.foreign\":{\"device_id\":\"foreign\",\"translation_key\":\"map\"},"
        "\"sensor.removed\":null,\"sensor.battery\":{\"device_id\":\"robot\"},"
        "\"image.last\":{\"device_id\":\"robot\",\"translation_key\":\"map\"}}");
    assert(reply && ha_entity_source_read_vacuum_batch(reply, items, 9, 0) == 8);
    assert(items[0].vacuum_role == HA_VACUUM_SOURCE_MAP && items[1].vacuum_role == HA_VACUUM_SOURCE_MODE);
    assert(items[2].vacuum_role == HA_VACUUM_SOURCE_NONE && items[3].vacuum_role == HA_VACUUM_SOURCE_NONE);
    assert(items[4].vacuum_role == HA_VACUUM_SOURCE_BATTERY && items[8].vacuum_role == HA_VACUUM_SOURCE_NONE);
    assert(ha_entity_source_read_vacuum_batch(reply, items, 9, 8) == 9 && items[8].vacuum_role == HA_VACUUM_SOURCE_MAP);
    ha_entity_source_vacuum_battery_only(items, 9);
    assert(items[0].vacuum_role == HA_VACUUM_SOURCE_NONE && items[1].vacuum_role == HA_VACUUM_SOURCE_NONE);
    assert(items[4].vacuum_role == HA_VACUUM_SOURCE_BATTERY && items[8].vacuum_role == HA_VACUUM_SOURCE_NONE);
    cJSON_Delete(reply);
}

int main(int argc, char **argv)
{
    /* Export the exact production query for HA integration validation. */
    if (argc > 1) {
        if (strcmp(argv[1], "--name-template") == 0) {
            printf(HA_DISCOVERY_DISPLAY_NAME);
            return 0;
        }
        char *query = ha_entity_source_template(argv[1], argc > 2 ? argv[2] : "\"\"", 0, 25);
        assert(query != NULL);
        puts(query);
        free(query);
        return 0;
    }
    vacuum_batches();
    const char *domains[] = {"sensor", "media_player", "light", "any", "room"};
    for (size_t i = 0; i < sizeof(domains) / sizeof(domains[0]); i++) {
        char *query = ha_entity_source_template(domains[i], "\"quote\\\"\\n\"", 25, 50);
        assert(query != NULL && strlen(query) < 4096);
        assert(strstr(query, "{% set offset = 25 %}") != NULL);
        assert(strstr(query, "integration_entities('easy_stock')") != NULL);
        assert(strstr(query, "xf=") != NULL && strstr(query, "ft=") != NULL);
        assert(strstr(query, "s.name") == NULL);
        assert(strstr(query, "entity_name(s.entity_id)") != NULL);
        if (strcmp(domains[i], "room") != 0) {
            assert(strstr(query, "device_attr(device, 'parent_device_id')") != NULL);
            assert(strstr(query, "area_id(s.entity_id)") != NULL);
            assert(strstr(query, "ns.peers|selectattr('key','in',keys)") != NULL);
        }
        free(query);
    }
    char *sonos = ha_entity_source_template("sonos_alarm", "\"\"", 0, 25);
    assert(sonos && strstr(sonos, "integration_entities('sonos')") && strstr(sonos, "device_id(id)") &&
        strstr(sonos, "state_attr(id, 'alarm_id')"));
    assert(ha_discovery_domain_supported("sonos_alarm"));
    assert(ha_discovery_entity_matches("switch.alarm", "sonos_alarm"));
    assert(ha_discovery_entity_matches("media_player.bedroom", "sonos_alarm"));
    assert(!ha_discovery_entity_matches("sensor.other", "sonos_alarm"));
    free(sonos);
    char *vacuum = ha_entity_source_template("vacuum_related", "\"vacuum.roborock_q8_max\"", 0, 40);
    assert(vacuum && strstr(vacuum, "device_entities(device)") && strstr(vacuum, "device_entities(other)") &&
        strstr(vacuum, "parent_device_id") && strstr(vacuum, "via_device_id"));
    free(vacuum);
    assert(ha_discovery_entity_matches("image.map", "vacuum_related"));
    assert(ha_discovery_entity_matches("select.mode", "vacuum_related"));
    assert(ha_discovery_entity_matches("sensor.battery", "vacuum_related"));
    assert(!ha_discovery_entity_matches("camera.live", "vacuum_related"));
    const ha_discovered_entity_t sockets[] = {
        {.id = "switch.matter_top", .name = "Top", .main_device = "Power strip", .room = "Office"},
        {.id = "switch.homekit_top", .name = "Top", .search_context = true},
        {.id = "image.map", .vacuum_role = HA_VACUUM_SOURCE_MAP},
    };
    cJSON *response = cJSON_CreateObject();
    cJSON *hits = cJSON_AddArrayToObject(response, "items");
    ha_entity_source_add_items(response, hits, sockets, 3, false);
    cJSON *peers = cJSON_GetObjectItemCaseSensitive(response, "context");
    assert(cJSON_GetArraySize(hits) == 2 && cJSON_GetArraySize(peers) == 1);
    cJSON *hit = cJSON_GetArrayItem(hits, 0), *peer = cJSON_GetArrayItem(peers, 0);
    assert(strcmp(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(hit, "name")), "Top") == 0);
    assert(strcmp(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(hit, "main_device")), "Power strip") == 0);
    assert(strcmp(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(peer, "id")), "switch.homekit_top") == 0);
    assert(cJSON_GetObjectItemCaseSensitive(peer, "main_device") == NULL);
    assert(strcmp(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(cJSON_GetArrayItem(hits, 1),
        "vacuum_role")), "map") == 0);
    cJSON_Delete(response);
    cJSON *raw = cJSON_Parse("{\"xf\":129,\"ft\":4,\"dm\":true}");
    ha_entity_search_meta_t meta;
    ha_entity_search_parse(raw, &meta);
    assert(meta.flags == 129 && meta.features_known && meta.features == 4 && meta.dimming);
    cJSON *output = cJSON_CreateObject();
    ha_entity_search_json(output, &meta);
    assert(cJSON_GetObjectItemCaseSensitive(output, "search_flags")->valueint == 129);
    assert(cJSON_GetObjectItemCaseSensitive(output, "supported_features")->valueint == 4);
    cJSON_Delete(raw); cJSON_Delete(output);
    raw = cJSON_Parse("{\"xf\":-1,\"ft\":4294967296}");
    ha_entity_search_parse(raw, &meta);
    assert(meta.flags == 0 && !meta.features_known && !meta.dimming);
    output = cJSON_CreateObject(); ha_entity_search_json(output, &meta);
    assert(cJSON_GetObjectItemCaseSensitive(output, "supported_features") == NULL);
    cJSON_Delete(raw); cJSON_Delete(output);
    puts("entity search: query bounds, metadata round-trip and invalid features passed");
    return 0;
}
