/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "ui/ui_sonos_alarm.h"

#include <stdio.h>
#include <string.h>

#include "cJSON.h"
#include "drivers/display_init.h"
#include "ha/ha_client.h"
#include "ha/ha_model.h"
#include "ui/fonts/app_symbols.h"
#include "ui/theme/ui_style.h"
#include "ui/theme/theme_default.h"
#include "ui/ui_i18n.h"
#include "ui/ui_popup.h"

#define ALARM_WAKE_GRACE_SECONDS 20
#define ALARM_VIEW_SECONDS 120
#define ALARM_CONFIRM_SECONDS 15

typedef struct {
    int id, hour, minute, second, volume;
    char recurrence[12];
    bool enabled;
    bool grouped;
} sonos_alarm_t;

static struct {
    char entity[APP_MAX_ENTITY_ID_LEN];
    char player[APP_MAX_ENTITY_ID_LEN];
    char room[APP_MAX_NAME_LEN];
    bool visible, wake, connected, available, player_playing;
    sonos_alarm_t alarm, pending, form_base;
    time_t now, next, scheduled, shown, ringing_until, chip_date, last_seen, last_next;
    int chip_status;
    uint32_t confirm_started;
    ha_state_version_t version;
    bool version_known, waiting;
    lv_obj_t *chip, *icon, *chip_time, *overlay, *card, *summary, *message, *stop;
    lv_obj_t *hour, *minute, *volume, *volume_label, *enabled, *save;
} s_alarm;
static ha_state_t s_scratch;

static bool matches_day(const char *recurrence, int weekday)
{
    if (strcmp(recurrence, "DAILY") == 0 || strcmp(recurrence, "ONCE") == 0) return true;
    if (strcmp(recurrence, "WEEKDAYS") == 0) return weekday >= 1 && weekday <= 5;
    if (strcmp(recurrence, "WEEKENDS") == 0) return weekday == 0 || weekday == 6;
    return strncmp(recurrence, "ON_", 3) == 0 && strchr(recurrence + 3, '0' + weekday) != NULL;
}

static time_t next_alarm(const sonos_alarm_t *alarm, time_t now)
{
    struct tm today;
    if (!alarm->enabled || !localtime_r(&now, &today) || today.tm_year < 120) return 0;
    for (int day = 0; day <= 7; ++day) {
        struct tm date = today;
        date.tm_mday += day;
        date.tm_hour = alarm->hour;
        date.tm_min = alarm->minute;
        date.tm_sec = alarm->second;
        date.tm_isdst = -1;
        time_t candidate = mktime(&date);
        if (candidate > now && date.tm_hour == alarm->hour && date.tm_min == alarm->minute &&
            matches_day(alarm->recurrence, date.tm_wday)) return candidate;
    }
    return 0;
}

static int day_offset(time_t now, time_t next)
{
    struct tm current, target;
    if (next == 0 || !localtime_r(&now, &current) || !localtime_r(&next, &target)) return -1;
    if (current.tm_year == target.tm_year && current.tm_yday == target.tm_yday) return 0;
    current.tm_mday++;
    current.tm_isdst = -1;
    if (mktime(&current) != (time_t)-1 && current.tm_year == target.tm_year && current.tm_yday == target.tm_yday) return 1;
    return 2;
}

