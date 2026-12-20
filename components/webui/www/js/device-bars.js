/* SPDX-License-Identifier: LicenseRef-FNCL-1.1 | Copyright (c) 2026 andre68723 */
// The panel's top and navigation bar around the layout canvas, view only: a port of main/ui/ui_pages.c and
// main/ui/nav_layout.c in panel pixels. The canvas keeps its size and coordinates; updateCanvasScale() makes the room.

const DEVICE_BARS_KEY = "betta.editor.deviceBars";
const DEVICE_BAR_H = 60; // APP_CONTENT_BOX_Y and the navigation bar's height

// Material Design Icons (Apache-2.0, main/ui/fonts/MDI-APACHE-2.0.txt), the panel's glyphs as 24 unit paths.
const DEVICE_GLYPHS = {
  room: "M12 3Q11.2 3 10.6 3.6Q10 4.2 10 5H3V19H2V21H22V19H21V5Q21 4.2 20.4 3.6Q19.8 3 19 3ZM12 5H19V19H12ZM5 11H7V13H5Z",
  floorplan: "M10 5V10H9V5H5V13H9V12H10V17H9V14H5V19H12V17H13V19H19V17H21V21H3V3H21V15H19V10H13V15H12V9H19V5Z",
  house: "M10 20V14H14V20H19V12H22L12 3L2 12H5V20Z",
  energy: "M11 15H6L13 1V9H18L11 23Z",
  dashboard: "M13 3V9H21V3ZM13 21H21V11H13ZM3 21H11V15H3ZM3 13H11V3H3Z",
  bed: "M19 7H11V14H3V5H1V20H3V17H21V20H23V11Q23 9.3 21.8 8.2Q20.7 7 19 7ZM7 13Q8.2 13 9.1 12.1Q10 11.2 10 10Q10 8.8 9.1 7.9Q8.2 7 7 7Q5.8 7 4.9 7.9Q4 8.8 4 10Q4 11.2 4.9 12.1Q5.8 13 7 13Z",
  weather: "M12.8 5.5Q14.5 6.2 15.4 7.9Q16.3 9.6 15.9 11.4Q16.9 12.3 17.4 13.5Q18 14.7 18 16V16.2Q18.5 16 19 16Q20.2 16 21.1 16.9Q22 17.8 22 19Q22 20.2 21.1 21.1Q20.2 22 19 22H6Q4.4 22 3.2 20.8Q2 19.6 2 18Q2 16.4 3.2 15.2Q4.4 14 6 14H6.3Q5.3 12.8 5.1 11.2Q4.8 9.7 5.5 8.2Q6.1 6.9 7.3 6Q8.5 5.2 9.9 5Q11.4 4.9 12.8 5.5ZM12 7.3Q10.6 6.7 9.2 7.2Q7.9 7.7 7.3 9Q7 9.8 7 10.6Q7 11.4 7.4 12.1Q8.2 11.2 9.4 10.6Q10.6 10 12 10Q13 10 14 10.4Q14 9.4 13.4 8.6Q12.8 7.7 12 7.3ZM13.5 3.7Q12.8 3.3 11.9 3.1L14.4 1.8L15.3 4.7Q14.5 4.1 13.5 3.7ZM6.1 4.5Q5.3 5 4.8 5.6L4.9 2.8L7.9 3.5Q6.9 3.8 6.1 4.5ZM18 9.7Q17.9 8.8 17.6 8L20 9.5L17.9 11.7Q18.1 10.8 18 9.7ZM3 11.3Q3.1 12.2 3.4 13L1.1 11.5L3.1 9.3Q3 10.3 3 11.3ZM19 18H16V16Q16 14.3 14.8 13.2Q13.6 12 12 12Q10.4 12 9.2 13.2Q8 14.3 8 16H6Q5.2 16 4.6 16.6Q4 17.2 4 18Q4 18.8 4.6 19.4Q5.2 20 6 20H19Q19.4 20 19.7 19.7Q20 19.4 20 19Q20 18.6 19.7 18.3Q19.4 18 19 18Z",
  music: "M21 3V15.5Q21 17 20 18Q18.9 19 17.5 19Q16 19 15 18Q14 17 14 15.5Q14 14.1 15 13Q16 12 17.5 12Q18.3 12 19 12.3V6.5L9 8.6V17.5Q9 18.9 8 20Q6.9 21 5.5 21Q4 21 3 20Q2 18.9 2 17.5Q2 16 3 15Q4 14 5.5 14Q6.3 14 7 14.3V6Z",
  climate: "M15 13V5Q15 3.8 14.1 2.9Q13.3 2 12 2Q10.7 2 9.9 2.9Q9 3.8 9 5V13Q7.7 14 7.2 15.5Q6.8 17.1 7.3 18.6Q7.8 20.1 9.1 21Q10.4 22 12 22Q13.6 22 14.9 21Q16.2 20.1 16.7 18.6Q17.2 17.1 16.8 15.5Q16.3 14 15 13ZM12 4Q12.4 4 12.7 4.3Q13 4.6 13 5V8H11V5Q11 4.6 11.3 4.3Q11.6 4 12 4Z",
  humidity: "M12 3.2Q11.5 3.8 11.1 4.4Q9.9 5.8 9 7.1Q7.7 9 6.9 10.6Q6 12.6 6 14Q6 15.6 6.8 17Q7.6 18.4 9 19.2Q10.4 20 12 20Q13.6 20 15 19.2Q16.4 18.4 17.2 17Q18 15.6 18 14Q18 11.5 15 7.1Q13.5 4.9 12 3.2ZM14.5 10 15.5 11 9.5 17 8.5 16ZM9.8 10Q10.3 10 10.6 10.4Q11 10.7 11 11.2Q11 11.8 10.6 12.1Q10.3 12.5 9.8 12.5Q9.2 12.5 8.9 12.1Q8.5 11.8 8.5 11.2Q8.5 10.7 8.9 10.4Q9.2 10 9.8 10ZM14.2 14.5Q14.8 14.5 15.1 14.9Q15.5 15.2 15.5 15.8Q15.5 16.3 15.1 16.6Q14.8 17 14.2 17Q13.7 17 13.4 16.6Q13 16.3 13 15.8Q13 15.2 13.4 14.9Q13.7 14.5 14.2 14.5Z",
  air: "M19 18.3V20Q19 20.8 18.4 21.4Q17.8 22 17 22H7Q6.2 22 5.6 21.4Q5 20.8 5 20V16.3Q4.2 16 3 16Q2.6 16 2.3 15.7Q2 15.4 2 15Q2 14.6 2.3 14.3Q2.6 14 3 14Q4.1 14 5 14.2V12.3Q4.2 12 3 12Q2.6 12 2.3 11.7Q2 11.4 2 11Q2 10.6 2.3 10.3Q2.6 10 3 10Q4.1 10 5 10.2V8.3Q4.2 8 3 8Q2.6 8 2.3 7.7Q2 7.4 2 7Q2 6.6 2.3 6.3Q2.6 6 3 6Q4.1 6 5 6.2V4Q5 3.2 5.6 2.6Q6.2 2 7 2H17Q17.8 2 18.4 2.6Q19 3.2 19 4V6.1Q20.9 6.5 21.7 7.3Q22 7.6 22 8Q22 8.4 21.7 8.7Q21.4 9 21 9Q20.7 9 20.3 8.7L19.9 8.5Q19.5 8.3 18.8 8.2Q18 8 17 8Q16.2 8 15.4 8.2Q14.9 8.4 14 8.9H13.9Q12.8 9.5 12.2 9.7Q11.2 10 10 10Q9.3 10 9 9.9V8Q9.3 8 10 8Q10.8 8 11.6 7.7Q12.1 7.5 13 7.1Q14.1 6.6 14.8 6.4Q15.8 6 17 6V4H7V20H17V18Q18 18 18.6 18.1Q18.9 18.2 19 18.3ZM17 10Q15.8 10 14.8 10.4Q14.1 10.6 13 11.1Q12.1 11.6 11.6 11.7Q10.8 12 10 12Q9.3 12 9 12V14Q9.3 14 10 14Q11.2 14 12.2 13.6Q12.8 13.5 13.9 12.9L14 12.9Q14.9 12.4 15.4 12.3Q16.2 12 17 12Q18 12 18.8 12.2Q19.5 12.3 19.9 12.5L20.3 12.7Q20.7 13 21 13Q21.4 13 21.7 12.7Q22 12.4 22 12Q22 11.6 21.7 11.3Q21.3 10.9 20.5 10.5Q19.1 10 17 10ZM17 14Q15.8 14 14.8 14.3Q14.1 14.6 13 15.1Q12.1 15.6 11.6 15.8Q10.8 16 10 16Q9.3 16 9 15.9V18Q9.3 18 10 18Q11.2 18 12.2 17.7Q12.8 17.4 13.9 16.9L14 16.9Q14.9 16.4 15.4 16.3Q16.2 16 17 16Q18.4 16 19.5 16.4Q20 16.5 20.3 16.7Q20.7 17 21 17Q21.4 17 21.7 16.7Q22 16.4 22 16Q22 15.6 21.7 15.3Q21.3 14.9 20.5 14.6Q19.1 14 17 14Z",
  sofa: "M12.5 7Q12.5 6.2 13.1 5.6Q13.7 5 14.5 5H18Q18.8 5 19.4 5.6Q20 6.2 20 7V9.1Q19.1 9.5 18.6 10.2Q18 11 18 12V14H12.5ZM6 12V14H11.5V7Q11.5 6.2 10.9 5.6Q10.3 5 9.5 5H6Q5.2 5 4.6 5.6Q4 6.2 4 7V9.1Q4.9 9.5 5.4 10.2Q6 11 6 12ZM20.7 10Q19.9 10.1 19.5 10.7Q19 11.3 19 12.1V15H5V12Q5 11.2 4.4 10.6Q3.8 10 3 10Q2.2 10 1.6 10.6Q1 11.2 1 12V17Q1 17.8 1.6 18.4Q2.2 19 3 19V21H5V19H19V21H21V19Q21.8 19 22.4 18.4Q23 17.8 23 17V12Q23 11.1 22.3 10.5Q21.6 9.9 20.7 10Z",
  tv: "M21 17H3V5H21ZM21 3H3Q2.2 3 1.6 3.6Q1 4.2 1 5V17Q1 17.8 1.6 18.4Q2.2 19 3 19H8V21H16V19H21Q21.8 19 22.4 18.4Q23 17.8 23 17V5Q23 4.2 22.4 3.6Q21.8 3 21 3Z",
  garage: "M19 20H17V11H7V20H5V9L12 5L19 9ZM8 12H16V14H8ZM8 15H16V17H8ZM16 18V20H8V18Z",
  light: "M12 2Q10.1 2 8.5 3Q6.9 3.9 6 5.5Q5 7.1 5 9Q5 10.7 5.8 12.3Q6.6 13.8 8 14.7V17Q8 17.4 8.3 17.7Q8.6 18 9 18H15Q15.4 18 15.7 17.7Q16 17.4 16 17V14.7Q17.4 13.8 18.2 12.3Q19 10.7 19 9Q19 7.1 18 5.5Q17.1 3.9 15.5 3Q13.9 2 12 2ZM9 21Q9 21.4 9.3 21.7Q9.6 22 10 22H14Q14.4 22 14.7 21.7Q15 21.4 15 21V20H9Z",
  ha: "M21.8 13H20V21H13V17.7L15.8 14.9L16.5 15Q17.4 15 18 14.4Q18.6 13.8 18.6 12.9Q18.6 12 18 11.4Q17.4 10.8 16.5 10.8Q15.6 10.8 15 11.4Q14.4 12 14.4 12.9L14.5 13.6L13 15.1V9.7Q13.5 9.4 13.8 8.9Q14.1 8.4 14.1 7.8Q14.1 6.9 13.5 6.3Q12.9 5.7 12 5.7Q11.1 5.7 10.5 6.3Q9.9 6.9 9.9 7.8Q9.9 8.4 10.2 8.9Q10.5 9.4 11 9.7V15.1L9.5 13.6L9.6 12.9Q9.6 12 9 11.4Q8.4 10.8 7.5 10.8Q6.6 10.8 6 11.4Q5.4 12 5.4 12.9Q5.4 13.8 6 14.4Q6.6 15 7.5 15L8.2 14.9L11 17.7V21H4V13H2.2Q1.8 13 1.7 13Q1.4 12.9 1.4 12.8Q1.5 12.6 2.3 11.7L11 3Q11.3 2.7 11.5 2.5Q11.8 2.3 12 2.3Q12.2 2.3 12.5 2.5Q12.7 2.7 13 3L17 7V6H19V9L21.8 11.8Q22.6 12.6 22.6 12.8Q22.6 12.9 22.4 13Q22.2 13 21.8 13ZM7.5 12Q7.9 12 8.1 12.3Q8.4 12.5 8.4 12.9Q8.4 13.3 8.1 13.5Q7.9 13.8 7.5 13.8Q7.1 13.8 6.9 13.5Q6.6 13.3 6.6 12.9Q6.6 12.5 6.9 12.3Q7.1 12 7.5 12ZM16.5 12Q16.9 12 17.1 12.3Q17.4 12.5 17.4 12.9Q17.4 13.3 17.1 13.5Q16.9 13.8 16.5 13.8Q16.1 13.8 15.9 13.5Q15.6 13.3 15.6 12.9Q15.6 12.5 15.9 12.3Q16.1 12 16.5 12ZM12 6.9Q12.4 6.9 12.6 7.1Q12.9 7.4 12.9 7.8Q12.9 8.2 12.6 8.4Q12.4 8.7 12 8.7Q11.6 8.7 11.4 8.4Q11.1 8.2 11.1 7.8Q11.1 7.4 11.4 7.1Q11.6 6.9 12 6.9Z",
  mqtt: "M18 11H14.8Q14.5 10.1 13.7 9.6Q12.9 9 12 9Q11.1 9 10.3 9.6Q9.5 10.1 9.2 11H6Q5.4 11 4.9 10.7Q4 10.2 4 9V8Q4 6.8 4.8 6.3Q5.3 6 6 6H16.2Q16.5 6.9 17.3 7.5Q18 8 19 8Q20.2 8 21.1 7.1Q22 6.2 22 5Q22 3.8 21.1 2.9Q20.2 2 19 2Q18 2 17.3 2.6Q16.5 3.1 16.2 4H6Q5.1 4 4.3 4.4Q3.2 4.8 2.7 5.7Q2 6.6 2 8V9Q2 10.4 2.7 11.3Q3.2 12.2 4.3 12.6Q5.1 13 6 13H9.2Q9.5 13.9 10.3 14.4Q11.1 15 12 15Q12.9 15 13.7 14.4Q14.5 13.9 14.8 13H18Q18.6 13 19.1 13.3Q20 13.8 20 15V16Q20 17.2 19.2 17.7Q18.7 18 18 18H7.8Q7.5 17.1 6.7 16.5Q6 16 5 16Q3.8 16 2.9 16.9Q2 17.8 2 19Q2 20.2 2.9 21.1Q3.8 22 5 22Q6 22 6.7 21.4Q7.5 20.9 7.8 20H18Q18.9 20 19.7 19.6Q20.7 19.2 21.3 18.3Q22 17.3 22 16V15Q22 13.6 21.3 12.7Q20.7 11.8 19.7 11.4Q18.9 11 18 11ZM19 4Q19.4 4 19.7 4.3Q20 4.6 20 5Q20 5.4 19.7 5.7Q19.4 6 19 6Q18.6 6 18.3 5.7Q18 5.4 18 5Q18 4.6 18.3 4.3Q18.6 4 19 4ZM5 20Q4.6 20 4.3 19.7Q4 19.4 4 19Q4 18.6 4.3 18.3Q4.6 18 5 18Q5.4 18 5.7 18.3Q6 18.6 6 19Q6 19.4 5.7 19.7Q5.4 20 5 20Z",
  wifi: "M12 3Q8.9 3 5.9 4Q2.9 5.1 0.4 7L12 21.5L23.7 7Q21.1 5.1 18.1 4Q15.1 3 12 3Z",
  alert: "M13 14H11V9H13ZM13 18H11V16H13ZM1 21H23L12 2Z",
  alarm: "M12 20Q10.1 20 8.5 19.1Q6.9 18.1 6 16.5Q5 14.9 5 13Q5 11.1 6 9.5Q6.9 7.9 8.5 6.9Q10.1 6 12 6Q13.9 6 15.5 6.9Q17.1 7.9 18 9.5Q19 11.1 19 13Q19 14.9 18 16.5Q17.1 18.1 15.5 19.1Q13.9 20 12 20ZM12 4Q9.6 4 7.5 5.2Q5.4 6.4 4.2 8.5Q3 10.5 3 13Q3 15.4 4.2 17.5Q5.4 19.6 7.5 20.8Q9.6 22 12 22Q14.4 22 16.5 20.8Q18.6 19.6 19.8 17.5Q21 15.4 21 13Q21 10.5 19.8 8.5Q18.6 6.4 16.5 5.2Q14.4 4 12 4ZM12.5 8H11V14L15.8 16.8L16.5 15.6L12.5 13.3ZM7.9 3.4 6.6 1.9 2 5.7 3.3 7.2ZM22 5.7 17.4 1.9 16.1 3.4 20.7 7.3Z",
};

