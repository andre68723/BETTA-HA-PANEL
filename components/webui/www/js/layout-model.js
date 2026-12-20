/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 Cpt_Kirk
 * Modified 2026 by andre68723 in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
 *
 * Layout model: pages, entity domains and suggestions, loading layout and entities
 *
 * Part of the web editor: classic scripts loaded in the order of index.html, sharing one global scope
 * (see docs/editor-source.md).
 */
function defaultLayout() {
  return {
    version: 1,
    pages: [
      {
        id: "living",
        title: t("layout.default_page.title"),
        widgets: [],
      },
    ],
  };
}

function defaultEnergyConfig() {
  return ENERGY_ENTITY_KEYS.reduce((config, key) => {
    config[key] = "";
    return config;
  }, { source: ENERGY_SOURCE_HA });
}

function isEnergyPage(page) {
  return page?.type === ENERGY_PAGE_TYPE;
}

const HOUSE_PAGE_TYPE = "house_dashboard";
function isHousePage(page) {
  return page?.type === HOUSE_PAGE_TYPE;
}
// Energy and house pages hold no tiles of their own.
function isFixedPage(page) {
  return isEnergyPage(page) || isHousePage(page);
}

function energyPageUsesHaSource(page) {
  if (!isEnergyPage(page)) return false;
  const source = typeof page.energy?.source === "string" ? page.energy.source.trim() : "";
  return source !== ENERGY_SOURCE_MANUAL;
}

function layoutHasHaEnergyPage() {
  return (editor.layout?.pages || []).some((page) => energyPageUsesHaSource(page));
}

function normalizeEnergyConfig(page) {
  if (!page || !isEnergyPage(page)) return;
  if (!page.energy || typeof page.energy !== "object" || Array.isArray(page.energy)) {
    page.energy = defaultEnergyConfig();
  }
  const source = typeof page.energy.source === "string" ? page.energy.source.trim() : "";
  const hasManualSensors = ENERGY_ENTITY_KEYS.some((key) => typeof page.energy[key] === "string" && page.energy[key].trim());
  page.energy.source = ENERGY_SOURCES.has(source) ? source : (hasManualSensors ? ENERGY_SOURCE_MANUAL : ENERGY_SOURCE_HA);
  for (const key of ENERGY_ENTITY_KEYS) {
    page.energy[key] = typeof page.energy[key] === "string" ? page.energy[key].trim() : "";
  }
  if (page.energy.details !== ENERGY_DETAILS_SIDE) delete page.energy.details; // the popup is the default and stays unsaved
  page.widgets = [];
}

function getEnergyInputs() {
  return {
    home_power_entity_id: el.energyHomePower,
    solar_power_entity_id: el.energySolarPower,
    grid_power_entity_id: el.energyGridPower,
    grid_import_power_entity_id: el.energyGridImport,
    grid_export_power_entity_id: el.energyGridExport,
    battery_power_entity_id: el.energyBatteryPower,
    battery_charge_power_entity_id: el.energyBatteryCharge,
    battery_discharge_power_entity_id: el.energyBatteryDischarge,
    battery_soc_entity_id: el.energyBatterySoc,
    gas_entity_id: el.energyGas,
    water_entity_id: el.energyWater,
  };
}

function clamp(value, min, max) {
  return Math.min(max, Math.max(min, value));
}

function snap(value) {
  return Math.round(value / GRID) * GRID;
}

function selectedPage() {
  if (!editor.layout) return null;
  return editor.layout.pages.find((p) => p.id === editor.selectedPageId) || null;
}

function selectedWidget() {
  const page = selectedPage();
  if (!page) return null;
  if (!Array.isArray(page.widgets)) return null;
  return page.widgets.find((w) => w.id === editor.selectedWidgetId) || null;
}

function inspectorWidgetType() {
  return selectedWidget()?.type || el.fType?.value || "sensor";
}

// The device-class rule set: a binary tile in the door look uses the door / window contact rules.
function inspectorRuleType() {
  const widget = selectedWidget();
  if (widget && widget.type === "binary_tile" && widget.display_mode === "door") return "contact_tile";
  return inspectorWidgetType();
}

function inspectorSliderEntityDomain() {
  if (el.fSliderEntityDomain) {
    return normalizeSliderEntityDomain(el.fSliderEntityDomain.value);
  }
  return normalizeSliderEntityDomain(selectedWidget()?.slider_entity_domain);
}

function inspectorButtonMode() {
  if (el.fButtonMode) {
    return normalizeButtonMode(el.fButtonMode.value);
  }
  return normalizeButtonMode(selectedWidget()?.button_mode);
}

function allowedEntityDomainsForWidgetType(
  type,
  sliderDomain = DEFAULT_SLIDER_ENTITY_DOMAIN,
  buttonMode = DEFAULT_BUTTON_MODE,
) {
  if (type === "wallbox_evcc") return ["select"];
  if (type === "empty_tile") return [];
  if (type === "sensor") return ["sensor", "binary_sensor"];
  if (type === "air_quality_tile") return ["sensor"];
  if (type === "graph" || type === "gauge" || type === "solar_forecast" || type === "energy_price_forecast" || type === "parqet_portfolio" || type === "stock_quotes" || type === "car_widget" || type === "bambu_printer" || type === "energy_timeline") return ["sensor"];
  if (type === "button") {
    const normalizedMode = normalizeButtonMode(buttonMode);
    return buttonModeRequiresMediaPlayer(normalizedMode) ? ["media_player"] : ["switch", "media_player"];
  }
  if (type === "light_tile") return ["light"];
  if (type === "heating_tile") return ["climate"];
  if (type === "weather_tile") return ["weather"];
  if (type === "todo_list") return ["todo"];
  if (type === "media_player" || type === "sonos_favorites") return ["media_player"];
  if (type === "vacuum_tile" || type === "roborock_tile") return ["vacuum"];
  if (type === "cover_tile") return ["cover"];
  if (type === "climate_tile") return ["climate"];
  if (type === "room_tile") return ["sensor", "climate"]; /* the anchor: a temperature sensor or climate entity */
  if (type === "scene_tile") return ["scene", "script", "button", "input_button", "lock"];
  if (type === "select_tile") return ["select", "input_select"];
  if (type === "datetime_tile") return ["input_datetime", "time", "date", "datetime"];
  if (type === "lock_tile") return ["lock"];
  if (type === "alarm_tile") return ["alarm_control_panel"];
  if (type === "binary_tile") return ["binary_sensor", "event"];
  if (type === "contact_tile") return ["binary_sensor"];
  if (type === "camera_tile") return ["camera", "image"];
  if (type === "fan_tile") return ["fan"];
  if (type === "slider") {
    const normalized = normalizeSliderEntityDomain(sliderDomain);
    if (normalized === "auto") {
      return ["light", "media_player", "cover"];
    }
    return [normalized];
  }
  return [];
}

function expectedDomainForWidgetType(
  type,
  sliderDomain = DEFAULT_SLIDER_ENTITY_DOMAIN,
  buttonMode = DEFAULT_BUTTON_MODE,
) {
  const domains = allowedEntityDomainsForWidgetType(type, sliderDomain, buttonMode);
  return domains.length === 1 ? domains[0] : "";
}