static bool read_alarm(const ha_state_t *state, sonos_alarm_t *alarm)
{
    if (strcmp(state->state, "on") != 0 && strcmp(state->state, "off") != 0) return false;
    cJSON *attrs = cJSON_Parse(state->attributes_json);
    const cJSON *id = cJSON_GetObjectItemCaseSensitive(attrs, "alarm_id");
    const char *clock = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(attrs, "time"));
    const char *recurrence = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(attrs, "recurrence"));
    const cJSON *volume = cJSON_GetObjectItemCaseSensitive(attrs, "volume");
    const cJSON *grouped = cJSON_GetObjectItemCaseSensitive(attrs, "include_linked_zones");
    *alarm = (sonos_alarm_t){ .enabled = strcmp(state->state, "on") == 0, .grouped = cJSON_IsTrue(grouped) };
    char trailing;
    bool ok = clock && recurrence && strlen(recurrence) < sizeof(alarm->recurrence) &&
        (cJSON_IsNumber(id) || cJSON_IsString(id)) && cJSON_IsNumber(volume) && cJSON_IsBool(grouped) &&
        sscanf(clock, "%2d:%2d:%2d%c", &alarm->hour, &alarm->minute, &alarm->second, &trailing) == 3 &&
        alarm->hour >= 0 && alarm->hour < 24 && alarm->minute >= 0 && alarm->minute < 60 &&
        alarm->second >= 0 && alarm->second < 60 && volume->valuedouble >= 0 && volume->valuedouble <= 1;
    if (ok) {
        char remainder;
        alarm->id = id->valueint;
        if (cJSON_IsString(id) && sscanf(id->valuestring, "%d%c", &alarm->id, &remainder) != 1) alarm->id = 0;
        ok = alarm->id > 0;
        alarm->volume = (int)(volume->valuedouble * 100 + 0.5);
        snprintf(alarm->recurrence, sizeof(alarm->recurrence), "%s", recurrence);
    }
    cJSON_Delete(attrs);
    return ok;
}

static void format_repeat(char *out, size_t size, const char *recurrence)
{
    if (strcmp(recurrence, "ONCE") == 0) {
        snprintf(out, size, "%s", ui_i18n_get("sonos_alarm.once", "Once"));
        return;
    }
    if (strcmp(recurrence, "DAILY") == 0 || strcmp(recurrence, "ON_0123456") == 0) {
        snprintf(out, size, "%s", ui_i18n_get("sonos_alarm.daily", "Every day"));
        return;
    }
    if (strcmp(recurrence, "WEEKDAYS") == 0) {
        snprintf(out, size, "%s", ui_i18n_get("sonos_alarm.weekdays", "Monday to Friday"));
        return;
    }
    static const char *const days[] = {
        "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday",
    };
    size_t written = 0;
    for (int day = 0; day < 7; ++day) {
        if (!matches_day(recurrence, day)) continue;
        char key[24];
        snprintf(key, sizeof(key), "weather.day_full_%d", day);
        int n = snprintf(out + written, size - written, "%s%s",
            written ? ", " : "", ui_i18n_get(key, days[day]));
        if (n < 0 || (size_t)n >= size - written) return;
        written += (size_t)n;
    }
    if (!written) snprintf(out, size, "%s", ui_i18n_get("sonos_alarm.unknown_repeat", "Unavailable"));
}

static void format_next(char *out, size_t size, time_t next)
{
    struct tm date;
    if (!next || !localtime_r(&next, &date)) {
        snprintf(out, size, "%s", ui_i18n_get("sonos_alarm.none", "No upcoming alarm"));
        return;
    }
    const int day = day_offset(s_alarm.now, next);
    if (day == 0 || day == 1) {
        snprintf(out, size, "%s, %02d:%02d", day == 0 ? ui_i18n_get("sonos_alarm.today", "Today") : ui_i18n_get("sonos_alarm.tomorrow", "Tomorrow"),
            date.tm_hour, date.tm_min);
    } else {
        snprintf(out, size, "%02d.%02d. · %02d:%02d", date.tm_mday, date.tm_mon + 1, date.tm_hour, date.tm_min);
    }
}

static void close_popup(lv_event_t *event)
{
    (void)event;
    if (s_alarm.overlay) lv_obj_delete(s_alarm.overlay);
}

static void popup_deleted(lv_event_t *event)
{
    (void)event;
    s_alarm.overlay = s_alarm.card = s_alarm.summary = s_alarm.message = s_alarm.stop = NULL;
    s_alarm.hour = s_alarm.minute = s_alarm.volume = s_alarm.volume_label = s_alarm.enabled = s_alarm.save = NULL;
}

static lv_obj_t *action(lv_obj_t *parent, const char *text, lv_event_cb_t clicked, ui_control_role_t role)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_set_size(button, lv_pct(100), 54);
    lv_obj_t *label = ui_popup_label_create(button, text, UI_POPUP_LABEL_BODY);
    lv_obj_center(label);
    ui_style_action_button(button, label, role, true);
    lv_obj_add_event_cb(button, clicked, LV_EVENT_CLICKED, NULL);
    return button;
}