// NAV_* of main/ui/nav_layout.h.
const NAV_BAR = { maxTabs: 16, margin: 14, gap: 8, homeGap: 12, fullMin: 112, homeMin: 72, compactMin: 64, compactMax: 96, overhead: 58 };

// nav_layout_compute(); C integer division throughout.
function deviceNavLayout(screenW, titleW, selected) {
  const n = Math.min(titleW.length, NAV_BAR.maxTabs);
  const { margin, gap } = NAV_BAR;
  const div = (a, b) => Math.trunc(a / b);
  const fit = (v, lo, hi) => (v < lo ? lo : (v > hi ? hi : v));
  const tabs = (xs) => xs.map(([x, w, showTitle]) => ({ x, w, showTitle }));
  if (n === 0) return tabs([]);
  const avail = screenW - 2 * margin;
  if (n === 1) {
    const w = fit(NAV_BAR.overhead + titleW[0], NAV_BAR.homeMin, div(screenW, 2));
    return tabs([[div(screenW - w, 2), w, true]]);
  }
  const homeW = fit(NAV_BAR.overhead + titleW[0], NAV_BAR.homeMin, div(screenW, 3));
  const equalW = div(avail - (n - 1) * gap, n);
  if (equalW >= NAV_BAR.fullMin && equalW >= homeW) {
    const x0 = margin + div(avail - (n * equalW + (n - 1) * gap), 2);
    return tabs(Array.from({ length: n }, (_, i) => [x0 + i * (equalW + gap), equalW, true]));
  }
  const each = div(avail - homeW - NAV_BAR.homeGap - (n - 2) * gap, n - 1);
  if (each >= NAV_BAR.fullMin) {
    return tabs(Array.from({ length: n }, (_, i) => (i === 0 ? [margin, homeW, true]
      : [margin + homeW + NAV_BAR.homeGap + (i - 1) * (each + gap), each, true])));
  }
  const sel = selected >= 0 && selected < n ? selected : -1;
  const room = avail - (n - 1) * (gap + NAV_BAR.compactMin);
  const quarter = div(screenW, 4);
  const cap = room > quarter ? Math.min(room, div(screenW, 2)) : quarter;
  const wide = sel >= 0 ? fit(NAV_BAR.overhead + titleW[sel], NAV_BAR.fullMin, cap) : 0;
  const smallCount = sel >= 0 ? n - 1 : n;
  const smallW = fit(smallCount > 0 ? div(avail - wide - (n - 1) * gap, smallCount) : NAV_BAR.compactMax,
    NAV_BAR.compactMin, NAV_BAR.compactMax);
  const total = wide + smallCount * smallW + (n - 1) * gap;
  let x = Math.max(margin, div(screenW - Math.min(total, avail), 2));
  return tabs(Array.from({ length: n }, (_, i) => {
    const shown = i === sel;
    const tab = [x, shown ? wide : smallW, shown];
    x += tab[1] + gap;
    return tab;
  }));
}

