/* SPDX-License-Identifier: LicenseRef-FNCL-1.1 | Copyright (c) 2026 andre68723 */
#include "ha/ha_entity_source.h"
#include "ha/ha_discovery_domains.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#endif

#define HA_VACUUM_DISCOVERY_BATCH 8

char *ha_entity_source_template(const char *domain, const char *search_literal, unsigned offset, unsigned page_size)
{
    const size_t capacity = 4096;
#ifdef ESP_PLATFORM
    char *template_text = heap_caps_calloc(1, capacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#else
    char *template_text = calloc(1, capacity);
#endif
    if (template_text == NULL) return NULL;
    int template_len = 0;
    char domains_jinja[384] = "[]"; /* the "any" and "room" domain lists, from ha_discovery_domains.c */
    (void)ha_discovery_domains_jinja(domain, domains_jinja, sizeof(domains_jinja));
    if (strcmp(domain, "sonos_alarm") == 0) {
        template_len = snprintf(template_text, capacity,
            "{%% set offset = %u %%}{%% set limit = %u %%}"
            "{%% set q = (%s|lower) %%}"
            "{%% set ns = namespace(items=[], total=0) %%}"
            "{%% for id in integration_entities('sonos')|sort %%}"
            "{%% set domain = id.split('.')[0] %%}"
            "{%% if domain == 'media_player' or (domain == 'switch' and state_attr(id, 'alarm_id') is not none) %%}"
            "{%% set device = device_id(id) %%}"
            "{%% set name = state_attr(id, 'friendly_name') or entity_name(id) or id %%}"
            "{%% if device and (q == '' or q in (id ~ ' ' ~ name)|lower) %%}"
            "{%% set idx = ns.total %%}{%% set ns.total = ns.total + 1 %%}"
            "{%% if idx >= offset and idx < offset + limit %%}"
            "{%% set ns.items = ns.items + [dict(id=id, name=name, device_id=device)] %%}"
            "{%% endif %%}{%% endif %%}{%% endif %%}{%% endfor %%}"
            "{{ {'total': ns.total, 'items': ns.items}|to_json }}",
            offset, page_size, search_literal);
    } else if (strcmp(domain, "vacuum_related") == 0) {
        /* Keep registry reads bounded to the robot and its own child devices. A child
         * with its own vacuum is a separate robot; a child's battery is its own. */
        template_len = snprintf(template_text, capacity,
            "{%% set offset = %u %%}{%% set limit = %u %%}"
            "{%% set robot = %s %%}"
            "{%% set device = device_id(robot) %%}"
            "{%% set own = device_entities(device) if device else [] %%}"
            "{%% set ns = namespace(items=[], total=0) %%}"
            "{%% if robot in own and (own|select('match', '^vacuum[.]')|list|count) == 1 %%}"
            "{%% for s in (states.image|list + states.select|list + expand(own))|unique(attribute='entity_id')|sort(attribute='entity_id') %%}"
            "{%% set id = s.entity_id %%}"
            "{%% set dc = s.attributes.device_class|default('', true) %%}"
            "{%% set image_or_mode = s.domain in ['image','select'] %%}"
            "{%% set other = device_id(id) if image_or_mode and id not in own else none %%}"
            "{%% set linked = other and (device_attr(other, 'parent_device_id') or "
            "device_attr(other, 'via_device_id')) == device and "
            "(device_entities(other)|select('match', '^vacuum[.]')|list|count) == 0 %%}"
            "{%% if (is_hidden_entity is not defined or not is_hidden_entity(id)) and ((image_or_mode and (id in own or linked)) "
            "or (id in own and s.domain == 'sensor' and dc == 'battery')) %%}"
            "{%% set idx = ns.total %%}{%% set ns.total = ns.total + 1 %%}"
            "{%% if idx >= offset and idx < offset + limit %%}"
            "{%% set a = s.attributes %%}"
            HA_DISCOVERY_DISPLAY_NAME
            "{%% set area = area_id(id) or '' %%}"
            "{%% set ns.items = ns.items + [dict(id=id, name=name, dc=dc, "
            "device_id=(other or device), main_device=(device_name(device) or ''), "
            "area_id=area, room=((area_name(area) or '') if area else ''))] %%}"
            "{%% endif %%}{%% endif %%}{%% endfor %%}{%% endif %%}"
            "{{ {'total': ns.total, 'items': ns.items}|to_json }}",
            offset, page_size, search_literal);
    } else if (strcmp(domain, "room") == 0) {
        /* Room cards (and the editor's per-room widget import): everything that belongs to an
         * area and can be shown for a room (temperature and humidity sensors, window/door/motion
         * sensors, lights, covers, fans, climate, media players, locks, switches, vacuums), with
         * its device class. */
        template_len = snprintf(template_text, capacity,
            "{%% set offset = %u %%}"
            "{%% set limit = %u %%}"
            "{%% set q = (%s|lower) %%}"
            "{%% set sc = ['temperature','humidity','battery'] %%}"
            "{%% set bc = ['window','door','opening','garage_door','motion','occupancy','presence','moving','battery'] %%}"
            HA_DISCOVERY_SOURCE_SETUP
            "{%% set ns = namespace(items=[], total=0) %%}"
            "{%% for s in states|sort(attribute='entity_id') %%}"
            "{%% set a = s.attributes %%}"
            "{%% set d = s.domain %%}"
            "{%% set dc = s.attributes.device_class|default('', true) %%}"
            "{%% if (d == 'sensor' and dc in sc) or (d == 'binary_sensor' and dc in bc) or (d not in ['sensor','binary_sensor'] and d in %s) %%}"
            HA_DISCOVERY_DISPLAY_NAME
            "{%% set room = area_name(s.entity_id) or '' %%}"
            "{%% if room != '' and (q == '' or q in room|lower) %%}"
            "{%% set idx = ns.total %%}"
            "{%% set ns.total = ns.total + 1 %%}"
            "{%% if idx >= offset and idx < offset + limit %%}"
            "{%% set ns.items = ns.items + [dict(id=s.entity_id, name=name, room=room, dc=dc, fl=(floor_name(s.entity_id) or '')" HA_DISCOVERY_SOURCE_FIELDS ")] %%}"
            "{%% endif %%}"
            "{%% endif %%}"
            "{%% endif %%}"
            "{%% endfor %%}"
            "{{ {'total': ns.total, 'items': ns.items}|to_json }}",
            (unsigned)offset, (unsigned)page_size, search_literal, domains_jinja);
    } else {
        /* Return hits first, followed by their same-name peers. The editor applies slot rules
         * to both before deciding whether a visible name is ambiguous. */
        const bool any = strcmp(domain, "any") == 0;
        char states_expr[64];
        snprintf(states_expr, sizeof(states_expr), "states.%s", domain);
        template_len = snprintf(template_text, capacity,
            "{%% set offset = %u %%}"
            "{%% set limit = %u %%}"
            "{%% set q = (%s|lower) %%}"
            "{%% set doms = %s %%}"
            HA_DISCOVERY_SOURCE_SETUP
            "{%% set ns = namespace(hits=[], peers=[], items=[]) %%}"
            "{%% for s in %s|sort(attribute='entity_id') if not doms or s.domain in doms %%}"
            "{%% set a = s.attributes %%}"
            HA_DISCOVERY_DISPLAY_NAME
            "{%% set area = area_id(s.entity_id) or '' %%}"
            "{%% set room = (area_name(area) or '') if area else '' %%}"
            "{%% set device = device_id(s.entity_id) %%}"
            "{%% set parent = device_attr(device, 'parent_device_id') if device else none %%}"
            "{%% set main = (device_name(parent or device) or '') if device else '' %%}"
            "{%% set hit = not q or q in (s.entity_id ~ ' ' ~ name ~ ' ' ~ room ~ ' ' ~ main)|lower %%}"
            "{%% set row = dict(state=s, name=name, key=name|trim|lower, area=area, room=room, main=main, hit=hit) %%}"
            "{%% if hit %%}{%% set ns.hits = ns.hits + [row] %%}"
            "{%% else %%}{%% set ns.peers = ns.peers + [row] %%}{%% endif %%}"
            "{%% endfor %%}"
            "{%% set keys = ns.hits|map(attribute='key')|unique|list %%}"
            "{%% set rows = ns.hits + (ns.peers|selectattr('key','in',keys)|list) %%}"
            "{%% for row in rows[offset:offset+limit] %%}"
            "{%% set s = row.state %%}{%% set a = s.attributes %%}"
            "{%% set ns.items = ns.items + [dict(id=s.entity_id, name=row.name, "
            "room=row.room, area_id=row.area, main_device=row.main, hit=row.hit, "
            "icon=(a.icon|default('', true)), dc=(a.device_class|default('', true))"
            HA_DISCOVERY_SOURCE_FIELDS ")] %%}"
            "{%% endfor %%}"
            "{{ {'total': rows|count, 'matches': ns.hits|count, 'items': ns.items}|to_json }}",
            offset, page_size, search_literal, domains_jinja, any ? "states" : states_expr);
    }
    if (template_len <= 0 || (size_t)template_len >= capacity) {
        free(template_text);
        return NULL;
    }
    return template_text;
}

void ha_entity_search_parse(const cJSON *entry, ha_entity_search_meta_t *out)
{
    const cJSON *flags = cJSON_GetObjectItemCaseSensitive(entry, "xf");
    const cJSON *features = cJSON_GetObjectItemCaseSensitive(entry, "ft");
    out->flags = cJSON_IsNumber(flags) && flags->valuedouble >= 0 && flags->valuedouble <= UINT32_MAX ? (uint32_t)flags->valuedouble : 0;
    out->features_known = cJSON_IsNumber(features) && features->valuedouble >= 0 && features->valuedouble <= UINT32_MAX;
    out->features = out->features_known ? (uint32_t)features->valuedouble : 0;
    out->dimming = cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(entry, "dm"));
}