static sonos_alarm_t draft(void)
{
    sonos_alarm_t value = s_alarm.form_base;
    value.hour = (int)lv_roller_get_selected(s_alarm.hour);
    value.minute = (int)lv_roller_get_selected(s_alarm.minute);
    if (value.hour != s_alarm.form_base.hour || value.minute != s_alarm.form_base.minute) value.second = 0;
    value.volume = (int)lv_slider_get_value(s_alarm.volume);
    value.enabled = lv_obj_has_state(s_alarm.enabled, LV_STATE_CHECKED);
    return value;
}

static void refresh_form(lv_event_t *event)
{
    (void)event;
    if (!s_alarm.hour) return;
    sonos_alarm_t value = draft();
    char text[64];
    format_next(text, sizeof(text), next_alarm(&value, s_alarm.now));
    lv_label_set_text_fmt(s_alarm.summary, "%s · %s", ui_i18n_get("sonos_alarm.next", "Next alarm"), text);
    lv_label_set_text_fmt(s_alarm.volume_label, "%s · %d%%", ui_i18n_get("sonos_alarm.volume", "Alarm volume"), value.volume);
}

static bool editable(void)
{
    return s_alarm.available && s_alarm.connected && !s_alarm.alarm.grouped;
}

static bool alarm_values_equal(const sonos_alarm_t *a, const sonos_alarm_t *b)
{
    return a->id == b->id && a->hour == b->hour && a->minute == b->minute && a->second == b->second &&
        a->volume == b->volume && a->enabled == b->enabled && a->grouped == b->grouped &&
        strcmp(a->recurrence, b->recurrence) == 0;
}

static void save_alarm(lv_event_t *event)
{
    (void)event;
    if (!editable() || s_alarm.waiting) return;
    if (!alarm_values_equal(&s_alarm.alarm, &s_alarm.form_base)) {
        lv_label_set_text(s_alarm.message, ui_i18n_get("sonos_alarm.changed", "Alarm changed in Sonos. Close and reopen."));
        return;
    }
    const sonos_alarm_t value = draft();
    if (alarm_values_equal(&s_alarm.alarm, &value)) {
        lv_label_set_text(s_alarm.message, ui_i18n_get("sonos_alarm.saved", "Saved in Sonos"));
        return;
    }
    char data[224];
    /* Home Assistant truncates to an integer after multiplying by 100. */
    const double volume = value.volume >= 100 ? 1.0 : value.volume / 100.0 + 0.000001;
    snprintf(data, sizeof(data),
        "{\"entity_id\":\"%s\",\"alarm_id\":%d,\"time\":\"%02d:%02d:%02d\",\"volume\":%.6f,\"enabled\":%s}",
        s_alarm.player, value.id, value.hour, value.minute, value.second, volume,
        value.enabled ? "true" : "false");
    if (ha_client_call_service("sonos", "update_alarm", data) != ESP_OK) {
        lv_label_set_text(s_alarm.message, ui_i18n_get("sonos_alarm.failed", "Sonos did not confirm the change"));
        return;
    }
    s_alarm.pending = value;
    s_alarm.waiting = true;
    s_alarm.confirm_started = lv_tick_get();
    lv_obj_add_state(s_alarm.save, LV_STATE_DISABLED);
    lv_label_set_text(s_alarm.message, ui_i18n_get("sonos_alarm.saving", "Waiting for Sonos..."));
}

static void stop_playback(lv_event_t *event)
{
    (void)event;
    if (!editable() || !s_alarm.player_playing || s_alarm.now >= s_alarm.ringing_until) return;
    char data[APP_MAX_ENTITY_ID_LEN + 22];
    snprintf(data, sizeof(data), "{\"entity_id\":\"%s\"}", s_alarm.player);
    if (ha_client_call_service("media_player", "media_stop", data) != ESP_OK) {
        lv_label_set_text(s_alarm.message, ui_i18n_get("sonos_alarm.stop_failed", "Could not stop playback"));
    }
}

