// SPDX-License-Identifier: LicenseRef-FNCL-1.1
// Copyright (c) 2026 andre68723 -- see docs/release-notes.md
import { test } from 'node:test';
import assert from 'node:assert/strict';
import { loadEditor } from './load_editor.mjs';

// Rendering is stubbed; the real file format, validation, normalization and history run together.
function setup(size) {
  const { run } = loadEditor(size);
  run(`
    globalThis.messages = [];
    setStatus = (text) => messages.push(text);
    renderAll = () => { normalizeLayoutWidgets(editor.layout); markDirty(); };
    loadEnergyPreview = async () => {};
    globalThis.Blob = class { constructor(parts) { this.size = layoutJsonBytes(parts.join('')); } };
    hideUndoToast = () => {}; closeWidgetActions = () => {};
    editor.activePane = 'layout';
    editor.layout = { pages: [
      { id: 'page_1', title: 'Living', widgets: [
        { id: 'page_1_sensor_1', type: 'sensor', title: 'T', entity_id: 'sensor.t', rect: { x: 0, y: 0, w: 300, h: 200 } } ] },
    ] };
    editor.selectedPageId = 'page_1';
    clearDirty();
    layoutHistoryReset();
    globalThis.file = () => buildPageFile(editor.layout.pages[0]);
    globalThis.load = (value) => importPageFromText(typeof value === 'string' ? value : JSON.stringify(value));
    globalThis.questions = []; globalThis.answer = true;
    window.confirm = (text) => { questions.push(text); return answer; };
    globalThis.blankPage = () => {
      editor.layout.pages.push({ id: 'page_' + (editor.layout.pages.length + 1), title: 'New', widgets: [] });
      editor.selectedPageId = editor.layout.pages.at(-1).id;
      renderAll();
    };
  `);
  return run;
}

test('the export is marked and leaves out the other orientation', () => {
  const run = setup();
  run(`editor.layout.pages[0].widgets[0].portrait_rect = { x: 0, y: 0, w: 300, h: 200 };`);
  const file = JSON.parse(run('JSON.stringify(file())'));
  assert.equal(file.format, 'betta-panel-page');
  assert.equal(file.version, 1);
  assert.deepEqual(file.canvas, { width: 1280, height: 680 });
  assert.equal(file.page.id, 'page_1');
  assert.equal('portrait_rect' in file.page.widgets[0], false);
  assert.equal('pages' in file, false);
});

test('import fills a blank page without asking, with new widget IDs and a copy title, and can be undone', () => {
  const run = setup();
  run('globalThis.exported = file(); blankPage(); globalThis.before = layoutSnapshot(); load(exported);');
  const pages = JSON.parse(run('JSON.stringify(editor.layout.pages)'));
  assert.equal(pages.length, 2);
  assert.deepEqual(pages[0], JSON.parse(run('before')).pages[0]);
  assert.equal(pages[1].id, 'page_2');
  assert.equal(pages[1].title, 'Living (copy)');
  assert.notEqual(pages[1].widgets[0].id, pages[0].widgets[0].id);
  assert.equal(run('questions.length'), 0);
  assert.equal(run('editor.dirty'), true);
  assert.match(run('messages.at(-1)'), /not saved yet/);
  assert.doesNotMatch(run('messages.at(-1)'), /canvas|outside/);
  run('layoutHistoryStep(-1);');
  assert.equal(run('layoutSnapshot()'), run('before'));
});

test('a page with content is only replaced after confirming, and keeps its own IDs on itself', () => {
  const run = setup();
  run(`globalThis.exported = file(); exported.page.title = 'Living'; globalThis.before = layoutSnapshot(); answer = false;`);
  assert.equal(run('load(exported)'), false);
  assert.match(run('questions[0]'), /Living/);
  assert.equal(run('layoutSnapshot()'), run('before'));
  assert.equal(run('answer = true; load(exported)'), true);
  assert.equal(run('editor.layout.pages.length'), 1);
  assert.equal(run('editor.layout.pages[0].title'), 'Living');
  assert.equal(run('editor.layout.pages[0].widgets[0].id'), 'page_1_sensor_1');
});

test('unused IDs and titles are kept', () => {
  const run = setup();
  run(`blankPage(); load({ ...file(), page: { id: 'kitchen', title: 'Kitchen', widgets: [
    { id: 'kitchen_sensor_1', type: 'sensor', entity_id: 'sensor.k', rect: { x: 0, y: 0, w: 300, h: 200 } } ] } });`);
  assert.equal(run('editor.layout.pages[1].id'), 'page_2');
  assert.equal(run('editor.layout.pages[1].title'), 'Kitchen');
  assert.equal(run('editor.layout.pages[1].widgets[0].id'), 'kitchen_sensor_1');
});

