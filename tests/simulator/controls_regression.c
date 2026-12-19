/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lvgl.h"
#include "cJSON.h"
#include "host_adapters.h"
#include "ui/ui_widget_factory.h"
#include "ui/ui_i18n.h"
#include "ui/theme/ui_style.h"
#include "ui/theme/color_contrast.h"
#include "ui/fonts/app_symbols.h"
#include "ui/ui_option_picker.h"
#include "ui/ui_pin_pad.h"
#include "ui/ui_sonos_alarm.h"
#include "ui/ui_pages.h"
#include "popup_contract_regression.h"

esp_err_t w_light_tile_create(const ui_widget_def_t *, lv_obj_t *, ui_widget_instance_t *);
void w_light_tile_apply_state(ui_widget_instance_t *, const ha_state_t *);
void w_light_tile_mark_unavailable(ui_widget_instance_t *);
void w_light_tile_set_visible(ui_widget_instance_t *, bool);
esp_err_t w_slider_create(const ui_widget_def_t *, lv_obj_t *, ui_widget_instance_t *);
void w_slider_apply_state(ui_widget_instance_t *, const ha_state_t *);
void w_slider_mark_unavailable(ui_widget_instance_t *);
esp_err_t w_vacuum_create(const ui_widget_def_t *, lv_obj_t *, ui_widget_instance_t *);
void w_vacuum_apply_state(ui_widget_instance_t *, const ha_state_t *);
void w_vacuum_mark_unavailable(ui_widget_instance_t *);
void w_vacuum_set_visible(ui_widget_instance_t *, bool);

