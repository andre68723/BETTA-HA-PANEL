// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
import test from "node:test";
import assert from "node:assert/strict";
import { loadEditor } from "./load_editor.mjs";

test("the setup page takes the country from the browser's language region, else DE", () => {
  const { run } = loadEditor();
  const country = (languages) => run(`navigator.languages = ${JSON.stringify(languages)}; browserCountryCode()`);
  assert.equal(country(["de-AT", "en-US"]), "AT");
  assert.equal(country(["de", "en-GB"]), "GB");
  assert.equal(country(["zh-Hans-CN"]), "CN");
  assert.equal(country(["de"]), "DE");
  assert.equal(country(["es-419"]), "DE");
  assert.equal(country(["en-ZA"]), "DE"); // the radio has no table for it
});

test("a configured panel keeps its saved country, a new one gets the browser's", () => {
  const { run } = loadEditor();
  run(`navigator.languages = ["de-CH"]; el.provWifiCountryCode = { value: "" };
    setProvisioningVisible = () => {}; renderWifiScanResults = () => {}; setWifiScanInfo = () => {}; setProvisioningInfo = () => {};`);
  const shown = (wifi) => run(`showProvisioningStage("wifi", { wifi: ${JSON.stringify(wifi)} }); el.provWifiCountryCode.value`);
  assert.equal(shown({ configured: false, country_code: "DE" }), "CH");
  assert.equal(shown({ configured: true, country_code: "US" }), "US");
});

test("the setup AP opens Wi-Fi provisioning even with saved Wi-Fi and Home Assistant credentials", () => {
  const { run } = loadEditor();
  run(`editor.settings = { wifi: { configured: true, setup_ap_active: true }, ha: { configured: true } }`);
  assert.equal(run("provisioningStageForSettings(editor.settings)"), "wifi");
  assert.equal(run("editor.settings.wifi.setup_ap_active = false; provisioningStageForSettings(editor.settings)"), null);
});