function deviceBarsEnabled() {
  return storageGet(DEVICE_BARS_KEY) === "1";
}

function setDeviceBars(on) {
  if (on) storageSet(DEVICE_BARS_KEY, "1");
  else storageRemove(DEVICE_BARS_KEY);
  renderDeviceBars();
  updateCanvasScale();
}

function deviceGlyph(name, size, className = "") {
  return `<svg class="${className}" viewBox="0 0 24 24" width="${size}" height="${size}" aria-hidden="true"><path d="${DEVICE_GLYPHS[name]}"/></svg>`;
}

function deviceTextWidth(text, px) {
  const context = document.createElement("canvas").getContext("2d");
  context.font = `500 ${px}px "BETTA Poppins"`;
  return Math.ceil(context.measureText(text).width);
}

// ui_runtime_stock_symbol_from_entity(): "sensor.sap_de" is "SAP.DE".
function deviceStockSymbol(entityId) {
  const name = String(entityId).replace(/^sensor\./, "").slice(0, 23).split(" ")[0];
  return name.replace(/_(?=..$)/, ".").replace(/_/g, " ").toUpperCase();
}

// What the panel would show now: the saved settings, and sample values where the editor has no live one.
function deviceBarModel(now = new Date()) {
  const settings = editor.settings || {};
  const topbar = settings.topbar || {};
  const pad = (value) => String(value).padStart(2, "0");
  const stockId = topbar.stock_entity_id || "";
  const state = stockId ? editor.states.get(stockId) : undefined;
  const number = Number.parseFloat(state);
  const unit = stockId ? entityDisplayInfo(stockId).unit || "" : "";
  const euro = !Number.isFinite(number) || unit === "" || unit === "€" || unit.toUpperCase() === "EUR";
  return {
    date: `${pad(now.getDate())}.${pad(now.getMonth() + 1)}.${now.getFullYear()}`,
    time: `${pad(now.getHours())}:${pad(now.getMinutes())}`,
    slots: Array.isArray(topbar.left_slots) ? topbar.left_slots : ["date"],
    weather: Boolean(topbar.weather_entity_id),
    stock: stockId ? { symbol: deviceStockSymbol(stockId), value: Number.isFinite(number) ? `${number.toFixed(2)}${euro ? "" : unit}` : "184.02", euro } : null,
    mqtt: settings.mqtt?.enabled === true && Boolean(settings.mqtt?.broker_host),
    alarm: topbar.sonos_alarm_visible === true && Boolean(topbar.sonos_alarm_entity) && Boolean(topbar.sonos_alarm_player),
    crash: editor.crashDump?.present === true,
  };
}