function secondaryEntityConfigForWidgetType(type) {
  if (type === "weather_tile") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.secondary_entity_weather_report",
      labelFallback: "Weather report sensor (optional)",
      invalidStatusKey: "layout.status.secondary_sensor_required",
    };
  }
  if (type === "heating_tile") {
    return {
      enabled: true,
      domain: "sensor",
      optional: false,
      labelKey: "layout.inspector.secondary_entity",
      labelFallback: "Actual entity (sensor)",
      invalidStatusKey: "layout.status.secondary_sensor_required",
    };
  }
  if (type === "vacuum_tile") {
    return {
      enabled: true,
      domain: "image",
      optional: true,
      labelKey: "layout.inspector.secondary_entity_vacuum",
      labelFallback: "Map entity (image, optional)",
      invalidStatusKey: "layout.status.secondary_image_required",
    };
  }
  if (type === "sonos_favorites") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.secondary_entity_sonos_favorites",
      labelFallback: "Favorites sensor (sensor)",
      invalidStatusKey: "layout.status.secondary_sensor_required",
    };
  }
  if (type === "car_widget") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.secondary_entity_car",
      labelFallback: "Charging power entity (sensor, optional)",
      invalidStatusKey: "layout.status.secondary_sensor_required",
    };
  }
  if (type === "energy_timeline") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.secondary_entity_energy_timeline",
      labelFallback: "Grid export energy counter (kWh, optional)",
      invalidStatusKey: "layout.status.secondary_sensor_required",
    };
  }
  if (type === "parqet_portfolio") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.secondary_entity_parqet_portfolio",
      labelFallback: "Unrealised gain sensor (optional)",
      invalidStatusKey: "layout.status.secondary_sensor_required",
    };
  }
  if (type === "energy_price_forecast") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.secondary_entity_energy_price_forecast",
      labelFallback: "Average sensor (EUR/kWh, optional)",
      invalidStatusKey: "layout.status.secondary_sensor_required",
    };
  }
  if (type === "gauge") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.secondary_entity_gauge",
      labelFallback: "Extra info 1 (sensor, optional, radial style only)",
      invalidStatusKey: "layout.status.secondary_sensor_required",
    };
  }
  return {
    enabled: false,
    domain: "",
    optional: true,
    labelKey: "layout.inspector.secondary_entity",
    labelFallback: "Actual entity (sensor)",
    invalidStatusKey: "layout.status.secondary_sensor_required",
  };
}

function tertiaryEntityConfigForWidgetType(type) {
  if (type === "vacuum_tile") {
    // Optional select entity holding the cleaning mode of a vacuum without
    // Roborock services (for example a Matter vacuum).
    return {
      enabled: true,
      domain: "select",
      optional: true,
      labelKey: "layout.inspector.tertiary_entity_vacuum",
      labelFallback: "Cleaning mode entity (select, optional)",
      invalidStatusKey: "layout.status.tertiary_select_required",
    };
  }
  if (type === "car_widget") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.tertiary_entity_car",
      labelFallback: "Range entity (sensor, optional)",
      invalidStatusKey: "layout.status.tertiary_sensor_required",
    };
  }
  if (type === "parqet_portfolio") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.tertiary_entity_parqet_portfolio",
      labelFallback: "XIRR sensor (optional)",
      invalidStatusKey: "layout.status.tertiary_sensor_required",
    };
  }
  if (type === "energy_timeline") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.tertiary_entity_energy_timeline",
      labelFallback: "Solar production energy counter (kWh, optional)",
      invalidStatusKey: "layout.status.tertiary_sensor_required",
    };
  }
  if (type === "gauge") {
    return {
      enabled: true,
      domain: "sensor",
      optional: true,
      labelKey: "layout.inspector.tertiary_entity_gauge",
      labelFallback: "Extra info 2 (sensor, optional, radial style only)",
      invalidStatusKey: "layout.status.tertiary_sensor_required",
    };
  }
  return {
    enabled: false,
    domain: "",
    optional: true,
    labelKey: "layout.inspector.tertiary_entity_car",
    labelFallback: "Range entity (sensor, optional)",
    invalidStatusKey: "layout.status.tertiary_sensor_required",
  };
}

function listEntitiesByDomain(domain) {
  if (!domain) return editor.entities;
  return editor.entities.filter((entity) => typeof entity.id === "string" && entity.id.startsWith(`${domain}.`));
}

// Home Assistant's friendly name for an entity, if the editor has already seen it (from the
// initial bulk entity fetch, or a picker result merged in since -- mergeEntityPickerItemsIntoEntities()).
// Used so a freshly added widget's title defaults to something a person recognizes ("Kueche") instead
// of falling all the way through to the raw entity_id ("light.kuche") or, worse, the widget's own
// internal auto-generated id ("page_1_light_tile_1") -- found while auditing which widget types show
// a name at all: none of them actually default to the HA name, only to whatever the editor put in
// `title` when the widget was created, which used to just be the id.
function entityFriendlyName(entityId) {
  if (!entityId) return "";
  const entity = editor.entities.find((candidate) => candidate?.id === entityId);
  return entity && typeof entity.name === "string" ? entity.name : "";
}

function strictEntitySourceType(type) {
  return type in ENTITY_SEARCH_PRIMARY;
}

function entitySourceMetadata(entity) {
  const registered = editor.entities.find(item => item.id === entity?.id) || {};
  const live = editor.stateMeta.get(entity?.id) || {};
  const identityFlags = ((registered.search_flags || 0) | (entity?.search_flags || 0)) & (8 | 16 | 32 | 128);
  return { ...registered, ...entity, ...live,
    search_flags: identityFlags | (live.search_flags ?? entity?.search_flags ?? registered.search_flags ?? 0),
    supported_features: live.supported_features ?? entity?.supported_features ?? registered.supported_features,
    capabilities: live.capabilities || entity?.capabilities || registered.capabilities,
    has_price_series: live.has_price_series ?? entity?.has_price_series ?? registered.has_price_series,
    has_solar_forecast: live.has_solar_forecast ?? entity?.has_solar_forecast ?? registered.has_solar_forecast,
    unit: live.unit || entity?.unit || registered.unit || "",
    state_class: live.state_class || entity?.state_class || registered.state_class || "",
    device_class: live.device_class || entity?.device_class || registered.device_class || "" };
}

function widgetEntitySourceMatches(entity, type, slot = "primary") {
  if (type === "bambu_printer" && slot !== "primary" && !((entitySourceMetadata(entity).search_flags || 0) & ENTITY_SEARCH_FLAGS.printer)) return false;
  return entitySearchRoleMatches(entity, widgetEntitySearchRole(type, slot));
}

// Missing cached metadata is not proof that a saved source is incompatible. Discovery
// can fill these fields later; eligibility of new search results remains strict.
function entitySourceMetadataKnown(entity, type, slot) {
  if (!entity?.id?.startsWith("sensor.")) return true;
  const meta = entitySourceMetadata(entity), role = widgetEntitySearchRole(type, slot);
  if (role === "counter") return !!meta.unit && (!!meta.state_class || !["Wh", "kWh", "MWh"].includes(meta.unit));
  if (role === "price") return typeof meta.has_price_series === "boolean";
  if (role === "solcast") return typeof meta.has_solar_forecast === "boolean";
  if (role === "monetary") return !!meta.device_class;
  return !!meta.unit;
}

