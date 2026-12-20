/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 */
const STATIC_IPV4_KEYS = ["ip", "netmask", "gateway", "dns"];

function parseIpv4Address(text) {
  const parts = text.split(".");
  if (parts.length !== 4 || parts.some((part) => !/^(?:0|[1-9][0-9]{0,2})$/.test(part) || Number(part) > 255)) {
    return null;
  }
  return parts.reduce((address, part) => address * 256 + Number(part), 0);
}

function validStaticIpv4(config) {
  const [ip, netmask, gateway, dns] = STATIC_IPV4_KEYS.map((key) => parseIpv4Address(config[key]));
  const unicast = (address) => {
    const first = address >>> 24;
    return first > 0 && first !== 127 && first < 224;
  };
  if (netmask === null || netmask === 0 || !unicast(ip) || !unicast(gateway) || !unicast(dns)) return false;
  const hostMask = ~netmask >>> 0;
  if (hostMask < 3 || (hostMask & (hostMask + 1)) !== 0) return false;
  const sameSubnet = (address) => ((ip ^ address) & netmask) === 0;
  const isHost = (address) => (address & hostMask) !== 0 && (address & hostMask) !== hostMask;
  return ip !== gateway && sameSubnet(gateway) && isHost(ip) && isHost(gateway) &&
    (!sameSubnet(dns) || isHost(dns));
}

function staticIpv4Controls(id) {
  const form = document.getElementById(id);
  if (!form) return null;
  const enabled = form.querySelector("[data-static-ipv4-enabled]");
  const fields = form.querySelector("[data-static-ipv4-fields]");
  const inputs = STATIC_IPV4_KEYS.map((key) => fields.querySelector(`[name="${key}"]`));
  return { form, enabled, fields, inputs };
}

function updateStaticIpv4Fields({ enabled, fields, inputs, form }) {
  fields.classList.toggle("hidden", !enabled.checked);
  for (const input of inputs) input.disabled = !enabled.checked;
  const ip = inputs[0].value.trim();
  form.querySelector("[data-static-ipv4-address]").textContent = enabled.checked && parseIpv4Address(ip) !== null
    ? t("wifi.ipv4.address", { url: `http://${ip}` })
    : "";
}

function renderStaticIpv4Form(id, config) {
  const controls = staticIpv4Controls(id);
  if (!controls) return;
  for (const node of controls.form.querySelectorAll("[data-i18n]")) {
    node.textContent = t(node.dataset.i18n);
  }
  controls.enabled.checked = Boolean(config?.ip);
  controls.inputs.forEach((input) => { input.value = config?.[input.name] || ""; });
  controls.form.oninput = () => updateStaticIpv4Fields(controls);
  updateStaticIpv4Fields(controls);
}

function readStaticIpv4Form(id) {
  const controls = staticIpv4Controls(id);
  if (!controls?.enabled.checked) return null;
  const config = Object.fromEntries(controls.inputs.map((input) => [input.name, input.value.trim()]));
  return validStaticIpv4(config) ? config : undefined;
}

function staticIpv4SaveFields() {
  const controls = staticIpv4Controls("settingsStaticIpv4");
  return controls ? [controls.enabled, ...controls.inputs] : [];
}

function staticIpv4RebootMessage(address) {
  return t("wifi.ipv4.reboot", { url: `http://${address}` });
}

function showStaticIpv4Trial(wifi) {
  const page = document.getElementById("staticIpv4TrialPage");
  const button = document.getElementById("staticIpv4ConfirmBtn");
  const info = document.getElementById("staticIpv4TrialInfo");
  const address = wifi.static_ipv4.ip;
  document.getElementById("staticIpv4TrialTitle").textContent = t("wifi.ipv4.trial_title");
  info.textContent = window.location.hostname === address
    ? t("wifi.ipv4.trial_info", { ip: address })
    : t("wifi.ipv4.trial_open", { url: `http://${address}` });
  button.textContent = t("wifi.ipv4.confirm");
  button.disabled = window.location.hostname !== address;
  button.onclick = async () => {
    button.disabled = true;
    try {
      await putSettings({ confirm_static_ipv4: true });
      window.location.reload();
    } catch (error) {
      info.textContent = t("provision.save_failed", { error: error.message });
      button.disabled = false;
    }
  };
  page.classList.remove("hidden");
  setProvisioningVisible(true);
}