// ui_pages_layout_topbar_left/right() for a view `width` pixels wide: the boxes of everything in the top bar.
// `measure(text, px)` is a text's width, `roles` the text sizes in use.
function deviceTopbarLayout(width, height, model, roles, measure) {
  const narrow = width < 1000;
  const tab5 = Math.max(width, height) === 1280 && Math.min(width, height) === 720;
  const panel4 = width === 720 && height === 720;
  const chipW = narrow ? 52 : 60;
  const gap = tab5 ? 20 : 8;
  const items = [];
  let right = 12; // distance from the right edge
  const place = (kind, w) => { items.push({ kind, x: width - right - w, w }); };
  place("wifi", chipW);
  right += chipW + gap;
  if (model.mqtt) {
    place("mqtt", chipW);
    right += chipW + gap;
  }
  place("ha", chipW);
  right += chipW + gap;
  if (model.crash) place("crash", 32);
  let clockOffset = 0;
  const clockW = narrow ? 88 : 180;
  if (model.alarm) {
    right += chipW + gap; // the warning's place is reserved even while it is hidden
    const alarmW = Math.max(narrow ? 70 : 84, measure("88:88", roles.meta) + 26);
    place("alarm", alarmW);
    const free = width - right - alarmW - (tab5 ? 10 : 6);
    const centred = Math.trunc((width + clockW) / 2);
    if (free < centred) clockOffset = free - centred;
  }
  items.push({ kind: "time", x: Math.trunc((width - clockW) / 2) + clockOffset, w: clockW });

  const maxShown = width < 700 ? 1 : (narrow ? 2 : 3);
  const limit = Math.trunc((width - clockW) / 2) + clockOffset - 8;
  let x = 16;
  let shown = 0;
  for (const [index, slot] of model.slots.slice(0, 3).entries()) {
    if (shown >= maxShown) break;
    if (model.slots.indexOf(slot) !== index) continue;
    let item = null;
    if (slot === "date") {
      const w = width < 700 ? 116 : (narrow ? 148 : 168);
      let px = roles.meta;
      while (px > 16 && measure(model.date, px) > w) px -= 2; // ui_text_fit()
      item = { kind: "date", w, px };
    } else if (slot === "weather" && model.weather) {
      item = { kind: "weather", w: narrow ? 104 : 116 };
    } else if (slot === "stock" && model.stock) {
      const { symbol, value, euro } = model.stock;
      const short = symbol.replace(/(?!^)\..*$/, "");
      const variants = [[symbol, true], [short, true]];
      if (panel4 || tab5) variants.push([short, false], ["", false]);
      const avail = limit - x;
      let need = 0;
      let picked = null;
      for (const [name, sign] of variants) {
        const text = name ? `${name} ${value}` : value;
        const euroShown = euro && sign;
        need = measure(text, roles.meta) + (euroShown ? 3 + measure("€", roles.meta) : 0) + 20;
        picked = { text, euroShown };
        if (need <= avail) break;
      }
      item = { kind: "stock", w: Math.min(need, avail), text: picked.text, euro: picked.euroShown };
    }
    if (!item || x + item.w > limit) continue;
    items.push({ ...item, x });
    x += item.w + 8;
    shown++;
  }
  return items;
}

