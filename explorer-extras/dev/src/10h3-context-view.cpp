// Columns in the View submenu of the right-click menu of a folder's empty space, in both forms of that menu: the
// modern one (a XAML flyout that FileExplorerExtensions.dll builds, its submenus through MenuFlyoutControl::
// CreateMenuHelper) and the classic one (a Win32 popup menu, shown with TrackPopupMenu). Without the command bar
// (Explorer Styler's "No command bar", for one), this is the way to Columns.
//
// The View submenu is recognised by its shape, in any language: Explorer's eight layouts, then a separator. Only the
// checked layout is a radio item. The desktop's View submenu has three sizes only, so it is left alone.

constexpr UINT kContextColumnsId = 0xEE01;  // The classic entry's command; the menu's own are around 0x7900.

// Ctrl+Shift+9 turns Columns on, next to Explorer's own Ctrl+Shift+1 to 8 for its layouts.
bool ColumnsShortcut(LPMSG msg) {
    if (!msg || msg->message != WM_KEYDOWN || msg->wParam < '1' || msg->wParam > '9' || !g_enabled || g_unloading) {
        return false;
    }
    if (msg->wParam != '9') {
        // Ctrl+Shift+1 to 8 in Columns: Explorer's own layouts. Columns steps aside and Explorer's view takes the layout.
        if (GetKeyState(VK_CONTROL) >= 0 || GetKeyState(VK_SHIFT) >= 0 || GetKeyState(VK_MENU) < 0) {
            return false;
        }
        WindowState* state = StateForThisThread(false);
        if (!state || !state->on) {
            return false;
        }
        static const struct {
            FOLDERVIEWMODE mode;
            int size;
        } layouts[8] = {{FVM_ICON, 256}, {FVM_ICON, 96},   {FVM_ICON, 48}, {FVM_SMALLICON, 16},
                        {FVM_LIST, 16},  {FVM_DETAILS, 16}, {FVM_TILE, 48}, {FVM_CONTENT, 32}};
        int index = (int)(msg->wParam - '1');
        Wh_Log(L"layout %d chosen with Ctrl+Shift in Columns", index + 1);
        LeaveColumns(state);
        RememberColumns(false);
        if (IShellBrowser* browser = BrowserOf(state->topLevel)) {
            if (IFolderView* view = FolderViewOf(browser)) {
                IFolderView2* view2 = nullptr;
                if (SUCCEEDED(view->QueryInterface(IID_PPV_ARGS(&view2))) && view2) {
                    view2->SetViewModeAndIconSize(layouts[index].mode, layouts[index].size);
                    view2->Release();
                }
                view->Release();
            }
        }
        return true;
    }
    if (GetKeyState(VK_CONTROL) >= 0 || GetKeyState(VK_SHIFT) >= 0 || GetKeyState(VK_MENU) < 0) {
        return false;
    }
    WindowState* state = StateForThisThread(false);
    if (!state) {
        return false;
    }
    if (!state->on) {
        Wh_Log(L"Columns chosen with Ctrl+Shift+9");
        ChooseColumns(state);
        if (state->on) {
            RememberColumns(true);
        }
    }
    return true;
}

// Ctrl+B (setting sidebarShortcut) shows or hides the navigation pane, and with it the sidebar over it: Explorer's own View, Show,
// Navigation pane entry is used, as a person would (the pane's tick does it a moment later, as for a click on the menu's entry).
bool NavPaneShortcut(LPMSG msg) {
    if (!msg || msg->message != WM_KEYDOWN || msg->wParam != 'B' || !g_sidebarShortcut || g_unloading) {
        return false;
    }
    if (GetKeyState(VK_CONTROL) >= 0 || GetKeyState(VK_SHIFT) < 0 || GetKeyState(VK_MENU) < 0) {
        return false;
    }
    WindowState* state = StateForThisThread(false);
    DetailsPane* pane = state ? state->details : nullptr;
    if (!pane || !pane->navOriginal) {
        Wh_Log(L"Ctrl+B: Explorer's navigation pane entry is not known yet (it needs the details pane on)");
        return false;
    }
    Wh_Log(L"Ctrl+B: the navigation pane is toggled");
    pane->navInvokeAt = GetTickCount64();
    return true;
}

