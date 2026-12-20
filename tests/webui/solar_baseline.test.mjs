// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
import test from "node:test";
import assert from "node:assert/strict";
import { loadEditor } from "./load_editor.mjs";

function setup() {
  const editor = loadEditor();
  editor.run(`editor.appScreenW = 720; editor.appScreenH = 720; editor.appText = { adaptive: true };
    editor.entities = [{ id: "sensor.wh", unit: "Wh" }];
    for (const [id, value] of [["sensor.rest", "5"], ["sensor.today", "30"], ["sensor.tomorrow", "10"], ["sensor.wh", "25000"]]) {
      editor.states.set(id, value);
    }
    globalThis.solar = (extra) => Object.assign({ id: "s", type: "solar_forecast", title: "Solar", rect: { x: 0, y: 0, w: 420, h: 300 },
      entity_id: "sensor.rest", forecast_today_entity_id: "sensor.today", forecast_tomorrow_entity_id: "sensor.tomorrow",
      solar_forecast_bar_orientation: "vertical" }, extra);`);
  return editor;
}

test("the baseline is off without a value and leaves the preview as it was", () => {
  const { run } = setup();
  const off = run("solarPreviewMarkup(solar({}))");
  assert.equal(run("solarPreviewMarkup(solar({ solar_forecast_baseline_kwh: 0 }))"), off);
  assert.doesNotMatch(off, /solar-preview-(base|above|track)/);
});

test("days above the baseline are marked and the scale covers the baseline", () => {
  const { run } = setup();
  const markup = run("solarPreviewMarkup(solar({ solar_forecast_baseline_kwh: 15 }))");
  assert.equal([...markup.matchAll(/class="solar-preview-above">/g)].length, 1); // today 30, tomorrow 10
  assert.match(markup, /solar-preview-base" style="bottom:50%"/);
  assert.match(markup, /Baseline 15 kWh/);
  assert.match(run("solarPreviewMarkup(solar({ solar_forecast_baseline_kwh: 60 }))"), /bottom:100%/);
  assert.match(run("solarPreviewMarkup(solar({ solar_forecast_baseline_kwh: 15, solar_forecast_bar_orientation: 'horizontal' }))"),
    /solar-preview-base" style="left:50%"/);
});

test("a fixed bar maximum below the baseline hides the line, not the label or the marks", () => {
  const { run } = setup();
  const markup = run("solarPreviewMarkup(solar({ solar_forecast_baseline_kwh: 17.5, solar_forecast_bar_max_kwh: 12 }))");
  assert.doesNotMatch(markup, /solar-preview-base"/);
  assert.match(markup, /Baseline 17,5 kWh/);
  assert.match(markup, /solar-preview-above/);
});

test("forecasts in Wh are compared in kWh", () => {
  const { run } = setup();
  const rows = run("solarPreviewRows(solar({ forecast_today_entity_id: 'sensor.wh', forecast_tomorrow_entity_id: '', solar_forecast_baseline_kwh: 20 }))");
  assert.equal(rows[1].above, true);
  assert.equal(rows[1].line, 80);
});

test("the label gives way to the name in a narrow header", () => {
  const { run } = setup();
  const narrow = run("solarPreviewMarkup(solar({ title: 'A rather long solar forecast name', solar_forecast_baseline_kwh: 15, rect: { x: 0, y: 0, w: 260, h: 220 } }))");
  assert.doesNotMatch(narrow, /Baseline 15 kWh/);
  assert.match(narrow, /solar-preview-base"/);
});

test("the value survives normalization; zero and nonsense remove it", () => {
  const { run } = setup();
  const normalized = (value) => run(`(() => { const layout = { pages: [{ id: "p", widgets: [solar({ solar_forecast_baseline_kwh: ${value} })] }] };
    normalizeLayoutWidgets(layout); return layout.pages[0].widgets[0].solar_forecast_baseline_kwh; })()`);
  assert.equal(normalized(17.5), 17.5);
  assert.equal(normalized(0), undefined);
  assert.equal(normalized(-3), undefined);
});