function deviceTopbarHtml(width, height, model, roles) {
  const status = width < 1000 ? 20 : 24;
  return deviceTopbarLayout(width, height, model, roles, deviceTextWidth).map((item) => {
    const box = `style="left:${item.x}px;width:${item.w}px${item.px ? `;font-size:${item.px}px` : ""}"`;
    const chip = (kind, body) => `<span class="db-chip db-${kind}" ${box}>${body}</span>`;
    switch (item.kind) {
      case "date": return `<span class="db-date" ${box}>${model.date}</span>`;
      case "time": return `<span class="db-time" ${box}>${model.time}</span>`;
      case "wifi": return chip("wifi", deviceGlyph("wifi", 26, "db-on"));
      case "ha": return chip("ha", deviceGlyph("ha", status, "db-on"));
      case "mqtt": return chip("mqtt", deviceGlyph("mqtt", status, "db-on"));
      case "alarm": return chip("alarm", `${deviceGlyph("alarm", 18)}<i>07:00</i>`);
      case "crash": return `<span class="db-crash" ${box}>${deviceGlyph("alert", 26)}</span>`;
      case "weather": return chip("weather", `<b>21°</b>${deviceGlyph("weather", 20)}`);
      default: return chip("stock", `${escapeHtml(item.text)}${item.euro ? "<i>€</i>" : ""}`);
    }
  }).join("");
}

