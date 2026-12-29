# Spec: redesigned Home page

Status: design locked on 2026-12-29 in `worktree-home` (based on `origin/main` 1.1.11, target line 1.2.0). Pending Ari's sign-off before Phase 1 coding.

## What it is

A redesigned **Home** surface for File Explorer (off by default, own `home` settings group). It replaces Explorer's Home view with five collapsible, customizable widgets (Quick access, Drives, Network, Tags, Recent files), adapts into a grouped **Column 0** when **Columns** is active, respects Explorer's default startup setting, and keeps the Details pane out of the way on Home.

## Goals

- **Home only.** Replaces Explorer's Home page (`::{F874310E-B6B7-47DC-BC84-B9E6B38F5903}`) and leaves This PC native.
- **Startup sync.** Follows Windows' *"Open File Explorer to"* setting (`LaunchTo`) and command-line / folder launches. Never forces Home when Explorer opens to This PC or a folder.
- **Works in every layout.**
  - **Native views** (Details, Icons, List, Tiles, Content): card/widget dashboard in a WinUI 3 island (`DesktopWindowXamlSource` + `DesktopChildSiteBridge`) over Explorer's file area (`SHELLDLL_DefView` / `FileExplorer_FolderViewIsland`), matching the visual reference.
  - **Columns mode:** Column 0 renders the same five collapsible sections in a grouped list; opening a folder, drive, network share, or tag opens its contents in **Column 1** to the right.
- **Details pane stays hidden on Home.** Never shown on the native Home view (hides automatically on Home and returns when navigating to a folder or tag list). In Columns mode, hidden or empty while focus is in Column 0 (Home), and active as soon as an item in Column 1+ is selected.
- **Native feel & portable safety.** Follows Windows' single-click vs double-click Explorer setting (`SHELLSTATE.fDoubleClickInWebView`), shares the island background options (`homeBackground`: Same as Columns, Explorer, Theme, Acrylic, Mica, Mica Alt), and stores all per-user preferences via `ModUserValue` / `ModListLoad` / `ModListSave` (safe in portable INI mode and multi-user installs).

## Non-goals

- Replacing This PC or Gallery.
- Changing Windows' `LaunchTo` registry value behind the user's back.
- Re-implementing shell operations already provided by `08b-menu-items.cpp`, `10j1-sidebar-favorites.cpp`, `10j2-sidebar-locations.cpp`, `04d-tag-index.cpp`, and `10j4-tag-results.cpp`.

## The five widgets

| Widget | Data source | Native Home layout | Columns (C0) layout |
| --- | --- | --- | --- |
| **Quick access** (`quickaccess`) | `FavoritesLoad()` + `FavoritesOrderLoad()` (already excludes `SFGAO_STREAM` archives) | Card grid: centered icon, label below, pin glyph top-right | Grouped rows with icon + name; opens target in C1 |
| **Drives** (`drives`) | `LocationEntries` fixed/removable drives + `GetDiskFreeSpaceExW` | Cards: drive icon, label (`Windows (C:)`), usage bar, `"X free of Y"` | Grouped drive rows with compact free-space bar; opens drive in C1 |
| **Network** (`network`) | Mapped `DRIVE_REMOTE` drives + `FOLDERID_NetHood` shortcuts | Cards, or info banner with a **Disable** button + header `…` menu when empty | Grouped network rows (or omitted/empty line if none); opens share in C1 |
| **Tags** (`tags`) | `TagListSnapshot()` + `TagIndexFiles()` | Card per tag: coloured tag icon, name, `…` menu, inline preview of first N files; header / "See all" opens `TagResultsShow` | Grouped tag rows with colour dot + count; opens tag's files in C1 |
| **Recent files** (`recent`) | `FOLDERID_Recent` (filtered: existing files, no temp/deleted items) | Compact list or cards (density setting), capped by max count | Grouped recent file rows; activates/previews in C1 or opens file |

- When **Labels** (`g_labels`) is off, the **Tags** widget is automatically hidden (no empty placeholder).
- Each section has a `^` collapse chevron (state persisted per user via `ModUserValue(L"home.collapsed.<id>")`).
- Each widget can be turned on or off in Windhawk settings, and empty widgets like **Network** also offer an inline **Disable** button.

## Interactions