static const char *phase;
static unsigned checks;
static uint32_t now;
#define CHECK(c) do { checks++; if (!(c)) { fprintf(stderr, "Controls regression line %d: %s\n", __LINE__, #c); exit(1); } } while (0)
static uint32_t tick(void) { return now; }
static void weather_delay(uint32_t ms) { now += ms; lv_timer_handler(); }
static void advance(void) { now += 100; lv_timer_handler(); sim_popup_contract_check(); }
static lv_obj_t *label(lv_obj_t *root, const char *text)
{
    if (lv_obj_check_type(root, &lv_label_class)) {
        const char *shown = lv_label_get_text(root);
        const size_t n = strlen(shown);
        if (strcmp(shown, text) == 0 || (n > 3 && strcmp(shown + n - 3, "...") == 0 &&
            strncmp(shown, text, n - 3) == 0)) return root;
    }
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); i++) {
        lv_obj_t *found = label(lv_obj_get_child(root, i), text);
        if (found != NULL) return found;
    }
    return NULL;
}
static void dump_labels(lv_obj_t *root)
{
    if (lv_obj_check_type(root, &lv_label_class)) fprintf(stderr, "Label: [%s]\n", lv_label_get_text(root));
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); i++) dump_labels(lv_obj_get_child(root, i));
}
static void click(lv_obj_t *root, const char *text)
{
    lv_obj_t *found = label(root, text);
    if (found == NULL) { fprintf(stderr, "Missing control label: %s (%s)\n", text, phase); dump_labels(root); }
    CHECK(found != NULL);
    lv_obj_t *button = lv_obj_get_parent(found);
    CHECK(lv_obj_check_type(button, &lv_button_class));
    lv_obj_send_event(button, LV_EVENT_CLICKED, NULL);
    advance();
}
static void sent(const char *domain, const char *service, const char *entity, const char *key, const char *value)
{
    const sim_service_calls_t *calls = sim_host_service_calls();
    CHECK(calls->count == 1 && strcmp(calls->domain, domain) == 0 && strcmp(calls->service, service) == 0);
    cJSON *data = cJSON_Parse(calls->data);
    CHECK(data != NULL);
    CHECK(strcmp(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(data, "entity_id")), entity) == 0);
    CHECK(strcmp(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(data, key)), value) == 0);
    CHECK(cJSON_GetArraySize(data) == 2);
    cJSON_Delete(data);
}
static void apply(ui_widget_instance_t *widget, bool light, const char *entity, const char *value, const char *attrs)
{
    ha_state_t state = {0};
    snprintf(state.entity_id, sizeof(state.entity_id), "%s", entity);
    snprintf(state.state, sizeof(state.state), "%s", value);
    snprintf(state.attributes_json, sizeof(state.attributes_json), "%s", attrs);
    sim_host_state_add(&state);
    if (light) w_light_tile_apply_state(widget, &state); else w_vacuum_apply_state(widget, &state);
    lv_obj_update_layout(widget->obj);
}
static bool same_color(lv_color_t a, lv_color_t b)
{
    return a.red == b.red && a.green == b.green && a.blue == b.blue;
}
static void semantic_controls_test(void)
{
    const ui_style_kind_t original_style = ui_style_get();
    char original_theme[32];
    snprintf(original_theme, sizeof(original_theme), "%s", theme_palette_active_id());
    const char *themes[] = {"classic_v1", "dark_v2", "light", "ocean", "contrast", "black"};
    const ui_style_kind_t styles[] = {UI_STYLE_FLAT, UI_STYLE_GLOW, UI_STYLE_GLASS, UI_STYLE_MATTE};
    for (size_t t = 0; t < sizeof(themes) / sizeof(themes[0]); t++) {
        CHECK(theme_palette_activate_by_id(themes[t]) == ESP_OK);
        for (size_t i = 0; i < sizeof(styles) / sizeof(styles[0]); i++) {
            ui_style_set(styles[i]);
            lv_obj_t *btn = lv_button_create(lv_screen_active());
            lv_obj_t *text = lv_label_create(btn);
            ui_style_action_button(btn, text, UI_CONTROL_ACTIVE, true);
            const lv_color_t active = lv_obj_get_style_bg_color(btn, LV_PART_MAIN);
            ui_style_action_button(btn, text, UI_CONTROL_SELECTED, true);
            CHECK(same_color(active, lv_obj_get_style_bg_color(btn, LV_PART_MAIN)));
            ui_style_action_button(btn, text, UI_CONTROL_PRIMARY, true);
            CHECK(same_color(active, lv_obj_get_style_bg_color(btn, LV_PART_MAIN)));
            ui_style_action_button(btn, text, UI_CONTROL_ACTION, true);
            const lv_color_t idle = lv_obj_get_style_bg_color(btn, LV_PART_MAIN);
            CHECK(!same_color(active, idle));
            ui_style_action_button(btn, text, UI_CONTROL_PRIMARY, false);
            CHECK(same_color(idle, lv_obj_get_style_bg_color(btn, LV_PART_MAIN)));
            CHECK(lv_obj_has_state(btn, LV_STATE_DISABLED));
            /* A disabled action stays legible in every theme and style: the LVGL theme's grey recolour is off and the
             * label keeps 3:1 on the button (an enabled one 4.5:1). */
            CHECK(lv_obj_get_style_recolor_opa(btn, LV_PART_MAIN) == LV_OPA_TRANSP);
            CHECK(ui_color_contrast_x100(lv_color_to_u32(lv_obj_get_style_text_color(text, LV_PART_MAIN)) & 0xFFFFFF,
                                         lv_color_to_u32(lv_obj_get_style_bg_color(btn, LV_PART_MAIN)) & 0xFFFFFF) >=
                  UI_CONTRAST_DISABLED_X100);
            ui_style_action_button(btn, text, UI_CONTROL_ACTION, true);
            CHECK(ui_color_contrast_x100(lv_color_to_u32(lv_obj_get_style_text_color(text, LV_PART_MAIN)) & 0xFFFFFF,
                                         lv_color_to_u32(lv_obj_get_style_bg_color(btn, LV_PART_MAIN)) & 0xFFFFFF) >=
                  UI_CONTRAST_TEXT_X100);
            CHECK(!lv_obj_has_state(btn, LV_STATE_DISABLED));
            lv_obj_delete(btn);
        }
    }
    CHECK(theme_palette_activate_by_id(original_theme) == ESP_OK);
    ui_style_set(original_style);
}
static void process_primary_test(void)
{
    ui_widget_def_t def = {.w = 300, .h = 300};
    snprintf(def.type, sizeof(def.type), "media_player");
    snprintf(def.entity_id, sizeof(def.entity_id), "media_player.semantic");
    ui_widget_instance_t widget = {0};
    CHECK(ui_widget_factory_create(&def, lv_screen_active(), &widget) == ESP_OK);
    ha_state_t state = {0};
    snprintf(state.entity_id, sizeof(state.entity_id), "%s", def.entity_id);
    snprintf(state.attributes_json, sizeof(state.attributes_json), "{\"supported_features\":65535}");
    snprintf(state.state, sizeof(state.state), "playing");
    ui_widget_factory_apply_state(&widget, &state);
    lv_obj_t *pause = label(widget.obj, APP_SYMBOL_PAUSE);
    CHECK(pause != NULL);
    const lv_color_t running = lv_obj_get_style_bg_color(lv_obj_get_parent(pause), LV_PART_MAIN);
    lv_obj_t *next = label(widget.obj, APP_SYMBOL_NEXT);
    CHECK(next != NULL);
    const lv_color_t secondary = lv_obj_get_style_bg_color(lv_obj_get_parent(next), LV_PART_MAIN);
    CHECK(!same_color(running, secondary));
    const struct {
        const char *state;
        const char *attrs;
        bool primary;
        bool previous;
        bool next;
    } cases[] = {
        {"paused", "{\"supported_features\":16400}", true, true, false},
        {"idle", "{\"supported_features\":16416}", true, false, false},
        {"off", "{\"supported_features\":16416}", false, false, false},
        {"unavailable", "{\"supported_features\":16416}", false, false, false},
        {"playing", "{\"supported_features\":33}", true, false, true},
        {"playing", "{\"supported_features\":16384}", false, false, false},
        {"playing", "{\"supported_features\":0}", false, false, false},
        {"playing", "{}", true, true, true},
    };
    lv_obj_t *previous = label(widget.obj, APP_SYMBOL_PREV);
    CHECK(previous != NULL);
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        snprintf(state.state, sizeof(state.state), "%s", cases[i].state);
        snprintf(state.attributes_json, sizeof(state.attributes_json), "%s", cases[i].attrs);
        ui_widget_factory_apply_state(&widget, &state);
        lv_obj_t *symbol = label(widget.obj, strcmp(cases[i].state, "playing") == 0 ? APP_SYMBOL_PAUSE : APP_SYMBOL_PLAY);
        CHECK(symbol != NULL);
        lv_obj_t *primary = lv_obj_get_parent(symbol);
        CHECK(same_color(running, lv_obj_get_style_bg_color(primary, LV_PART_MAIN)) == cases[i].primary);
        CHECK(lv_obj_has_state(primary, LV_STATE_DISABLED) == !cases[i].primary);
        CHECK(lv_obj_has_state(lv_obj_get_parent(previous), LV_STATE_DISABLED) == !cases[i].previous);
        CHECK(lv_obj_has_state(lv_obj_get_parent(next), LV_STATE_DISABLED) == !cases[i].next);
    }

    /* A click routes one-sided features through their explicit HA actions. */
    snprintf(state.state, sizeof(state.state), "paused");
    snprintf(state.attributes_json, sizeof(state.attributes_json), "{\"supported_features\":16384}");
    ui_widget_factory_apply_state(&widget, &state);
    sim_host_service_reset(ESP_OK);
    click(widget.obj, APP_SYMBOL_NEXT);
    CHECK(sim_host_service_calls()->count == 0);
    click(widget.obj, APP_SYMBOL_PLAY);
    CHECK(sim_host_service_calls()->count == 1);
    CHECK(strcmp(sim_host_service_calls()->service, "media_play") == 0);
    click(widget.obj, APP_SYMBOL_PAUSE);
    CHECK(sim_host_service_calls()->count == 1);

    snprintf(state.state, sizeof(state.state), "playing");
    snprintf(state.attributes_json, sizeof(state.attributes_json), "{\"supported_features\":1}");
    ui_widget_factory_apply_state(&widget, &state);
    sim_host_service_reset(ESP_OK);
    click(widget.obj, APP_SYMBOL_PAUSE);
    CHECK(sim_host_service_calls()->count == 1);
    CHECK(strcmp(sim_host_service_calls()->service, "media_pause") == 0);
    click(widget.obj, APP_SYMBOL_PLAY);
    CHECK(sim_host_service_calls()->count == 1);
    lv_obj_delete(widget.obj);
}