function refreshEntitySourceWarning(widget = selectedWidget()) {
  const warning = el.entitySourceWarning;
  if (!warning) return;
  const invalid = [], pending = [];
  if (["air_quality_tile", "energy_timeline", "energy_price_forecast", "parqet_portfolio"].includes(widget?.type)) {
    const fields = [["entity_id", "primary", "layout.inspector.entity_" + widget.type]];
    if (widget.type === "air_quality_tile") fields.push(...AIR_ROLES.map(([key, , , role]) => [key, `air_${role}`, `air.${role}`]));
    if (widget.type === "parqet_portfolio") fields.push(
      ["secondary_entity_id", "secondary", "layout.inspector.secondary_entity_parqet_portfolio"],
      ["tertiary_entity_id", "tertiary", "layout.inspector.tertiary_entity_parqet_portfolio"],
      ["dividends_entity_id", "parqet_dividends", "layout.inspector.parqet_dividends"],
      ["return_entity_id", "parqet_return", "layout.inspector.parqet_return"]);
    if (widget.type === "energy_timeline") fields.push(
      ["secondary_entity_id", "secondary", "layout.inspector.secondary_entity_energy_timeline"],
      ["tertiary_entity_id", "tertiary", "layout.inspector.tertiary_entity_energy_timeline"],
      ["battery_charge_entity_id", "etl_charge", "layout.inspector.etl_charge"],
      ["battery_discharge_entity_id", "etl_discharge", "layout.inspector.etl_discharge"],
      ["battery_soc_entity_id", "etl_soc", "layout.inspector.etl_soc"],
      ["forecast_today_entity_id", "etl_forecast", "layout.inspector.etl_forecast"]);
    if (widget.type === "energy_price_forecast") fields.push(["secondary_entity_id", "secondary", "layout.inspector.secondary_entity_energy_price_forecast"]);
    for (const [key, slot, label] of fields) {
      if (!widget[key] || widgetEntitySourceMatches({ id: widget[key] }, widget.type, slot)) continue;
      const fieldsToCheck = entitySourceMetadataKnown({ id: widget[key] }, widget.type, slot) ? invalid : pending;
      fieldsToCheck.push(t(label, {}, t("layout.inspector.entity")));
    }
  }
  warning.textContent = invalid.length ? t(invalid.length === 1 ? "entity_source.invalid_summary_one" : "entity_source.invalid_summary_many", { count: invalid.length }) : "";
  warning.classList.toggle("hidden", !invalid.length);
  const helpKey = { air_quality_tile: "air.sources_hint", energy_timeline: "layout.inspector.energy_timeline_hint", energy_price_forecast: "entity_source.price_help",
    parqet_portfolio: "entity_source.parqet_help" }[widget?.type];
  const help = widget?.type === "energy_timeline" ? el.energyTimelineHint : el.entitySourceHint;
  if (el.entitySourceHint) el.entitySourceHint.classList.toggle("hidden", !helpKey || widget?.type === "energy_timeline");
  if (help && helpKey) {
    const texts = [t(helpKey)];
    if (invalid.length) texts.push(t("entity_source.invalid_details", { fields: invalid.join(", ") }));
    if (pending.length) texts.push(t("entity_source.pending_details", { fields: pending.join(", ") }));
    const text = texts.join("\n\n");
    if (help.textContent !== text) help.textContent = text;
  }
}

function entityMatchesWidgetType(
  entity,
  type,
  sliderDomain = DEFAULT_SLIDER_ENTITY_DOMAIN,
  buttonMode = DEFAULT_BUTTON_MODE,
) {
  if (type === "empty_tile") return true;

  const id = typeof entity?.id === "string" ? entity.id : "";
  if (!id) return false;

  const allowedDomains = allowedEntityDomainsForWidgetType(type, sliderDomain, buttonMode);
  if (!allowedDomains.length) return true;
  const matchesDomain = allowedDomains.some((domain) => id.startsWith(`${domain}.`));
  if (!matchesDomain) return false;
  const modelEntity = entity?.capabilities
    ? entity
    : editor.entities.find((candidate) => candidate?.id === id);
  if (type === "slider" && id.startsWith("light.") && modelEntity?.capabilities?.dimming === false) {
    return false;
  }
  return true;
}

function applyEntityClassRule(list, type, slot) {
  return Array.isArray(list) ? list.filter(entity => widgetEntitySourceMatches(entity, type, slot)) : list;
}

function listEntitiesForWidgetType(
  type,
  sliderDomain = DEFAULT_SLIDER_ENTITY_DOMAIN,
  buttonMode = DEFAULT_BUTTON_MODE,
) {
  if (type === "empty_tile") return [];
  return applyEntityClassRule(
    editor.entities.filter((entity) => entityMatchesWidgetType(entity, type, sliderDomain, buttonMode)),
    type,
    "primary",
  );
}

// Default for a second field (for example the actual temperature of a heating tile): the first entity of the
// domain that fits the widget's device class rule.
function pickDefaultSecondaryEntity(type, domain) {
  const list = applyEntityClassRule(listEntitiesByDomain(domain), type, "secondary");
  return list.length > 0 ? list[0].id : "";
}

function pickDefaultEntityForWidgetType(
  type,
  sliderDomain = DEFAULT_SLIDER_ENTITY_DOMAIN,
  buttonMode = DEFAULT_BUTTON_MODE,
) {
  if (type === "empty_tile") return "";
  const matching = listEntitiesForWidgetType(type, sliderDomain, buttonMode);
  if (matching.length > 0) return matching[0].id;
  return "";
}

function uniqueId(prefix, list, accessor = (x) => x.id) {
  let i = 1;
  while (true) {
    const candidate = `${prefix}_${i}`;
    if (!list.some((entry) => accessor(entry) === candidate)) return candidate;
    i += 1;
  }
}

function sanitizeIdPart(value) {
  const normalized = String(value || "")
    .trim()
    .toLowerCase()
    .replace(/[^a-z0-9_]+/g, "_")
    .replace(/^_+|_+$/g, "");
  return normalized || "item";
}

function createWidgetIdForPage(page, type, taken = []) {
  const pagePart = sanitizeIdPart(page?.id || page?.title || "page");
  const typePart = sanitizeIdPart(type || "widget");
  const allWidgets = editor.layout?.pages?.flatMap((p) => (Array.isArray(p.widgets) ? p.widgets : [])) || [];

  let i = 1;
  while (true) {
    const suffix = `_${i}`;
    const candidate = `${`${pagePart}_${typePart}`.slice(0, 31 - suffix.length)}${suffix}`;
    if (!allWidgets.some((widget) => widget?.id === candidate) && !taken.includes(candidate)) {
      return candidate;
    }
    i += 1;
  }
}

async function apiGet(path) {
  const response = await fetch(path, { cache: "no-store" });
  if (!response.ok) throw new Error(`${response.status} ${response.statusText}`);
  return response.json();
}

function setEntityOptionsList(target, entities) {
  target.innerHTML = "";
  const options = entities.filter(entity => typeof entity?.id === "string" && entity.id.length);
  const details = entityPickerDuplicateDetails(options);
  for (const entity of options) {
    const option = document.createElement("option");
    option.value = entity.id;
    const name = entity.name || entity.id;
    const context = details.get(entity.id);
    option.label = context && context !== entity.id
      ? `${name} · ${context}` : `${entity.id} (${name})`;
    target.appendChild(option);
  }
}

function normalizeEntitySearchTerm(value) {
  if (typeof value !== "string") return "";
  const trimmed = value.trim();
  if (!trimmed) return "";
  const wildcardIndex = trimmed.indexOf("*");
  if (wildcardIndex < 0) return trimmed;
  return trimmed.slice(wildcardIndex + 1).trim();
}