- **Click & selection:** reads Windows' single-click vs double-click Explorer preference (`SHGetSetSettings` / `SHELLSTATE`). Selecting a card or row highlights it; activating opens the folder/drive/tag/file (or opens Column 1 in Columns mode).
- **Context menus:** full shell context menu (`ShowItemFlyoutFor` from `08b-menu-items.cpp`) plus mod actions: **Unpin from Quick access** on Quick access cards, **Eject** on removable drives, and the tag `…` menu (Rename, Recolour, Delete, Open).
- **Drag & Drop:** full OLE `IDropTarget` on the Home island:
  - Drop a folder on **Quick access** -> pins to Quick access (`FavoritesPinLater`).
  - Drop files on a **Tag** card -> applies that tag (`TagsAddToItems`).
  - Drop files on a folder or drive card -> hands off to the target folder's shell `IDropTarget` (copy/move).
  - Always clears `DropDescription` on `DragLeave`.
- **Widget reordering:** drag section headers or use header `…` move up/down actions; order saved per user via `ModListSave(L"home.order", ...)`.

## Settings (`home` group in `settings.schema.json`)

- `homeEnabled` (`bool`, default `false`): **Replace the Home page**
- `homeBackground` (`int`, default `-1`): **Home background** (Same as Columns / Explorer / Theme / Acrylic / Mica / Mica Alt)
- `homeShowQuickAccess` (`bool`, default `true`)
- `homeShowDrives` (`bool`, default `true`)
- `homeShowNetwork` (`bool`, default `true`)
- `homeShowTags` (`bool`, default `true`)
- `homeShowRecent` (`bool`, default `true`)
- `homeDensity` (`int`, default `0`): **Card density** (Normal / Compact)
- `homeRecentLimit` (`int`, default `12`): **Recent files shown** (5 to 50)
- `homeTagPreviewLimit` (`int`, default `6`): **Files shown per tag card** (0 to 20)

*(Remember: no `: ` colon-space inside any setting description, as `build.py` rejects it.)*

## Architecture and code layout

New modular files under `explorer-extras/dev/src/` (built via `build.py`, never editing `.wh.cpp` by hand):

- `10k-home.cpp`: Home page detection (`IsHomeFolder`), `HomePanel` lifecycle (island creation, placement over Explorer's file area, DPI/theme/background via `IslandBackgroundTick`, per-window state on `WindowState*`), Details pane suppression hook.
- `10k1-home-widgets.cpp`: The five widget builders (Quick access, Drives, Network, Tags, Recent files), background loaders (never blocking the UI thread), collapse/order state, and empty-state banners.
- `10k2-home-dnd.cpp`: OLE `IDropTarget` for Home (pin, tag, folder/drive drop) and widget header reordering.
- `10k3-home-selftest.cpp`: Debug self-tests (`HOME SELFTEST pass`) covering widget order/collapse persistence, recent-files filtering, and Home CLSID detection.
- Targeted hooks in existing files:
  - `05-state.cpp`: `HomePanel* home = nullptr;` on `WindowState`.
  - `10d-details-pane.cpp`: hide Details pane while native Home is active, and hide/clear when Columns focus is in Home C0.
  - `07-columns.cpp` / `09-input.cpp`: render Home as grouped Column 0 when Columns is active on Home, and open C1 on selection/activation.
  - `11-window.cpp` / `12-entry.cpp`: start/release Home with window lifecycle, read `home*` settings.

## Implementation phases

### Phase 1 (`1.2.0`): Native Home surface + 5 widgets + startup sync + Details pane rule
- Home detection (`::{F874310E-B6B7-47DC-BC84-B9E6B38F5903}`) respecting Explorer's `LaunchTo` startup setting.
- WinUI 3 island placement over Explorer's file area with `homeBackground` support.
- All 5 collapsible widgets (Quick access, Drives with free-space bar, Network with empty-state Disable banner, Tags with inline N-file preview + click to open `TagResultsShow`, Recent files).
- Single-click vs double-click synced with Windows Explorer.
- Details pane strictly hidden on native Home view.
- Self-tests + smoke test update + visual check by Ari.

### Phase 2 (`1.2.1`): Columns mode integration (grouped Column 0 -> Column 1)
- When Columns is active on Home, Column 0 displays the 5 collapsible sections in grouped list form.
- Clicking/selecting a folder, drive, network share, or tag opens its contents in Column 1 to the right.
- Details pane stays hidden or empty while focus is in Column 0, and activates normally on Column 1+.
- Visual check by Ari.

### Phase 3 (`1.2.2`): Reordering, full Drag & Drop, context menus, density & polish
- Widget reordering (drag section headers + `…` menu) persisted per user.
- Full OLE Drag & Drop (pin folder to Quick access, tag files on Tag card, copy/move to folder/drive card).
- Full shell context menus (`ShowItemFlyoutFor`) + Unpin from Quick access / Eject / tag `…` menu.
- Density & item-count settings (`homeDensity`, `homeRecentLimit`, `homeTagPreviewLimit`) + README/docs update + `-Release` (`x86-64` + `arm64`) verification.
