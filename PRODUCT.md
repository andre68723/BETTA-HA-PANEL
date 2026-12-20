# Product

<!-- impeccable:product-schema 1 -->

## Platform

web

## Users

The owner and the household. The owner configures the dashboard in the browser editor; everyone else only taps the
wall panel and never sees the editor. Interface languages: English and German.

## Product Purpose

BETTA HA Panel is ESP-IDF firmware for ESP32-P4 wall panels with a Home Assistant dashboard that is laid out at run
time. It has two user interfaces that must agree with each other:

- **On-device UI** (LVGL 9, C): the dashboard on the panel. Fixed resolutions: panel4 720 × 720, Tab5 1280 × 720
  (portrait 720 × 1280), panel10 and paneljc 1280 × 800. Touch operation, dense information, readable from where the
  panel hangs. Four selectable appearances: Flat, Glow (default for new installations), Glass, Matte.
- **Web editor** (HTML, CSS, JavaScript, no framework): edits pages, widgets and settings on a desktop or tablet. Its
  canvas previews each tile with the panel's geometry and text roles (`tilePreviewMarkup`); the LVGL simulator is the
  reference render.

Success: a household member finds and operates a control at a glance; the owner can arrange a page without guessing
how it will look on the panel.

## Operating Context

Panels are wall-mounted and checked in passing. The viewing distance has not been measured; judge legibility on the
real device. The editor is opened rarely, mostly on a desktop, sometimes on a phone or tablet for a quick change.
Review of the device UI uses SDL simulator renders (`scripts/simulator.sh`, `scripts/layout_report.sh`); these show
layout fit, not hardware behavior.

## Capabilities and Constraints

- Touch targets on the panel aim for at least 44 px effective size; the top-bar chips extend their hit area beyond the
  frame.
- Fixed pixel geometry per variant; the editor previews follow it. Widget text uses semantic roles
  (`hero`, `key`, `value`, `label`, `meta`), never fixed pixel sizes.
- Memory and task limits shape the UI (PSRAM, LVGL lock rules); see `AGENTS.md` and `docs/development/`.
- Panel10 and paneljc-v2 are compile-checked only.

## Brand Commitments

The project is a fork of an upstream project (baseline v0.8.2 by Cpt_Kirk); attribution and SPDX headers stay.
Typeface on the panel and in the editor preview: Poppins (OFL), see `main/ui/fonts/README.md`. No further brand
assets were confirmed.

## Evidence on Hand

Public simulator renders and documentation captures in `docs/img/` (synthetic data). No user research, usage data or
photographs of the installed panels are in the repository; none may be invented.

## Product Principles

1. The panel is for the household, the editor for the owner: device screens never need an explanation.
2. The editor preview and the LVGL render describe the same tile: structure and geometry agree.
3. A style changes the surface, never legibility: text and tracks keep their contrast in every style and theme.
4. State is always visible: unavailable, stale or offline is shown, not hidden.
5. Public material uses synthetic data; no personal names, locations or addresses.

## Accessibility & Inclusion

Text contrast at least 4.5:1 (3:1 for large text) in every built-in theme and style; editor interface text at least
11 px; editor controls reachable by keyboard. German and English text must fit the same geometry.