static void fan_selection_test(void)
{
    ui_widget_def_t def = {.w = 300, .h = 300};
    snprintf(def.type, sizeof(def.type), "fan_tile");
    snprintf(def.entity_id, sizeof(def.entity_id), "fan.semantic");
    ui_widget_instance_t widget = {0};
    CHECK(ui_widget_factory_create(&def, lv_screen_active(), &widget) == ESP_OK);
    ha_state_t state = {0};
    snprintf(state.entity_id, sizeof(state.entity_id), "%s", def.entity_id);
    snprintf(state.state, sizeof(state.state), "off");
    snprintf(state.attributes_json, sizeof(state.attributes_json),
        "{\"percentage\":50,\"percentage_step\":50,\"preset_mode\":\"Auto\",\"preset_modes\":[\"Auto\",\"Sleep\"]}");
    ui_widget_factory_apply_state(&widget, &state);
    lv_obj_t *selected = label(widget.obj, "Auto"), *other = label(widget.obj, "Sleep");
    CHECK(selected != NULL && other != NULL);
    CHECK(!same_color(lv_obj_get_style_bg_color(lv_obj_get_parent(selected), LV_PART_MAIN),
                      lv_obj_get_style_bg_color(lv_obj_get_parent(other), LV_PART_MAIN)));
    snprintf(state.state, sizeof(state.state), "unavailable");
    ui_widget_factory_apply_state(&widget, &state);
    CHECK(lv_obj_has_state(lv_obj_get_parent(selected), LV_STATE_DISABLED));
    CHECK(same_color(lv_obj_get_style_bg_color(lv_obj_get_parent(selected), LV_PART_MAIN),
                     lv_obj_get_style_bg_color(lv_obj_get_parent(other), LV_PART_MAIN)));
    lv_obj_delete(widget.obj);
}

