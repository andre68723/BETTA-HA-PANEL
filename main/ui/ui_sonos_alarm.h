/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#pragma once

#include <time.h>

#include "lvgl.h"
#include "settings/runtime_settings.h"

bool ui_sonos_alarm_configure(const runtime_settings_t *settings);
void ui_sonos_alarm_attach(lv_obj_t *chip);
void ui_sonos_alarm_click(lv_event_t *event);
void ui_sonos_alarm_tick(time_t now, bool connected);
