<!-- SPDX-License-Identifier: LicenseRef-FNCL-1.1 | Copyright (c) 2026 andre68723 -- file added in the andre68723/BETTA-HA-PANEL fork, see docs/release-notes.md -->
# Web editor

Open `http://<panel-ip>` in a browser once the panel has joined your Wi-Fi. The editor runs on the panel and
edits its saved layout and settings. First-time Wi-Fi and Home Assistant setup are in
[Install and set up](getting-started.md).

## Layout: pages and widgets { #layout-workspace }

![Current editor showing a living-room page and its light inspector](img/examples/editor-layout.png)

The **page list** and **widget list** are on the left, the dashboard **preview** in the centre and the
**inspector** of the selected widget on the right.
On desktop, the two lists scroll independently so the preview and actions stay in view.

1. Under **Pages**, choose **+ Page → Blank page**. Use the pencil beside its name to rename it; choose a navigation icon in the page inspector
   ([Pages and layouts](pages.md)). For a complete first exercise, follow [your first light](getting-started.md#5-control-your-first-light).
2. Add a widget with **+ Widget**, or search for an entity first and pick a compatible widget.
3. Drag it into place and resize it. Select it to edit its entity, title and options.
4. **Save** to apply the layout to the panel.

When several entities have the same name, the picker shows their main device and room where available.
Search by either detail to narrow the list. An entity ID identifies entries that still look alike.
Removing an optional widget binding in the Inspector's picker keeps the search open so you can choose a replacement.

The preview follows the display's dashboard area and the active theme and style. It is a browser
representation: check the panel itself for exact fonts, clipping and touch. The
[page examples](pages.md) use the firmware's LVGL simulator.
Click an empty spot (or press Esc) to leave a widget and edit the page itself.

The header groups the page title, status and **Text size** on the left. Undo, Redo, Reload and Save are icon buttons on the
right, beside the JSON menu and the dark/light toggle. Hover an icon to read its action; JSON offers Export and
Import JSON, from a file or pasted text. The info button beside Text size shows the panel's current font sizes. With **Panel follows** (off by default, remembered by
the browser) the panel shows the page you choose in the editor, as far as it is saved.
Standard, Larger and Largest apply immediately to the whole
panel and are saved on their own, independent of the layout's Save button.

### Copy one page to another panel

The icon switch at the top right of the canvas changes between the preview and the **Configuration** of the selected
page: its JSON, read-only and with unsaved changes. The icons above the code **copy** it to the clipboard or **download**
it as a file.

On the other panel, add a blank page (**+ Page → Blank page**) and switch to **Configuration**. Paste the text into the
field below the code (Ctrl/Cmd+V) and press **Import page**, or use **Choose file…**. The import fills the selected page and
asks first if that page is not blank.

- A widget ID used on another page gets a new one; a title used by another page is marked as a copy.
- The widget and layout size limits of the receiving panel apply.
- You are warned when the page comes from another canvas size or orientation, or when widgets sit outside the visible area.
  A Tab5 file holds only the shown orientation; the other one is placed automatically.
- Energy dashboard and room overview pages are copied with their settings and rooms. Alerts are not part of a page.
- Nothing reaches the panel until **Save**; **Undo** restores the previous page.

A page file and a whole-layout file are told apart: each import rejects the other kind.

**Panel bars** (off by default, remembered by the browser) shows the panel's top and navigation bar around the canvas, as
far as the saved settings define them: the top-bar items, status symbols and one tab per page. They are for viewing only.
The weather, alarm time and connection states are samples, as is a quote without a current value; the clock is the
browser's.

The **Live view** button after **Panel follows** shows one screenshot of what the panel displays, popups included, taken when the dialog opens.
**Refresh** takes a new one, **Download** saves the shown image. The panel compresses it as JPEG (quality 90, hardware encoder), so fine text is
slightly softened. It is a snapshot, not a continuous view: it
does not save the layout or apply unsaved editor changes; only the arrows change the panel's page. It it is no proof of backlight or touch behavior. If a request fails or takes longer than 30 s, the previous image stays, marked as such.
Closing the dialog cancels an in-progress load in the browser.

