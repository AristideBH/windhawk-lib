# Explorer Extras, changelog

Versions are the `@version` of the mod. The newest is first. Dates are when the version was tested by the author.

## 1.2.5 (2026-12-29)

- Home page: the Network and Recent files sections are hidden at first. Show them from the **Sections** list. A choice already made from that list is kept.
- Home page: a grid of cards no longer ends on a row of one or two: it uses fewer, wider columns.
- Home page: long names on cards wrap to two lines, and the whole name is in a tooltip.
- Home page: Quick access cards and their icons are a bit bigger.
- Test build only: a `CLICKTRACE` log of what is under the cursor when the mouse button goes down over an Explorer window, for the report of clicks not reaching a window's content.

## 1.2.4 (2026-12-29)

- Home sections can be hidden and shown from the page: **Hide section** and a **Sections** list in each section's menu, the same list on a right-click of the empty background, and **Show sections** when everything is hidden. The Home column shares it.
- The Network banner's **Disable** uses the same choice, so the list brings Network back. Switching the Network setting off and on no longer does.

## 1.2.3 (2026-12-29)

- Home page: each section's menu button now sits at the right edge of its cards, and follows the window's size.

## 1.2.2 (2026-12-29)

- Fixed: "This folder is empty" was drawn over the rows of the Home column and of a tag's column.
- Home sections can be reordered, by dragging a header or with Move up and Move down in its menu. The page and the Home column share the order.
- Drag and drop on the Home page: a folder onto Quick access pins it, files onto a tag card get the tag, and files onto a folder or drive card are copied or moved as in Explorer.
- Right-click menus on the Home page, the Home column and tag columns: the shell's menu, with Unpin from Quick access and Eject; a tag's menu; a section's menu.
- A tag's Rename and Delete work with the sidebar off.
- The Network section can be disabled from the Home column too. Compact density also applies to tag cards and all rows.

## 1.2.1 (2026-12-29)

- Home page: cards share the whole width, with even gaps between rows and columns and tighter section spacing.
- On Home with the Home page on, the View menu greys out the layouts that do nothing there.
- Columns on Home: the first column lists the Home sections as groups. A folder, drive or network place opens in the next column, and so do a tag's files.
- The Details pane stays empty while the Home column has the focus.

## 1.2.0 (2026-12-29)