test('a larger source canvas and widgets outside the area are reported', () => {
  const big = setup();
  big('globalThis.exported = file(); blankPage(); exported.page.widgets[0].rect.x = 900; CANVAS_WIDTH = 720; CANVAS_HEIGHT = 600; load(exported);');
  assert.match(big('messages.at(-1)'), /1280x680 canvas, this panel has 720x600/);
  assert.match(big('messages.at(-1)'), /1 widget\(s\) sit outside/);
});

test('a Tab5 portrait editor fits the widgets and stores them as portrait positions', () => {
  const run = setup();
  run(`globalThis.exported = file(); exported.page.widgets[0].rect.x = 900;
    blankPage(); editor.layout.orientation = 'portrait'; CANVAS_WIDTH = 720; CANVAS_HEIGHT = 1160; load(exported);`);
  const widget = JSON.parse(run('JSON.stringify(editor.layout.pages[1].widgets[0])'));
  assert.ok(widget.rect.x + widget.rect.w <= 720);
  assert.deepEqual(widget.portrait_rect, widget.rect);
  assert.match(run('messages.at(-1)'), /other orientation/);
});

test('energy and room overview pages are copied with their settings', () => {
  const run = setup();
  run(`blankPage(); load({ ...file(), page: { id: 'e', title: 'Energy', type: 'energy_dashboard', energy: { source: 'ha_energy' }, widgets: [] } });
    blankPage(); load({ ...file(), page: { id: 'h', title: 'Rooms', type: 'house_dashboard',
      house: { rooms: [{ name: 'Bath', entity_id: 'sensor.bath' }] }, widgets: [] } });`);
  assert.equal(run('editor.layout.pages[1].type'), 'energy_dashboard');
  assert.equal(run('editor.layout.pages[1].energy.source'), 'ha_energy');
  assert.equal(run('editor.layout.pages[2].house.rooms[0].name'), 'Bath');
  assert.equal(run('questions.length'), 0);
});

test('wrong files and exceeded limits change nothing', () => {
  const run = setup();
  run('globalThis.before = layoutSnapshot();');
  const rejects = (code, pattern) => {
    assert.throws(() => run(code), pattern);
    assert.equal(run('layoutSnapshot()'), run('before'));
  };
  rejects('load(editor.layout)', /whole-layout file/);
  rejects('load({ hello: 1 })', /Not a BETTA page file/);
  rejects("load('nonsense')", /JSON/);
  rejects('load({ ...file(), version: 2 })', /unknown format version/);
  rejects("load({ ...file(), page: { id: 'x', type: 'other' } })", /Unknown page type/);
  rejects("load({ ...file(), page: { id: 'x', widgets: [{ id: 'a', type: 'sensor' }, { id: 'a', type: 'sensor' }] } })", /ID/i);
  run('MAX_LAYOUT_BYTES = layoutStoredBytes(editor.layout) - 1;');
  rejects('load(file())', /too large/);
  run('MAX_LAYOUT_BYTES = 32 * 1024;');
  rejects('importLayoutFromText(JSON.stringify(file()))', /page file/);
});

test('the configuration view shows the export text with unsaved changes', () => {
  const run = setup();
  run(`globalThis.code = { textContent: '' };
    document.getElementById = (id) => id === 'pageConfigJson' ? code : { disabled: false };
    editor.canvasView = 'config'; editor.layout.pages[0].title = 'Unsaved'; renderPageConfig();`);
  assert.equal(run('code.textContent'), run('pageFileText(selectedPage())'));
  assert.equal(JSON.parse(run('code.textContent')).page.title, 'Unsaved');
});

test('copying works without navigator.clipboard (plain http)', async () => {
  const run = setup();
  run(`globalThis.copied = [];
    window.isSecureContext = false;
    globalThis.note = { textContent: '' }; globalThis.done_ = false;
    document.getElementById = (id) => id === 'pageCopyNote' ? note
      : { classList: { toggle: (name, on) => { done_ = on; } } };
    document.body = { appendChild(field) { globalThis.field = field; } };
    document.createElement = () => ({ style: {}, setAttribute() {}, select() {}, remove() { this.gone = true; } });
    document.execCommand = (command) => { copied.push([command, field.value]); return true; };
    globalThis.done = copyPageConfig();`);
  await run('done');
  assert.equal(run('copied[0][0]'), 'copy');
  assert.equal(run('copied[0][1]'), run('pageFileText(selectedPage())'));
  assert.equal(run('field.gone'), true);
  assert.match(run('note.textContent'), /copied/);
  assert.equal(run('done_'), true);
});