Use the **Copy screenshot image** icon next to **Download** or **Copy preview image** above the layout canvas to
share an image. The layout image includes unsaved edits and the optional panel bars. When the browser allows direct
clipboard access, the editor confirms that the image was copied. On the panel’s HTTP connection, right-click or
touch and hold the live screenshot or the generated preview image, then choose **Copy Image** from the browser menu.

In the dialog, **←** and **→** (arrow keys or buttons) go to the previous or next saved page, from the last page on to the
first. The panel switches to that page and stays there; then a new picture is taken. The panel does not report which page
it shows, so the first step counts from the page selected in the editor.

??? info "Tab5: portrait and landscape"

    The editor loads the orientation currently shown on the device. Both layouts are stored separately, and
    rotating the panel does not change an already open layout: reload it to edit the other orientation.
    Saving from a stale orientation is refused with a reload message. See
    [automatic rotation](display.md#tab5-automatic-rotation).

An Energy page has its own options in the page inspector: the data source and **Seven-day view**
(popup or right-hand panel, see [Energy dashboard](pages.md#seven-day-details)). Both are saved with the layout.

![Energy page options in the inspector: data source and Seven-day details](img/examples/editor-energy.png){ width="314" }

The Inspector column stays reserved when changing selection. Its title has an info icon for each widget and
page, with the summary of its guide and a documentation link.

The widget inspector has the same order for every widget. Its header shows the widget type, the name (edit it
in place) and the main entity's device class and unit. Below follow **Entities** (what the
tile reads or controls, including its data source), **Display** (what it shows) and **Controls** (what tap and
long press do); a section without options is left out. **Placement** comes last and starts folded, with the
position and size in its heading. Open it to edit **Position** (distances from the left and top edges of the
canvas) and **Size** (width and height). The arrow buttons and arrow keys in these fields step by 10 px.
Optional groups such as the Energy timeline's battery and forecast sensors fold and
start open when something is set in them. A section with explanations has an info icon behind its heading;
click it to read them in a popup. Close it with Escape, the Close button or a click outside.
The device class comes from Home Assistant, for example **Temperature**, **Shutter**, **Speaker** or **Outlet**.
It describes the selected entity, while **Room**, **Sensor** or **Cover** identifies the widget type.
**No device class** means HA listed a class-capable entity without a class; domains such as locks and scenes
do not receive that badge. Classes are informational here; the Sensor widget offers additional number,
unit and time formats where applicable. Control actions follow the entity's supported features.
The page inspector has the same form: the kind of page and its title (edit it in place), then **Navigation**
for the bar icon, **Rooms** on a Room overview, and **Entities** and **Display** on an Energy dashboard, where battery
and gas/water sensors fold.

Entities are rows: the role and the entity's Home Assistant name, for a widget shortened by the words all of
its entities share; the entity ID is in the tooltip. The Energy page's sensors and the weather and stock entities
in the settings use the same rows. A click opens the entity search, whose results match the field's allowed entity
types. The entity that is set stays on top with **Keep**, and the search starts with its ID without the last word,
which lists the other entities of the same device; typing replaces it. **Remove** clears an optional entity, and a
typed ID can be used only when it meets the field’s domain and metadata filters; it is marked as not found once a completed search
does not list it. Room entities use **Add entity**, with up to seven additional rows. Click a row to change it, **↑** to reorder it or **×** to remove it; the extra field uses an entity already assigned to the card.

Car, Parqet, Energy timeline, Gauge and Solar forecast show only configured optional bindings. Select a free function
next to **Add assignment**, then choose its entity. **×** removes that assignment and makes the role available again.
Solar forecast days are offered in order and each entity only once; **×** removes the last day. Sensor lists and Stocks & ETFs rows have **↑** and **×** like room entities.
The primary entity stays visible; changing widgets preserves their saved bindings.

Every search popup shows its active domains and field-specific filters, including when no entity matches.
Fields that accept every entity of their domains say that no additional device-class filter applies.
Temperature, power, range, battery, monetary and percentage fields use their corresponding measurements;
Stocks & ETFs and Sonos targets also check their integration. The printer's field searches use its detected
role assignments. Energy counters require suitable state classes, and electricity prices require a price series.
Some meanings need your choice: **Monetary** does not distinguish portfolio value from fees, and an energy
reading alone does not identify a forecast. Those limits are stated in the popup. Existing bindings are preserved.
The **Entities** info icon explains source requirements, optional bindings and what to check when a chart stays empty.
A confirmed mismatch shows only a short status; its field details are in that help popup. Missing cached metadata
alone is not an incompatibility warning: open the entity search to load the source information.

The Wallbox detects its bindings from the selected evcc loadpoint and instance. Its entity rows are read-only;
with one loadpoint, a new blank widget selects it automatically. Enable missing entities in Home Assistant and
press **Find loadpoints** again. Both optional headers need extra tile height; the inspector names the minimum
when the selected header does not fit in the preview or on the panel.

The missing-entity banner lists the page and widget for each affected binding. For a room
overview it lists the room. Open the corresponding settings and replace the old entity ID.

The widget list names each widget by its title (its kind and entity are in the tooltip); the search also finds
the widget type and entity ID, such as `media_player`. Use the widget row's **⧉** button to duplicate it, or its **⋯** menu for **Copy to page** / **Move to page**.
Choose another normal page; all entity bindings and options are retained. The destination is selected
and the widget is placed in free space when available. Energy and Room overview pages have no editable widgets.

The header above the canvas shows its size in pixels, the screen without the top bar and the navigation bar. The selected
tile is framed on all sides; an empty tile stays behind the tiles placed on it.

On the canvas, **Tab** reaches the tiles and selects the focused one (Enter or Space select it too). The arrow keys move the
selected tile by one grid step; **Shift**+arrows (or **Alt**+arrows) resize it from the bottom right corner within the limits
of its type: right and down make it larger, left and up smaller. Below 1100 px the whole canvas scales to the screen width. **Esc** closes the Add widget, entity picker and room
import dialogs; Tab stays inside the open dialog and the focus returns to where it started. The first Tab stop is a
**Skip to content** link.

**Undo** and **Redo** cover widget, page and Inspector edits, including imports. One drag or continuous text edit
is one step. Use Ctrl/Cmd+Z and Ctrl/Cmd+Shift+Z (also Ctrl+Y); shortcuts inside fields keep their normal text behavior.
Save keeps the history; undoing a saved change requires saving again. A successful Reload or browser refresh
starts a new history. Failed loads and saves preserve current edits. History is limited to 50 steps and a memory budget.

Widget options change the editor model as you edit; **Save** writes it to the panel. Sensor history has two
separate switches: the Graph's [History from Home Assistant](widgets/graph.md#history-source) selects its data
source, [History on tap](history.md#enable-and-open-history) adds a detail popup to other widgets.

## Settings

Everything outside the dashboard is under **Settings**, in three groups:

| Group | Page | What you set |
| --- | --- | --- |
| Device and connections | **Device** | Room name (the device ID), status, restart, log |
| | **Network** | Wi-Fi network, country, password, IPv4 address |
| | **Home Assistant & MQTT** | Address and token, optional MQTT broker for notifications |
| Display and messages | **Display** | Night mode, brightness, display protection, built-in camera ([guide](display.md)) |
| | **Design** | Appearance style and colour theme ([guide](appearance.md)) |
| | **Top bar** | Items beside the clock ([guide](top-bar.md)) |
| | **Sound** | Volume and night mute, on displays with audio ([guide](notifications.md#sound)) |
| | **Alerts** | Doorbell and event cards ([guide](notifications.md#doorbell-and-event-alerts)) |
| System | **Language & time** | Language, time zone from a list, time server |
| | **Backup & security** | Backup and restore, admin password, factory reset |
| | **Firmware** | Update check, manual install, versions and memory |

Many settings apply live; the Save button on the right applies the rest and restarts the panel only when Wi-Fi,
Home Assistant, MQTT, the time server or room settings changed. Custom themes and translations are JSON files.

### Fixed IPv4 address

The panel uses DHCP by default. In **Settings → Network → Wi-Fi**, enable **Use a fixed IPv4 address** to enter
the address, subnet mask, gateway and DNS server. Use an unused address outside the router’s DHCP pool.
The panel and gateway need different host addresses on the same subnet.

Save, then open the displayed `http://<fixed-ip>` from the panel’s network. Click **Keep this address** within
two minutes. The trial starts when the panel joins Wi-Fi. If you skip confirmation, lose access or interrupt
power during the trial, the panel starts again on DHCP with the saved Wi-Fi credentials. Find the new address
in the router’s client list or in the panel’s Wi-Fi status. If it cannot join or get an address on DHCP, join the
setup Wi-Fi shown on the panel and open `http://192.168.4.1`.

To return to DHCP, clear **Use a fixed IPv4 address** and save. Changing the saved Wi-Fi credentials, country or
access point lock also starts a trial if a fixed address is configured. Full backups omit the fixed address so
another panel can join with its own address.

## Backups and restore

Open **Settings → Backup & security** to export or restore the dashboard configuration.

| Export | Includes |
| --- | --- |
| Full backup | Layout, non-secret settings, custom themes and translations |
| Layout JSON (Layout tab) | Pages, widgets and configured alerts |

Wi-Fi and MQTT passwords, the Home Assistant token and the admin password are **excluded**: enter them again
after a factory flash or a move to another device. Local graph samples are not part of the exports. Backups
still contain entity IDs, network names and server addresses, so review them before sharing.

Saved layouts, language, appearance, text size and colours apply live. If the panel is busy, it retries automatically.

## Firmware updates

**Settings → Firmware** checks for new firmware daily and can install it at night. Use **Install manually** to
upload an image or enter an OTA URL, always for the exact variant of your display. Read the
[upgrade notes](release-notes.md#upgrading-from-upstream-v082) first: bootloader and partition-table changes
need USB, see [Install and set up](getting-started.md#update-later).



## Restart and crash reports

**Settings → Device → Restart panel** restarts the device without clearing layout or settings; the page also
shows the recent restart history, device information, memory and the log.

**Device status → C6 Wi-Fi memory** shows the Wi-Fi coprocessor's free heap, its lowest free heap since
the C6 started and its largest internal allocation block. A report arrives about once a minute; the minimum
appears after the first periodic report. Samples older than three minutes or from a lost transport are marked stale.
Expand **Memory details** for DMA memory, the last diagnostic error and the sample retained at the last
connection incident. That incident is separate from the live reading and can belong to an earlier panel boot.
Unavailable diagnostics do not prevent Wi-Fi from working. When the co-processor firmware has no memory monitor (the prebuilt
ESP-Hosted 3.1.0 image), the whole **C6 Wi-Fi memory** row is hidden. C6 memory is separate from the
panel's RAM and PSRAM; internal and DMA memory overlap and cannot be added together.

If a crash report is stored, the editor shows a banner. Download the report under **Settings → Device** before
removing it; it may belong to an earlier run, so check its time, and it can contain private memory contents,
so share it only with someone you trust.

For access protection see the [Security](SECURITY.md). Developers: [Web editor source](editor-source.md) and
[crash-dump details](coredump.md).