function parseEntitySearchInput(rawValue, fallbackDomain = "") {
  const value = typeof rawValue === "string" ? rawValue.trim() : "";
  let domain = typeof fallbackDomain === "string" ? fallbackDomain.trim().toLowerCase() : "";
  let search = value;

  const dotIndex = value.indexOf(".");
  if (dotIndex > 0) {
    const candidateDomain = value.slice(0, dotIndex).trim().toLowerCase();
    if (/^[a-z0-9_]+$/.test(candidateDomain)) {
      domain = candidateDomain;
      search = value.slice(dotIndex + 1);
    }
  }

  search = normalizeEntitySearchTerm(search);
  return { domain, search };
}

function entityContainsSearch(entity, search) {
  if (!search) return true;
  const needle = search.toLowerCase();
  const id = String(entity?.id || "").toLowerCase();
  const name = String(entity?.name || "").toLowerCase();
  return id.includes(needle) || name.includes(needle);
}

function filterLocalEntitySuggestions(source, domain, search, maxItems) {
  const results = [];
  for (const entity of source) {
    if (!entity || typeof entity.id !== "string" || entity.id.length === 0) continue;
    if (domain && !entity.id.startsWith(`${domain}.`)) continue;
    if (!entityContainsSearch(entity, search)) continue;
    results.push(entity);
    if (results.length >= maxItems) break;
  }
  return results;
}

// Cleaning programs of the vacuum's mode select, read from the panel's Home Assistant state: a real drop-down list
// with "keep the last used program" first. The saved value stays selectable even when the list cannot be read yet.
function fillVacuumModeSelect(options, current) {
  const select = el.fVacuumDefaultMode;
  if (!select) return;
  const wanted = current !== undefined ? current : select.value;
  select.replaceChildren();
  const add = (value, text) => {
    const option = document.createElement("option");
    option.value = value;
    option.textContent = text;
    select.appendChild(option);
  };
  add("", t("layout.inspector.vacuum_default_mode_none"));
  const seen = new Set([""]);
  for (const option of options) {
    if (!seen.has(option)) {
      seen.add(option);
      add(option, option);
    }
  }
  if (wanted && !seen.has(wanted)) add(wanted, wanted);
  select.value = wanted || "";
}

let vacuumModeOptionsRequest = 0;
async function loadVacuumModeOptions(entityId) {
  const widget = selectedWidget();
  const select = el.fVacuumDefaultMode;
  if (!select || widget?.type !== "vacuum_tile") return;
  const request = ++vacuumModeOptionsRequest;
  const id = String(entityId || "").trim();
  let options = [];
  if (id.startsWith("select.")) {
    try {
      const data = await apiGet(`/api/state?entity_id=${encodeURIComponent(id)}`);
      const attrs = JSON.parse(data.items?.[0]?.attributes_json || "{}");
      options = Array.isArray(attrs.options) ? attrs.options.map(String) : [];
    } catch (_) { /* keep the empty list */ }
  }
  if (request === vacuumModeOptionsRequest && selectedWidget() === widget &&
      String(widget.tertiary_entity_id || "") === id && el.fTertiaryEntity?.value.trim() === id) {
    fillVacuumModeSelect(options, widget.default_mode || "");
  }
}

async function fetchEntitySuggestions(domain, search, limit) {
  const params = new URLSearchParams();
  if (domain) params.set("domain", domain);
  if (search) params.set("search", search);
  params.set("limit", String(limit));
  const data = await apiGet(`/api/entities?${params.toString()}`);
  return Array.isArray(data.items) ? data.items : [];
}

function primaryEntitySource() {
  const inspectorType = inspectorWidgetType();
  const sliderDomain = inspectorSliderEntityDomain();
  const buttonMode = inspectorButtonMode();
  const typedOptions = listEntitiesForWidgetType(inspectorType, sliderDomain, buttonMode);
  return typedOptions.length > 0 || strictEntitySourceType(inspectorType) ? typedOptions : editor.entities;
}

function defaultPrimaryEntityDomain() {
  return expectedDomainForWidgetType(inspectorWidgetType(), inspectorSliderEntityDomain(), inspectorButtonMode());
}

function entityDomainFromValue(value) {
  const text = String(value || "").trim();
  const dotIndex = text.indexOf(".");
  if (dotIndex <= 0) return "";
  const domain = text.slice(0, dotIndex).trim().toLowerCase();
  return /^[a-z0-9_]+$/.test(domain) ? domain : "";
}

function preferredInspectorPrimaryDomain(input) {
  const allowed = allowedEntityDomainsForWidgetType(inspectorWidgetType(), inspectorSliderEntityDomain(), inspectorButtonMode());
  if (!allowed.length) return "";
  const currentDomain = entityDomainFromValue(input?.value);
  if (currentDomain && allowed.includes(currentDomain)) {
    return currentDomain;
  }
  return expectedDomainForWidgetType(inspectorWidgetType(), inspectorSliderEntityDomain(), inspectorButtonMode()) || allowed[0];
}

// Extra widget bindings use the same search and change event as the primary three fields.
const INSPECTOR_EXTRA_ENTITY_FIELDS = [
  ...AIR_ROLES.map(([, field, domains, role]) => ["air_quality_tile", `air_${role}`, `fAir${field}`, domains, `air_${role}`]),
  ["energy_timeline", "etl_charge", "fEtlCharge", "sensor", "etl_charge"],
  ["energy_timeline", "etl_discharge", "fEtlDischarge", "sensor", "etl_discharge"],
  ["energy_timeline", "etl_soc", "fEtlSoc", "sensor", "etl_soc"],
  ["energy_timeline", "etl_forecast", "fEtlForecast", "sensor", "etl_forecast"],
  ["car_widget", "car_precond", "fCarPrecond", "switch,input_boolean,climate,button,input_button,select", "car_precond"],
  ["car_widget", "car_lock", "fCarLock", "lock,binary_sensor", "car_lock"],
  ["car_widget", "car_temp", "fCarTemp", "sensor", "car_temp"],
  ["vacuum_tile", "vacuum_battery", "fVacuumBattery", "sensor", "vacuum_battery"],
  ["parqet_portfolio", "parqet_dividends", "fParqetDividends", "sensor", "parqet_dividends"],
  ["parqet_portfolio", "parqet_return", "fParqetReturn", "sensor", "parqet_return"],
  ...[2, 3, 4, 5, 6, 7, 8].map(n => ["sensor", `sensor_list_${n}`, `fSensorList${n - 1}`, "sensor,binary_sensor", "sensor_list_choose"]),
  ...[2, 3, 4, 5, 6, 7, 8].map(n => ["stock_quotes", `stock_${n}`, `fStock${n - 1}`, "sensor", "stock_quote_any"]),
  ["bambu_printer", "bambu_camera", "fBambuCamera", "camera", "bambu_camera"],
  ...["Nozzle", "Bed", "Progress", "Remaining", "Stage", "Job", "Pause", "Resume", "Stop"].map(field =>
    ["bambu_printer", `bambu_${field.toLowerCase()}`, `fBambu${field}`,
      ["Pause", "Resume", "Stop"].includes(field) ? "button" : "sensor", `bambu_${field.toLowerCase()}`]),
];

