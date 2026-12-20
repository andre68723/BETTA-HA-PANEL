/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- see docs/release-notes.md
 */

const VACUUM_SOURCES = [
  ["secondary", "secondary_entity_id", "fSecondaryEntity", "map", "image."],
  ["tertiary", "tertiary_entity_id", "fTertiaryEntity", "mode", "select."],
  ["vacuum_battery", "battery_entity_id", "fVacuumBattery", "battery", "sensor."],
];
let vacuumDiscovery = null;

function vacuumInspectorSelection(widget) {
  if (widget?.type !== "vacuum_tile" || vacuumDiscovery?.widget !== widget) vacuumDiscovery = null;
}

function vacuumPickerSuggestions(target, domain, search) {
  const request = vacuumDiscovery;
  const source = VACUUM_SOURCES.find(([slot]) => slot === target?.slot);
  if (!source || !request?.items || request.widget !== selectedWidget() ||
      request.id !== request.widget.entity_id) return [];
  return filterLocalEntitySuggestions(
    normalizeEntityPickerItems(request.items.filter(item => item.vacuum_role === source[3]), domain),
    domain, search.toLowerCase(), Infinity);
}

function vacuumDiscoverPickerSources(target) {
  const widget = selectedWidget();
  if (widget?.type !== "vacuum_tile" || !VACUUM_SOURCES.some(([slot]) => slot === target.slot)) return;
  if (vacuumDiscovery?.widget === widget && vacuumDiscovery.id === widget.entity_id) return;
  void discoverVacuumSources(widget);
}

function bindVacuumSourceEdits() {
  for (const [, key, field] of VACUUM_SOURCES) {
    for (const event of ["input", "change"]) {
      el[field]?.addEventListener(event, () => {
        if (vacuumDiscovery?.widget === selectedWidget()) vacuumDiscovery.emptyFields?.delete(key);
      });
    }
  }
}

// Keep the initial edit and its delayed autofill in one undo step while it is
// still the latest edit. An intervening layout edit keeps its own history entry.
function renderVacuumSelection(widget, previousId, render) {
  if (widget.type !== "vacuum_tile" || widget.entity_id === previousId) {
    render();
    return;
  }
  const group = Symbol("vacuum selection");
  const previousGroup = layoutHistory.group;
  layoutHistory.group = group;
  try { render(); }
  finally { layoutHistory.group = previousGroup; }
  void discoverVacuumSources(widget, group);
}

async function discoverVacuumSources(widget, group = null) {
  const id = widget.entity_id || "";
  if (!/^vacuum\.[a-z0-9_]+$/.test(id)) return;
  const emptyFields = group && new Set(VACUUM_SOURCES
    .filter(([, key, field]) => !widget[key] && !el[field]?.value.trim())
    .map(([, key]) => key));
  const request = { widget, id, emptyFields, items: null };
  vacuumDiscovery = request;
  const current = () => vacuumDiscovery === request && selectedWidget() === widget &&
    widget.type === "vacuum_tile" && widget.entity_id === id && el.fEntity?.value.trim() === id;
  const params = new URLSearchParams({ domain: "vacuum_related", search: id });
  let data;
  try {
    for (let poll = 0; poll < 28 && current(); poll++) {
      data = await apiGet("/api/ha/light_entities?" + params + (poll === 0 ? "&refresh=1" : ""));
      if (data.domain !== "vacuum_related" || data.search !== id || data.status === "disconnected") break;
      if (data.status === "ready") break;
      await new Promise(resolve => window.setTimeout(resolve, LIGHT_ENTITY_PICKER_POLL_MS));
    }
  } catch {
    // The usual entity picker and manual bindings remain available.
  }
  if (!current() || data?.status !== "ready" || data.domain !== "vacuum_related" || data.search !== id) {
    if (vacuumDiscovery === request) vacuumDiscovery = null;
    return;
  }
  request.items = [...new Map((Array.isArray(data.items) ? data.items : [])
    .filter(item => typeof item?.id === "string" && /^[a-z_]+\.[a-z0-9_]+$/.test(item.id) &&
      VACUUM_SOURCES.some(([, , , role, prefix]) => item.vacuum_role === role && item.id.startsWith(prefix)))
    .map(item => [item.id, item])).values()];
  mergeEntityPickerItemsIntoEntities(request.items);
  let filled = false;
  if (group && data.truncated === false) {
    for (const [, key, field, role] of VACUUM_SOURCES) {
      if (!emptyFields.has(key) || widget[key] || el[field]?.value.trim()) continue;
      const matches = request.items.filter(item => item.vacuum_role === role);
      if (matches.length !== 1) continue;
      widget[key] = matches[0].id;
      filled = true;
    }
  }
  if (filled) {
    const previousGroup = layoutHistory.group;
    layoutHistory.group = layoutHistory.lastGroup === group ? group : null;
    try { renderAll(); }
    finally { layoutHistory.group = previousGroup; }
  }
  const target = editor.lightPicker.inspectorTarget;
  if (vacuumPickerSuggestions(target, target?.domain, entityPickerSearchValue()).length) {
    renderLightEntityPicker();
  }
}