static void audit_state(ui_widget_instance_t *widget, const char *id, const char *raw, const char *attrs)
{
    ha_state_t state = {0};
    snprintf(state.entity_id, sizeof(state.entity_id), "%s", id);
    snprintf(state.state, sizeof(state.state), "%s", raw);
    snprintf(state.attributes_json, sizeof(state.attributes_json), "%s", attrs);
    sim_host_state_add(&state);
    ui_widget_factory_apply_state(widget, &state);
    lv_obj_update_layout(widget->obj);
}
static void option_text(void *user, size_t i, char *out, size_t len)
{
    (void)user;
    snprintf(out, len, "%s", i == 0 ? "Off" : "On");
}
static void picker_roles_test(void)
{
    ui_option_picker_cfg_t cfg = {.title = "Selection", .count = 2, .current = 0, .label = option_text};
    lv_obj_t *picker = ui_option_picker_open(&cfg);
    CHECK(picker != NULL);
    sim_popup_contract_check();
    lv_obj_t *off = label(picker, "Off"), *on = label(picker, "On");
    CHECK(off != NULL && on != NULL);
    CHECK(!same_color(lv_obj_get_style_bg_color(lv_obj_get_parent(off), LV_PART_MAIN),
                      lv_obj_get_style_bg_color(lv_obj_get_parent(on), LV_PART_MAIN)));
    ui_option_picker_close(picker);
    ui_pin_pad_cfg_t pin = {.title = "Code"};
    lv_obj_t *pad = ui_pin_pad_open(&pin);
    CHECK(pad != NULL);
    sim_popup_contract_check();
    lv_obj_t *ok = label(pad, "OK"), *one = label(pad, "1");
    CHECK(ok != NULL && one != NULL);
    CHECK(same_color(lv_obj_get_style_bg_color(lv_obj_get_parent(ok), LV_PART_MAIN),
                     lv_obj_get_style_bg_color(lv_obj_get_parent(one), LV_PART_MAIN)));
    ui_pin_pad_close(pad);
}
static void stale_controls_test(void)
{
    /* An open selector and a queued target change must not outlive availability. */
    ui_widget_def_t def = {.w = 320, .h = 300};
    snprintf(def.type, sizeof(def.type), "climate_tile");
    snprintf(def.entity_id, sizeof(def.entity_id), "climate.audit");
    ui_widget_instance_t widget = {0};
    CHECK(ui_widget_factory_create(&def, lv_screen_active(), &widget) == ESP_OK);
    const char *attrs = "{\"temperature\":22,\"hvac_modes\":[\"off\",\"heat\"]}";
    audit_state(&widget, def.entity_id, "heat", attrs);
    click(widget.obj, "Heat");
    CHECK(lv_obj_get_child_count(lv_layer_top()) > 0);
    audit_state(&widget, def.entity_id, "unavailable", attrs);
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
    lv_obj_t *minus = label(widget.obj, APP_SYMBOL_MINUS);
    CHECK(minus != NULL && lv_obj_has_state(lv_obj_get_parent(minus), LV_STATE_DISABLED));
    audit_state(&widget, def.entity_id, "off", attrs);
    CHECK(!lv_obj_has_state(lv_obj_get_parent(minus), LV_STATE_DISABLED));
    lv_obj_delete(widget.obj);

    snprintf(def.type, sizeof(def.type), "datetime_tile");
    snprintf(def.entity_id, sizeof(def.entity_id), "time.audit");
    CHECK(ui_widget_factory_create(&def, lv_screen_active(), &widget) == ESP_OK);
    audit_state(&widget, def.entity_id, "06:30:00", "{}");
    lv_obj_send_event(widget.obj, LV_EVENT_CLICKED, NULL);
    CHECK(lv_obj_get_child_count(lv_layer_top()) > 0);
    audit_state(&widget, def.entity_id, "unavailable", "{}");
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
    lv_obj_send_event(widget.obj, LV_EVENT_CLICKED, NULL);
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
    lv_obj_delete(widget.obj);

    snprintf(def.type, sizeof(def.type), "heating_tile");
    snprintf(def.entity_id, sizeof(def.entity_id), "climate.heating_audit");
    snprintf(def.style_variant, sizeof(def.style_variant), "arc_semi");
    CHECK(ui_widget_factory_create(&def, lv_screen_active(), &widget) == ESP_OK);
    audit_state(&widget, def.entity_id, "heat", attrs);
    minus = label(widget.obj, "-");
    CHECK(minus != NULL && !lv_obj_has_state(lv_obj_get_parent(minus), LV_STATE_DISABLED));
    audit_state(&widget, def.entity_id, "unknown", attrs);
    CHECK(lv_obj_has_state(lv_obj_get_parent(minus), LV_STATE_DISABLED));
    lv_obj_send_event(widget.obj, LV_EVENT_CLICKED, NULL);
    CHECK(!ui_style_card_is_active(widget.obj));
    audit_state(&widget, def.entity_id, "off", attrs);
    CHECK(!lv_obj_has_state(lv_obj_get_parent(minus), LV_STATE_DISABLED));
    lv_obj_delete(widget.obj);

    /* A trigger's unknown timestamp is valid; a missing/unavailable trigger is not. */
    snprintf(def.type, sizeof(def.type), "scene_tile");
    snprintf(def.entity_id, sizeof(def.entity_id), "scene.audit");
    def.style_variant[0] = '\0';
    CHECK(ui_widget_factory_create(&def, lv_screen_active(), &widget) == ESP_OK);
    sim_host_service_reset(ESP_OK);
    lv_obj_send_event(widget.obj, LV_EVENT_CLICKED, NULL);
    CHECK(sim_host_service_calls()->count == 0);
    audit_state(&widget, def.entity_id, "unknown", "{}");
    lv_obj_send_event(widget.obj, LV_EVENT_CLICKED, NULL);
    CHECK(sim_host_service_calls()->count == 1);
    audit_state(&widget, def.entity_id, "unavailable", "{}");
    sim_host_service_reset(ESP_OK);
    lv_obj_send_event(widget.obj, LV_EVENT_CLICKED, NULL);
    CHECK(sim_host_service_calls()->count == 0);
    lv_obj_delete(widget.obj);
}