function inspectorEntityPickerTarget(targetKey) {
  const widgetType = inspectorWidgetType();
  const primaryDomains = allowedEntityDomainsForWidgetType(inspectorRuleType(), inspectorSliderEntityDomain(), inspectorButtonMode());
  const secondaryConfig = secondaryEntityConfigForWidgetType(widgetType);
  const tertiaryConfig = tertiaryEntityConfigForWidgetType(widgetType);
  const extraTargets = {};
  for (const [type, slot, field, domains, title] of INSPECTOR_EXTRA_ENTITY_FIELDS) {
    if (type !== widgetType) continue;
    extraTargets[slot] = { input: el[field], domain: domains.includes(",") ? "any" : domains,
      allowedDomains: domains.split(","), titleKey: `layout.inspector.${title}`, titleFallback: "Choose Entity" };
  }
  if (widgetType === "wallbox_evcc") {
    for (const [, field, domains] of [...EVCC_BINDINGS, ...EVCC_SITE_BINDINGS]) {
      extraTargets[`evcc_${field.toLowerCase()}`] = { input: el[`fEvcc${field}`],
        domain: domains.includes(",") ? "any" : domains, allowedDomains: domains.split(","),
        titleKey: `evcc.${field.toLowerCase()}`, titleFallback: "Choose Entity" };
    }
  }
  if (widgetType === "room_tile") {
    const extras = roomEntitiesFromInspector();
    extraTargets.room_entities = { input: el.fRoomEntities, domain: "any", append: true,
      allowedDomains: ["sensor", "binary_sensor", "light", "cover", "fan", "climate", "media_player", "lock", "switch", "vacuum"],
      excludedEntityIds: [el.fEntity?.value, ...extras],
      titleKey: "layout.inspector.room_entities", titleFallback: "Room entities" };
    if (extras.length >= 7) delete extraTargets.room_entities;
    const mode = el.fRoomExtraMode?.value;
    extraTargets.room_extra = { input: el.fRoomExtraEntity, domain: ROOM_EXTRA_DOMAINS[mode],
      allowedEntityIds: roomExtraCandidates(mode, el.fEntity?.value || "", extras),
      titleKey: "layout.inspector.room_extra_entity", titleFallback: "Entity" };
  }
  const targets = {
    ...extraTargets,
    primary: {
      input: el.fEntity,
      domain: primaryDomains.length > 1 ? "any" : preferredInspectorPrimaryDomain(el.fEntity),
      allowedDomains: primaryDomains,
      // The title of the widget type's own picker ("Choose light") when there is one.
      titleKey: ENTITY_PICKER_CONFIGS[widgetType]?.titleKey || "layout.inspector.entity",
      titleFallback: ENTITY_PICKER_CONFIGS[widgetType]?.titleFallback || "Choose Entity",
    },
    secondary: {
      input: el.fSecondaryEntity,
      domain: secondaryConfig.domain,
      titleKey: widgetType === "sonos_favorites"
        ? "entity_picker.title_sonos_favorites_sensor"
        : secondaryConfig.labelKey,
      titleFallback: widgetType === "sonos_favorites"
        ? "Choose Sonos Favorites Sensor"
        : secondaryConfig.labelFallback,
      initialSearch: widgetType === "sonos_favorites" ? "sonos_favorites" : "",
    },
    tertiary: {
      input: el.fTertiaryEntity,
      domain: tertiaryConfig.domain,
      titleKey: tertiaryConfig.labelKey,
      titleFallback: tertiaryConfig.labelFallback,
    },
    solar_today: {
      input: el.fSolarForecastToday,
      domain: "sensor",
      titleKey: "layout.inspector.solar_today",
      titleFallback: "Today forecast",
    },
    solar_tomorrow: {
      input: el.fSolarForecastTomorrow,
      domain: "sensor",
      titleKey: "layout.inspector.solar_tomorrow",
      titleFallback: "Tomorrow forecast",
    },
    solar_day_3: {
      input: el.fSolarForecastDay3,
      domain: "sensor",
      titleKey: "layout.inspector.solar_day_3",
      titleFallback: "Day 3 forecast",
    },
    solar_day_4: {
      input: el.fSolarForecastDay4,
      domain: "sensor",
      titleKey: "layout.inspector.solar_day_4",
      titleFallback: "Day 4 forecast",
    },
    solar_day_5: {
      input: el.fSolarForecastDay5,
      domain: "sensor",
      titleKey: "layout.inspector.solar_day_5",
      titleFallback: "Day 5 forecast",
    },
    solar_day_6: {
      input: el.fSolarForecastDay6,
      domain: "sensor",
      titleKey: "layout.inspector.solar_day_6",
      titleFallback: "Day 6 forecast",
    },
    solar_day_7: {
      input: el.fSolarForecastDay7,
      domain: "sensor",
      titleKey: "layout.inspector.solar_day_7",
      titleFallback: "Day 7 forecast",
    },
  };
  const target = targets[targetKey];
  if (!target?.input || target.input.disabled || !target.domain) {
    return null;
  }
  // A forecast day offers only entities no other day or the remaining-today reading already uses.
  if (widgetType === "solar_forecast" && targetKey.startsWith("solar_")) {
    const used = ["fEntity", "fSolarForecastToday", "fSolarForecastTomorrow",
      ...[3, 4, 5, 6, 7].map(day => `fSolarForecastDay${day}`)]
      .filter(field => el[field] && el[field] !== target.input).map(field => el[field].value.trim()).filter(Boolean);
    return { ...target, slot: targetKey, excludedEntityIds: used };
  }
  return { ...target, slot: targetKey };
}

async function openInspectorEntityPicker(targetKey, options = {}) {
  const target = inspectorEntityPickerTarget(targetKey);
  if (!target) return;
  if (options.stockMulti && inspectorWidgetType() === "stock_quotes") {
    target.stockSelection = [...new Set(stockQuoteInputs().map(input => input.value.trim()).filter(Boolean))];
    target.stockWidgetId = selectedWidget()?.id;
  }
  if (inspectorWidgetType() === "bambu_printer") {
    const widget = selectedWidget();
    try { bambuPrinters = await bambuFetchPrinters(); }
    catch (error) { bambuSetDetectStatus(String(error.message || error)); return; }
    if (selectedWidget() !== widget) return;
    const binding = targetKey === "primary" ? "entity_id" : BAMBU_BINDINGS.find(([, field]) => el[field] === target.input)?.[0];
    const currentPrinter = targetKey !== "primary" && bambuPrinters.find(printer => printer.entities?.entity_id === widget?.entity_id);
    target.allowedEntityIds = (currentPrinter ? [currentPrinter] : bambuPrinters).map(printer => printer.entities?.[binding]).filter(Boolean);
    target.restrictionHint = "entity_picker.filter_printer_role";
  }
  const widgetId = selectedWidget()?.id;
  target.resolveAfterRemoval = () => selectedWidget()?.id === widgetId ? inspectorEntityPickerTarget(targetKey) : null;
  openLightEntityPicker(`inspector_${targetKey}`, {
    inspectorTarget: target,
    configOverride: { ...entityPickerConfigForDomain(target.domain, target.titleKey, target.titleFallback),
      allowedDomains: target.allowedDomains, allowedEntityIds: target.allowedEntityIds,
      excludedEntityIds: target.excludedEntityIds, restrictionHint: target.restrictionHint },
    initialSearch: target.initialSearch || (target.append ? "" : entitySiblingSearch(target.input?.value.trim())),
    searchFromBinding: !target.initialSearch && !target.append,
    resetSearch: true, selectSearch: true,
  });
  vacuumDiscoverPickerSources(target);
}

function assignInspectorEntity(target, id) {
  if (!target?.input || target.input.disabled || !/^[a-z0-9_]+\.[a-zA-Z0-9_]+$/.test(id)) return false;
  const domain = id.split(".")[0];
  if (target.domain !== "any" && target.domain !== domain) return false;
  if (target.allowedDomains?.length && !target.allowedDomains.includes(domain)) return false;
  if (target.allowedEntityIds && !target.allowedEntityIds.includes(id)) return false;
  if (target.excludedEntityIds?.includes(id)) return false;
  if (target.append) {
    const ids = target.input.value.split(/[\n,;]+/).map(value => value.trim()).filter(Boolean);
    if (ids.length >= 7 || ids.includes(id)) return false;
    target.input.value = [...ids, id].join("\n");
  } else target.input.value = id;
  target.input.dispatchEvent(new Event("change", { bubbles: true }));
  target.input.focus();
  return true;
}