function deviceNavHtml(width, height, pages, selected, roles) {
  const titles = pages.map((page) => String(page.title || page.id || ""));
  const scrolls = height > width && pages.length > 8;
  const navW = scrolls ? 1280 : width;
  const layout = deviceNavLayout(navW, titles.map((title) => deviceTextWidth(title, roles.label)), selected);
  const shown = layout[selected];
  const scroll = scrolls && shown ? Math.max(0, shown.x + shown.w - width) : 0; // lv_obj_scroll_to_view()
  const size = width < 1000 ? 20 : 24;
  return layout.map((tab, index) => {
    const key = pageIconKey(pages[index]);
    const icon = DEVICE_GLYPHS[key] ? deviceGlyph(key, size) : "";
    const home = index === 0;
    const text = tab.showTitle ? titles[index] : (!home && !icon ? String(index + 1) : "");
    const max = home ? tab.w - NAV_BAR.overhead : tab.w - 20 - (icon ? 32 : 0);
    const label = text ? `<span style="max-width:${max}px">${escapeHtml(text)}</span>` : "";
    return `<span class="db-tab${home ? " db-home" : ""}${index === selected ? " is-active" : ""}" style="left:${tab.x - scroll}px;width:${tab.w}px">${icon}${label}</span>`;
  }).join("");
}

