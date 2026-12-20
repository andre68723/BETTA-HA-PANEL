/* SPDX-License-Identifier: LicenseRef-FNCL-1.1 | Copyright (c) 2026 andre68723 */

function canWriteImageClipboard() {
  return Boolean(window.isSecureContext && navigator.clipboard?.write && typeof ClipboardItem === "function");
}

async function writeImageClipboard(png) {
  if (!canWriteImageClipboard()) return false;
  try {
    // Safari requires starting the write in the click handler, before awaiting the PNG.
    await navigator.clipboard.write([new ClipboardItem({ "image/png": png })]);
    return true;
  } catch (_) {
    return false;
  }
}

function pngFromImage(image, width = image.naturalWidth, height = image.naturalHeight) {
  const canvas = document.createElement("canvas");
  canvas.width = width;
  canvas.height = height;
  canvas.getContext("2d").drawImage(image, 0, 0, width, height);
  return new Promise((resolve, reject) => {
    canvas.toBlob((blob) => blob ? resolve(blob) : reject(new Error("PNG encoding failed")), "image/png");
  });
}

async function pngFromUrl(url) {
  const image = new Image();
  image.src = url;
  await image.decode();
  return pngFromImage(image);
}

function layoutImageSource() {
  const stage = document.getElementById("canvasStage").cloneNode(true);
  const height = CANVAS_HEIGHT + (deviceBarsEnabled() ? 2 * DEVICE_BAR_H : 0);
  stage.style.width = `${CANVAS_WIDTH}px`;
  stage.style.height = `${height}px`;
  stage.style.setProperty("--canvas-scale", "1");
  stage.querySelector("#canvas").style.top = deviceBarsEnabled() ? `${DEVICE_BAR_H}px` : "0";
  stage.querySelector("#deviceNavbar").style.top = `${CANVAS_HEIGHT + DEVICE_BAR_H}px`;

  // Use the active editor CSS so styles, fonts, SVG icons and pseudo-elements match the preview.
  // An SVG used as an image renders this subtree without scripts or external requests.
  const svgNs = "http://www.w3.org/2000/svg";
  const svg = document.createElementNS(svgNs, "svg");
  svg.setAttribute("width", CANVAS_WIDTH);
  svg.setAttribute("height", height);
  svg.setAttribute("data-theme", document.documentElement.dataset.theme || "");
  svg.style.cssText = document.documentElement.style.cssText;
  const style = document.createElementNS(svgNs, "style");
  style.textContent = Array.from(document.styleSheets)
    .filter((sheet) => !sheet.disabled && (!sheet.href || new URL(sheet.href).origin === location.origin))
    .flatMap((sheet) => Array.from(sheet.cssRules, (rule) => rule.cssText))
    .join("\n");
  const content = document.createElementNS(svgNs, "foreignObject");
  content.setAttribute("width", CANVAS_WIDTH);
  content.setAttribute("height", height);
  const body = document.body.cloneNode(false);
  body.append(stage);
  body.style.margin = "0";
  svg.append(style, content);
  content.append(body);
  return "data:image/svg+xml;charset=utf-8," + encodeURIComponent(new XMLSerializer().serializeToString(svg));
}

function showLayoutImage(png) {
  const dialog = document.getElementById("layoutImageDialog");
  const image = document.getElementById("layoutImage");
  const url = URL.createObjectURL(png);
  image.src = url;
  dialog.addEventListener("close", () => {
    image.removeAttribute("src");
    URL.revokeObjectURL(url);
  }, { once: true });
  dialog.showModal();
}

async function copyLayoutImage() {
  const button = document.getElementById("layoutImageCopyBtn");
  const status = document.getElementById("layoutImageStatus");
  button.setAttribute("aria-disabled", "true");
  status.textContent = t("image_copy.preparing");
  const png = Promise.resolve().then(() => pngFromUrl(layoutImageSource()));
  try {
    const copied = await writeImageClipboard(png);
    if (copied) status.textContent = t("image_copy.copied");
    else {
      showLayoutImage(await png);
      status.textContent = "";
    }
  } catch (_) {
    status.textContent = t("image_copy.layout_error");
  } finally {
    button.removeAttribute("aria-disabled");
  }
}

function initLayoutImageCopy() {
  const button = document.getElementById("layoutImageCopyBtn");
  if (!button) return;
  button.onclick = () => {
    if (!button.hasAttribute("aria-disabled")) void copyLayoutImage();
  };
}
