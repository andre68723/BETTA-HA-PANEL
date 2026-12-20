// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Editing marks of canvas tiles: tiles touch each other, so nothing may be drawn outside a tile.
import test from "node:test";
import assert from "node:assert/strict";
import { readFileSync, readdirSync } from "node:fs";

const www = new URL("../../components/webui/www/", import.meta.url);
const files = ["styles.css", ...readdirSync(new URL("css/", www)).map((name) => `css/${name}`)];
const css = files.map((name) => readFileSync(new URL(name, www), "utf8")).join("\n").replace(/\/\*[\s\S]*?\*\//g, "");
const rules = [...css.matchAll(/([^{}]+)\{([^{}]*)\}/g)].map(([, selector, body]) => ({ selector: selector.trim(), body }));
const marks = rules.filter(({ selector }) => /(widget-box|empty-tile)/.test(selector)
  && /(selected|focus|dragging|resizing|overlapping|empty-tile-ring)/.test(selector)
  && !/(control-selected|tp-)/.test(selector));
const shadows = [...css.matchAll(/--mark-(?!seam)[a-z-]+:\s*([^;]+);/g)].map(([, value]) => value);

test("editing marks never reach outside their tile", () => {
  assert.ok(marks.length > 5 && shadows.length === 4);
  for (const { selector, body } of marks) {
    for (const [, offset] of body.matchAll(/outline-offset:\s*([^;]+)/g)) assert.match(offset, /^-/, selector);
    if (/outline:(?!\s*none)/.test(body)) assert.match(css, /\.overlapping \{[^}]*outline-offset: -3px/, selector);
    for (const [, value] of body.matchAll(/box-shadow:\s*([^;]+)/g)) assert.match(value, /^var\(--mark-/, selector);
    assert.doesNotMatch(body, /transform:/, selector);
  }
  for (const value of shadows) {
    for (const layer of value.split(/,(?![^(]*\))/)) assert.match(layer.trim(), /^inset 0 0 0 \d+px /);
  }
});

test("marks lie above the tile content and do not take the pointer from the resize corner", () => {
  const overlay = marks.find(({ selector }) => selector.endsWith("::after") && /content:/.test(rules.find((r) => r.selector === selector).body));
  assert.ok(overlay);
  assert.match(overlay.body, /inset: 0;/);
  assert.match(overlay.body, /pointer-events: none/);
  assert.match(overlay.body, /z-index: 20/);
});
