// SPDX-License-Identifier: LicenseRef-FNCL-1.1 | Copyright (c) 2026 andre68723
import { test } from "node:test";
import assert from "node:assert/strict";
import { loadEditor } from "./load_editor.mjs";

test("secure image copy passes a pending PNG to the clipboard during the click", async () => {
  const { run } = loadEditor();
  run(`
    window.isSecureContext = true;
    globalThis.ClipboardItem = class {
      constructor(data) { this.data = data; }
    };
    globalThis.png = new Promise((resolve) => { globalThis.finishPng = resolve; });
    navigator.clipboard = {
      write([item]) {
        globalThis.written = item.data;
        return item.data["image/png"];
      },
    };
    globalThis.result = writeImageClipboard(png);
  `);
  assert.equal(run('written["image/png"] === png'), true);
  run('finishPng("encoded PNG")');
  assert.equal(await run("result"), true);
  run('navigator.clipboard.write = () => Promise.reject(new Error("denied"))');
  assert.equal(await run("writeImageClipboard(png)"), false);
});

test("insecure live image copy offers manual copy only when a screenshot is shown", async () => {
  const { run } = loadEditor();
  run(`
    globalThis.copyStatus = { textContent: "" };
    document.getElementById = (id) => id === "liveViewCopyStatus" ? copyStatus : null;
    editor.i18nMap = WEB_I18N_BUILTIN.en;
    window.isSecureContext = false;
  `);
  await run("liveViewCopy()");
  assert.equal(run("copyStatus.textContent"), "");
  await run('liveView.current = { url: "blob:shown" }; liveViewCopy()');
  assert.match(run("copyStatus.textContent"), /choose Copy Image/);
  run("liveView.current = null; liveViewClose()");
  assert.equal(run("copyStatus.textContent"), "");
});