- New, off by default: a redesigned Home page (settings group "Home") with five collapsible widgets: Quick access, Drives (usage bar and free space), Network, Tags (with a preview of each tag's files) and Recent files.
- It covers Explorer's Home only when the window is already there: "Open File Explorer to" and folder launches are unchanged, and This PC stays native.
- The Details pane is not shown on the Home page and comes back when you leave it.
- Cards and rows open with one or two clicks, following Windows' own Folder Options.
- Columns over Home, drag and drop, reordering and context menus on Home come in later versions.

## 1.1.11 (2026-12-28)

### Changed
- **Less work when idle:** the tag list file and the saved orders are read again only when needed.
- **Several users:** the order of Favorites and tags, hidden places and closed sections are kept per user.
- **Cloud folders** registered for the whole computer are listed too.

### Fixed
- **Favorites:** zip archives are no longer listed as pinned folders.
- **Tag lists:** leaving the list while a name is typed drops it instead of keeping half a name, and a right-click on a location opens the menu.
- **Sidebar:** a click or Enter after a row was moved is no longer ignored, the drop hint goes when a drag leaves, and edges are measured with the screen's scale.

## 1.1.10 (2026-12-28)

### Changed
- **Favorites:** the menu and the drop hint now say **Quick access**, which is what Sidebar Favorites are.
- **Tags:** one change (rename, colour, delete) runs at a time, for all windows. It goes on when the sidebar is made again, and a second one shows a notice.
- **Tag index:** the drives are walked again at start only after 24 hours, and a watcher that overflows rescans its own drive only, at most once an hour.
- **Storage:** the tag list and the tag index are now files in the mod's storage folder, one per user. The tag list is moved there once; the index is built again.
- **Portable Windhawk:** the order of Favorites and tags, and hidden places, are kept in values an INI file can hold.

### Fixed
- **Sidebar:** a folder name with a quote or an ampersand no longer stops the sidebar from being built, and a failed build is not retried all the time.
- **Tag lists:** the periodic reload no longer ends a name being typed, and unchanged rows and icons are no longer made again.
- **Settings:** the sidebar is made again only when one of its settings changes.
- **Startup:** the saved tag index is read on a background thread.
- **Stability:** handlers that held their own element, queued work for a closed window, a slow drive piling up threads and a few unload cases.

## 1.1.9 (2026-12-28)

### Fixed
- **View menu, pane entries:** **Navigation pane** and **Details pane** could show an icon and a check mark with no text.
- **View menu, two dots:** with Columns on, **Details** could keep its dot next to **Columns**.

## 1.1.8 (2026-12-28)

### Fixed
- **Sidebar, idle and background windows:** the sidebar checks its window less often when nothing happens there, instead of every 60 ms.
- **Sidebar splitter:** with swapped mouse buttons, a drag over Explorer's splitter is followed with the right button.
- **Sidebar and tag list backgrounds:** when Explorer's list colour cannot be read, the theme colour is applied once, as in the catalog line.
- **Sidebar without Columns:** turning Columns off no longer closes the sidebar.
- **Sidebar settings:** a change to the drive options is read before the sidebar is made again.
- **Tag index:** a saved index file of an unexpected size is refused before memory is reserved for it, and unloading is safer.
- Includes the fixes of 1.0.25 (below).

## 1.0.25 (2026-12-28)

Stability, reliability and performance fixes.

### Fixed
- **Unload:** no endless wait for a window thread that can no longer be opened, and handlers that hear handled events are now released on their thread.
- **Short timers** (column width animation, open in new tab, drag label fade, toolbar refresh) are held until they stop, so they can no longer be dropped before they run.
- **Details pane:** swapped mouse buttons are honoured by the splitter and the preview focus checks.
- **Explorer's list colour:** when it cannot be read, the theme colour is applied once instead of being retried all the time; failed drawing resources are handled.
- **Labels:** less work on each paint, and the last painted row is released with the fonts.
- **Graphics adapter list:** stops on any enumeration error.

## 1.1.7 (2026-12-02)

From the AI review of the catalog update (1.0.24, below), which this line shares.

### Fixed
- **The sidebar's right edge:** the grip over Explorer's splitter reacts only to the primary mouse button, honours swapped buttons, and with touch or pen leaves the splitter free for a moment so the next touch resizes the pane (as the details pane's edge, 1.0.24).
- Everything else of 1.0.24 (rename, menus, backgrounds and the rest) is in this line too.

## 1.1.6 (2026-12-02)

### Added
- **Device rows in the details pane of This PC**, from the catalog line (1.0.23, below): the device and its model, Windows, the processor, the memory, the graphics and how long Windows has been running, after "Contains". The rest of 1.0.23 was already in this line, from 1.1.0 to 1.1.5.

## 1.1.5 (2026-12-01)

### Added
- **Ctrl+B shows and hides the navigation pane** (and with it the sidebar), as View, Show, Navigation pane does. It is a setting (**Sidebar**, off by default) and needs the details pane on, which brings the navigation pane's entry along.
- **Hidden items in Columns** (when Explorer shows them) have a faded icon, as in Explorer's own views.
- **Right-click on the tag lists:** a tag in the list of tags opens its menu (as in the sidebar); a file in a tag's list also offers **Remove the tag**; the empty space opens a menu: Open in new tab, the tag's entries, Sort by and Refresh in a tag's list, and New tag, Sort by (name, number of files) and Refresh in the list of tags. Rename and New tag there type the name in the list itself.
- **Back from a tag's list** opened from the list of tags (the arrow, Backspace, Alt+Left, Escape) goes back to the list of tags.

### Fixed
- **Columns not offered or restored in a This PC window:** on a recent Windows build the View menu of that window lists Explorer's Details and Preview pane entries right after the eight layouts, with no separator; the mod no longer took it for the View menu, so it added no Columns entry and restored nothing. Both orders are accepted. The search for the View menu also keeps trying for about 18 s instead of 2.
- **Rename in Columns** from the toolbar's Rename button and from the right-click menu, for one item or several: the toolbar's waited for a reload that never came (it was meant for a new folder), and the menu's did nothing for several items.
- **A crash on right-click in Columns** with some programs' menu entries installed (issues 4 and 7): the mod's right-click menus now get Explorer's view as their site, as Explorer's own do, ask an entry for its name only within the menu's range and with a wider buffer, and log each entry before asking it, so a crash that is left names its entry.
- **The details pane's left edge:** the pane also covers Explorer's splitter beside it, whose opaque strip showed next to a translucent pane. A thin divider marks its edge, and dragging the edge still resizes the pane.
- **The details pane's Tags section** does not show for items that cannot carry tags (This PC, a library, a phone), instead of a line saying so; it fades in when it comes back.
- **The sidebar's icons** are sharp and whole: each is the icon's own frame for 16 px times the display scale, as Explorer's navigation pane draws it, instead of the columns' 20 px picture shrunk down. They are read again when the window moves to a screen of another scale.
- **The list of tags** no longer leaves an empty band under its title (the row of the column titles, which it does not have).
- **The tag lists' background** is the Columns panel's (**Panel background**), Acrylic and Mica included, instead of always the theme colour.
- **The sidebar's row highlights:** the hover and the selected fills are the same shape, 4 px in from each side of the sidebar, instead of touching its edges; the icons and names do not move.

## 1.1.4 (2026-11-30)

### Added
- **Acrylic and Mica backgrounds** (issue 5): **Panel background** for Columns now offers Acrylic, Mica and Mica Alt, which let the desktop show through like a translucent Explorer (for example with Windows 11 File Explorer Styler), instead of a solid colour that covered it. The sidebar and the details pane have their own **Sidebar background** and **Pane background**, which follow the Columns panel's by default.
- **Columns in the right-click menu:** right-clicking the empty space of a folder now offers Columns in its **View** submenu, after Explorer's own layouts, in both the Windows 11 menu and the classic one. Without the command bar (for example with File Explorer Styler's "No command bar"), this is the way to Columns.
- **Ctrl+Shift+9** turns Columns on, next to Explorer's own Ctrl+Shift+1 to 8. The right-click menus show it, as Explorer shows its own.
- **The menu of a column's empty space** now lists what Explorer's own does under its quick row: View (Columns checked, and Explorer's layouts to leave it), Sort by, Group by, New and the entries other programs add.

### Fixed
- **The sidebar's right edge:** the sidebar now also covers Explorer's own splitter and margin, whose opaque strip and double border showed beside a translucent sidebar. A thin divider marks its edge, and dragging the edge still resizes the pane (Explorer's own splitter takes the drag).
- **The details pane over Acrylic or Mica:** its pages no longer paint a solid background over the backdrop.
- **Columns not restored in a new window** (issue 6): when the window does not show a folder within 5 s (a page that is not a folder, such as Home on some builds, or a slow start), Columns is restored when the first folder shows, instead of not at all.

## 1.1.3 (2026-11-25)

### Removed
- **The Toolbar part**, as in 1.0.22 of the catalog line: its spacing and corners are a Windows 11 File Explorer Styler config (`docs/toolbar-styler.md`), and the resizable search box is the Explorer Search Box Resize mod.

The catalog line (1.0.21 and 1.0.22, below) and the sidebar's test builds (1.0.21 to 1.0.24 and 1.1.x) were numbered apart; this version brings them together.

## 1.1.2 (2026-11-25)

### Changed
- **Labels are off by default** (**Show labels**), as the catalog review asked: they are the one part of the mod that writes into files. Turning them on works as before. With labels off, the sidebar does not start the tag index.

## 1.1.1 (2026-11-24)

### Fixed
- **Columns missing from the View menu.** The tag index watcher could re-read the same tagged files thousands of times in a row, which kept Explorer busy so that the mod gave up looking for the View menu. A file is now read at most once a second.

## 1.1.0 (2026-11-24)

### Added
- **Sidebar** (off by default, **Replace the navigation pane**): Favorites, Locations and Tags in place of Explorer's navigation pane. Pin by drop, drag to reorder, folded sections, drives and devices group, This PC, Recycle Bin and drive menus, keyboard use. Documented in `docs/sidebar.md`.
- **Tag lists:** a tag opens the files that carry it, from a background index of the fixed local drives, with sortable and resizable columns, the details pane, the right-click menu and Back. Open in a new tab names the tab after the tag. Rename, recolour and delete a tag on every file, with progress.
- **Options:** header hover, collapsible or flat drives, tag counts, tags order (recent, mine, by name) and number shown, free-space bar and eject button on drives, keyboard in the sidebar.
- **Columns:** a muted notice in an empty column and a spinner while a folder loads (**Notice in an empty column, and while one loads**, under Columns, Content).
- **Right-click menus** of the sidebar and of tag lists share one menu with Explorer's own entries, and sidebar settings apply live.

## 1.0.24 (2026-11-23, a sidebar test build; the catalog line's 1.0.24 is the next section)

Groundwork for the sidebar (design in `docs/superpowers/specs/2026-11-23-sidebar-design.md`); nothing in the interface changes yet.

### Added
- **A tag list** (`03d-tag-list.cpp`): the user's tags with name, colour, hidden and last-use time, kept as one value. The "Add a tag" flyout now reads its suggestions from it, and a tag added to a file is added to the list. The eight recent tags the first builds stored are taken in once.
- **A tag index** (`04d-tag-index.cpp`): which files carry each tag, across the fixed local drives. One Explorer process walks the drives in the background and watches them for stream writes, the others read what it saved. It is started by the debug build only for now; the sidebar will start it. Rename, recolour and delete passes rewrite the tag on every file and keep the files' times.

### Fixed
- `build.py` reads the parts with Windows line endings, as a git worktree checks them out.

## 1.0.24 (2026-12-02)

From the AI review of the 1.0.23 update.

### Fixed
- **The details pane's edge:** the grip over Explorer's splitter now reacts only to the primary mouse button (a right or middle click on it does nothing, and nothing is pressed that the user did not press), honours swapped buttons, and with touch or pen leaves the splitter free for a moment so the next touch resizes the pane.
- **Rename from the toolbar:** the item renamed at once is a *selected* one with the name in Explorer's box (names are not unique with the extensions hidden: `report.docx` and `report.pdf` are both "report"); a new item is renamed once the column lists it, and the one Explorer's view has selected is taken when several share the name.
- **The View entry of the right-click menu** is added only to the View submenu, not to a Sort by or Group by that has the same shape; in the classic menu Explorer's own layout mark comes off while Columns is on.
- **The menu's site** (the 1.0.23 crash fix) is given only when Explorer's view shows the column's folder.
- **The details pane's Tags section** also appears for paths of 260 characters or more.
- **The restore wait** on a page that is not a folder (Home) slows down after two minutes, and the search for the Sort menu stops after the first seconds.
- **The panel and pane backgrounds** are applied again when the first try could not sample Explorer's colour, and are read once when the panel is made.
- **Graphics on This PC** come from DXGI: only the adapters that are present, without software ones.
- **The pane's View menu entries** are put back when Explorer makes the View menu again.
- The unused parts of the menu builder, empty blocks and other leftovers the review listed are gone, and every shell menu entry is asked its name through the same guarded call.

## 1.0.23 (2026-12-02)

Fixes for the issues reported on the project page, and a finishing pass on Columns and the details pane.

### Added
- **Acrylic, Mica and Mica Alt backgrounds** (issue 5): **Panel background** for Columns now offers them, which let the desktop show through like a translucent Explorer (for example with Windows 11 File Explorer Styler), instead of a solid colour that covered it. The details pane has its own **Pane background**, which follows the Columns panel's by default.
- **Columns in the right-click menu:** right-clicking the empty space of a folder offers Columns in its **View** submenu, after Explorer's own layouts, in both the Windows 11 menu and the classic one. Without the command bar (for example with File Explorer Styler's "No command bar"), this is the way to Columns.
- **Ctrl+Shift+9** turns Columns on, next to Explorer's own Ctrl+Shift+1 to 8, which leave Columns for that layout. The right-click menus show the shortcut, as Explorer shows its own.
- **The menu of a column's empty space** lists what Explorer's own does under its quick row: View (Columns checked, and Explorer's layouts to leave it), Sort by (with Tags), Group by, New and the entries other programs add. It opens under the pointer, like the other menus.
- **A notice in an empty column, and a spinner while a folder loads** (**Notice in an empty column, and while one loads**, under Columns, Content).
- **Hidden items in Columns** (when Explorer shows them) have a faded icon, as in Explorer's own views.
- **Device rows in the details pane of This PC:** after "Contains", in the pane's own table: the device and its model, Windows (edition, version, build, architecture), the processor and its cores, the memory, the graphics and how long Windows has been running. A click on a value copies it, as for the pane's other rows. Nothing that identifies the machine beyond its name: no serial number, no address.

### Fixed
- **A crash on right-click in Columns** with some programs' menu entries installed (issues 4 and 7): the mod's right-click menus now get Explorer's view as their site, as Explorer's own do, ask an entry for its name only within the menu's range and with a wider buffer, and log each entry before asking it, so a crash that is left names its entry.
- **Columns not restored in a new window** (issue 6): when the window does not show a folder within 5 s (a page that is not a folder, such as Home on some builds, or a slow start), Columns is restored when the first folder shows, instead of not at all.
- **Columns not offered or restored in a This PC window:** on a recent Windows build the View menu of that window lists Explorer's Details and Preview pane entries right after the eight layouts, with no separator; the mod no longer took it for the View menu, so it added no Columns entry and restored nothing. Both orders are accepted. The search for the View menu also keeps trying for about 18 s instead of 2.
- **Rename in Columns** from the toolbar's Rename button and from the right-click menu, for one item or several: the toolbar's waited for a reload that never came (it was meant for a new folder), and the menu's did nothing for several items.
- **The details pane over Acrylic or Mica:** its pages no longer paint a solid background over the backdrop, and the pane covers Explorer's splitter beside it, whose opaque strip showed. A thin divider marks its edge, and dragging the edge still resizes the pane.
- **The details pane's Tags section** does not show for items that cannot carry tags (This PC, a library, a phone), instead of a line saying so; it fades in when it comes back.
- **A shortcut whose target is gone** no longer opens Windows' "Problem with shortcut" box once for each such shortcut when a folder is listed (the Recent folder is full of them).
- **Grouping by a number** (Home: Quick access, Favorites, Recent) shows the property's own names and keeps the numeric order.

## 1.0.22 (2026-11-25)

### Removed
- **The Toolbar part**, as the catalog review asked for a smaller mod: its spacing and round corners are now a config for Windows 11 File Explorer Styler (`docs/toolbar-styler.md`), and the resizable search box is its own mod, Explorer Search Box Resize. Updating the mod puts Explorer's own toolbar back.

## 1.0.21 (2026-11-25)

### Changed
- **Labels are off by default** (**Show labels**), as the catalog review asked: they are the one part of the mod that writes into files. Turning them on works as before.

## 1.0.20 (2026-11-23)

### Fixed
From the seventh AI review:
- **Drag that leaves the panel and comes back:** the panel's auto-scroll and the spring-loading of a folder work again. The mod's tick only waits, while a dialog or a drag of the mod is open, for what takes the panel or the window down.
- **Preview handler of a window that closes during the preview:** the handler is unloaded and released when its preview call returns after the window is gone (its process kept the file open).

The two points left (labels in the files, the overlap with other mods) are the maintainers' calls, as the PR says.

## 1.0.19 (2026-11-23)

### Fixed
- **A file selected in an earlier column showed its parent folder in the details pane.** Coming back up to a folder, Explorer puts back the selection it remembers for it (the folder the user came up from), which undid the mod's selection of the file. The selection is checked again for 1.6 s and set again if Explorer took it back.

## 1.0.18 (2026-11-23)

### Fixed
- **Per-folder memory** keeps the folders you open, not only those you change: the one used longest ago makes room for a new one, and only that one value is written (it rewrote all 150 on each eviction).
- **Tags in Group by:** Explorer is told to read a folder again only when the folder has labels.
- **Icons during a delete's fade:** the icons of the new listing wait for their rows, so no row keeps another file's icon.
- **Compress** gives plain names in the archive. A name gets `.\` in front only when it starts with @ or -, which tar would take for an option.
- Tidy: `no_destroy` is gone from the plain mutexes, maps and sets of the mod (the ones that hold WinRT objects keep it).

## 1.0.17 (2026-11-23)

### Fixed
- **Details pane across tabs:** at most four follow-ups a window in ten seconds, so a pane that Explorer will not change is left as it is instead of being toggled again and again.

## 1.0.16 (2026-11-23)

### Fixed
- **Details pane in a new tab:** Explorer applies its own setting to the tab a little after it opens, and could undo the mod's follow-up. The tab is looked at again, up to twice.

## 1.0.15 (2026-11-23)

### Fixed
From the sixth AI review:
- **Crash with Preview documents and code off.** Selecting a picture, a video or a song built no card for the preview, and the preview then used it. The card is built for them whatever the setting for documents says.
- **A window that closes inside a dialog, a preview call or a drag of the mod** is released after them, not under them. The mod's tick leaves the panel alone while one is open, the drop onto a folder holds its own reference on the target, and a window's queue is cleared under the lock the mod's threads use.
- **Rename** takes the items by their ids before the first one is renamed (a dialog of the rename can read the folder again and move the row numbers), checks that the column is still there afterwards, and a menu opened during the fade of a deleted row no longer keeps old row numbers.
- **Mouse buttons swapped:** a drag out of the panel no longer drops at once. The drag button is the physical right one then.
- **Touch drag** gives no preferred effect any more (except out of an archive, where it is a copy): the target decides, as for the mouse.
- **A window that closes** lets go of the menu's templates and style and of its wait timers.
- Smaller ones: no more null queue in the unload's drain, the readers check the unload under their lock before a job is queued, Keywords are served as labels only when the write guard is in too, Extract here and Compress work on the Desktop, a window's drop registration is forgotten with the window, turning every area off then on again releases the labels' and the toolbar's objects.
- **Details pane:** the shell's preview stays above the pane when the pane is raised, a change made with Alt+Shift+P counts as your choice for the other tabs, and with Preview redirect off the tabs are left alone.
- **Thumbnails:** the black of a folder's picture goes, but a photo or a video frame keeps its black.
- Left as they are: the labels' streams and the overlap with other mods (the PR says why).

## 1.0.14 (2026-11-23)

### Fixed
- **A folder held under a drag** no longer opens when that would remove the column the drag comes from, or the folder being dragged.
- **Columns switched off** with the details pane off but labels or the toolbar on no longer takes their handlers with it.
- Looked at and left as they are: the 400 ms follow-up timer (a running timer is owned by its queue), the touch drag operations and the type cache (both per thread, cancelled and freed by each window's own cleanup).

## 1.0.13 (2026-11-23)

### Fixed
- **Details pane follows your last choice** is read from Explorer's own pane (shown or not) when you toggle, not from the mod's pane, which lags behind it. Toggling off then on across tabs no longer comes back hidden.

## 1.0.12 (2026-11-23)

### Fixed
- **Details pane and a new tab.** The new tab's window came up over the mod's pane, and Explorer's own pane showed in every tab. The pane is brought to the front when the tab changes, and kept there while the tab settles.

## 1.0.11 (2026-11-23)

### Fixed
- **Touch drag** of items taken out of an archive offers a copy only and prefers a copy (it forced a move).
- **Unload** no longer waits for a window whose thread has ended before it ran the cleanup (the wait ends with the thread).
- **Undo of a delete** finds the item in the Recycle Bin when Explorer hides file extensions.
- Not changed: the navigation pane drop fallback. A drop is made after the button is up, so the keys it passes are right.

## 1.0.10 (2026-11-23)

### Fixed
- **Black squares on folder pictures**, in the columns and in the details pane. The shell gives the thumbnail of some folders (empty ones) as a picture on opaque black. Such a picture is given up for the folder's icon, which has its transparency; every other thumbnail is kept.

## 1.0.9 (2026-11-23)

### Fixed
- **Icons.** (see 1.0.10 for the black squares)

## 1.0.8 (2026-11-23)

### Fixed
- **Icons.** A picture the shell gave without an alpha channel showed on a black square (folders in the columns): the black that touches its edge is now transparent. An item whose thumbnail could not be made showed Fluent's default glyph (some PDFs, a folder): its type icon is asked for then.

## 1.0.7 (2026-11-23)

### Fixed
- **First column reset by a click on a row.** In Home or Quick access a folder row is a link: Explorer reported the folder's own id, which did not match the one the mod had asked for, so the columns were rebuilt with that folder first. The two are now compared by their path on disk too.

## 1.0.6 (2026-11-23)

### Fixed
- **Compress to** failed everywhere the folder is a special one (the Desktop, Downloads): the folder was given to tar by its display name. It is the path on disk now.
- **Group by** showed the Tags entry twice in a folder with several grouping types set: Explorer lists the entry twice there. Only the first is shown, with the check of either.
- **Details pane across tabs and windows.** Explorer keeps the pane per tab and per window. A tab or a window that comes to the front now follows what you chose last, once.
- Not found yet: the freeze after a sidebar click with two tabs open, and the first column being reset by a click on a row. The debug log now records each navigation pane click, with the cursor position.

## 1.0.5 (2026-11-23)

### Fixed
- **Several tabs and windows.** Since 0.78.10 a tab switch was noticed late or not at all, because the windows the timer looked for were kept from the last tick: the panel and Explorer's sort and group options then followed the wrong tab, and the columns were rebuilt back and forth. The lookup is done each tick again, and every tab switch is seen at once.
- **Sidebar.** The setting **Sidebar sets the first column** is back (on by default): a click on Home, Gallery, OneDrive or a pinned folder in the navigation pane makes it the first column. Off, the columns follow it like any other navigation.
- Fixes from the fifth AI review:
  - the context menu is held by a reference of its own while a command runs, so a confirmation or Open with can no longer free it under the command
  - a pending icon goes to the row it is filed under and the row is checked, so a delete followed by scrolling cannot reach a row that is not built
  - the preview handler's calls hold a message loop scope, so a closing window or the unload waits for them
  - a window that closes lets go of its labels' fonts, flyouts and menu entries and leaves the list of threads
  - Compress to: names go to tar as `.
ame` (a name starting with @ or -C is a name), a failed archive is deleted with a message, there is no 10-minute limit, and too many items say so
  - the pane's island is built into locals, a window without a XAML root no longer stops the entry tick, the name of the Tags property is made once for all threads, `IsBadStringPtrW` is gone, a lost capture ends the pane's resize drag, the Windows folder is asked from Windows, and no reader thread starts while the mod unloads
- Still open from that review, to do next: the touch drag's default effect, the closing-window race at unload, the per-thread XAML objects of a closed window, the Recycle Bin names for undo with hidden extensions, and the navigation pane drop fallback.

## 1.0.3 (2026-11-18)

### Changed
- The mod folder is tidier: it holds the README, the changelog, the mod file (`explorer-extras.wh.cpp`), `assets/` and `docs/`. The parts, the build script, the settings schema and the developer notes moved to `dev/`; the feedback notes to `docs/`. The mod file itself is unchanged.
- The README has a 40-second video tour at the top and three captures (Columns, the details pane, Labels). The mod's own readme shows the first frame of the video as its picture.

## 1.0.1 (2026-11-18)

### Fixed
- Columns: the last column has its line on the right again (it was fixed off in 0.66, with the option; it is now fixed on, and there is still no setting).
- Columns: the round badge behind the chevron of the folder you came from is behind the chevron again. It had stayed in the column where the chevron was before the labels' dots got a column of their own.

## 1.0.0 (2026-11-18)

The first stable release. The mod is no longer called a beta.

### Changed
- The README and the mod's own readme are rewritten, with the same text for the four features (Columns, Details pane, Labels, Toolbar), a short "Good to know" part (labels stay in the files, QuickLook, what was tested, built with AI assistance) and an Install part that starts from Windhawk's catalog.

## 0.79 (2026-11-18)

### Fixed, from the fourth AI review of the catalog pull request
- The recent tags are kept as one single-line value per tag (`labels.recent.0` and so on, with a count), not as one text with line breaks: portable Windhawk keeps its storage in an INI file, which cannot hold a line break, so the list was lost at every restart there. The list you had is empty after this update.
- A write of Tags through the hooked property store reads the item's own stream to know which labels to take out, instead of asking the folder cache, which may have dropped the folder since the editor showed the list.
- A very long Markdown file is previewed up to 600 blocks, then a "…", instead of building the whole page.
- The details pane's timer step keeps the file list, tab and details host windows it found, like Columns does, instead of searching the window tree each time.

### Documented
- Labels stay in the files after the mod is disabled or uninstalled, also on network shares that support named streams; **Clear tags** removes them while the mod runs. Said in the README, the labels page and the mod's own readme.

### Changed
- Content and Tiles views: the dots after the text sit on the line of that text (in Content they were about 3 pixels too low, in Tiles 2), and in Content a little further from it (4 pixels more at 100 percent).

### Added
- **Recent tags.** The **Add a tag** flyout (in the details pane and from the right-click menu) lists, under **Recent**, the last eight named tags you used, with their colours: one click gives one to the selection, so a name is typed once. They are kept between sessions in the mod's storage.

## 0.78 (2026-11-18)

### Fixed, from the third AI review of the catalog pull request
- The Sort by and Group by entry that the mod renames (Windows calls it Keywords, **Mots clés** in French) gets Windows' own name back when the mod unloads.
- Hooks that were set with raw casts (the paint hook, the property store) are set with typed pointers, and the catalog file leaves out the log statements that only a test build writes.
- A folder on a network share is never asked whether it still exists, from the window's thread: an offline share could freeze the window for half a minute. The columns of a deleted network folder are therefore not pruned by that check.
- A timer tick of Columns no longer walks the window tree twice: the file list and tab windows it found are kept while they are still shown.
- A label served as a Tags value is never written into a file's own metadata: a write of Keywords through the hooked property store takes out the label names the file did not already have as keywords (a real keyword with a label's name stays). Checked by hand with Properties, Details on a JPEG with the keyword Holiday and two labels: adding a tag wrote only "Holiday;Beach". That dialog uses a store the hook does not touch, so the guard is a second line of defence.

### Added
- **Sort and group by tags.** Explorer's own **Sort by**, **Group by** and **Tags** column use the labels: in **Group by** choose **Tags** (**Mots clés** in French; under **More** in **Sort by**), and each label is a group (an item with two labels is in both). The tags a file already has are kept, and the labels added to them. Done by serving the labels as the `System.Keywords` property from a hook on the property store of Explorer's file system items, found with a probe, so no schema is registered and no admin rights are needed. A folder not read yet when Explorer first asks is read again by Explorer as soon as it is, and an item moves to its group when its label is set. Columns groups by Tags too (each label is a group, an item in each of its labels), and the entry Windows calls Keywords (**Mots clés** in French) is renamed to the mod's own **Étiquettes** / **Tags** in the Sort by and Group by menus. A setting, **Sort and group by tags** (on), in the Labels group.

## 0.77 (2026-11-17)

### Fixed, from the second AI review of the catalog pull request
- Unloading the mod waits for every window's thread with no time limit, and outside a dialog or drag of the mod, so a busy window can no longer run the cleanup after the mod is gone.
- No more `IsBadReadPtr` in the labels' DirectUI code: a `VirtualQuery` check, and a null check in the paint hook.
- Labels work when the mod starts with Explorer: the paint hook is installed when `dui70.dll` loads, which can be after the mod.
- The **Tags** entry is taken out of Explorer's right-click menus when the mod unloads.
- Toolbar: switching the area off gives back Explorer's own corners exactly, a settings change reaches every window even when Columns and the details pane are off, and a window gets the toolbar when only the toolbar is on.
- The paint hook no longer takes the lock on the window states for each element it paints.
- Labels never wait for the disk on the window's thread: the pane's Tags section, the **Tags** submenu and the check that a drive keeps the tag stream are read on a mod thread (the items are there at once, disabled, until the read is done), and every tag is written on a mod thread, whatever the number of items. A slow or offline network share no longer freezes the window.
- The catalog file leaves out the debug-only self-tests, and the start line shows the real version.

### Added
- **Toolbar**, a new area, with its own **Toolbar** group on Windhawk's page. Every part is a setting, and switching the area off, or unloading the mod, puts Explorer's own values back.
  - **Navigation buttons.** Explorer gave Back, Forward, Up and Refresh a margin of 8 on each side, so two buttons were 16 apart and the address bar sat 17 away from Refresh. **Gap between the navigation buttons** (4 pixels by default, 0 to 16) and **Gap between the navigation buttons and the address bar** (4, 0 to 16, Explorer's is 8). The address bar takes the room that frees.
  - **Command bar.** **Gap between the command bar buttons** (4 pixels by default, 0 to 8, Explorer's is 8). It follows the buttons Explorer builds as the selection changes.
  - **Search box.** **Resize the search box by dragging** (on): a handle on the edge between the address bar and the search box with the left-right resize cursor, for the mouse, touch and pen. A double click or double tap goes back to **Search box width** (0 keeps Explorer's proportion, up to 800). A dragged width is kept across windows and restarts until the setting changes, and a narrower window keeps 240 pixels for the address bar.
  - **Corners.** **Corner radius of the address bar** and **Corner radius of the search box** (4 by default, Explorer's own; 0 to 16).

### Changed
- New defaults, from the author's own settings: double-click on empty space goes up one column (on), only real Desktop items (on), no focus outline (off), the theme's colour as the panel background (instead of Explorer's), no accent on stale columns (off), alternate row shading (on).

## 0.76.2 (2026-11-17)

### Fixed, the smaller findings of the Labels review
- Writing a tag no longer cuts the stream before the new text is written, so a write that fails cannot leave an item with no tags, and a hidden or system item can be tagged again.
- A file that is in use, or that you have no access to, is no longer reported as having tags "this version cannot read": the pane and the menus say it is in use or read-only.
- Hidden items are read for labels only when Explorer shows hidden items, so a hidden file can no longer take the dot away from a visible one with the same displayed name.
- On a drive that cannot keep labels, the Tags entry of both right-click menus is greyed, with "needs an NTFS drive" in its name, instead of missing.
- The fonts and flyouts that labels keep on each window thread are released at unload.

## 0.76 (2026-11-17)

### Fixed, from a review of the whole Labels work
- The handlers that the right-click menu gave to Explorer's elements are taken off at unload in every window, also in one that was open before the mod loaded (such a window has no state of its own, so nothing took them off before). This could have crashed Explorer after the mod was disabled or updated.
- A folder is read again when you show it, so a rename, a file tagged by another program or a file copied in shows its dot (0.77.23: no longer every 20 seconds while it is on show, which was a lot of reading on a network folder). The read of a folder you leave is cancelled. Before, a folder read once kept its dots until Explorer restarted.
- Tagging one of two items that show the same name (hidden extensions) no longer puts the dot on both, and a newly tagged item no longer has its dot on top of the type text in Content.
- The pane says when an item has no dot because another item shows the same name.
- A tag name such as `{wip}` or with unusual characters can no longer stop the pane from showing a file.
- Tags from the right-click menus (Explorer's and Columns') now report a read-only or locked file, and refresh the pane. Many files are written on a thread of the mod, not by the window, and a big selection is not read every time the pane or the menu is built.
- After **Show labels** is switched off, the dots go at once and the Tags entry of a menu that was already built is taken out.

## 0.75 (2026-11-17)

### Added
- **Labels**, a new area: colour labels, like the tags of macOS, on files and folders. A label is a coloured dot with an optional name, from seven colours and a neutral gray, up to 16 on an item.
- The dots show after the name in every view of Explorer's own list (Details, List, Tiles, Content, and the icon sizes) and in Columns, stacked when there are several and with a small plus when there are more than four. They follow the light and dark theme.
- A **Tags** section in the details pane: the labels of the selection as badges that wrap, an **Add a tag** link (the colours and an optional name), and a menu on each badge to remove it. With several items selected, a label on only some of them is dimmed, and its menu can add it to all.
- A **Tags** entry in the right-click menu, in Explorer's own list and in Columns: the colours as checkable items, **Add tag** and **Clear tags**.
- Labels are kept in a named stream of the file itself, so they follow it on NTFS when it is copied or moved. The file's dates are not changed. A drive that is not NTFS, a read-only file or a file in use is told to you, not guessed at.
- A **Labels** group on Windhawk's page: **Show labels**, and a name for each colour ("Red = Urgent").
- Window threads that the mod never saw being created (a window open before the mod loaded) are found by class, so labels work in them too.
- 0.75.1 and 0.75.2: in Content and Tiles the dot starts at the text edge of the name, and the Type line of a Content row is measured with the size of its own font.
- 0.74.x: the hook on Explorer's right-click menu; 0.73: Columns; 0.72: the pane; 0.70 to 0.71: the dots on the list.

## 0.68 (2026-11-17)

### Changed
- A new setting, **Count folder sizes by itself** (Details pane, Pane), off by default. A folder's size, contents and types are no longer counted when it is selected, which used some CPU on a slow computer: the pane shows a button, **Get folder size**, and counts when you press it. On, it counts by itself as before.
- 0.68.2: the readme in Windhawk and the README say that a folder's size is counted when you press Calculate, or by itself if the setting is on.
- 0.68.1: the folder size button is a compact **Calculate** button in the row "Size and content", the name on the left and the button on the right like the other details.
- The wheel hook is gone. A preview scrolls with the wheel without it, so the mod no longer puts a global mouse hook in Explorer.

## 0.67 (2026-11-17)

### Changed
- Archives open as folders when Windows hides their extension (the default: `backup.zip` is shown as `backup`). The real name decides, not the name shown.
- Renaming keeps the extension that is really there, shown or hidden, and a name with dots (`v1.2 notes`) is no longer cut at its last dot. This holds for one item and for several.
- 0.67.1: with a grouping on, Invert selection and Select none from the toolbar leave no group header selected.
- Taking Explorer's selection after a toolbar command, such as Invert selection, is linear: a big folder no longer makes the window wait.

## 0.66 (2026-11-16)

### Changed
- The mod's own settings window is gone: the settings are on the mod's page in Windhawk, in groups (Columns with its Behaviour, Content, Layout and Memory; Details pane with its Pane and Previews; and a new Limits group). The switch of each area is the first setting of its group. How it was built is kept in `docs/settings-window-notes.md`.
- Four options are fixed in the code, at the values they had: the marks of cloud, network and device items, a folder held under a drag opening, no line on the last column, and a click in the navigation pane making its folder the first column (this one now on for everybody).
- A change on Windhawk's page applies at once, and the columns are fitted and read again when it needs it.
- The settings keys changed with the groups, so every setting returns to its default once.
- The "Extras" entry of the toolbar's ... menu is gone, since it only opened the window.
- 0.66.4: the details pane's button in the toolbar no longer shows a ticked state: no accent colour, and the icon stays as Explorer draws it (the one-colour icon is gone with it). After this update, if the mod's settings page looks wrong, use Windhawk's reset to defaults once: the settings were renamed in 0.66.
- 0.66.3, from the third review: the calls that can show a dialog (paste, a drop, a rename in place) also hold the cleanup back until they return; the timer that waits for a dialog is held, so it ticks; the first change of a setting rebuilds the columns too; icons are asked for at the scale of the window's monitor; two leftover fields of the settings window are gone.
- 0.66.2: the macro for debug-only log lines is no longer named like a Windhawk symbol (`Wh_LogV` is now `LogVerbose`), which the catalog check flagged.
- 0.66.1: the texts of the settings, the readme in Windhawk and the documents are brought up to date (the minimum width and the item limit had no description).

## 0.65 (2026-11-16)

### Changed
- Type-to-jump uses the character the key makes on your keyboard layout (accented letters, digits that need Shift on AZERTY).
- A folder or file made from the toolbar's New menu is renamed in the column once it is listed, as the one just made, not the item that was selected.
- Icons are asked for at the size of the screen (they were 32 px and soft at high DPI).
- The log of a normal build is quiet: the lines that come with every click, selection or drag are only in a debug build.

## 0.64 (2026-11-16)

From the second catalog review.

### Changed
- The cleanup at unload no longer runs inside a dialog or a drag the mod started (a Delete confirmation, Properties, a paste, a drag out): it waits until that ends. The touch-drag operations that are still waiting are cancelled, and waited for without a time limit.
- The mouse-wheel hook for out-of-process previews belongs to one window thread, and is on only while the pointer is over the preview.
- A context menu no longer keeps its submenus and buttons alive until the window closes.
- Switching Columns off keeps the details pane; before, the pane went with it.
- The notify window's class counts any registration failure as a failure.
- "Open in new tab" presses the tab strip's add button, as a click would. 0.60 had changed it to the folder's `opennewtab` verb, which opened a new window.

## 0.63 (2026-11-16)

Smaller fixes, from the Windhawk catalog review.

### Changed
- OneDrive files of every sync state get their mark (the reparse tag mask kept only one of sixteen).
- A `.ts` file is a video only if it is an MPEG transport stream; TypeScript files are shown as text.
- The folder size is not counted for a drive's root or a network share, where the count ran for its whole time limit.
- The columns' width limits are read together, so a change made at the wrong moment cannot reverse them. The pane's preview height is shared safely between windows.
- System libraries are loaded from System32 only. Windhawk's own helpers replace hand-made hook and string-setting code. Settings that were always on are gone, and so are a few unused functions and a log helper that grew without end.

## 0.62 (2026-11-16)

### Changed
- A context menu, a drag or a rename in a column is closed or cancelled when that column's listing changes under it (a download finishing in the folder, for example), or when the column is removed. It kept row numbers, so Compress, Move or Rename could act on other files. The pointers to a removed column are cleared too.

## 0.61 (2026-11-16)

### Changed
- The timers of the panel and of the details pane no longer tick every 60 ms in every window. A window you are working in keeps the quick tick; a window left alone ticks every 120 to 250 ms, and one in the background every 400 ms. Anything pending, a drag, a load, an animation or a playing sound, keeps the quick tick.

## 0.60 (2026-11-16)

Hooks and input, from the Windhawk catalog review.

### Changed
- Alt+P is taken in Explorer's accelerator hook, on the window's own thread. The mod no longer installs a system-wide keyboard hook for each window, which every keystroke on the computer waited on.
- The mod sends no keys. The details pane is shown and hidden through Explorer's own Details control, as a click would. "Open in new tab" uses the folder's own verb instead of Ctrl+T, which went to whatever window had the focus.
- The preview handler is asked to take the focus itself. The mod no longer attaches Explorer's input to another process's.

## 0.59 (2026-11-16)

### Changed
- A closed Explorer window now releases what the mod put in it: the panel, the details pane (its player and preview handler included), the menu entries and the window's state. It was left behind before, a little more with each window closed. The mod watches the window's own destruction for this. 0.59.1 also stops a song or video playing in a window that was open before the mod loaded and then closed, and makes the unload wait for a touch drag that is still getting its files ready.

## 0.58 (2026-11-16)

### Changed
- Every handler the mod gives to a XAML element is now kept as a revoker and taken off at unload, before anything is closed. XAML freed those handlers late, after the mod was gone, which crashed Explorer just after a disable. The handlers of removed elements are dropped from the list as it grows. 0.58.1 and 0.58.2 cover the routed handlers (the settings page, the slider, the list) and the last few events.
- Thread-local objects no longer run code when a thread ends after the mod is unloaded.

## 0.57 (2026-11-16)

Unload safety, from the Windhawk catalog review. 0.57.1 also revokes the click handlers left on Explorer's own toolbar and View menu. 0.57.2 runs the window's queue before the mod is unloaded, so XAML finishes freeing what the mod closed (it crashed Explorer just after a disable). 0.57.3 also does it after the settings window is released, and waits a set time, not only for the marker. 0.57.4 bounds the loop, which could spin while a window kept posting messages.

### Changed
- Every thread the mod starts is kept and waited for when the mod unloads: the folder size, the preview reader, the details reader, compress and the "switch off" cleanup. None is left running.
- An archive being made stops when the mod unloads, and the partial file is removed.
- Reading a folder stops when the mod unloads, and a slow network folder is told to give up.
- Unloading waits for each window's cleanup as long as it takes, instead of giving up after 4 seconds.
- The settings window is released properly at unload, instead of being left behind.

## 0.56 (2026-11-16)

Fixes from the Windhawk catalog review.

### Changed
- The mod writes no log file and no icon files. The debug log setting and the "Open the log" action are gone; the mod logs through Windhawk.
- Folder memory is stored one value per folder, so it no longer loses everything past 32,767 characters or in portable Windhawk.
- Preview handlers run in their own process only. Undoing a new folder removes it only when it is empty. Compress ends its options with `--` and works at a drive root.
- The notify window class is registered with the mod's own module and its result is checked.
- A drag no longer sends tree-view messages to other programs. Probe and dead code removed.

## Beta, 0.55 (2026-11-16)

The first public beta. Explorer Extras is now more than the Columns layout: it has a details pane and a settings window, each its own area.

### Added
- **Details pane**, in Columns and every other view: a preview on top and the details below, in place of Explorer's Details and Preview panes. Previews of PDF, text and code, Markdown, images (full size, zoom, pan, animated GIF), video and sound. Several selected items show as a fanned stack. Folders show their size, contents and types, counted in the background.
- Alt+P, the View menu and the toolbar button all show and hide the pane. The View menu gets one pane entry, with the navigation pane entry beside it.
- Settings: previews on or off by kind, size limits, big images open on a button, previews that open on a button only.
- **Settings window** in English and French, following the display language. It opens on its first page and has an About card.
- Columns: folders first, alternate row shading, an accent badge on the path chevron (with an animated entrance and exit).
- Touch: a sideways drag from a column's empty space scrolls the columns.

### Works with
- QuickLook (the Space-bar previewer) in Columns, since Explorer's own view follows the selection.

### Tested
- On ARM64 and x86-64, and the mod was unloaded and removed without leaving a trace.

### Changed
- A slow second click renames only in the active column, and a rename is cancelled by a click anywhere else.
- A click in the navigation pane gives the keyboard to the first column, and Down then selects its first row.
- The README is shorter and lists areas; the Columns details moved to `docs/columns.md`.

### Fixed
- A second finger no longer leaves the columns' scrolling switched off.
- Several rough edges of the pane's animations, its resize, and its previews found while building it.

## 0.36 (2026-11-15), release candidate cleanup

- The settings window's sidebar is a rail of icons on a narrow window.
- Option texts shortened; the debug log is off by default; several always-on options no longer have a switch.

## 0.35 and earlier (2026-11-12 to 2026-11-14)

- 0.35: grouped columns patch in place; the empty-space flyout is one quick row; rows fade in and out.
- 0.33 to 0.34: the file flyout rebuilt from a Figma; context menu behaviour; surgical column refresh.
- 0.29 to 0.32: touch (hold and drag, drops, rubber band).
- 0.24 to 0.28: the settings window and its schema.
- 0.3 to 0.23: the Columns layout, drag and drop between columns, windows and apps, per folder memory, archives, undo.

