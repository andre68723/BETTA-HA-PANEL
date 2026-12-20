// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
import test from "node:test";
import assert from "node:assert/strict";
import { loadEditor } from "./load_editor.mjs";

const config = { ip: "192.168.10.32", netmask: "255.255.255.0", gateway: "192.168.10.1", dns: "1.1.1.1" };

test("static IPv4 requires canonical IPv4 addresses and valid hosts on a contiguous subnet", () => {
  const valid = loadEditor().fn("validStaticIpv4");
  assert.equal(valid(config), true);
  assert.equal(valid({ ip: "10.0.0.2", netmask: "255.255.255.252", gateway: "10.0.0.1", dns: "10.0.0.1" }), true);
  for (const change of [
    { ip: "192.168.10.032" }, { ip: "192.168.10.256" }, { ip: "192.168.10.0" },
    { ip: "127.0.0.2", gateway: "127.0.0.1" }, { ip: "192.168.10.32\n" }, { ip: "" },
    { gateway: config.ip }, { gateway: "192.168.11.1" }, { gateway: "192.168.10.255" },
    { netmask: "255.255.250.0" }, { netmask: "255.255.255.254" }, { netmask: "0.0.0.0" },
    { dns: "" }, { dns: "239.1.2.3" }, { dns: "192.168.10.255" },
  ]) assert.equal(valid({ ...config, ...change }), false, JSON.stringify(change));
});

test("setup saves static IPv4 and reloads it, retains inputs while toggling, and sends null for DHCP", async () => {
  const { run } = loadEditor();
  run(`
    el.provWifiSsid = { value: "my-network" };
    el.provWifiCountryCode = { value: "DE" };
    const made = [];
    let message;
    setProvisioningInfo = (stage, text) => { message = text; };
    putSettings = async (payload) => {
      made.push(payload);
      return { confirm_ipv4_at: payload.wifi.static_ipv4?.ip };
    };
    const enabled = { checked: false };
    const inputs = STATIC_IPV4_KEYS.map((name) => ({ name, value: "" }));
    const addressHint = {};
    const form = {
      querySelector: () => addressHint,
      querySelectorAll: () => [],
    };
    const fields = { classList: { toggle() {} } };
    staticIpv4Controls = () => ({ form, enabled, inputs, fields });
    renderStaticIpv4Form("provisioningStaticIpv4", ${JSON.stringify(config)});
  `);
  assert.equal(run("enabled.checked"), true);
  assert.match(run("addressHint.textContent"), /http:\/\/192\.168\.10\.32/);
  await run("saveWifiProvisioning()");
  assert.deepEqual(JSON.parse(run("JSON.stringify(made[0].wifi.static_ipv4)")), config);
  assert.match(run("message"), /http:\/\/192\.168\.10\.32/);

  await run("enabled.checked = false; form.oninput(); saveWifiProvisioning()");
  assert.equal(run("made[1].wifi.static_ipv4"), null);
  assert.equal(run("inputs.every(input => input.disabled)"), true);

  await run("enabled.checked = true; form.oninput(); saveWifiProvisioning()");
  assert.deepEqual(JSON.parse(run("JSON.stringify(made[2].wifi.static_ipv4)")), config);
  await run('inputs[2].value = "192.168.99.1"; saveWifiProvisioning()');
  assert.equal(run("made.length"), 3);
});

test("confirmation requires the new browser address and sends a dedicated save", async () => {
  const { run } = loadEditor();
  run(`
    const trialNodes = {};
    document.getElementById = (id) => (trialNodes[id] ??= { classList: { remove() {} } });
    const requests = [];
    putSettings = async (payload) => { requests.push(payload); };
    let reloads = 0;
    window.location = { hostname: "betta-panel.local", reload() { reloads++; } };
    const trialConfig = { static_ipv4: ${JSON.stringify(config)} };
    showStaticIpv4Trial(trialConfig);
  `);
  assert.equal(run("trialNodes.staticIpv4ConfirmBtn.disabled"), true);
  await run(`
    window.location.hostname = trialConfig.static_ipv4.ip;
    showStaticIpv4Trial(trialConfig);
    trialNodes.staticIpv4ConfirmBtn.onclick();
  `);
  assert.equal(run("JSON.stringify(requests)"), '[{"confirm_static_ipv4":true}]');
  assert.equal(run("reloads"), 1);
});
