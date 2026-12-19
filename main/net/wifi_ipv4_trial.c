/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
#include "net/wifi_ipv4_trial.h"

#include <stdatomic.h>
#include <stdlib.h>

#include "bsp/display.h"
#include "esp_log.h"
#include "settings/runtime_settings.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "util/log_tags.h"
#include "util/reboot_log_esp.h"

typedef enum {
    TRIAL_OFF,
    TRIAL_OPEN,
    TRIAL_CONFIRMING,
    TRIAL_EXPIRED,
} trial_state_t;

static _Atomic trial_state_t s_state;
static wifi_ipv4_t s_candidate;
static int64_t s_deadline;
static esp_timer_handle_t s_timer;

static void check_deadline(void *arg)
{
    (void)arg;
    if (esp_timer_get_time() < s_deadline) return;

    trial_state_t expected = TRIAL_OPEN;
    if (!atomic_compare_exchange_strong(&s_state, &expected, TRIAL_EXPIRED)) return;

    ESP_LOGW(TAG_WIFI, "Static IPv4 trial expired, restarting with DHCP");
    reboot_log_mark(REBOOT_CAUSE_SETTINGS);
    (void)bsp_display_backlight_off();
    esp_restart();
}

esp_err_t wifi_ipv4_trial_start(const wifi_ipv4_t *config)
{
    const esp_timer_create_args_t args = {
        .callback = check_deadline,
        .name = "ipv4_trial",
        .skip_unhandled_events = true,
    };
    esp_err_t err = esp_timer_create(&args, &s_timer);
    if (err != ESP_OK) return err;

    s_candidate = *config;
    s_deadline = esp_timer_get_time() + WIFI_IPV4_TRIAL_SECONDS * 1000000LL;
    atomic_store(&s_state, TRIAL_OPEN);
    return esp_timer_start_periodic(s_timer, 1000000);
}

const wifi_ipv4_t *wifi_ipv4_trial_candidate(void)
{
    return atomic_load(&s_state) == TRIAL_OFF ? NULL : &s_candidate;
}

esp_err_t wifi_ipv4_trial_confirm(uint32_t local_address)
{
    if (local_address != s_candidate.ip) return ESP_ERR_INVALID_ARG;
    trial_state_t expected = TRIAL_OPEN;
    if (esp_timer_get_time() >= s_deadline ||
        !atomic_compare_exchange_strong(&s_state, &expected, TRIAL_CONFIRMING)) {
        return ESP_ERR_INVALID_STATE;
    }

    /* Confirmation and regular settings writes run on the HTTP task. The timer never writes settings. */
    runtime_settings_t *settings = calloc(1, sizeof(*settings));
    esp_err_t err = settings != NULL ? runtime_settings_load(settings) : ESP_ERR_NO_MEM;
    if (err == ESP_OK) {
        settings->wifi_ipv4 = s_candidate;
        err = runtime_settings_save(settings);
    }
    free(settings);
    atomic_store(&s_state, err == ESP_OK ? TRIAL_OFF : TRIAL_OPEN);
    if (err == ESP_OK) (void)esp_timer_stop(s_timer);
    return err;
}