// The shortcut hint of the Columns entry, in the words of the entry before it ("Ctrl+Maj+8" gives "Ctrl+Maj+9").
winrt::hstring ColumnsShortcutHint(mux::Controls::MenuFlyoutItemBase const& before) {
    std::wstring hint = LayoutShortcutText(9);
    try {
        if (auto item = before.try_as<muxc::MenuFlyoutItem>()) {
            std::wstring text(item.KeyboardAcceleratorTextOverride());
            if (!text.empty() && text.back() == L'8') {
                text.back() = L'9';
                hint = text;
            }
        }
    } catch (...) {
    }
    return winrt::hstring{hint};
}

// ---- Modern menu ----

using ContextCreateMenuHelper_t = void(WINAPI*)(void* self, void* flyout, void* items);
ContextCreateMenuHelper_t ContextCreateMenuHelper_Original;

void WINAPI ContextCreateMenuHelper_Hook(void* self, void* flyout, void* items) {
    ContextCreateMenuHelper_Original(self, flyout, items);
    if (!g_enabled || g_unloading || !flyout) {
        return;
    }
    try {
        WindowState* state = StateForThisThread(false);
        if (!state) {
            return;  // Not a File Explorer window's thread (the desktop's menu, for one).
        }
        auto& menu = *(muxc::MenuFlyout*)flyout;
        auto list = menu.Items();
        // A folder that is not grouped has nothing after the eight layouts.
        if (list.Size() < 8 || (list.Size() > 8 && !list.GetAt(8).try_as<muxc::MenuFlyoutSeparator>())) {
            return;
        }
        winrt::hstring group;
        for (uint32_t i = 0; i < 8; i++) {
            auto item = list.GetAt(i);
            if (item.try_as<muxc::MenuFlyoutSeparator>() || item.try_as<muxc::MenuFlyoutSubItem>()) {
                return;
            }
            if (auto radio = item.try_as<muxc::RadioMenuFlyoutItem>()) {
                group = radio.GroupName();
            }
        }
        if (group.empty()) {
            return;  // No checked layout: not the View submenu.
        }
        // After the separator View has Expand and Collapse all groups; Sort by and Group by have Ascending and Descending, radio items.
        for (uint32_t i = 9; i < list.Size(); i++) {
            if (list.GetAt(i).try_as<muxc::RadioMenuFlyoutItem>()) {
                return;
            }
        }
        muxc::RadioMenuFlyoutItem entry;
        entry.Text(Str(L"menu.columns"));
        entry.Name(L"WindhawkContextColumns");  // The toolbar's View menu takes it out again if this menu is that one (10).
        entry.GroupName(group);
        entry.Icon(MakeColumnsIcon());
        entry.IsChecked(state->on);
        entry.KeyboardAcceleratorTextOverride(ColumnsShortcutHint(list.GetAt(7)));
        auto weakMenu = winrt::make_weak(menu);
        Keep(entry, entry.Click(winrt::auto_revoke, [weakMenu](Inspectable const&, mux::RoutedEventArgs const&) {
            // Explorer's own entries close the menu themselves; this one does it too.
            try {
                if (auto submenu = weakMenu.get()) {
                    submenu.Hide();
                }
                if (auto bar = t_lastContextMenu.get()) {
                    bar.Hide();
                }
            } catch (...) {
            }
            WindowState* now = StateForThisThread(false);
            if (now && !g_unloading) {
                Wh_Log(L"Columns chosen in the right-click menu");
                ChooseColumns(now);
                if (now->on) {
                    RememberColumns(true);
                }
            }
        }));
        list.InsertAt(8, entry);
        LogVerbose(L"right-click menu: Columns added to View, window=%p", (void*)state->topLevel);
    } catch (...) {
        LogHresult(L"ContextCreateMenuHelper_Hook");
    }
}

// ---- Classic menu ----

// The View submenu among the menu's top-level entries, or null.
HMENU ContextFindViewSubmenu(HMENU menu) {
    int count = GetMenuItemCount(menu);
    for (int i = 0; i < count && i < 40; i++) {
        HMENU sub = GetSubMenu(menu, i);
        if (LayoutSubmenuShape(sub)) {
            return sub;
        }
    }
    return nullptr;
}

