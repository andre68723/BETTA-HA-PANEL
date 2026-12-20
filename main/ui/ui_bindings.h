/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 Cpt_Kirk
 * Modified 2026 by andre68723 in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"

typedef enum {
    UI_BINDINGS_MEDIA_ACTION_PLAY_PAUSE = 0,
    UI_BINDINGS_MEDIA_ACTION_STOP,
    UI_BINDINGS_MEDIA_ACTION_NEXT,
    UI_BINDINGS_MEDIA_ACTION_PREVIOUS,
    UI_BINDINGS_MEDIA_ACTION_PLAY,
    UI_BINDINGS_MEDIA_ACTION_PAUSE,
} ui_bindings_media_action_t;

esp_err_t ui_bindings_toggle_entity(const char *entity_id);
esp_err_t ui_bindings_set_entity_power(const char *entity_id, bool on);
esp_err_t ui_bindings_set_slider_value(const char *entity_id, int value);
esp_err_t ui_bindings_set_climate_target_c(const char *entity_id, float celsius);
esp_err_t ui_bindings_set_light_color_temp_kelvin(const char *entity_id, int kelvin);
esp_err_t ui_bindings_set_light_rgb_color(const char *entity_id, uint8_t r, uint8_t g, uint8_t b);
esp_err_t ui_bindings_media_player_action(const char *entity_id, ui_bindings_media_action_t action);
/* media_player.shuffle_set / repeat_set; repeat_mode is "off", "all" or "one". */
esp_err_t ui_bindings_media_player_set_shuffle(const char *entity_id, bool shuffle);
esp_err_t ui_bindings_media_player_set_repeat(const char *entity_id, const char *repeat_mode);
esp_err_t ui_bindings_media_player_play_favorite(const char *entity_id, const char *favorite_item_id);
