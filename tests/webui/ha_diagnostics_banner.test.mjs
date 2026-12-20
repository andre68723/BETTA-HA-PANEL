// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Copyright (c) 2026 andre68723 -- added in the BETTA-HA-PANEL fork
import test from "node:test";
import assert from "node:assert/strict";
import { loadEditor } from "./load_editor.mjs";

function setup(stored = {}) {
  const { run } = loadEditor();
  run(`
    function node() { return { textContent: '', hidden: true, children: [], innerHTML: '',
      setAttribute() {}, appendChild(child) { this.children.push(child); } }; }
    for (const key of ['haDiagnosticsBanner', 'haDiagnosticsTitle', 'haDiagnosticsHint',
      'haDiagnosticsList', 'haDiagnosticsDismiss']) el[key] = node();
    document.createElement = node;
    globalThis.stored = ${JSON.stringify(stored)};
    storageGet = key => stored[key] ?? null;
    storageSet = (key, value) => { stored[key] = value; };
    globalThis.missing = ['sensor.meter_in', 'sensor.meter_out'];
    apiGet = async () => ({ missing_entities: missing, missing_total: missing.length });
    bindHaDiagnosticsBanner();
  `);
  return run;
}

test("dismissing the missing-entity banner hides it across reloads until the set changes", async () => {
  const run = setup();
  await run("loadHaDiagnostics()");
  assert.equal(run("el.haDiagnosticsBanner.hidden"), false);
  run("el.haDiagnosticsDismiss.onclick()");
  assert.equal(run("el.haDiagnosticsBanner.hidden"), true);
  await run("loadHaDiagnostics()");
  assert.equal(run("el.haDiagnosticsBanner.hidden"), true);

  const reloaded = setup(run("stored"));
  await reloaded("loadHaDiagnostics()");
  assert.equal(reloaded("el.haDiagnosticsBanner.hidden"), true);
  reloaded("missing.push('sensor.other')");
  await reloaded("loadHaDiagnostics()");
  assert.equal(reloaded("el.haDiagnosticsBanner.hidden"), false);
});

test("missing entity rows name every affected page and widget, including house rooms", async () => {
  const run = setup();
  run(`
    missing = ['button.printer_pause', 'sensor.meter_in', 'sensor.unmapped'];
    editor.layout = { pages: [
      { id: 'devices', title: 'Geräte', widgets: [
        { id: 'printer', title: 'a1', type: 'bambu_printer', pause_entity_id: missing[0] },
        { id: 'meter', title: '', entity_id: missing[1], sensor_entities: [missing[1]] },
      ] },
      { id: 'house', title: 'Haus', type: 'house_dashboard', house: {
        rooms: [{name:'Küche', room_entities: [missing[1]]}]
      } },
    ] };
  `);
  await run("loadHaDiagnostics()");
  const lines = run("el.haDiagnosticsList.children.map(row => row.children.map(line => line.textContent))");
  assert.deepEqual(JSON.parse(JSON.stringify(lines)), [
    ["button.printer_pause", "Geräte → a1"],
    ["sensor.meter_in", "Geräte → meter", "Haus → Küche"],
    ["sensor.unmapped"],
  ]);
});