void ha_entity_search_json(cJSON *entry, const ha_entity_search_meta_t *meta)
{
    cJSON_AddNumberToObject(entry, "search_flags", meta->flags);
    if (meta->features_known) cJSON_AddNumberToObject(entry, "supported_features", meta->features);
    cJSON *capabilities = cJSON_AddObjectToObject(entry, "capabilities");
    if (capabilities != NULL) cJSON_AddBoolToObject(capabilities, "dimming", meta->dimming);
}

void ha_entity_source_add_items(cJSON *root, cJSON *items, const ha_discovered_entity_t *entities,
    uint16_t count, bool include_device_id)
{
    cJSON *context = NULL;
    for (uint16_t i = 0; i < count; i++) {
        const ha_discovered_entity_t *src = &entities[i];
        if (src->search_context && context == NULL) {
            context = cJSON_AddArrayToObject(root, "context");
        }
        if (src->search_context && context == NULL) continue;
        cJSON *item = cJSON_CreateObject();
        if (item == NULL) {
            continue;
        }
        cJSON_AddStringToObject(item, "id", src->id);
        cJSON_AddStringToObject(item, "name", src->name);
        cJSON_AddStringToObject(item, "room", src->room);
        cJSON_AddStringToObject(item, "area_id", src->area_id);
        if (src->main_device[0] != '\0') {
            cJSON_AddStringToObject(item, "main_device", src->main_device);
        }
        if (include_device_id) {
            cJSON_AddStringToObject(item, "device_id", src->device_id);
        }
        switch (src->vacuum_role) {
            case HA_VACUUM_SOURCE_MAP: cJSON_AddStringToObject(item, "vacuum_role", "map"); break;
            case HA_VACUUM_SOURCE_MODE: cJSON_AddStringToObject(item, "vacuum_role", "mode"); break;
            case HA_VACUUM_SOURCE_BATTERY: cJSON_AddStringToObject(item, "vacuum_role", "battery"); break;
            case HA_VACUUM_SOURCE_NONE: break;
        }
        cJSON_AddStringToObject(item, "icon", src->icon);
        cJSON_AddStringToObject(item, "device_class", src->device_class);
        cJSON_AddStringToObject(item, "unit", src->unit);
        cJSON_AddStringToObject(item, "state_class", src->state_class);
        cJSON_AddBoolToObject(item, "has_price_series", src->has_price_series);
        cJSON_AddBoolToObject(item, "has_solar_forecast", src->has_solar_forecast);
        ha_entity_search_json(item, &src->search);
        cJSON_AddStringToObject(item, "floor", src->floor);
        cJSON_AddItemToArray(src->search_context ? context : items, item);
    }
}

