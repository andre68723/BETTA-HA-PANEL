/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 Cpt_Kirk
 * Modified 2026 by andre68723 in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#pragma once

#include "esp_err.h"

esp_err_t ui_i18n_init(const char *language_code);
void ui_i18n_reset(void);
const char *ui_i18n_get(const char *key, const char *fallback);
const char *ui_i18n_get_language(void);
const char *ui_i18n_media_state(const char *state);