// Puts the entry in, when the menu is a File Explorer window's and has the View submenu. Returns the submenu.
HMENU ContextAddClassicEntry(HMENU menu, UINT flags, WindowState** stateOut) {
    *stateOut = nullptr;
    if (!g_enabled || g_unloading || !menu || !(flags & TPM_RETURNCMD)) {
        return nullptr;  // Without TPM_RETURNCMD the command would go to the window, which does not know it.
    }
    WindowState* state = StateForThisThread(false);
    if (!state) {
        return nullptr;
    }
    HMENU view = ContextFindViewSubmenu(menu);
    if (!view || GetMenuState(menu, kContextColumnsId, MF_BYCOMMAND) != (UINT)-1) {
        return nullptr;
    }
    std::wstring text = Str(L"menu.columns");
    MENUITEMINFOW item = {sizeof(item)};
    item.fMask = MIIM_FTYPE | MIIM_ID | MIIM_STRING | MIIM_STATE;
    item.fType = MFT_STRING | MFT_RADIOCHECK;
    item.fState = state->on ? MFS_CHECKED : 0;
    item.wID = kContextColumnsId;
    item.dwTypeData = text.data();
    if (!InsertMenuItemW(view, 8, TRUE, &item)) {
        return nullptr;
    }
    if (state->on) {
        // Columns is the layout shown: Explorer's own mark on its hidden view's layout comes off, or two would show.
        for (int i = 0; i < 8; i++) {
            CheckMenuItem(view, i, MF_BYPOSITION | MF_UNCHECKED);
        }
    }
    *stateOut = state;
    LogVerbose(L"right-click menu (classic): Columns added to View, window=%p", (void*)state->topLevel);
    return view;
}

// After the menu closed: the entry is taken out again, and when it was chosen, Columns is turned on once the menu's
// caller is done (Explorer never sees the command).
BOOL ContextAfterClassic(HMENU view, WindowState* state, BOOL result) {
    if (!view) {
        return result;
    }
    DeleteMenu(view, kContextColumnsId, MF_BYCOMMAND);
    if ((UINT)result != kContextColumnsId) {
        return result;
    }
    Wh_Log(L"Columns chosen in the classic right-click menu");
    try {
        if (state->queue) {
            state->queue.TryEnqueue([]() {
                WindowState* now = StateForThisThread(false);
                if (now && !g_unloading) {
                    ChooseColumns(now);
                    if (now->on) {
                        RememberColumns(true);
                    }
                }
            });
        }
    } catch (...) {
    }
    return 0;
}

using ContextTrackPopupMenu_t = BOOL(WINAPI*)(HMENU, UINT, int, int, int, HWND, const RECT*);
ContextTrackPopupMenu_t ContextTrackPopupMenu_Original;
BOOL WINAPI ContextTrackPopupMenu_Hook(HMENU menu, UINT flags, int x, int y, int reserved, HWND owner, const RECT* rect) {
    WindowState* state = nullptr;
    HMENU view = ContextAddClassicEntry(menu, flags, &state);
    BOOL result = ContextTrackPopupMenu_Original(menu, flags, x, y, reserved, owner, rect);
    return ContextAfterClassic(view, state, result);
}

using ContextTrackPopupMenuEx_t = BOOL(WINAPI*)(HMENU, UINT, int, int, HWND, LPTPMPARAMS);
ContextTrackPopupMenuEx_t ContextTrackPopupMenuEx_Original;
BOOL WINAPI ContextTrackPopupMenuEx_Hook(HMENU menu, UINT flags, int x, int y, HWND owner, LPTPMPARAMS params) {
    WindowState* state = nullptr;
    HMENU view = ContextAddClassicEntry(menu, flags, &state);
    BOOL result = ContextTrackPopupMenuEx_Original(menu, flags, x, y, owner, params);
    return ContextAfterClassic(view, state, result);
}

void ContextInstallClassicHooks() {
    bool popup = WindhawkUtils::SetFunctionHook(TrackPopupMenu, ContextTrackPopupMenu_Hook, &ContextTrackPopupMenu_Original);
    bool popupEx =
        WindhawkUtils::SetFunctionHook(TrackPopupMenuEx, ContextTrackPopupMenuEx_Hook, &ContextTrackPopupMenuEx_Original);
    Wh_Log(L"right-click menu: classic menu hooks %d %d", popup ? 1 : 0, popupEx ? 1 : 0);
}
