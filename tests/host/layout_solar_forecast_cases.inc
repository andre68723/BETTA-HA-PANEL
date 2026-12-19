/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * Layout validation cases of the solar forecast widget, included by test_main.c (uses its forecast_rect).
 */
    expect_valid("solar seven days with day 6 and 7", W("\"type\":\"solar_forecast\",\"entity_id\":\"sensor.a\",\"forecast_day_6_entity_id\":\"sensor.d6\",\"forecast_day_7_entity_id\":\"sensor.d7\",\"forecast_days\":7,%s", forecast_rect));
    expect_invalid("solar day 7 needs a sensor", W("\"type\":\"solar_forecast\",\"entity_id\":\"sensor.a\",\"forecast_day_7_entity_id\":\"light.d7\",%s", forecast_rect), "forecast_day_7_entity_id");
    expect_valid("solar baseline", W("\"type\":\"solar_forecast\",\"entity_id\":\"sensor.a\",\"solar_forecast_baseline_kwh\":17.5,%s", forecast_rect));
    expect_valid("solar baseline off", W("\"type\":\"solar_forecast\",\"entity_id\":\"sensor.a\",\"solar_forecast_baseline_kwh\":0,%s", forecast_rect));
    expect_invalid("negative solar baseline", W("\"type\":\"solar_forecast\",\"entity_id\":\"sensor.a\",\"solar_forecast_baseline_kwh\":-1,%s", forecast_rect), "solar_forecast_baseline_kwh");
    expect_invalid("string solar baseline", W("\"type\":\"solar_forecast\",\"entity_id\":\"sensor.a\",\"solar_forecast_baseline_kwh\":\"15\",%s", forecast_rect), "solar_forecast_baseline_kwh");
