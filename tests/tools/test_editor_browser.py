# SPDX-License-Identifier: LicenseRef-FNCL-1.1
# Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md
"""Keyboard and accessibility behaviour of the web editor in a real browser (Playwright, Chromium).

The Node tests run the editor scripts in a VM without layout or focus. This drives the local editor server with
synthetic data. It skips itself where Playwright or a browser is missing:

    uv run --locked --group screenshots python -m unittest discover -s tests/tools -p 'test_editor_browser.py'
"""
import io
import re
import sys
import tempfile
import threading
import unittest
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools'))

try:
    from PIL import Image, ImageChops
    from playwright.sync_api import sync_playwright
except ImportError:  # pragma: no cover - depends on the environment
    sync_playwright = None

from editor_local import build_server

DIALOGS = [
    # (overlay id, opener script)
    ('addTileOverlay', 'openAddTileDialog()'),
    ('lightEntityPickerOverlay', "openLightEntityPicker('light_tile')"),
    ('roomImportOverlay', 'openRoomImportPicker()'),
]


@unittest.skipIf(sync_playwright is None, 'Playwright is not installed (uv run --group screenshots)')
class EditorBrowserTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temp = tempfile.TemporaryDirectory()
        cls.server = build_server(port=0, state_path=Path(cls.temp.name) / 'state.json', all_widgets=True, reset=True)
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()
        cls.url = f'http://127.0.0.1:{cls.server.server_port}/'
        cls.pw = sync_playwright().start()
        try:
            cls.browser = cls.pw.chromium.launch(headless=True)
        except Exception as error:  # browser binary missing
            cls.pw.stop()
            cls.server.shutdown()
            cls.server.server_close()
            cls.temp.cleanup()
            raise unittest.SkipTest(f'No Chromium for Playwright: {error}')

    @classmethod
    def tearDownClass(cls):
        cls.browser.close()
        cls.pw.stop()
        cls.server.shutdown()
        cls.server.server_close()
        cls.thread.join()
        cls.temp.cleanup()

    def open_editor(self, width=1440, height=900):
        page = self.browser.new_page(viewport={'width': width, 'height': height})
        self.addCleanup(page.close)
        page.goto(self.url, wait_until='networkidle')
        page.wait_for_function('() => editor.editorStarted && editor.entities.length > 0')
        return page

    def test_vacuum_registry_sources_and_manual_selection_at_phone_width(self):
        page = self.open_editor(390, 844)
        q8, multi, missing, slow = ('vacuum.roborock_q8_max', 'vacuum.two_maps', 'vacuum.legacy', 'vacuum.slow')
        results = {
            q8: [
                dict(id='image.erdgeschoss', name='Erdgeschoss', vacuum_role='map'),
                dict(id='select.programme', name='Programme', vacuum_role='mode'),
                dict(id='sensor.charge', name='Ladestand', vacuum_role='battery', device_class='battery'),
            ],
            multi: [
                dict(id='image.plan_a', name='Reinigungsplan', vacuum_role='map'),
                dict(id='image.plan_b', name='Reinigungsplan', vacuum_role='map'),
            ],
            missing: [],
        }
        saved_requests = []

        def discovery(route):
            query = parse_qs(urlsplit(route.request.url).query)
            domain = query.get('domain', [''])[0]
            robot = query.get('search', [''])[0]
            if domain == 'vacuum_related':
                if robot == slow:
                    saved_requests.append(route)
                    return
                route.fulfill(json=dict(domain=domain, search=robot, status='ready',
                                        truncated=False, items=results[robot]))
            elif domain == 'vacuum' and route.request.method == 'GET':
                route.fulfill(json=dict(status='ready', items=[
                    dict(id=entity_id, name=entity_id) for entity_id in (q8, multi, missing, slow)]))
            else:
                route.continue_()

        page.route('**/api/ha/light_entities?*', discovery)
        page.evaluate("""async () => {
            setActivePane('layout');
            selectedPage().widgets = [];
            await loadI18nLanguage('de');
        }""")

        def new_vacuum():
            page.evaluate("addWidget('vacuum_tile', {entityId: ''}); layoutHistoryReset()")

        def choose_robot(robot):
            page.locator('#fEntityWrap .inspector-entity-row').click()
            page.locator(f'#lightEntityPickerRooms button[title="{robot}"]').click()

        def sources():
            return page.evaluate("VACUUM_SOURCES.map(([, key]) => selectedWidget()?.[key] || '')")

        new_vacuum()
        choose_robot(q8)
        page.wait_for_function("() => selectedWidget().battery_entity_id === 'sensor.charge'")
        self.assertEqual(sources(), ['image.erdgeschoss', 'select.programme', 'sensor.charge'])
        page.locator('#layoutUndoBtn').click()
        self.assertEqual(sources(), ['', '', ''])
        page.locator('#layoutRedoBtn').click()
        self.assertEqual(sources(), ['image.erdgeschoss', 'select.programme', 'sensor.charge'])

        new_vacuum()
        choose_robot(multi)
        page.locator('#fSecondaryEntityWrap .inspector-entity-row').click()
        group = page.locator('#lightEntityPickerRooms details').filter(has_text='Vorschläge für diesen Saugroboter')
        group.wait_for()
        self.assertEqual(group.locator('button').count(), 2)
        self.assertTrue(group.evaluate("(el) => el.scrollWidth <= el.clientWidth + 1"))
        self.assertEqual(sources(), ['', '', ''])
        page.locator('#lightEntityPickerSearch').fill('image.manual_map')
        page.locator('#lightEntityPickerUseIdBtn').click()
        choose_robot(missing)
        page.wait_for_function("() => vacuumDiscovery?.items?.length === 0")
        self.assertEqual(sources(), ['image.manual_map', '', ''])

        new_vacuum()
        choose_robot(slow)
        choose_robot(q8)
        page.wait_for_function("() => selectedWidget().battery_entity_id === 'sensor.charge'")
        self.assertEqual(len(saved_requests), 1)
        saved_requests[0].fulfill(json=dict(domain='vacuum_related', search=slow, status='ready', truncated=False,
                                            items=[dict(id='image.obsolete', vacuum_role='map')]))
        page.wait_for_load_state('networkidle')
        self.assertEqual(sources(), ['image.erdgeschoss', 'select.programme', 'sensor.charge'])

    def test_touching_tiles_keep_their_edges_and_bounds(self):
        page = self.open_editor()
        page.evaluate("""() => {
            const [left, right] = selectedPage().widgets;
            left.rect = {x: 20, y: 20, w: 200, h: 150};
            right.rect = {x: 220, y: 20, w: 200, h: 150};
            selectedPage().widgets = [left, right];
            editor.selectedWidgetId = null;
            renderCanvas();
        }""")
        tiles = page.locator('#canvas .widget-box')
        bounds = [tile.bounding_box() for tile in tiles.all()]
        self.assertAlmostEqual(bounds[0]['x'] + bounds[0]['width'], bounds[1]['x'], delta=0.1)
        for appearance in ('glass', 'matte'):
            with self.subTest(appearance=appearance):
                page.evaluate('style => document.body.dataset.uiStyle = style', appearance)
                self.assertEqual([tile.bounding_box() for tile in tiles.all()], bounds)
                widths, shadow = tiles.first.evaluate("""tile => {
                    const style = getComputedStyle(tile);
                    return [[style.borderTopWidth, style.borderRightWidth,
                             style.borderBottomWidth, style.borderLeftWidth], style.boxShadow];
                }""")
                if appearance == 'glass':
                    self.assertEqual(widths, ['1px'] * 4)
                else:
                    self.assertEqual(widths, ['0px'] * 4)
                    self.assertIn('inset', shadow)

    def test_dialogs_are_labelled_modals(self):
        page = self.open_editor()
        for overlay, _ in DIALOGS:
            node = page.locator(f'#{overlay}')
            self.assertEqual(node.get_attribute('role'), 'dialog', overlay)
            self.assertEqual(node.get_attribute('aria-modal'), 'true', overlay)
            labelled = node.get_attribute('aria-labelledby')
            self.assertTrue(labelled and page.locator(f'#{labelled}').count() == 1, overlay)

    def test_dialogs_focus_trap_escape_and_focus_return(self):
        page = self.open_editor()
        opener = page.locator('#addTileBtn')
        for overlay, script in DIALOGS:
            with self.subTest(overlay=overlay):
                opener.focus()
                page.evaluate(script)
                page.wait_for_function(f"!document.getElementById('{overlay}').classList.contains('hidden')")
                inside = f"document.getElementById('{overlay}').contains(document.activeElement)"
                self.assertTrue(page.evaluate(inside), 'focus moves into the dialog')
                for key in ['Tab'] * 40 + ['Shift+Tab'] * 40:
                    page.keyboard.press(key)
                    self.assertTrue(page.evaluate(inside), f'{key} leaves the dialog')
                page.keyboard.press('Escape')
                page.wait_for_function(f"document.getElementById('{overlay}').classList.contains('hidden')")
                self.assertEqual(page.evaluate('document.activeElement.id'), 'addTileBtn', 'focus returns to the opener')

    def test_layout_image_fallback_uses_full_preview_with_panel_bars(self):
        page = self.open_editor(width=390)
        page.evaluate("Object.defineProperty(window, 'isSecureContext', { value: false })")
        page.locator('#deviceBarsToggle').check()
        button = page.locator('#layoutImageCopyBtn')
        self.assertEqual(button.get_attribute('title'), button.get_attribute('aria-label'))
        button.click()
        image = page.locator('#layoutImage')
        image.wait_for(state='visible')
        result = image.evaluate("""async (image) => {
            await image.decode();
            const bitmap = document.createElement('canvas');
            bitmap.width = image.naturalWidth;
            bitmap.height = image.naturalHeight;
            const ctx = bitmap.getContext('2d');
            ctx.drawImage(image, 0, 0);
            return {
                width: image.naturalWidth, height: image.naturalHeight,
                top: [...ctx.getImageData(5, 5, 1, 1).data],
                page: [...ctx.getImageData(5, DEVICE_BAR_H + 5, 1, 1).data],
            };
        }""")
        self.assertEqual(result['width'], page.evaluate('CANVAS_WIDTH'))
        self.assertEqual(result['height'], page.evaluate('CANVAS_HEIGHT + 2 * DEVICE_BAR_H'))
        self.assertEqual(result['top'][3], 255)
        self.assertNotEqual(result['top'], result['page'])
        page.keyboard.press('Escape')
        page.locator('#layoutImageDialog').wait_for(state='hidden')
        page.locator('#layoutImage:not([src])').wait_for(state='attached')
        page.locator('#canvasViewConfigBtn').click()
        self.assertFalse(button.is_visible())

    def test_canvas_tiles_work_with_the_keyboard(self):
        page = self.open_editor()
        tile = page.locator('#canvas .widget-box').first
        self.assertEqual(tile.get_attribute('role'), 'button')
        self.assertTrue(tile.get_attribute('aria-label'))
        self.assertEqual(tile.get_attribute('tabindex'), '0')
        page.keyboard.press('Escape')  # nothing selected
        tile.focus()
        page.keyboard.press('Tab')  # focus visible: reaches the next tile and selects it
        second = page.evaluate('document.activeElement.dataset.widgetId')
        self.assertEqual(page.evaluate('editor.selectedWidgetId'), second)
        rect = page.evaluate('({...selectedWidget().rect})')
        page.keyboard.press('ArrowRight')
        moved = page.evaluate('({...selectedWidget().rect})')
        self.assertEqual(moved['x'], min(rect['x'] + 10, 1280 - rect['w']))
        self.assertEqual(page.evaluate('document.activeElement.dataset.widgetId'), second, 'focus survives the re-render')
        page.keyboard.press('Alt+ArrowDown')
        grown = page.evaluate('({...selectedWidget().rect})')
        self.assertEqual((grown['x'], grown['y']), (moved['x'], moved['y']), 'resizing keeps the corner')
        self.assertGreaterEqual(grown['h'], moved['h'])
        self.assertEqual(page.evaluate('document.activeElement.dataset.widgetId'), second)
        # Shift+arrows resize by one grid step in both directions, within the limits; the tile does not move.
        page.evaluate("Object.assign(selectedWidget().rect, {x: 20, y: 20, w: 400, h: 300}); renderCanvas()")
        page.locator(f'#canvas .widget-box[data-widget-id="{second}"]').focus()
        for key, size in (('Shift+ArrowRight', (410, 300)), ('Shift+ArrowDown', (410, 310)),
                          ('Shift+ArrowLeft', (400, 310)), ('Shift+ArrowUp', (400, 300))):
            page.keyboard.press(key)
            rect = page.evaluate('({...selectedWidget().rect})')
            self.assertEqual((rect['x'], rect['y'], rect['w'], rect['h']), (20, 20, *size), key)
        limits = page.evaluate('widgetSizeLimits(widgetSizeType(selectedWidget()))')
        for _ in range(100):
            page.keyboard.press('Shift+ArrowUp')
        self.assertEqual(page.evaluate('selectedWidget().rect.h'), limits['minH'])
        self.assertEqual(page.locator(f'#canvas .widget-box[data-widget-id="{second}"]').get_attribute('aria-pressed'), 'true')

    def test_placement_arrows_step_by_the_grid(self):
        page = self.open_editor()
        page.locator('#canvas .widget-box').first.click()
        page.locator('details:has(#fX) > summary').last.click()

        def set_rect(**values):
            page.evaluate('values => { Object.assign(selectedWidget().rect, values); renderCanvas(); renderInspector(); }',
                          values)

        def arrow(field, key):
            page.locator(f'#{field}').press(key)
            value = page.evaluate('key => selectedWidget().rect[key]', field[1].lower())
            self.assertEqual(page.locator(f'#{field}').input_value(), str(value), f'{field} shows the applied value')
            return value

        set_rect(x=150, y=150, w=300, h=200)
        limits = page.evaluate("""() => ({...widgetSizeLimits(widgetSizeType(selectedWidget())),
            canvasW: CANVAS_WIDTH, canvasH: CANVAS_HEIGHT})""")
        for field, start in (('fX', 150), ('fY', 150), ('fW', 300), ('fH', 200)):
            with self.subTest(field=field):
                self.assertEqual(arrow(field, 'ArrowUp'), start + 10)
                self.assertEqual(arrow(field, 'ArrowDown'), start)
                self.assertEqual(arrow(field, 'ArrowDown'), start - 10)
        # Off the grid (an imported layout): each arrow goes to the neighbouring grid line.
        set_rect(x=151)
        self.assertEqual(arrow('fX', 'ArrowDown'), 150)
        set_rect(x=151)
        self.assertEqual(arrow('fX', 'ArrowUp'), 160)
        # The ends of the range hold, also where they are not on the grid.
        set_rect(x=0, w=300)
        self.assertEqual(arrow('fX', 'ArrowDown'), 0)
        set_rect(w=limits['minW'])
        self.assertEqual(arrow('fW', 'ArrowDown'), limits['minW'])
        end = limits['canvasW'] - 303
        set_rect(x=end - end % 10, w=303)
        set_rect(w=303, x=end)
        self.assertEqual(arrow('fX', 'ArrowDown'), end - end % 10)
        # The spin buttons of the field step the same way.
        set_rect(x=150, w=300)
        field = page.locator('#fX')
        field.hover()
        box = field.bounding_box()
        for offset, expected in ((0.3, 160), (0.7, 150)):
            spinner_x = page.evaluate("""() => { const n = document.getElementById('fX'), s = getComputedStyle(n);
                return n.getBoundingClientRect().right - parseFloat(s.paddingRight) - parseFloat(s.borderRightWidth) - 6; }""")
            page.mouse.click(spinner_x, box['y'] + box['height'] * offset)
            self.assertEqual(page.evaluate('selectedWidget().rect.x'), expected)
        # Typing still works; the value is snapped to the grid.
        field.fill('237')
        field.press('Tab')
        self.assertEqual((page.evaluate('selectedWidget().rect.x'), field.input_value()), (240, '240'))

    def open_variant(self, variant, width=1440, height=900):
        server = build_server(port=0, variant=variant, state_path=Path(self.temp.name) / f'{variant}.json', reset=True)
        thread = threading.Thread(target=server.serve_forever, daemon=True)
        thread.start()
        self.addCleanup(lambda: (server.shutdown(), server.server_close(), thread.join()))
        page = self.browser.new_page(viewport={'width': width, 'height': height})
        self.addCleanup(page.close)
        page.goto(f'http://127.0.0.1:{server.server_port}/', wait_until='networkidle')
        page.wait_for_function('editor.editorStarted && editor.entities.length > 0')
        return page

    def test_canvas_size_is_shown(self):
        def set_language(page, language):
            page.evaluate('language => loadI18nLanguage(language).then(() => renderCanvas())', language)

        for variant, size in (('panel4', '720 × 600'), ('paneljc', '1280 × 680')):
            with self.subTest(variant=variant):
                page = self.open_variant(variant)
                label = page.locator('#canvasSize')
                set_language(page, 'en')
                self.assertEqual(label.inner_text(), f'Canvas {size} px')
                self.assertTrue(label.get_attribute('title'))
                set_language(page, 'de')
                self.assertEqual(label.inner_text(), f'Zeichenfläche {size} px')
                page.set_viewport_size({'width': 390, 'height': 844})
                box = label.bounding_box()
                self.assertTrue(label.is_visible() and box['x'] >= 0 and box['x'] + box['width'] <= 390, box)
                page.locator('#settingsTabBtn').click()
                self.assertFalse(label.is_visible(), 'layout view only')
        page = self.open_variant('paneljc')
        set_language(page, 'en')
        page.evaluate("applyCanvasGeometry({canvas_w: 800, canvas_h: 1160}, true)")  # portrait
        self.assertEqual(page.locator('#canvasSize').inner_text(), 'Canvas 800 × 1160 px')

    def test_weather_day_cards_keep_their_rows_level(self):
        page = self.open_variant('panel4')
        for forecast_days in (3, 5, 6):
            with self.subTest(days=forecast_days):
                rows = page.evaluate("""days => {
                    const widget = { ...selectedPage().widgets[0], id: 'w', type: 'weather_tile', weather_view: 'days',
                        forecast_days: days, show_precipitation: true, rect: { x: 0, y: 0, w: 360, h: 400 } };
                    selectedPage().widgets = [widget];
                    renderCanvas();
                    return [...document.querySelectorAll('#canvas .tp-day')].map(card => [...card.children].map(node =>
                        [node.offsetTop, node.tagName === 'EM' ? node.innerHTML.split('<br>').length === 2
                            && node.offsetHeight : 0]));
                }""", forecast_days)
                self.assertEqual(len(rows), forecast_days)
                for card in rows[1:]:
                    self.assertEqual(card, rows[0])

    def test_selection_and_focus_marks_stay_inside_their_tile(self):
        page = self.open_variant('panel4')
        # Four tiles that touch each other and the canvas edges; later ones paint over earlier ones.
        page.evaluate("""() => {
            const widgets = selectedPage().widgets.slice(0, 4);
            selectedPage().widgets = widgets;
            const rects = [[0, 0, 360, 300], [360, 0, 360, 300], [0, 300, 360, 300], [360, 300, 360, 300]];
            widgets.forEach((widget, i) => {
                const [x, y, w, h] = rects[i];
                widget.rect = { x, y, w, h };
            });
            renderCanvas();
        }""")

        yellow, accent = '#ffd05e', 'var(--accent)'

        def rgb(colour):
            value = page.evaluate("""c => { const n = document.createElement('i'); n.style.color = c;
                document.body.append(n); const v = getComputedStyle(n).color; n.remove(); return v; }""", colour)
            return tuple(int(part) for part in re.findall(r'\d+', value)[:3])

        def canvas_shot():
            return Image.open(io.BytesIO(page.screenshot(animations='disabled'))).convert('RGB')

        def assert_ring(index, inset, colour, shot):
            """Every side of the mark, `inset` canvas px inside the tile, is painted in `colour`."""
            rect = page.locator('#canvas .widget-box').nth(index).bounding_box()
            want = rgb(colour)
            middle_x, middle_y = rect['x'] + rect['width'] / 2 + 25, rect['y'] + rect['height'] / 2 + 25
            inwards = inset * page.evaluate('editor.canvasScale')
            sides = {
                'top': [(middle_x, rect['y'] + inwards + d) for d in (-2, -1, 0, 1, 2)],
                'bottom': [(middle_x, rect['y'] + rect['height'] - inwards + d) for d in (-2, -1, 0, 1, 2)],
                'left': [(rect['x'] + inwards + d, middle_y) for d in (-2, -1, 0, 1, 2)],
                'right': [(rect['x'] + rect['width'] - inwards + d, middle_y) for d in (-2, -1, 0, 1, 2)],
            }
            for side, points in sides.items():
                seen = [shot.getpixel((int(x), int(y))) for x, y in points]
                self.assertTrue(any(all(abs(a - b) <= 40 for a, b in zip(pixel, want)) for pixel in seen),
                                f'tile {index} {side}: {seen} instead of {want}')

        def assert_contained(index, before, after):
            """Marking a tile changes no pixel of the canvas outside that tile."""
            rect = page.locator('#canvas .widget-box').nth(index).bounding_box()
            area = page.locator('.canvas-stage').bounding_box()
            box = (int(area['x']), int(area['y']), int(area['x'] + area['width']), int(area['y'] + area['height']))
            diff = ImageChops.difference(before.crop(box), after.crop(box)).convert('L')
            changed = diff.point(lambda v: 255 if v > 8 else 0).getbbox()  # ignore antialiasing noise
            self.assertIsNotNone(changed, 'the tile is marked')
            left, top, right, bottom = (changed[0] + box[0], changed[1] + box[1], changed[2] + box[0], changed[3] + box[1])
            self.assertTrue(left >= rect['x'] - 1 and top >= rect['y'] - 1 and right <= rect['x'] + rect['width'] + 1
                            and bottom <= rect['y'] + rect['height'] + 1, f'tile {index}: {changed} leaves {rect}')

        def unmarked():
            page.evaluate('document.activeElement.blur(); editor.selectedWidgetId = null; renderCanvas()')
            return canvas_shot()

        for theme in ('dark', 'light'):
            page.evaluate('theme => { document.documentElement.dataset.theme = theme; }', theme)
            for style in ('flat', 'glow', 'glass', 'matte'):
                page.evaluate('style => { document.body.dataset.uiStyle = style; }', style)
                for index in range(4):
                    with self.subTest(theme=theme, style=style, tile=index, ring='selected'):
                        before = unmarked()
                        page.evaluate("""index => selectWidgetLive(selectedPage().widgets[index].id,
                            document.querySelectorAll('#canvas .widget-box')[index])""", index)
                        page.evaluate('document.activeElement.blur()')
                        after = canvas_shot()
                        assert_ring(index, 3, yellow, after)
                        assert_contained(index, before, after)
        for index in range(4):
            with self.subTest(tile=index, ring='focus'):
                before = unmarked()
                page.evaluate("document.querySelectorAll('#canvas .widget-box')[0].focus()")
                page.keyboard.press('Shift+Tab')
                for _ in range(index + 1):
                    page.keyboard.press('Tab')
                self.assertTrue(page.evaluate(
                    'i => document.activeElement === document.querySelectorAll("#canvas .widget-box")[i]', index))
                after = canvas_shot()
                assert_ring(index, 3, yellow, after)
                assert_ring(index, 6, accent, after)
                assert_contained(index, before, after)
        # The overlay above the content does not take the pointer from the resize corner.
        corner = page.locator('#canvas .widget-box').nth(0).bounding_box()
        self.assertEqual(page.evaluate('p => document.elementFromPoint(p[0], p[1]).className',
                                       [corner['x'] + corner['width'] - 6, corner['y'] + corner['height'] - 6]),
                         'resize-handle')
        # An empty tile stays behind the tile lying on it; its mark is still on top.
        page.evaluate("""() => {
            const [back, front] = selectedPage().widgets;
            selectedPage().widgets = [{ ...back, type: 'empty_tile', rect: { x: 100, y: 100, w: 300, h: 300 } },
                { ...front, rect: { x: 100, y: 240, w: 500, h: 160 } }];
            renderCanvas();
            selectWidgetLive(back.id, document.querySelector('#canvas .widget-box'));
            document.activeElement.blur();
        }""")
        ring = page.locator('#canvas .empty-tile-ring')
        self.assertEqual(ring.bounding_box(), page.locator('#canvas .widget-box').first.bounding_box())
        self.assertEqual(ring.evaluate('n => [getComputedStyle(n).display, getComputedStyle(n).pointerEvents]'),
                         ['block', 'none'])
        assert_ring(0, 2, yellow, canvas_shot())

    def test_tabs_chips_and_headings_expose_state(self):
        page = self.open_editor()
        tabs = {name: page.locator(f'#{name}TabBtn') for name in ('layout', 'settings')}
        self.assertEqual(page.locator('.mode-tabs').get_attribute('role'), 'tablist')
        self.assertEqual([tabs[n].get_attribute('aria-selected') for n in tabs], ['true', 'false'])
        page.locator('#settingsTabBtn').click()
        self.assertEqual([tabs[n].get_attribute('aria-selected') for n in tabs], ['false', 'true'])
        page.locator('#layoutTabBtn').focus()
        page.keyboard.press('ArrowRight')
        self.assertEqual(page.evaluate('document.activeElement.id'), 'settingsTabBtn')
        page.keyboard.press('ArrowLeft')
        self.assertEqual(tabs['layout'].get_attribute('aria-selected'), 'true')
        current = page.locator('.mini-page-btn[aria-current="page"]')
        self.assertEqual(current.count(), 1)
        self.assertIn('active', current.get_attribute('class'))
        visible_h1 = page.evaluate('[...document.querySelectorAll("h1")].filter(n => n.getClientRects().length).length')
        self.assertEqual(visible_h1, 1)
        self.assertTrue(page.locator('#workspaceMain').get_attribute('aria-labelledby'))

    def test_skip_link_is_the_first_stop_and_moves_to_the_workspace(self):
        page = self.open_editor()
        page.keyboard.press('Tab')
        self.assertEqual(page.evaluate('document.activeElement.id'), 'skipLink')
        box = page.locator('#skipLink').bounding_box()
        self.assertTrue(box and box['y'] >= 0, 'visible while focused')
        page.keyboard.press('Enter')
        self.assertEqual(page.evaluate('document.activeElement.id'), 'workspaceMain')

    def test_visible_fields_have_an_accessible_name(self):
        page = self.open_editor()
        probe = """() => [...document.querySelectorAll('input, select, textarea')]
            .filter(n => n.type !== 'hidden' && n.getClientRects().length)
            .filter(n => !(n.getAttribute('aria-label') || n.getAttribute('aria-labelledby') || (n.labels && n.labels.length)))
            .map(n => n.id || n.outerHTML.slice(0, 60))"""
        page.evaluate("editor.selectedWidgetId = editor.layout.pages[0].widgets[0].id; renderAll()")
        self.assertEqual(page.evaluate(probe), [], 'layout pane')
        page.evaluate('setActivePane("settings")')
        self.assertEqual(page.evaluate(probe), [], 'settings pane')
        page.evaluate('setActivePane("layout")')
        for script in ('openAddTileDialog()', "openLightEntityPicker('light_tile')", 'openRoomImportPicker()'):
            page.evaluate(script)
            self.assertEqual(page.evaluate(probe), [], script)
            page.keyboard.press('Escape')

    def test_phone_touch_targets_and_canvas_fit(self):
        context = self.browser.new_context(viewport={'width': 390, 'height': 844}, has_touch=True, is_mobile=True)
        self.addCleanup(context.close)
        page = context.new_page()
        page.goto(self.url, wait_until='networkidle')
        page.wait_for_function('editor.editorStarted && editor.entities.length > 0')
        self.assertTrue(page.evaluate('matchMedia("(pointer: coarse)").matches'))
        probe = """() => [...document.querySelectorAll('button, a[href], select, summary, input:not([type=hidden])')]
            .filter(n => n.getClientRects().length && !n.closest('#canvas') && n.id !== 'localEditorView' && n.id !== 'skipLink')
            .map(n => { const box = n.getBoundingClientRect(), label = n.closest('label');
              const hit = (n.type === 'checkbox' || n.type === 'radio') && label ? label.getBoundingClientRect() : box;
              return [n.id || n.className, Math.round(Math.max(box.height, hit.height))]; })
            .filter(([, height]) => height < 44)"""
        self.assertEqual(page.evaluate(probe), [], 'layout pane')
        page.evaluate('setActivePane("settings")')
        self.assertEqual(page.evaluate(probe), [], 'settings pane')
        page.evaluate('setActivePane("layout")')
        wrap = page.evaluate('({client: el.canvasWrap.clientWidth, scroll: el.canvasWrap.scrollWidth})')
        self.assertLessEqual(wrap['scroll'], wrap['client'], 'the whole canvas fits the width')
        self.assertGreaterEqual(page.evaluate('parseFloat(getComputedStyle(document.querySelector(".mini-page-btn")).fontSize)'), 12)

    def test_visible_chrome_text_is_at_least_12px(self):
        probe = """() => [...document.querySelectorAll('body *')]
            .filter(n => [...n.childNodes].some(c => c.nodeType === 3 && c.textContent.trim()) && n.getClientRects().length)
            .filter(n => !n.closest('#canvas, .modal-overlay.hidden'))
            .map(n => [n.id || n.className.toString().slice(0, 40) || n.tagName, parseFloat(getComputedStyle(n).fontSize)])
            .filter(([, size]) => size < 12)"""
        for width in (1440, 390):
            page = self.open_editor(width=width, height=900)
            self.assertEqual(page.evaluate(probe), [], f'layout pane at {width}')
            page.evaluate('setActivePane("settings")')
            self.assertEqual(page.evaluate(probe), [], f'settings pane at {width}')


if __name__ == '__main__':
    unittest.main()
