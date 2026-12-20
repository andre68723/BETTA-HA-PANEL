// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
import { test } from "node:test";
import assert from "node:assert/strict";
import { execFileSync, spawnSync } from "node:child_process";
import fs from "node:fs";
import os from "node:os";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { loadEditor } from "./load_editor.mjs";

const ROOT = path.join(path.dirname(fileURLToPath(import.meta.url)), "../..");

test("Panel bars: off by default, remembered by the browser", () => {
  const { run } = loadEditor();
  run(`
    const store = new Map();
    window.localStorage = { getItem: k => store.get(k) ?? null, setItem: (k, v) => store.set(k, String(v)), removeItem: k => store.delete(k) };
  `);
  assert.equal(run("deviceBarsEnabled()"), false);
  run("setDeviceBars(true)");
  assert.equal(run("deviceBarsEnabled()"), true);
  run("setDeviceBars(false)");
  assert.equal(run("store.size"), 0);
});

test("Panel bars: the tabs sit where nav_layout.c puts them", { skip: spawnSync("cc", ["--version"]).status !== 0 }, () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), "betta-nav-"));
  const driver = path.join(dir, "driver.c");
  fs.writeFileSync(driver, `#include <stdio.h>
#include <stdlib.h>
#include "ui/nav_layout.h"
int main(int argc, char **argv) {
  int w[NAV_MAX_TABS] = {0}; int n = argc - 3;
  for (int i = 0; i < n; i++) w[i] = atoi(argv[3 + i]);
  nav_layout_t l; nav_layout_compute(&l, atoi(argv[1]), n, atoi(argv[2]), w);
  for (int i = 0; i < l.count; i++) printf("%d,%d,%d;", l.tab[i].x, l.tab[i].w, l.tab[i].show_title);
  return 0;
}`);
  const binary = path.join(dir, "driver");
  execFileSync("cc", ["-I", path.join(ROOT, "main"), driver, path.join(ROOT, "main/ui/nav_layout.c"), "-o", binary]);
  const { run } = loadEditor();
  try {
    for (const screen of [480, 720, 800, 1280]) {
      for (let pages = 1; pages <= 12; pages++) {
        for (const title of [30, 90, 260]) {
          const widths = Array.from({ length: pages }, (_, i) => title + (i * 17) % 70);
          const selected = pages % 3;
          const expected = execFileSync(binary, [screen, selected, ...widths].map(String), { encoding: "utf8" });
          const actual = run(`deviceNavLayout(${screen}, ${JSON.stringify(widths)}, ${selected})
            .map(tab => [tab.x, tab.w, Number(tab.showTitle)].join()).join(";") + ";"`);
          assert.equal(actual, expected, `${screen} px, ${pages} pages, title ${title}`);
        }
      }
    }
  } finally {
    fs.rmSync(dir, { recursive: true, force: true });
  }
});

test("Panel bars: the top bar shows what fits left of the clock", () => {
  const { run } = loadEditor();
  run(`
    const roles = { meta: 20 };
    const measure = (text, px) => Math.round(text.length * px * 0.5);
    const model = { date: "05.10.2026", slots: ["date", "weather", "stock"], weather: true,
      stock: { symbol: "SAP.DE", value: "184.02", euro: true }, mqtt: true, alarm: false, crash: false };
    globalThis.kinds = (w, h, extra = {}) => deviceTopbarLayout(w, h, { ...model, ...extra }, roles, measure).map(i => i.kind).join();
  `);
  assert.equal(run("kinds(720, 720)"), "wifi,mqtt,ha,time,date,weather"); // two left items on 720 px
  assert.equal(run("kinds(1280, 800)"), "wifi,mqtt,ha,time,date,weather,stock");
  assert.equal(run("kinds(480, 800, { mqtt: false })"), "wifi,ha,time,date"); // one on a narrow screen
  assert.equal(run("kinds(720, 720, { weather: false, crash: true })"), "wifi,mqtt,ha,crash,time,date,stock");
});