// Remove in the entity picker: clears an optional binding. The main entity and appended lists (room entities) have none.
function removeInspectorEntity(target) {
  if (!target?.input || target.input.disabled || !target.slot || target.slot === "primary" || target.append) return false;
  target.input.value = "";
  target.input.dispatchEvent(new Event("change", { bubbles: true }));
  return true;
}

// Names in the inspector's entity rows: Home Assistant's name without the words all named entities start with
// ("Trade Republic Gesamtwert", "Trade Republic XIRR" -> "Gesamtwert", "XIRR"); "" where the editor knows no name.
// An entity counts as missing only when a complete search result that would contain its ID lacks it. The editor's
// entity list holds only what the panel subscribes; counters the panel reads as statistics (an Energy timeline's
// battery) are not in it and are not missing.
function entityMissingFromSearch(id) {
  const domain = String(id || "").split(".")[0];
  return Object.entries(editor.lightPicker.itemsByDomain).some(([key, items]) => {
    const split = key.indexOf("|"), search = key.slice(split + 1);
    return key.slice(0, split) === domain && id.includes(search) && editor.lightPicker.truncatedByDomain[key] === false
      && !items.some(item => item?.id === id);
  });
}

function inspectorEntityRowNames(ids) {
  const names = ids.map(id => {
    const entity = id ? editor.entities.find(item => item?.id === id) : null;
    return entity?.name && entity.name !== id ? String(entity.name) : "";
  });
  // The shared leading words (usually the device) are dropped from the rows that share them. Rows of another device, such as an
  // outdoor weather entity, neither break the shortening of the others nor lose their own name.
  const named = names.filter(Boolean).map(name => name.split(" "));
  const groups = new Map();
  for (const words of named) groups.set(words[0], [...(groups.get(words[0]) || []), words]);
  const biggest = [...groups.values()].reduce((best, group) => (group.length > best.length ? group : best), []);
  let prefix = biggest.length >= 2 ? biggest[0] : [];
  for (const words of biggest.slice(1)) {
    let i = 0;
    while (i < prefix.length && i < words.length && prefix[i] === words[i]) i++;
    prefix = prefix.slice(0, i);
  }
  return names.map(name => {
    const words = name.split(" ");
    return name && prefix.length && words.length > prefix.length && prefix.every((word, i) => words[i] === word) ? words.slice(prefix.length).join(" ") : name;
  });
}

function openSettingsTopbarEntityPicker(kind, inputOverride = null) {
  const target = kind === "weather"
    ? {
        input: el.settingsTopbarWeatherEntity,
        domain: "weather",
        titleKey: "entity_picker.title_weather",
        titleFallback: "Choose Weather",
      }
    : {
        input: el.settingsTopbarStockEntity,
        domain: "sensor",
        titleKey: "entity_picker.title_sensor",
        titleFallback: "Choose Sensor",
      };
  if (inputOverride) target.input = inputOverride;
  if (!target.input || target.input.disabled) return;
  target.slot = "settings";
  target.ruleType = kind === "weather" ? "weather_tile" : "stock_quotes";
  openLightEntityPicker(`settings_topbar_${kind}`, {
    inspectorTarget: target,
    configOverride: entityPickerConfigForDomain(target.domain, target.titleKey, target.titleFallback),
    initialSearch: entitySiblingSearch(target.input.value.trim()), resetSearch: true, selectSearch: true,
  });
}

// The Energy page's sensors, all optional, use the same search as a widget's entities.
function openPageSensorPicker(input) {
  if (!input || input.disabled) return;
  const titleKey = "entity_picker.title_sensor", titleFallback = "Choose Sensor";
  openLightEntityPicker("page_sensor", {
    inspectorTarget: { input, domain: "sensor", slot: input === el.energyBatterySoc ? "battery" : input === el.energyGas ? "gas" : input === el.energyWater ? "water" : "power", ruleType: "energy_page", titleKey, titleFallback },
    configOverride: entityPickerConfigForDomain("sensor", titleKey, titleFallback),
    initialSearch: entitySiblingSearch(input.value.trim()), resetSearch: true, selectSearch: true,
  });
}

function scheduleEntityAutocomplete(kind, immediate = false) {
  const isSecondary = kind === "secondary";
  const isTertiary = kind === "tertiary";
  const state = isTertiary ? entityAutocomplete.tertiary : (isSecondary ? entityAutocomplete.secondary : entityAutocomplete.primary);
  const input = isTertiary ? el.fTertiaryEntity : (isSecondary ? el.fSecondaryEntity : el.fEntity);
  const options = isTertiary ? document.getElementById("tertiaryEntityOptions") : (isSecondary ? el.sensorEntityOptions : el.entityOptions);
  const secondaryConfig = secondaryEntityConfigForWidgetType(inspectorWidgetType());
  const tertiaryConfig = tertiaryEntityConfigForWidgetType(inspectorWidgetType());
  if (!input || !options) return;
  if (input.disabled) return;
  if (isSecondary && !secondaryConfig.enabled) return;
  if (isTertiary && !tertiaryConfig.enabled) return;

  if (state.timerId !== null) {
    window.clearTimeout(state.timerId);
    state.timerId = null;
  }

  const run = async () => {
    const requestSeq = ++state.requestSeq;
    const raw = input.value || "";
    const fallbackDomain = isTertiary ? tertiaryConfig.domain : (isSecondary ? secondaryConfig.domain : defaultPrimaryEntityDomain());
    const { domain, search } = parseEntitySearchInput(raw, fallbackDomain);
    const source = isTertiary
      ? listEntitiesByDomain(tertiaryConfig.domain)
      : (isSecondary ? listEntitiesByDomain(secondaryConfig.domain) : primaryEntitySource());
    const allowedDomains = isTertiary
      ? [tertiaryConfig.domain]
      : (isSecondary
        ? [secondaryConfig.domain]
        : allowedEntityDomainsForWidgetType(inspectorWidgetType(), inspectorSliderEntityDomain(), inspectorButtonMode()));

    if (domain && allowedDomains.length > 0 && !allowedDomains.includes(domain)) {
      setEntityOptionsList(options, []);
      return;
    }

    const slotName = isTertiary ? "tertiary" : (isSecondary ? "secondary" : "primary");
    const widgetType = inspectorRuleType();
    const localResults = applyEntityClassRule(
      filterLocalEntitySuggestions(source, domain, search, ENTITY_AUTOCOMPLETE_MAX_ITEMS * 4),
      widgetType,
      slotName,
    ).slice(0, ENTITY_AUTOCOMPLETE_MAX_ITEMS);
    setEntityOptionsList(options, localResults);

    const shouldQueryApi = domain.length > 0 || search.length >= 2;
    if (!shouldQueryApi) return;

    try {
      const remoteResults = await fetchEntitySuggestions(domain, search, ENTITY_AUTOCOMPLETE_MAX_ITEMS);
      if (requestSeq !== state.requestSeq) return;
      if (remoteResults.length > 0) {
        setEntityOptionsList(options, applyEntityClassRule(remoteResults, widgetType, slotName));
      }
    } catch (_) {
      // Keep local fallback options.
    }
  };

  if (immediate) {
    void run();
    return;
  }

  state.timerId = window.setTimeout(() => {
    state.timerId = null;
    void run();
  }, ENTITY_AUTOCOMPLETE_DEBOUNCE_MS);
}