static lv_obj_t *roller(lv_obj_t *parent, unsigned int count, unsigned int selected)
{
    char options[180]; /* 60 two-digit numbers, separators and terminator */
    size_t used = 0;
    for (unsigned int i = 0; i < count; ++i) {
        used += (size_t)snprintf(options + used, sizeof(options) - used, "%s%02u", i ? "\n" : "", i);
    }
    lv_obj_t *obj = lv_roller_create(parent);
    lv_obj_set_style_text_font(obj, ui_font_role(UI_TEXT_VALUE), LV_PART_MAIN);
    lv_obj_set_style_text_font(obj, ui_font_role(UI_TEXT_VALUE), LV_PART_SELECTED);
    lv_roller_set_options(obj, options, LV_ROLLER_MODE_NORMAL);
    lv_roller_set_visible_row_count(obj, 3);
    lv_roller_set_selected(obj, selected, LV_ANIM_OFF);
    lv_obj_set_width(obj, 106);
    lv_obj_add_event_cb(obj, refresh_form, LV_EVENT_VALUE_CHANGED, NULL);
    return obj;
}

static void open_popup(bool automatic)
{
    if (!s_alarm.chip || s_alarm.overlay) return;
    s_alarm.overlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(s_alarm.overlay);
    lv_obj_set_size(s_alarm.overlay, lv_pct(100), lv_pct(100));
    lv_obj_set_style_bg_color(s_alarm.overlay, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(s_alarm.overlay, LV_OPA_60, LV_PART_MAIN);
    lv_obj_add_event_cb(s_alarm.overlay, popup_deleted, LV_EVENT_DELETE, NULL);
    s_alarm.card = ui_popup_card_create(s_alarm.overlay);
    lv_obj_set_size(s_alarm.card, 490, LV_SIZE_CONTENT);
    lv_obj_set_style_max_width(s_alarm.card, lv_pct(94), LV_PART_MAIN);
    lv_obj_set_style_max_height(s_alarm.card, lv_pct(90), LV_PART_MAIN);
    lv_obj_set_style_pad_all(s_alarm.card, 20, LV_PART_MAIN);
    lv_obj_set_style_pad_row(s_alarm.card, 12, LV_PART_MAIN);
    lv_obj_set_flex_flow(s_alarm.card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scrollable(s_alarm.card, true);
    lv_obj_set_scroll_dir(s_alarm.card, LV_DIR_VER);
    lv_obj_center(s_alarm.card);

    ui_popup_label_create(s_alarm.card, automatic ? ui_i18n_get("sonos_alarm.at_time", "Scheduled alarm time") : ui_i18n_get("sonos_alarm.title", "Sonos alarm"),
        UI_POPUP_LABEL_TITLE);
    lv_obj_t *room = ui_popup_label_create(s_alarm.card, s_alarm.room[0] ? s_alarm.room : s_alarm.player, UI_POPUP_LABEL_BODY);
    lv_obj_set_width(room, lv_pct(100));
    s_alarm.summary = ui_popup_label_create(s_alarm.card, "", automatic ? UI_POPUP_LABEL_VALUE : UI_POPUP_LABEL_BODY);
    lv_obj_set_width(s_alarm.summary, lv_pct(100));
    if (automatic) {
        struct tm time;
        if (localtime_r(&s_alarm.shown, &time)) {
            lv_label_set_text_fmt(s_alarm.summary, "%02d:%02d", time.tm_hour, time.tm_min);
        }
        s_alarm.stop = action(s_alarm.card, ui_i18n_get("sonos_alarm.stop", "Stop Sonos playback"), stop_playback, UI_CONTROL_PRIMARY);
    } else if (editable()) {
        s_alarm.form_base = s_alarm.alarm;
        char repeat[192];
        format_repeat(repeat, sizeof(repeat), s_alarm.form_base.recurrence);
        lv_obj_t *schedule = ui_popup_label_create(s_alarm.card, "", UI_POPUP_LABEL_BODY);
        lv_label_set_text_fmt(schedule, "%s · %s", ui_i18n_get("sonos_alarm.repeat", "Repeat"), repeat);
        lv_obj_set_width(schedule, lv_pct(100));
        ui_popup_label_create(s_alarm.card, ui_i18n_get("sonos_alarm.time", "Alarm time"), UI_POPUP_LABEL_CAPTION);
        lv_obj_t *row = lv_obj_create(s_alarm.card);
        lv_obj_remove_style_all(row);
        lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(row, 10, LV_PART_MAIN);
        s_alarm.hour = roller(row, 24, (unsigned int)s_alarm.alarm.hour);
        ui_popup_label_create(row, ":", UI_POPUP_LABEL_VALUE);
        s_alarm.minute = roller(row, 60, (unsigned int)s_alarm.alarm.minute);
        s_alarm.volume_label = ui_popup_label_create(s_alarm.card, "", UI_POPUP_LABEL_BODY);
        s_alarm.volume = lv_slider_create(s_alarm.card);
        lv_obj_set_size(s_alarm.volume, lv_pct(96), 22);
        lv_obj_set_ext_click_area(s_alarm.volume, 12);
        lv_slider_set_value(s_alarm.volume, s_alarm.alarm.volume, LV_ANIM_OFF);
        lv_obj_add_event_cb(s_alarm.volume, refresh_form, LV_EVENT_VALUE_CHANGED, NULL);
        s_alarm.enabled = lv_checkbox_create(s_alarm.card);
        lv_checkbox_set_text(s_alarm.enabled, ui_i18n_get("sonos_alarm.enabled", "Alarm on"));
        lv_obj_set_style_text_font(s_alarm.enabled, ui_font_role(UI_TEXT_LABEL), LV_PART_MAIN);
        lv_obj_set_ext_click_area(s_alarm.enabled, 12);
        if (s_alarm.alarm.enabled) lv_obj_add_state(s_alarm.enabled, LV_STATE_CHECKED);
        lv_obj_add_event_cb(s_alarm.enabled, refresh_form, LV_EVENT_VALUE_CHANGED, NULL);
        if (strcmp(s_alarm.form_base.recurrence, "ONCE") != 0) {
            lv_obj_t *hint = ui_popup_label_create(s_alarm.card,
                ui_i18n_get("sonos_alarm.repeat_hint", "The alarm time applies to all selected days. Change days in Sonos."),
                UI_POPUP_LABEL_HINT);
            lv_obj_set_width(hint, lv_pct(100));
        }
        s_alarm.save = action(s_alarm.card, ui_i18n_get("sonos_alarm.save", "Save alarm"), save_alarm, UI_CONTROL_PRIMARY);
        if (s_alarm.waiting) lv_obj_add_state(s_alarm.save, LV_STATE_DISABLED);
        refresh_form(NULL);
    } else {
        lv_label_set_text(s_alarm.summary, s_alarm.available ?
            ui_i18n_get("sonos_alarm.grouped", "Turn off grouped rooms in Sonos") : ui_i18n_get("sonos_alarm.unavailable", "Sonos alarm unavailable"));
    }
    if (!automatic && !s_alarm.available && s_alarm.last_seen) {
        struct tm seen;
        char previous[64];
        format_next(previous, sizeof(previous), s_alarm.last_next);
        if (localtime_r(&s_alarm.last_seen, &seen)) {
            lv_obj_t *last = ui_popup_label_create(s_alarm.card, "", UI_POPUP_LABEL_HINT);
            lv_label_set_text_fmt(last, "%s · %02d.%02d. %02d:%02d\n%s",
                ui_i18n_get("sonos_alarm.last_seen", "Last confirmed"), seen.tm_mday, seen.tm_mon + 1,
                seen.tm_hour, seen.tm_min, previous);
            lv_obj_set_width(last, lv_pct(100));
        }
    }
    s_alarm.message = ui_popup_label_create(s_alarm.card,
        s_alarm.waiting ? ui_i18n_get("sonos_alarm.saving", "Waiting for Sonos...") : "", UI_POPUP_LABEL_HINT);
    lv_obj_set_width(s_alarm.message, lv_pct(100));
    action(s_alarm.card, ui_i18n_get("sonos_alarm.close", "Close"), close_popup, UI_CONTROL_ACTION);
}

static bool player_can_stop(void)
{
    if (!ha_model_get_state(s_alarm.player, &s_scratch) || strcmp(s_scratch.state, "playing") != 0) return false;
    cJSON *attrs = cJSON_Parse(s_scratch.attributes_json);
    const cJSON *members = cJSON_GetObjectItemCaseSensitive(attrs, "group_members");
    const cJSON *features = cJSON_GetObjectItemCaseSensitive(attrs, "supported_features");
    /* An explicit, ungrouped player with HA MediaPlayerEntityFeature.STOP. */
    const int member_count = cJSON_GetArraySize(members);
    const char *member = cJSON_GetStringValue(cJSON_GetArrayItem(members, 0));
    const bool can_stop = cJSON_IsArray(members) &&
        (member_count == 0 || (member_count == 1 && member && strcmp(member, s_alarm.player) == 0)) &&
        cJSON_IsNumber(features) && (features->valueint & 4096) != 0;
    cJSON_Delete(attrs);
    return can_stop;
}

static void chip_deleted(lv_event_t *event)
{
    (void)event;
    close_popup(NULL);
    s_alarm.chip = s_alarm.icon = s_alarm.chip_time = NULL;
}

bool ui_sonos_alarm_configure(const runtime_settings_t *settings)
{
    if (strcmp(s_alarm.entity, settings->topbar_sonos_alarm_entity) != 0 ||
        strcmp(s_alarm.player, settings->topbar_sonos_alarm_player) != 0 ||
        s_alarm.wake != settings->topbar_sonos_alarm_wake ||
        s_alarm.visible != settings->topbar_sonos_alarm_visible) {
        s_alarm.scheduled = s_alarm.shown = s_alarm.ringing_until = 0;
        s_alarm.available = s_alarm.version_known = s_alarm.waiting = false;
        s_alarm.last_seen = s_alarm.last_next = 0;
        s_alarm.room[0] = '\0';
    }
    snprintf(s_alarm.entity, sizeof(s_alarm.entity), "%s", settings->topbar_sonos_alarm_entity);
    snprintf(s_alarm.player, sizeof(s_alarm.player), "%s", settings->topbar_sonos_alarm_player);
    s_alarm.visible = settings->topbar_sonos_alarm_visible && s_alarm.entity[0] && s_alarm.player[0];
    s_alarm.wake = settings->topbar_sonos_alarm_wake;
    return s_alarm.visible;
}

void ui_sonos_alarm_attach(lv_obj_t *chip)
{
    s_alarm.chip = chip;
    s_alarm.chip_status = -1;
    lv_obj_add_event_cb(chip, chip_deleted, LV_EVENT_DELETE, NULL);
    s_alarm.icon = lv_label_create(chip);
    lv_obj_set_style_text_font(s_alarm.icon, APP_FONT_SYMBOL_SMALL, LV_PART_MAIN);
    lv_label_set_text(s_alarm.icon, APP_SYMBOL_ALARM);
    s_alarm.chip_time = lv_label_create(chip);
    lv_obj_set_style_text_font(s_alarm.chip_time, ui_font_role(UI_TEXT_META), LV_PART_MAIN);
    lv_obj_set_hidden(s_alarm.chip_time, true);
    lv_obj_set_hidden(chip, !s_alarm.visible);
}

void ui_sonos_alarm_click(lv_event_t *event)
{
    (void)event;
    open_popup(s_alarm.now < s_alarm.ringing_until);
}

static void confirm_write(void)
{
    if (!s_alarm.waiting) return;
    bool confirmed = s_alarm.available && alarm_values_equal(&s_alarm.alarm, &s_alarm.pending);
    if (!confirmed && s_alarm.connected && lv_tick_elaps(s_alarm.confirm_started) < ALARM_CONFIRM_SECONDS * 1000U) return;
    s_alarm.waiting = false;
    if (confirmed) s_alarm.form_base = s_alarm.alarm;
    if (s_alarm.save) lv_obj_clear_state(s_alarm.save, LV_STATE_DISABLED);
    if (s_alarm.message) lv_label_set_text(s_alarm.message,
        confirmed ? ui_i18n_get("sonos_alarm.saved", "Saved in Sonos") : ui_i18n_get("sonos_alarm.failed", "Sonos did not confirm the change"));
}

void ui_sonos_alarm_tick(time_t now, bool connected)
{
    if (!s_alarm.visible || !s_alarm.chip) return;
    const time_t previous = s_alarm.now;
    s_alarm.now = now;
    if (s_alarm.stop && now >= s_alarm.ringing_until) close_popup(NULL);
    if (!connected) s_alarm.version_known = false;
    s_alarm.connected = connected;
    ha_state_version_t version;
    bool current = connected && ha_model_get_state_versioned(s_alarm.entity, &s_scratch, &version);
    if (current && (!s_alarm.version_known || version.revision != s_alarm.version.revision)) {
        s_alarm.version = version;
        s_alarm.version_known = true;
        s_alarm.available = read_alarm(&s_scratch, &s_alarm.alarm);
        (void)ha_model_get_entity_name(s_alarm.player, s_alarm.room, sizeof(s_alarm.room));
    } else if (!current) {
        s_alarm.available = false;
    }
    /* Fire only when crossing a previously observed deadline. Booting, reconnecting
     * or stepping the clock forward past the grace window does not open a stale popup. */
    if (editable() && s_alarm.alarm.enabled && s_alarm.scheduled > previous && now >= s_alarm.scheduled &&
        now - previous <= ALARM_WAKE_GRACE_SECONDS && s_alarm.shown < s_alarm.scheduled &&
        next_alarm(&s_alarm.alarm, previous) == s_alarm.scheduled) {
        s_alarm.shown = s_alarm.scheduled;
        s_alarm.ringing_until = now + ALARM_VIEW_SECONDS;
        if (s_alarm.wake && !s_alarm.overlay && display_note_alarm_activity()) {
            open_popup(true);
        }
    }
    s_alarm.next = s_alarm.available ? next_alarm(&s_alarm.alarm, now) : 0;
    if (s_alarm.available) {
        s_alarm.last_seen = now;
        s_alarm.last_next = s_alarm.next;
    }
    s_alarm.scheduled = editable() ? s_alarm.next : 0;
    time_t tomorrow_at = s_alarm.next;
    if (s_alarm.next && day_offset(now, s_alarm.next) == 0 && strcmp(s_alarm.alarm.recurrence, "ONCE") != 0) {
        tomorrow_at = next_alarm(&s_alarm.alarm, s_alarm.next);
    }
    const bool tomorrow = day_offset(now, tomorrow_at) == 1;
    const int status = !editable() ? 0 : tomorrow ? 1 : 2;
    if (status != s_alarm.chip_status || (tomorrow && tomorrow_at != s_alarm.chip_date)) {
        s_alarm.chip_status = status;
        s_alarm.chip_date = tomorrow_at;
        lv_obj_set_hidden(s_alarm.chip_time, status == 2);
        const lv_color_t color = status == 1 ? ui_style_accent(lv_color_hex(APP_UI_COLOR_TOPBAR_TEXT)) :
            lv_color_hex(status == 0 ? APP_UI_COLOR_TOPBAR_MUTED : APP_UI_COLOR_TOPBAR_STATUS_OFF);
        lv_obj_set_style_text_color(s_alarm.icon, color, LV_PART_MAIN);
        lv_obj_set_style_text_color(s_alarm.chip_time, lv_color_hex(APP_UI_COLOR_TOPBAR_TEXT), LV_PART_MAIN);
        if (status == 1) lv_label_set_text_fmt(s_alarm.chip_time, "%02d:%02d", s_alarm.alarm.hour, s_alarm.alarm.minute);
        if (status == 0) lv_label_set_text(s_alarm.chip_time, "?");
    }
    if (s_alarm.stop) {
        s_alarm.player_playing = editable() && now < s_alarm.ringing_until && player_can_stop();
        lv_obj_set_hidden(s_alarm.stop, !s_alarm.player_playing);
    }
    if (!editable() && s_alarm.save) {
        lv_obj_add_state(s_alarm.save, LV_STATE_DISABLED);
        if (!s_alarm.waiting) lv_label_set_text(s_alarm.message, ui_i18n_get("sonos_alarm.unavailable", "Sonos alarm unavailable"));
    } else if (s_alarm.save && !s_alarm.waiting) {
        lv_obj_clear_state(s_alarm.save, LV_STATE_DISABLED);
    }
    confirm_write();
}
