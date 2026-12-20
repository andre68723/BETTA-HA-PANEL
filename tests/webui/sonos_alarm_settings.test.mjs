// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Copyright (c) 2026 andre68723 -- added in the BETTA-HA-PANEL fork
import test from "node:test";
import assert from "node:assert/strict";
import { loadEditor } from "./load_editor.mjs";

test("Sonos discovery works with an empty state cache and matches the player by device", async () => {
  const { run } = loadEditor();
  run(`
    document.querySelectorAll = () => [];
    document.createElement = () => ({});
    for (const field of ['Visible', 'Fields', 'Entity', 'Player', 'PlayerChoice', 'PlayerInfo', 'Search', 'Status']) {
      el['settingsSonosAlarm' + field] = { value: '', replaceChildren(...options) { this.options = options; } };
    }
    el.settingsSonosAlarmVisible.checked = true;
    globalThis.requestPath = null;
    apiGet = async (path) => {
      requestPath = path;
      return { domain: 'sonos_alarm', status: 'ready', items: [
        {id:'switch.bedroom_alarm', name:'Morning', device_id:'room-a'},
        {id:'media_player.bedroom', name:'Bedroom', device_id:'room-a'},
        {id:'media_player.kitchen', name:'Kitchen', device_id:'room-b'}
      ]};
    };
  `);
  await run("discoverSonosAlarmOptions()");
  assert.match(run("requestPath"), /domain=sonos_alarm&refresh=1/);
  assert.equal(run("el.settingsSonosAlarmEntity.options[1].value"), "switch.bedroom_alarm");
  run('refreshSonosAlarmOptions("switch.bedroom_alarm", "media_player.kitchen")');
  assert.equal(run("el.settingsSonosAlarmPlayer.value"), "media_player.bedroom");
  assert.equal(run("el.settingsSonosAlarmPlayer.options.length"), 2);
  assert.equal(run("el.settingsSonosAlarmPlayerChoice.hidden"), true);
  assert.equal(run("el.settingsSonosAlarmPlayerInfo.hidden"), false);
  assert.match(run("el.settingsSonosAlarmPlayerInfo.textContent"), /Bedroom/);
  run(`
    sonosAlarmDiscovery.items.push({id:'media_player.bedroom_second', name:'Second', device_id:'room-a'});
    refreshSonosAlarmOptions("switch.bedroom_alarm", "");
  `);
  assert.equal(run("el.settingsSonosAlarmPlayerChoice.hidden"), false);
  assert.equal(run("el.settingsSonosAlarmPlayerInfo.hidden"), true);
  assert.equal(run("el.settingsSonosAlarmPlayer.options.length"), 3);
});