function scheduleSettingsWeatherAutocomplete(immediate = false, inputOverride = null) {
  const input = inputOverride || el.settingsTopbarWeatherEntity;
  const options = el.settingsWeatherEntityOptions;
  const state = entityAutocomplete.settingsWeather;
  if (!input || !options || !state) return;

  if (state.timerId !== null) {
    window.clearTimeout(state.timerId);
    state.timerId = null;
  }

  const run = async () => {
    const requestSeq = ++state.requestSeq;
    const { search } = parseEntitySearchInput(input.value || "", "weather");
    const localResults = filterLocalEntitySuggestions(
      listEntitiesByDomain("weather"),
      "weather",
      search,
      ENTITY_AUTOCOMPLETE_MAX_ITEMS,
    );
    setEntityOptionsList(options, localResults);

    if (search.length < 2) return;
    try {
      const remoteResults = await fetchEntitySuggestions("weather", search, ENTITY_AUTOCOMPLETE_MAX_ITEMS);
      if (requestSeq !== state.requestSeq) return;
      if (remoteResults.length > 0) {
        setEntityOptionsList(options, remoteResults);
      }
    } catch (_) {
      // Keep local fallback options.
    }
  };

  if (immediate) {
    void run();
    return;
  }

  state.timerId = window.setTimeout(() => {
    state.timerId = null;
    void run();
  }, ENTITY_AUTOCOMPLETE_DEBOUNCE_MS);
}

function scheduleSettingsStockAutocomplete(input, immediate = false) {
  const options = el.settingsStockEntityOptions;
  const state = entityAutocomplete.settingsStocks;
  if (!input || !options || !state) return;

  if (state.timerId !== null) {
    window.clearTimeout(state.timerId);
    state.timerId = null;
  }

  const run = async () => {
    const requestSeq = ++state.requestSeq;
    const { search } = parseEntitySearchInput(input.value || "", "sensor");
    const localResults = filterLocalEntitySuggestions(
      listEntitiesByDomain("sensor"),
      "sensor",
      search,
      ENTITY_AUTOCOMPLETE_MAX_ITEMS,
    );
    setEntityOptionsList(options, localResults);

    if (search.length < 2) return;
    try {
      const remoteResults = await fetchEntitySuggestions("sensor", search, ENTITY_AUTOCOMPLETE_MAX_ITEMS);
      if (requestSeq !== state.requestSeq) return;
      if (remoteResults.length > 0) {
        setEntityOptionsList(options, remoteResults);
      }
    } catch (_) {
      // Keep local fallback options.
    }
  };

  if (immediate) {
    void run();
    return;
  }

  state.timerId = window.setTimeout(() => {
    state.timerId = null;
    void run();
  }, ENTITY_AUTOCOMPLETE_DEBOUNCE_MS);
}

let layoutLoadRequest = 0;

async function loadLayout() {
  const requestId = ++layoutLoadRequest;
  const previous = layoutSnapshot();
  setStatus(t("layout.status.loading"));
  try {
    const candidate = await apiGet("/api/layout");
    if (requestId !== layoutLoadRequest) return false;
    validateLayoutStructure(candidate);
    if (layoutSnapshot() !== previous) {
      setStatus(t("layout.status.load_changed"), true);
      return false;
    }
    const before = { layout: editor.layout, pageId: editor.selectedPageId,
      widgetId: editor.selectedWidgetId, width: CANVAS_WIDTH, height: CANVAS_HEIGHT,
      saved: savedLayoutSnapshot };
    layoutHistory.suspended = true;
    try {
      editor.layout = candidate;
      applyCanvasGeometry(candidate, true);
      normalizeLayoutWidgets(candidate);
      editor.selectedPageId = candidate.pages[0].id;
      editor.selectedWidgetId = null;
      renderAll();
      clearDirty();
      hideUndoToast();
      closeWidgetActions();
    } catch (err) {
      editor.layout = before.layout;
      editor.selectedPageId = before.pageId;
      editor.selectedWidgetId = before.widgetId;
      savedLayoutSnapshot = before.saved;
      applyCanvasGeometry({ canvas_w: before.width, canvas_h: before.height }, true);
      // Repaint the original model if a presentation/normalization failure
      // interrupted installation. Keep the original error and history intact.
      if (before.layout) { try { renderAll(); } catch (_) {} }
      setDirtyState(layoutSnapshot() !== savedLayoutSnapshot);
      throw err;
    } finally {
      layoutHistory.suspended = false;
    }
    layoutHistoryReset();
    setStatus(t("layout.status.loaded"));
    return true;
  } catch (err) {
    if (requestId !== layoutLoadRequest) return false;
    // At first startup provide an editable empty canvas, while retaining the
    // failure status. A failed reload must preserve model, selection and history.
    if (!editor.layout) {
      editor.layout = defaultLayout();
      editor.selectedPageId = editor.layout.pages[0].id;
      editor.selectedWidgetId = null;
      renderAll();
      clearDirty();
      layoutHistoryReset();
    }
    setStatus(t("layout.status.load_failed", { error: err.message }), true);
    return false;
  }
}

// The panel answers /api/entities and /api/state in pages of 128; a layout can use more entities than that.
async function apiGetAllItems(path) {
  const items = [];
  for (let page = 0; page < 64; page += 1) {
    const separator = path.includes("?") ? "&" : "?";
    const data = await apiGet(page === 0 ? path : `${path}${separator}offset=${items.length}`);
    const pageItems = Array.isArray(data.items) ? data.items : [];
    items.push(...pageItems);
    if (pageItems.length === 0 || !Number.isFinite(data.total) || items.length >= data.total) break;
  }
  return items;
}

async function loadEntities() {
  try {
    editor.entities = await apiGetAllItems("/api/entities");
    renderEntityOptions();
    renderCanvas(); // the sensor and gauge previews show each entity's unit
  } catch (err) {
    setStatus(t("layout.status.entity_fetch_failed", { error: err.message }), true);
  }
}