static void light_test(void)
{
    ui_widget_def_t def = {.w = 240, .h = 240};
    snprintf(def.entity_id, sizeof(def.entity_id), "light.test");
    ui_widget_instance_t widget = {0};
    CHECK(w_light_tile_create(&def, lv_screen_active(), &widget) == ESP_OK);
    const char *effects = "{\"supported_color_modes\":[\"onoff\"],\"effect\":\"None\",\"effect_list\":[\"None\",\"A\\\"B\\\\C\",\"Rainbow\"]}";
    apply(&widget, true, "light.test", "off", effects);
    lv_obj_t *button = lv_obj_get_child(widget.obj, 5);
    CHECK(!lv_obj_is_hidden(button));
    sim_host_service_reset(ESP_OK);
    lv_obj_send_event(button, LV_EVENT_CLICKED, NULL);
    click(lv_layer_top(), "A\"B\\C");
    sent("light", "turn_on", "light.test", "effect", "A\"B\\C");
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
    /* A stale picker is dismissed when capabilities change. */
    lv_obj_send_event(button, LV_EVENT_CLICKED, NULL);
    apply(&widget, true, "light.test", "on", "{\"supported_color_modes\":[\"onoff\"]}");
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0 && lv_obj_is_hidden(button));
    /* Color lights keep their controls and offer effects below their presets. */
    const char *color = "{\"supported_color_modes\":[\"rgb\"],\"rgb_color\":[255,0,0],\"effect\":\"None\",\"effect_list\":[\"None\",\"Rainbow\"]}";
    apply(&widget, true, "light.test", "on", color);
    lv_obj_send_event(button, LV_EVENT_CLICKED, NULL);
    click(lv_layer_top(), "Effect: None");
    sim_host_service_reset(ESP_FAIL);
    click(lv_layer_top(), "Rainbow");
    CHECK(label(lv_layer_top(), "Effect: None") != NULL);
    sim_host_service_reset(ESP_OK);
    click(lv_layer_top(), "Effect: None");
    click(lv_layer_top(), "Rainbow");
    sent("light", "turn_on", "light.test", "effect", "Rainbow");
    CHECK(label(lv_layer_top(), "Effect: Rainbow") != NULL);
    click(lv_layer_top(), "Effect: Rainbow");
    w_light_tile_set_visible(&widget, false);
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
    lv_obj_send_event(button, LV_EVENT_CLICKED, NULL);
    w_light_tile_mark_unavailable(&widget);
    sim_host_service_reset(ESP_OK);
    lv_obj_send_event(button, LV_EVENT_CLICKED, NULL);
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0 && sim_host_service_calls()->count == 0);
    apply(&widget, true, "light.test", "on", effects);
    lv_obj_send_event(button, LV_EVENT_CLICKED, NULL);
    sim_host_set_online(false);
    click(lv_layer_top(), "Rainbow");
    CHECK(sim_host_service_calls()->count == 0);
    sim_host_set_online(true);
    lv_obj_send_event(button, LV_EVENT_CLICKED, NULL);
    lv_obj_delete(widget.obj);
    advance();
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
}
static void vacuum_test(void)
{
    ui_widget_def_t def = {.w = 240, .h = 220};
    snprintf(def.entity_id, sizeof(def.entity_id), "vacuum.test");
    snprintf(def.tertiary_entity_id, sizeof(def.tertiary_entity_id), "select.test_mode");
    ui_widget_instance_t widget = {0};
    CHECK(w_vacuum_create(&def, lv_screen_active(), &widget) == ESP_OK);
    const char *attrs = "{\"supported_features\":40,\"fan_speed\":\"Normal\",\"fan_speed_list\":[\"Normal\",\"Turbo\"]}";
    apply(&widget, false, "vacuum.test", "docked", attrs);
    apply(&widget, false, "select.test_mode", "Auto", "{\"options\":[\"Auto\",\"Mop\"]}");
    lv_obj_t *primary = lv_obj_get_parent(label(widget.obj, APP_SYMBOL_PLAY));
    CHECK(primary != NULL);
    const lv_color_t idle = lv_obj_get_style_bg_color(primary, LV_PART_MAIN);
    CHECK(same_color(idle, lv_obj_get_style_bg_color(lv_obj_get_parent(label(widget.obj, "Auto")), LV_PART_MAIN)));
    apply(&widget, false, "vacuum.test", "cleaning", attrs);
    CHECK(label(primary, APP_SYMBOL_PAUSE) != NULL);
    CHECK(!same_color(idle, lv_obj_get_style_bg_color(primary, LV_PART_MAIN)));
    apply(&widget, false, "vacuum.test", "paused", attrs);
    CHECK(same_color(idle, lv_obj_get_style_bg_color(primary, LV_PART_MAIN)));
    apply(&widget, false, "vacuum.test", "returning", attrs);
    CHECK(!same_color(idle, lv_obj_get_style_bg_color(primary, LV_PART_MAIN)));
    /* A Home press that cannot be sent says so instead of doing nothing; the next state replaces the notice. */
    apply(&widget, false, "vacuum.test", "cleaning", attrs);
    sim_host_service_reset(ESP_ERR_INVALID_STATE);
    phase = "vacuum home not sent";
    click(widget.obj, APP_SYMBOL_HOME);
    CHECK(label(widget.obj, "Home Assistant not connected") != NULL);
    CHECK(label(widget.obj, "Returning") == NULL);
    apply(&widget, false, "vacuum.test", "cleaning", attrs);
    CHECK(label(widget.obj, "Home Assistant not connected") == NULL);
    apply(&widget, false, "vacuum.test", "docked", attrs);
    sim_host_service_reset(ESP_OK);
    phase = "vacuum initial fan";
    click(widget.obj, "Normal");
    click(lv_layer_top(), "Turbo");
    sent("vacuum", "set_fan_speed", "vacuum.test", "fan_speed", "Turbo");
    CHECK(label(widget.obj, "Turbo") != NULL);
    /* The separate cleaning-mode entity still receives its own action. */
    sim_host_service_reset(ESP_OK);
    phase = "vacuum mode";
    click(widget.obj, "Auto");
    click(lv_layer_top(), "Mop");
    sent("select", "select_option", "select.test_mode", "option", "Mop");
    apply(&widget, false, "vacuum.test", "docked", attrs);
    sim_host_service_reset(ESP_FAIL);
    click(widget.obj, "Normal"); click(lv_layer_top(), "Turbo");
    CHECK(label(widget.obj, "Normal") != NULL);
    click(widget.obj, "Normal");
    w_vacuum_set_visible(&widget, false);
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
    click(widget.obj, "Normal");
    w_vacuum_mark_unavailable(&widget);
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
    sim_host_service_reset(ESP_OK);
    click(widget.obj, "Normal");
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0 && sim_host_service_calls()->count == 0);
    apply(&widget, false, "vacuum.test", "docked", "{\"supported_features\":8,\"fan_speed\":\"Normal\",\"fan_speed_list\":[\"Normal\"]}");
    CHECK(label(widget.obj, "Normal") != NULL && lv_obj_is_hidden(lv_obj_get_parent(label(widget.obj, "Normal"))));
    apply(&widget, false, "vacuum.test", "docked", attrs);
    click(widget.obj, "Normal");
    lv_obj_delete(widget.obj); advance();
    CHECK(lv_obj_get_child_count(lv_layer_top()) == 0);
}
static void cached_favorites_test(void)
{
    ui_widget_def_t def = {.w = 400, .h = 400};
    snprintf(def.type, sizeof(def.type), "sonos_favorites");
    snprintf(def.entity_id, sizeof(def.entity_id), "media_player.synthetic");
    snprintf(def.secondary_entity_id, sizeof(def.secondary_entity_id), "sensor.synthetic_favorites");
    ui_widget_instance_t widget = {0};
    CHECK(ui_widget_factory_create(&def, lv_screen_active(), &widget) == ESP_OK);
    ha_state_t state = {0};
    snprintf(state.entity_id, sizeof(state.entity_id), "%s", def.secondary_entity_id);
    snprintf(state.state, sizeof(state.state), "1");
    snprintf(state.attributes_json, sizeof(state.attributes_json), "{\"items\":{\"FV:1\":\"Old station\"}}");
    ui_widget_factory_apply_state(&widget, &state);
    CHECK(label(widget.obj, "Old station") != NULL);
    ui_widget_factory_set_visible(&widget, false);
    lv_obj_set_hidden(widget.obj, true);
    snprintf(state.attributes_json, sizeof(state.attributes_json), "{\"items\":{\"FV:2\":\"New station\"}}");
    ui_widget_factory_apply_state(&widget, &state);
    ui_widget_factory_set_visible(&widget, true);
    lv_obj_set_hidden(widget.obj, false);
    CHECK(label(widget.obj, "New station") != NULL && label(widget.obj, "Old station") == NULL);
    char saved_language[16];
    snprintf(saved_language, sizeof(saved_language), "%s", ui_i18n_get_language());
    CHECK(ui_i18n_init("de") == ESP_OK);
    audit_state(&widget, def.entity_id, "playing", "{}");
    CHECK(label(widget.obj, "spielt") != NULL);
    audit_state(&widget, def.entity_id, "buffering", "{}");
    CHECK(label(widget.obj, "Puffert") != NULL);
    CHECK(ui_i18n_init(saved_language) == ESP_OK);
    lv_obj_delete(widget.obj);
}

