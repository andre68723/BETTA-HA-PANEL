/* SPDX-License-Identifier: LicenseRef-FNCL-1.1
 * Copyright (c) 2026 andre68723 -- see docs/release-notes.md
 */
// One page as a JSON file, to copy it to another panel. The file is marked with its own format name so it cannot be
// taken for a whole layout. Importing fills the selected page (after asking, unless it is blank); only Save writes it.
const PAGE_FILE_FORMAT = "betta-panel-page";
const PAGE_FILE_VERSION = 1;
const PAGE_TITLE_MAX = 63;

// The page as the canvas shows it; the Tab5's other orientation is not part of the file.
function buildPageFile(page) {
  const copy = JSON.parse(JSON.stringify(page));
  for (const widget of copy.widgets || []) {
    delete widget.landscape_rect;
    delete widget.portrait_rect;
  }
  return {
    format: PAGE_FILE_FORMAT,
    version: PAGE_FILE_VERSION,
    canvas: { width: CANVAS_WIDTH, height: CANVAS_HEIGHT },
    ...(editor.layout.orientation ? { orientation: editor.layout.orientation } : {}),
    page: copy,
  };
}

// The one text of a page: shown in the configuration view, copied and downloaded.
function pageFileText(page) {
  return page ? JSON.stringify(buildPageFile(page), null, 2) : "";
}

// Energy fields apply on change; read them once more so nothing typed is missing from the file.
function currentPageFileText() {
  const page = selectedPage();
  if (!page) return "";
  if (isEnergyPage(page)) applyEnergyPageConfig({ render: false });
  normalizeLayoutWidgets(editor.layout);
  return pageFileText(page);
}

function pageFileName(page) {
  return `betta-page-${sanitizeIdPart(page.title || page.id)}-${new Date().toISOString().slice(0, 10)}.json`;
}

// The result of Copy stays beside the button until the shown text changes.
function showCopyNote(text) {
  const note = document.getElementById("pageCopyNote");
  if (note) note.textContent = text;
  document.getElementById("pageCopyBtn")?.classList?.toggle("is-done", text === t("layout.page.copied"));
}