function renderDeviceBars() {
  const top = document.getElementById("deviceTopbar");
  const nav = document.getElementById("deviceNavbar");
  if (!top || !nav) return;
  const on = deviceBarsEnabled() && Boolean(editor.layout);
  top.hidden = nav.hidden = !on;
  if (!on) return;
  const roles = { meta: textRoleSize("meta", 20), label: textRoleSize("label", 24), value: textRoleSize("value", 28) };
  const width = CANVAS_WIDTH;
  const height = CANVAS_HEIGHT + 2 * DEVICE_BAR_H;
  for (const bar of [top, nav]) {
    bar.style.width = `${width}px`;
    for (const [role, px] of Object.entries(roles)) bar.style.setProperty(`--db-${role}`, `${px}px`);
  }
  top.innerHTML = deviceTopbarHtml(width, height, deviceBarModel(), roles);
  const pages = editor.layout.pages || [];
  nav.innerHTML = deviceNavHtml(width, height, pages, pages.findIndex((page) => page.id === editor.selectedPageId), roles);
}

// The toggle in the header, the clock and the titles measured again once the panel's font is there.
function initDeviceBars() {
  const toggle = document.getElementById("deviceBarsToggle");
  if (!toggle) return;
  toggle.checked = deviceBarsEnabled();
  toggle.addEventListener("change", () => setDeviceBars(toggle.checked));
  document.fonts?.load?.('500 20px "BETTA Poppins"').then(renderDeviceBars, () => {});
  setInterval(() => { if (deviceBarsEnabled()) renderDeviceBars(); }, 30000);
  renderDeviceBars();
  updateCanvasScale();
}