static lv_obj_t *find_slider(lv_obj_t *root)
{
    if (lv_obj_check_type(root, &lv_slider_class)) return root;
    for (uint32_t i = 0; i < lv_obj_get_child_count(root); i++) {
        lv_obj_t *found = find_slider(lv_obj_get_child(root, i));
        if (found != NULL) return found;
    }
    return NULL;
}
/* A finger on the slider: press, move to `value`, release. */
static void drag_slider(lv_obj_t *slider, int value)
{
    lv_obj_send_event(slider, LV_EVENT_PRESSED, NULL);
    lv_slider_set_value(slider, value, LV_ANIM_OFF);
    lv_obj_send_event(slider, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(slider, LV_EVENT_RELEASED, NULL);
    advance();
}
static void slider_unavailable_test(void)
{
    lv_screen_load(lv_obj_create(NULL));
    ui_widget_def_t def = {.w = 360, .h = 240};
    strcpy(def.type, "slider"); strcpy(def.entity_id, "light.slider_test"); strcpy(def.title, "Slider");
    ui_widget_instance_t widget = {0};
    CHECK(w_slider_create(&def, lv_screen_active(), &widget) == ESP_OK);
    lv_obj_t *slider = find_slider(widget.obj);
    CHECK(slider != NULL);
    ha_state_t state = {0};
    snprintf(state.entity_id, sizeof(state.entity_id), "light.slider_test");
    snprintf(state.state, sizeof(state.state), "on");
    snprintf(state.attributes_json, sizeof(state.attributes_json), "{\"brightness_pct\":40}");
    w_slider_apply_state(&widget, &state);
    advance();
    const unsigned before = sim_host_slider_sets();
    CHECK(!lv_obj_has_state(slider, LV_STATE_DISABLED));
    drag_slider(slider, 70);
    CHECK(sim_host_slider_sets() == before + 1 && sim_host_slider_last() == 70);

    /* unavailable: no send, no value shown, the slider is disabled and the state stays unavailable */
    snprintf(state.state, sizeof(state.state), "unavailable");
    state.attributes_json[0] = '\0';
    w_slider_apply_state(&widget, &state);
    advance();
    CHECK(lv_obj_has_state(slider, LV_STATE_DISABLED));
    drag_slider(slider, 30);
    CHECK(sim_host_slider_sets() == before + 1);
    CHECK(lv_slider_get_value(slider) == 0 && label(widget.obj, "unavailable") != NULL);

    /* going unavailable in the middle of a drag drops the rest of that drag */
    snprintf(state.state, sizeof(state.state), "on");
    snprintf(state.attributes_json, sizeof(state.attributes_json), "{\"brightness_pct\":40}");
    w_slider_apply_state(&widget, &state);
    advance();
    CHECK(!lv_obj_has_state(slider, LV_STATE_DISABLED) && lv_slider_get_value(slider) == 40);
    lv_obj_send_event(slider, LV_EVENT_PRESSED, NULL);
    w_slider_mark_unavailable(&widget);
    lv_slider_set_value(slider, 90, LV_ANIM_OFF);
    lv_obj_send_event(slider, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_send_event(slider, LV_EVENT_RELEASED, NULL);
    advance();
    CHECK(sim_host_slider_sets() == before + 1 && lv_slider_get_value(slider) == 0 && label(widget.obj, "unavailable") != NULL);

    /* the entity is back: the slider works again and the stale 90 % is not replayed */
    w_slider_apply_state(&widget, &state);
    advance();
    CHECK(!lv_obj_has_state(slider, LV_STATE_DISABLED));
    drag_slider(slider, 55);
    CHECK(sim_host_slider_sets() == before + 2 && sim_host_slider_last() == 55);
}

static void sonos_alarm_test(void)
{
    char language[16];
    snprintf(language, sizeof(language), "%s", ui_i18n_get_language());
    CHECK(ui_i18n_init("en") == ESP_OK);
    runtime_settings_t settings = { .topbar_sonos_alarm_visible = true, .topbar_sonos_alarm_wake = true,
        .topbar_sonos_alarm_entity = "switch.test_alarm", .topbar_sonos_alarm_player = "media_player.test_speaker" };
    /* The real page creates the chip hidden. A live settings save must lay it
     * out again, even if neither Wi-Fi width nor MQTT visibility changed. */
    ui_pages_reset();
    CHECK(ui_pages_add("sonos", "Sonos") != NULL);
    CHECK(ui_pages_show_index(0));
    lv_obj_t *screen = lv_screen_active();
    lv_obj_t *icon = label(screen, APP_SYMBOL_ALARM);
    CHECK(icon != NULL);
    lv_obj_t *chip = lv_obj_get_parent(icon);
    CHECK(lv_obj_is_hidden(chip));
    ui_pages_set_topbar_sonos_alarm_visible(ui_sonos_alarm_configure(&settings));
    lv_obj_update_layout(screen);
    CHECK(!lv_obj_is_hidden(chip));
    lv_area_t chip_area, screen_area;
    lv_obj_get_coords(chip, &chip_area);
    lv_obj_get_coords(screen, &screen_area);
    CHECK(chip_area.x1 > (screen_area.x1 + screen_area.x2) / 2);
    CHECK(chip_area.x2 < screen_area.x2);


    ha_state_t alarm = {
        .entity_id = "switch.test_alarm", .state = "on",
        .attributes_json = "{\"alarm_id\":\"4\",\"time\":\"07:00:00\",\"volume\":0.29,"
                           "\"recurrence\":\"ON_56\",\"include_linked_zones\":false}",
    };
    ha_state_t player = {
        .entity_id = "media_player.test_speaker", .state = "playing",
        .attributes_json = "{\"friendly_name\":\"Bedroom\",\"supported_features\":4096,"
                           "\"group_members\":[\"media_player.test_speaker\"]}",
    };
    sim_host_state_add(&alarm);
    sim_host_state_add(&player);
    struct tm morning = { .tm_year = 126, .tm_mon = 11, .tm_mday = 5, .tm_hour = 7, .tm_isdst = -1 };
    const time_t scheduled = mktime(&morning);
    lv_obj_t *layer = lv_layer_top();
    const uint32_t children = lv_obj_get_child_count(layer);
    ui_sonos_alarm_tick(scheduled - 36000, true);
    CHECK(label(chip, "07:00") != NULL);
    ui_sonos_alarm_click(NULL);
    CHECK(label(layer, "Next alarm · Tomorrow, 07:00") != NULL);
    CHECK(label(layer, "Repeat · Friday, Saturday") != NULL);
    CHECK(label(layer, "Alarm time") != NULL);
    CHECK(label(layer, "The alarm time applies to all selected days. Change days in Sonos.") != NULL);
    CHECK(label(layer, "Bedroom") != NULL);
    lv_obj_t *alarm_card = lv_obj_get_child(lv_obj_get_child(layer, -1), 0);
    lv_obj_t *checkbox = NULL;
    lv_obj_t *hour = NULL;
    for (uint32_t i = 0; i < lv_obj_get_child_count(alarm_card); ++i) {
        lv_obj_t *child = lv_obj_get_child(alarm_card, i);
        if (lv_obj_check_type(child, &lv_checkbox_class)) checkbox = child;
        lv_obj_t *first = lv_obj_get_child(child, 0);
        if (first && lv_obj_check_type(first, &lv_roller_class)) hour = first;
    }
    CHECK(checkbox != NULL && hour != NULL);
    lv_obj_remove_state(checkbox, LV_STATE_CHECKED);
    lv_obj_send_event(checkbox, LV_EVENT_VALUE_CHANGED, NULL);
    CHECK(label(layer, "Next alarm · No upcoming alarm") != NULL);
    CHECK(label(layer, "Repeat · Friday, Saturday") != NULL);
    lv_roller_set_selected(hour, 8, LV_ANIM_OFF);
    lv_obj_send_event(hour, LV_EVENT_VALUE_CHANGED, NULL);
    sim_host_service_reset(ESP_OK);
    click(layer, "Save alarm");
    CHECK(sim_host_service_calls()->count == 1);
    CHECK(strcmp(sim_host_service_calls()->domain, "sonos") == 0);
    CHECK(strcmp(sim_host_service_calls()->service, "update_alarm") == 0);
    cJSON *data = cJSON_Parse(sim_host_service_calls()->data);
    CHECK(data && cJSON_IsFalse(cJSON_GetObjectItemCaseSensitive(data, "enabled")));
    CHECK(cJSON_GetObjectItemCaseSensitive(data, "alarm_id")->valueint == 4);
    CHECK(strcmp(cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(data, "time")), "08:00:00") == 0);
    CHECK(cJSON_GetObjectItemCaseSensitive(data, "recurrence") == NULL);
    cJSON_Delete(data);
    CHECK(label(layer, "Saved in Sonos") == NULL);
    CHECK(label(layer, "Waiting for Sonos...") != NULL);
    snprintf(alarm.state, sizeof(alarm.state), "off");
    char *hour_text = strstr(alarm.attributes_json, "07:00:00");
    CHECK(hour_text != NULL);
    hour_text[1] = '8';
    sim_host_state_add(&alarm);
    ui_sonos_alarm_tick(scheduled - 35999, true);
    CHECK(label(layer, "Saved in Sonos") != NULL);
    CHECK(label(layer, "Repeat · Friday, Saturday") != NULL);
    click(layer, "Close");

    hour_text[1] = '7';
    snprintf(alarm.state, sizeof(alarm.state), "on");
    sim_host_state_add(&alarm);
    sim_host_service_reset(ESP_OK);
    ui_sonos_alarm_tick(scheduled - 1, true);
    ui_sonos_alarm_tick(scheduled, true);
    CHECK(lv_obj_get_child_count(layer) == children + 1);
    CHECK(label(layer, "Scheduled alarm time") != NULL);
    CHECK(sim_host_service_calls()->count == 0);
    sim_host_service_reset(ESP_OK);
    click(layer, "Stop Sonos playback");
    CHECK(sim_host_service_calls()->count == 1);
    CHECK(strcmp(sim_host_service_calls()->service, "media_stop") == 0);
    ui_sonos_alarm_tick(scheduled + 121, true);
    CHECK(lv_obj_get_child_count(layer) == children);

    ui_sonos_alarm_tick(scheduled - 1, true);
    ui_sonos_alarm_tick(scheduled, false);
    ui_sonos_alarm_tick(scheduled + 1, true);
    CHECK(lv_obj_get_child_count(layer) == children);
    ui_sonos_alarm_tick(scheduled + 2, false);
    CHECK(label(chip, "?") != NULL);
    settings.topbar_sonos_alarm_visible = false;
    ui_pages_set_topbar_sonos_alarm_visible(ui_sonos_alarm_configure(&settings));
    CHECK(lv_obj_is_hidden(chip));
    CHECK(ui_i18n_init(language) == ESP_OK);
}

/* Horizontal gauges of one height draw the same bar, with or without the extras row. */
static void gauge_bar_height_test(void)
{
    esp_err_t w_gauge_create(const ui_widget_def_t *, lv_obj_t *, ui_widget_instance_t *);
    for (int h = 70; h <= 300; h += 10) {
        lv_area_t bar[2];
        for (int extras = 0; extras < 2; extras++) {
            ui_widget_def_t def = {.w = 300, .h = h};
            snprintf(def.type, sizeof(def.type), "gauge");
            snprintf(def.title, sizeof(def.title), "Gauge");
            snprintf(def.entity_id, sizeof(def.entity_id), "sensor.gauge");
            snprintf(def.style_variant, sizeof(def.style_variant), "horizontal");
            if (extras) snprintf(def.secondary_entity_id, sizeof(def.secondary_entity_id), "sensor.gauge_extra");
            def.gauge_max = 100;
            ui_widget_instance_t widget = {0};
            CHECK(w_gauge_create(&def, lv_screen_active(), &widget) == ESP_OK);
            advance();
            lv_obj_update_layout(widget.obj);
            lv_obj_t *found = NULL;
            for (uint32_t i = 0; i < lv_obj_get_child_count(widget.obj); i++) {
                lv_obj_t *child = lv_obj_get_child(widget.obj, i);
                if (lv_obj_check_type(child, &lv_bar_class)) found = child;
            }
            CHECK(found != NULL);
            lv_obj_get_coords(found, &bar[extras]);
            lv_obj_delete(widget.obj);
        }
        CHECK(bar[0].y1 == bar[1].y1);
        CHECK(bar[0].y2 == bar[1].y2);
    }
}

static void tile_edges_test(void)
{
    const ui_style_kind_t previous = ui_style_get();
    const ui_style_kind_t styles[] = {UI_STYLE_GLASS, UI_STYLE_MATTE};
    ui_widget_def_t def = {.x = 20, .y = 30, .w = 160, .h = 120};
    snprintf(def.type, sizeof(def.type), "sensor");
    snprintf(def.entity_id, sizeof(def.entity_id), "sensor.tile_edges");
    for (size_t i = 0; i < sizeof(styles) / sizeof(styles[0]); ++i) {
        ui_style_set(styles[i]);
        ui_widget_instance_t widget = {0};
        CHECK(ui_widget_factory_create(&def, lv_screen_active(), &widget) == ESP_OK);
        ui_widget_factory_mark_unavailable(&widget);
        lv_obj_update_layout(widget.obj);
        CHECK(lv_obj_get_x(widget.obj) == def.x);
        CHECK(lv_obj_get_y(widget.obj) == def.y);
        CHECK(lv_obj_get_width(widget.obj) == def.w);
        CHECK(lv_obj_get_height(widget.obj) == def.h);
        if (styles[i] == UI_STYLE_GLASS) {
            CHECK(lv_obj_get_style_border_width(widget.obj, LV_PART_MAIN) == 1);
            CHECK(lv_obj_get_style_border_side(widget.obj, LV_PART_MAIN) == LV_BORDER_SIDE_FULL);
            CHECK(lv_obj_get_style_border_opa(widget.obj, LV_PART_MAIN) == LV_OPA_40);
        } else {
            CHECK(lv_obj_get_style_border_width(widget.obj, LV_PART_MAIN) == 0);
            CHECK(lv_obj_get_style_outline_width(widget.obj, LV_PART_MAIN) == 1);
            CHECK(lv_obj_get_style_outline_pad(widget.obj, LV_PART_MAIN) == -1);
            CHECK(lv_obj_get_style_outline_opa(widget.obj, LV_PART_MAIN) == LV_OPA_30);
        }
        lv_obj_delete(widget.obj);
    }
    ui_style_set(previous);
}

int sim_controls_regression(void)
{
    now = lv_tick_get(); lv_tick_set_cb(tick);
    sim_host_set_online(true);
    void sim_room_air_regression(void);
    phase = "room air"; sim_room_air_regression();
    phase = "semantic roles"; semantic_controls_test();
    phase = "popup contracts"; sim_popup_contract_regression(weather_delay);
    void sim_weather_now_regression(void (*delay)(uint32_t));
    sim_weather_now_regression(weather_delay);
    phase = "media primary"; process_primary_test();
    phase = "fan selection"; fan_selection_test();
    phase = "picker roles"; picker_roles_test();
    phase = "unavailable actions"; stale_controls_test();
    phase = "light"; light_test(); phase = "vacuum"; vacuum_test();
    phase = "cached favorites"; cached_favorites_test();
    phase = "Sonos alarm"; sonos_alarm_test();
    phase = "slider unavailable"; slider_unavailable_test();
    phase = "gauge bar height"; gauge_bar_height_test();
    phase = "tile edges"; tile_edges_test();
    /* A fixture can contain more entities than widget slots. Keep the firmware model's capacity. */
    ha_state_t capacity_state = {0};
    snprintf(capacity_state.state, sizeof(capacity_state.state), "1");
    for (int i = 0; i <= APP_MAX_WIDGETS_TOTAL; i++) {
        snprintf(capacity_state.entity_id, sizeof(capacity_state.entity_id), "sensor.capacity_%d", i);
        sim_host_state_add(&capacity_state);
    }
    CHECK(ha_model_get_state(capacity_state.entity_id, NULL));
    printf("controls regression: %u checks passed\n", checks);
    int sim_camera_regression(void);
    sim_host_service_reset(ESP_OK);
    return sim_camera_regression();
}