function exportPage() {
  const page = selectedPage();
  if (!page) return;
  const blob = new Blob([currentPageFileText()], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = pageFileName(page);
  a.click();
  URL.revokeObjectURL(url);
}

function parsePageFile(text) {
  // Indented files are larger than the stored layout; this only keeps absurd input out of the parser.
  if (layoutJsonBytes(text) > MAX_LAYOUT_BYTES * 4) throw new Error(t("layout.page.too_large"));
  const file = JSON.parse(text);
  if (Array.isArray(file?.pages)) throw new Error(t("layout.page.is_layout"));
  if (file?.format !== PAGE_FILE_FORMAT) throw new Error(t("layout.page.invalid"));
  if (file.version !== PAGE_FILE_VERSION) throw new Error(t("layout.page.version"));
  const { canvas, page } = file;
  if (!(canvas?.width > 0 && canvas?.height > 0) || !page || typeof page !== "object" || Array.isArray(page)) {
    throw new Error(t("layout.page.invalid"));
  }
  if (![undefined, "", "dashboard", ENERGY_PAGE_TYPE, HOUSE_PAGE_TYPE].includes(page.type)) {
    throw new Error(t("layout.page.type"));
  }
  validateLayoutStructure({ pages: [page] }); // the page on its own: ids and widget limit
  return file;
}

function importedPageTitle(title, pages) {
  const used = new Set(pages.map((page) => page.title || page.id));
  const suffix = t("layout.pages.copy_suffix");
  let result = title.slice(0, PAGE_TITLE_MAX);
  while (used.has(result)) result = `${result.slice(0, PAGE_TITLE_MAX - suffix.length)}${suffix}`;
  return result;
}

// Differences of the source panel worth a warning: orientation, or a canvas of another size. A portrait canvas grows
// with its content, so only its width counts there.
function pageCanvasWarning(file) {
  const orientationOf = (width, height, stored) => stored || (width >= height ? "landscape" : "portrait");
  const from = orientationOf(file.canvas.width, file.canvas.height, file.orientation);
  const to = orientationOf(CANVAS_WIDTH, CANVAS_HEIGHT, editor.layout.orientation);
  const sameSize = file.canvas.width === CANVAS_WIDTH && (to === "portrait" || file.canvas.height === CANVAS_HEIGHT);
  if (from === to && sameSize) return "";
  return t(from === to ? "layout.page.warn_canvas" : "layout.page.warn_orientation",
    { from: `${file.canvas.width}x${file.canvas.height}`, to: `${CANVAS_WIDTH}x${CANVAS_HEIGHT}` });
}

// A new, untouched page: nothing is lost when the import replaces it.
function isBlankPage(page) {
  if (isEnergyPage(page)) return false;
  return isHousePage(page) ? !page.house?.rooms?.length : !page.widgets?.length;
}

// Fills the selected page with the file's page. The page keeps its ID; returns false when the user declines.
function importPageFromText(text) {
  const file = parsePageFile(text);
  const target = selectedPage();
  if (!target) return false;
  if (!isBlankPage(target) &&
      !window.confirm(t("layout.page.confirm_replace", { name: target.title || target.id }))) return false;
  layoutHistoryBoundary();
  const candidate = JSON.parse(JSON.stringify(editor.layout));
  const index = candidate.pages.findIndex((entry) => entry.id === target.id);
  const others = candidate.pages.filter((entry) => entry.id !== target.id);
  const page = JSON.parse(JSON.stringify(file.page));
  page.id = target.id;
  page.title = importedPageTitle(String(page.title || target.title || page.id), others);

  const widgets = isFixedPage(page) ? [] : page.widgets;
  const taken = new Set(others.flatMap((entry) => (entry.widgets || []).map((widget) => widget.id)));
  const own = new Set(widgets.map((widget) => widget.id));
  candidate.pages[index] = page;
  page.widgets = [];
  for (const widget of widgets) {
    if (taken.has(widget.id)) widget.id = createWidgetIdForPage(page, widget.type, [...taken, ...own]);
    taken.add(widget.id);
    delete widget.landscape_rect;
    delete widget.portrait_rect;
    // The panel rejects a portrait position outside its limits on Save; fit it here instead.
    if (candidate.orientation === "portrait" && widget.rect) {
      widget.rect = clampRectToCanvas(widget.rect, widgetSizeType(widget));
      widget.portrait_rect = { ...widget.rect };
    }
  }
  page.widgets = widgets;
  normalizeLayoutWidgets(candidate);
  validateLayoutStructure(candidate);
  const bytes = layoutStoredBytes(candidate);
  if (bytes > MAX_LAYOUT_BYTES) throw new Error(t("layout.status.too_large", { size: bytes, max: MAX_LAYOUT_BYTES }));

  const notes = [t("layout.page.imported", { name: page.title }), pageCanvasWarning(file)];
  const outside = countWidgetsOutsideCanvas({ pages: [page] });
  if (outside > 0) notes.push(t("layout.page.warn_outside", { count: outside }));
  editor.layout = candidate;
  editor.selectedWidgetId = null;
  renderAll();
  setStatus(notes.filter(Boolean).join(" "));
  if (isEnergyPage(page)) void loadEnergyPreview();
  return true;
}

// Read-only view of the selected page in place of the preview; renderCanvas() keeps it current.
function renderPageConfig() {
  const code = document.getElementById("pageConfigJson");
  if (!code || editor.canvasView !== "config") return;
  const page = selectedPage();
  const text = pageFileText(page);
  if (code.textContent !== text) { // an unchanged text keeps the user's selection
    code.textContent = text;
    showCopyNote("");
  }
  const name = document.getElementById("pageConfigName");
  if (name) name.textContent = page ? pageFileName(page) : "";
  for (const id of ["pageCopyBtn", "pageExportBtn"]) document.getElementById(id).disabled = !text;
}

function setCanvasView(view) {
  editor.canvasView = view;
  const config = view === "config";
  document.getElementById("layoutImageCopyBtn").hidden = config;
  document.getElementById("layoutImageStatus").hidden = config;
  document.getElementById("canvasStage").hidden = config;
  el.canvasWrap.classList.toggle("config", config);
  showCopyNote("");
  document.getElementById("pageConfigView").hidden = !config;
  document.getElementById("canvasViewPreviewBtn").setAttribute("aria-pressed", String(!config));
  document.getElementById("canvasViewConfigBtn").setAttribute("aria-pressed", String(config));
  if (config) {
    deselectWidget(); // Delete and the arrow keys must not change a tile that is out of sight
    currentPageFileText();
    renderPageConfig();
  } else {
    renderCanvas();
  }
}

// The panel serves the editor over plain http, where navigator.clipboard does not exist: copy from a hidden field then.
async function copyText(text) {
  if (window.isSecureContext && navigator.clipboard) {
    try {
      await navigator.clipboard.writeText(text);
      return true;
    } catch (_) { /* permission refused: try the field */ }
  }
  const focused = document.activeElement;
  const field = document.createElement("textarea");
  field.value = text;
  field.setAttribute("readonly", "");
  field.style.position = "fixed";
  field.style.opacity = "0";
  document.body.appendChild(field);
  field.select();
  let copied = false;
  try {
    copied = document.execCommand("copy");
  } catch (_) { /* unsupported */ }
  field.remove();
  focused?.focus?.();
  return copied;
}

async function copyPageConfig() {
  const text = currentPageFileText();
  if (!text) return;
  if (await copyText(text)) {
    showCopyNote(t("layout.page.copied"));
    return;
  }
  // Last resort: leave the text selected for Ctrl/Cmd+C.
  window.getSelection?.().selectAllChildren(document.getElementById("pageConfigJson"));
  showCopyNote(t("layout.page.copy_failed"));
}

function bindPageTransfer() {
  const exportButton = document.getElementById("pageExportBtn");
  if (!exportButton) return;
  const file = document.getElementById("pageImportFile");
  const paste = document.getElementById("pageImportPaste");
  const apply = document.getElementById("pageImportBtn");
  paste.oninput = () => { apply.disabled = !paste.value.trim(); };
  document.getElementById("pageImportFileBtn").onclick = () => file.click();
  const load = (text) => {
    try {
      if (importPageFromText(text)) paste.value = "";
      apply.disabled = !paste.value.trim();
    } catch (err) {
      setStatus(t("layout.page.import_failed", { error: err.message }), true);
    }
  };
  exportButton.onclick = exportPage;
  document.getElementById("pageCopyBtn").onclick = () => void copyPageConfig();
  document.getElementById("canvasViewPreviewBtn").onclick = () => setCanvasView("preview");
  document.getElementById("canvasViewConfigBtn").onclick = () => setCanvasView("config");
  apply.onclick = () => {
    if (paste.value.trim()) load(paste.value.trim());
  };
  file.onchange = async () => {
    const chosen = file.files?.[0];
    if (!chosen) return;
    const text = await chosen.text();
    file.value = ""; // the same file can be imported again
    load(text);
  };
}
