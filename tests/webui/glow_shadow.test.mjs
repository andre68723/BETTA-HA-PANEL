// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
import { test } from "node:test";
import assert from "node:assert/strict";
import fs from "node:fs";

test("Glow tiles cast nothing onto their neighbours", () => {
  const css = fs.readFileSync(new URL("../../components/webui/www/css/style-glow.css", import.meta.url), "utf8");
  const tile = css.match(/#canvas \.widget-box \{([^}]*)\}/)[1];
  assert.match(tile, /box-shadow:\s*inset /);
});