bool ha_entity_source_add_vacuum_batch(cJSON *root, const ha_discovered_entity_t *items, size_t count, size_t offset)
{
    cJSON *ids = cJSON_AddArrayToObject(root, "entity_ids");
    if (ids == NULL) return false;
    for (size_t i = offset; i < count && i < offset + HA_VACUUM_DISCOVERY_BATCH; i++) {
        cJSON *id = cJSON_CreateString(items[i].id);
        if (id == NULL || !cJSON_AddItemToArray(ids, id)) {
            cJSON_Delete(id);
            return false;
        }
    }
    return true;
}

size_t ha_entity_source_read_vacuum_batch(const cJSON *result, ha_discovered_entity_t *items, size_t count, size_t offset)
{
    size_t i = offset;
    for (; i < count && i < offset + HA_VACUUM_DISCOVERY_BATCH; i++) {
        ha_discovered_entity_t *item = &items[i];
        const cJSON *entry = cJSON_GetObjectItemCaseSensitive(result, item->id);
        const char *device_id = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(entry, "device_id"));
        item->vacuum_role = cJSON_IsObject(entry) && device_id != NULL && strcmp(device_id, item->device_id) == 0
            ? ha_registry_vacuum_source(entry, item->id, item->device_class) : HA_VACUUM_SOURCE_NONE;
    }
    return i;
}

void ha_entity_source_vacuum_battery_only(ha_discovered_entity_t *items, size_t count)
{
    /* Older HA may lack get_entries. The scoped live battery class is still available.
     * If a later batch failed, the previously resolved map/mode choices may be incomplete. */
    for (size_t i = 0; i < count; i++) {
        if (items[i].vacuum_role != HA_VACUUM_SOURCE_BATTERY) items[i].vacuum_role = HA_VACUUM_SOURCE_NONE;
    }
}