async function refreshStates() {
  try {
    const items = await apiGetAllItems("/api/state");
    editor.states = new Map();
    editor.stateMeta = new Map();
    for (const item of items) {
      editor.states.set(item.entity_id, item.state);
      try {
        const attrs = JSON.parse(item.attributes_json || "{}");
        {
          editor.stateMeta.set(item.entity_id, {
            ...entitySearchAttributeMetadata(item.state, attrs),
            device_class: attrs.device_class || "",
            friendly_name: typeof attrs.friendly_name === "string" ? attrs.friendly_name : "",
            sonos_alarm: Number(attrs.alarm_id) > 0 && typeof attrs.recurrence === "string" &&
              typeof attrs.include_linked_zones === "boolean",
            sonos_alarm_time: typeof attrs.time === "string" && /^\d{2}:\d{2}(:\d{2})?$/.test(attrs.time)
              ? attrs.time.slice(0, 5) : "",
            sonos_alarm_grouped: attrs.include_linked_zones === true,
            unit: attrs.unit_of_measurement || "",
            state_class: attrs.state_class || "",
            has_price_series: !!attrs.pf || (Array.isArray(attrs.data) && attrs.data.length > 1 &&
              attrs.data.every(row => row && ("start_time" in row || "time_ts" in row) && ("price_per_kwh" in row || "da_cons" in row))) ||
              (["EUR/kWh", "€/kWh", "EUR/MWh", "€/MWh", "ct/kWh", "c/kWh", "¢/kWh"].includes(attrs.unit_of_measurement) &&
                [...(Array.isArray(attrs.raw_today) ? attrs.raw_today : []), ...(Array.isArray(attrs.raw_tomorrow) ? attrs.raw_tomorrow : [])].filter(row => row && typeof row.start === "string" && Number.isFinite(row.value)).length > 1),
            has_solar_forecast: Array.isArray(attrs.detailedForecast) || Array.isArray(attrs.fc_kw),
            vehicle_name: typeof attrs.vehicle?.name === "string" ? attrs.vehicle.name : "",
            weather_temperature: typeof attrs.temperature === "number" ? attrs.temperature : null,
            weather_humidity: typeof attrs.humidity === "number" ? attrs.humidity : null,
            temperature_unit: attrs.temperature_unit || "",
            current_temperature: typeof attrs.current_temperature === "number" ? attrs.current_temperature : null,
            percentage: typeof attrs.percentage === "number" ? attrs.percentage : null,
            percentage_step: typeof attrs.percentage_step === "number" ? attrs.percentage_step : null,
            preset_mode: typeof attrs.preset_mode === "string" ? attrs.preset_mode : "",
            preset_modes: Array.isArray(attrs.preset_modes) ? attrs.preset_modes.filter(v => typeof v === "string").slice(0, 3) : [],
            supported_features: typeof attrs.supported_features === "number" ? attrs.supported_features : null,
            current_position: typeof attrs.current_position === "number" ? attrs.current_position : null,
            options: Array.isArray(attrs.options) ? attrs.options.filter(v => typeof v === "string").slice(0, 32) : null,
            shuffle: attrs.shuffle === true,
            repeat: typeof attrs.repeat === "string" ? attrs.repeat : "off",
          });
        }
      } catch (_) { /* attributes cut off by the size limit: no meta */ }
    }
    renderCanvas();
    refreshEntitySourceWarning();
    refreshSonosAlarmOptions();
  } catch (_) {
    // Keep previous preview values.
  }
}

async function loadEnergyPreview() {
  if (!layoutHasHaEnergyPage()) {
    if (editor.energySnapshot !== null) {
      editor.energySnapshot = null;
      renderCanvas();
    }
    return;
  }
  try {
    editor.energySnapshot = await apiGet("/api/ha/energy");
    renderCanvas();
  } catch (_) {
    if (editor.energySnapshot !== null) {
      editor.energySnapshot = null;
      renderCanvas();
    }
  }
}

function widgetSupportsName(type) {
  return WIDGET_NAME_TYPES.has(type);
}

function widgetNameDefault(type) {
  return !WIDGET_NAME_HIDDEN_BY_DEFAULT.has(type);
}

function widgetShowsName(widget) {
  if (typeof widget.show_name === "boolean") return widget.show_name;
  if (!widgetNameDefault(widget.type)) return false;
  return widget.type !== "sensor" || widget.sensor_show_label !== false;
}

// A gauge too narrow for its name would show "SH…": the name is switched off when it does not fit and back on (the type's
// default, so nothing is stored) when the gauge is wide enough. Applied when a gauge is added or its width changes; ticking
// "Show name" afterwards still wins until the next resize. Poppins at 16 px averages about 9 px per character.
const GAUGE_NAME_CHAR_PX = 9;
const GAUGE_NAME_PAD_PX = 16;

function gaugeNameFits(widget) {
  const name = String(widget.title || widget.id || "");
  return Number(widget.rect?.w || 0) >= name.length * GAUGE_NAME_CHAR_PX + GAUGE_NAME_PAD_PX;
}

function autoGaugeName(widget) {
  if (!widget || widget.type !== "gauge") return;
  if (gaugeNameFits(widget)) delete widget.show_name;
  else widget.show_name = false;
}

function widgetNamePreview(widget, tag = "div", attributes = "") {
  if (!widgetShowsName(widget)) return "";
  const name = escapeHtml(widget.title || widget.id || widget.type);
  return `<${tag}${attributes ? ` ${attributes}` : ""}>${name}</${tag}>`;
}

// ---- Room card extra field (room_extra_mode / room_extra_entity_id) ------------------------------------------
// One optional piece of information or one direct action for an entity that already belongs to the card: the room's own
// entity_id or one of its room_entities. The firmware checks the same rules (layout_validate.c, util/room_extra.c).
const ROOM_EXTRA_MODES = ["default", "humidity", "cover", "media_player"];
const ROOM_EXTRA_DOMAINS = { humidity: "sensor", cover: "cover", media_player: "media_player" };

function roomExtraCardIds(primary, extras) {
  const ids = [];
  for (const id of [primary, ...(Array.isArray(extras) ? extras : [])]) {
    if (typeof id === "string" && id && !ids.includes(id)) ids.push(id);
  }
  return ids;
}

// A humidity sensor as far as Home Assistant told us; an entity whose class is unknown is not excluded.
function roomExtraIsHumidity(id) {
  const entity = (editor.entities || []).find((candidate) => candidate?.id === id);
  return !entity || !entity.device_class || entity.device_class === "humidity";
}

function roomExtraCandidates(mode, primary, extras) {
  const domain = ROOM_EXTRA_DOMAINS[mode];
  if (!domain) return [];
  return roomExtraCardIds(primary, extras).filter(
    (id) => id.startsWith(`${domain}.`) && (mode !== "humidity" || roomExtraIsHumidity(id)));
}

// Writes the two fields onto a widget or a house room, or removes them (default mode, or an entity that does not fit).
// Returns true when a chosen entity had to be dropped.
function applyRoomExtra(target, mode, entityId, primary, extras) {
  const wanted = ROOM_EXTRA_MODES.includes(mode) && mode !== "default";
  const fits = wanted && roomExtraCandidates(mode, primary, extras).includes(entityId);
  if (fits) {
    target.room_extra_mode = mode;
    target.room_extra_entity_id = entityId;
  } else {
    delete target.room_extra_mode;
    delete target.room_extra_entity_id;
  }
  return wanted && !fits;
}

// Re-checks a saved choice against the card (after an import or an edit of the room entities).
function normalizeRoomExtra(target, primary, extras) {
  if (!target || (target.room_extra_mode === undefined && target.room_extra_entity_id === undefined)) return false;
  return applyRoomExtra(target, target.room_extra_mode, target.room_extra_entity_id, primary, extras);
}


// Compact navigation: beyond fullNavPages() pages the bottom bar shows the page icons (a number when a page has none) and the title only
// for the shown page, so pages must be told apart by icon. The icon a page really gets: its own key, "none" is no icon, empty is
// automatic, which is the room icon for the first page and nothing for the others (ui_pages_icon_key in firmware).
function effectivePageIcon(layout, index) {
  const key = typeof layout.pages[index].icon === "string" ? layout.pages[index].icon : "";
  if (key === "none") return "";
  if (key === "") return index === 0 ? "room" : "";
  return key;
}

// What is wrong with one page's tab in a layout that needs the compact bar: "missing" (it would show its number) or "shared"
// (another page has the same icon); "" when all is well or the bar is not compact.
function navIconIssue(layout, index, fullPages) {
  if (!layout || !Array.isArray(layout.pages) || layout.pages.length <= fullPages) return "";
  const mine = effectivePageIcon(layout, index);
  if (mine === "") return "missing";
  for (let i = 0; i < layout.pages.length; i++) {
    if (i !== index && effectivePageIcon(layout, i) === mine) return "shared";
  }
  return "";
}
