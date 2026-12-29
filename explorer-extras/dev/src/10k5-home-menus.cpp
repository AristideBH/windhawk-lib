// The menus of the Home page and of its columns: the shell's menu of an item, a tag's menu, a section's menu (Move up, Move
// down, Disable for Network), and the prompts of a tag's Rename and Delete where there is no sidebar to hold them.

// Reads again, a moment from now, what a command may have changed.
void HomeRefreshSoon(WindowState* state) {
    if (!state || g_unloading) {
        return;
    }
    ULONGLONG now = GetTickCount64();
    if (state->home) {
        state->home->reloadAt = now + 900;
    }
    for (auto& column : state->columns) {
        if (column->homeKind && column->homeColumn) {
            column->homeColumn->loadedAt = now - 9100;
        }
    }
}

// Where a tag's prompt goes when the sidebar is off: what is on screen.
mux::FrameworkElement TagsFallbackAnchor(WindowState* state) {
    if (state->tagView && state->tagView->active && state->tagView->root) {
        return state->tagView->root;
    }
    if (state->home && state->home->shown && state->home->root) {
        return state->home->root;
    }
    if (state->on && state->rootGrid) {
        return state->rootGrid;
    }
    return nullptr;
}

// A section hidden or shown from the page: both views follow at once.
void HomeShowSection(WindowState* state, int section, bool show) {
    HomeStoreHidden(section, !show);
    if (state->home && state->home->stack) {
        HomeRefresh(state, state->home, false);  // Sets what shows, and reads what has nothing yet.
    }
    for (auto& column : state->columns) {
        if (column->homeKind == kHomeColumnRoot) {
            HomeColumnRender(state, column.get());
            HomeColumnLoad(state, column.get());
        }
    }
}

// The order changed: the page and the column follow.
void HomeOrderChanged(WindowState* state) {
    if (state->home) {
        HomeApplyOrder(state->home);
    }
    for (auto& column : state->columns) {
        if (column->homeKind == kHomeColumnRoot) {
            HomeColumnRender(state, column.get());
        }
    }
}

void HomeSaveOrder(WindowState* state, std::vector<int> const& order) {
    std::vector<std::wstring> ids;
    for (int section : order) {
        ids.push_back(kHomeSectionIds[section]);
    }
    ModListSave(L"home.order", ids);
    HomeOrderChanged(state);
}

// One step up or down among the sections that show.
void HomeMoveSection(WindowState* state, int section, int delta) {
    auto order = HomeOrder();
    int to = HomeOrderStep(order, section, delta, HomeSectionWanted);
    if (to >= 0) {
        HomeSaveOrder(state, HomeOrderMoved(order, section, to));
    }
}

// A section's header let go on another's: it takes that place.
void HomeDropSection(WindowState* state, int section, int target) {
    auto order = HomeOrder();
    for (size_t i = 0; i < order.size(); i++) {
        if (order[i] == target && section != target) {
            HomeSaveOrder(state, HomeOrderMoved(order, section, (int)i));
            return;
        }
    }
}

// Runs a menu's choice after the menu has closed, on the window's thread.
void HomeQueued(std::function<void(WindowState*)> work) {
    WindowState* state = StateForThisThread(false);
    if (!state || !state->queue || g_unloading) {
        return;
    }
    state->queue.TryEnqueue([state, work]() {
        if (g_unloading || StateForThisThread(false) != state) {
            return;
        }
        try {
            work(state);
        } catch (...) {
            LogHresult(L"a choice of a Home menu");
        }
    });
}

// The five sections, in the user's order, ticked while they show.
template <typename Items>
void HomeFillSections(Items items) {
    const wchar_t* titles[kHomeSections] = {L"home.quickaccess", L"home.drives", L"home.network", L"home.tags", L"home.recent"};
    for (int section : HomeOrder()) {
        muxc::ToggleMenuFlyoutItem item;
        item.Text(Str(titles[section]));
        item.IsChecked(HomeSectionWanted(section));
        item.IsEnabled(HomeSectionAllowed(section));
        Keep(item, item.Click(winrt::auto_revoke, [section](Inspectable const& sender, mux::RoutedEventArgs const&) {
            auto self = sender.try_as<muxc::ToggleMenuFlyoutItem>();
            if (!self) {
                return;
            }
            bool show = self.IsChecked();
            HomeQueued([section, show](WindowState* now) { HomeShowSection(now, section, show); });
        }));
        items.Append(item);
    }
}

void HomeSectionsMenu(mux::FrameworkElement const& anchor, winrt::Windows::Foundation::Point at) {
    muxc::MenuFlyout menu;
    HomeFillSections(menu.Items());
    muxc::Primitives::FlyoutShowOptions options;
    options.Position(at);
    menu.ShowAt(anchor, options);
}

void HomeSectionMenu(int section, mux::FrameworkElement const& anchor) {
    muxc::MenuFlyout menu;
    auto add = [&](const wchar_t* text, std::function<void(WindowState*)> work) {
        muxc::MenuFlyoutItem item;
        item.Text(Str(text));
        Keep(item, item.Click(winrt::auto_revoke, [work](Inspectable const&, mux::RoutedEventArgs const&) { HomeQueued(work); }));
        menu.Items().Append(item);
    };
    add(L"home.moveup", [section](WindowState* now) { HomeMoveSection(now, section, -1); });
    add(L"home.movedown", [section](WindowState* now) { HomeMoveSection(now, section, 1); });
    add(L"home.hide", [section](WindowState* now) { HomeShowSection(now, section, false); });
    menu.Items().Append(muxc::MenuFlyoutSeparator());
    muxc::MenuFlyoutSubItem sections;
    sections.Text(Str(L"home.sections"));
    HomeFillSections(sections.Items());
    menu.Items().Append(sections);
    menu.ShowAt(anchor);
}

// Rename in a small box over `anchor`: the list of tags and the sidebar have their own, the Home page has none.
void HomePromptRename(WindowState* state, std::wstring const& name, mux::FrameworkElement const& anchor) {
    if (!anchor) {
        return;
    }
    auto box = LoadXaml(std::wstring(L"<TextBox ") + kXamlNs + L" MaxLength='" + std::to_wstring(kLabelsMaxName) +
                        L"' MinWidth='200' AutomationProperties.AutomationId='HomeTagRename'/>")
                   .as<muxc::TextBox>();
    box.Text(name);
    muxc::Flyout flyout;
    flyout.Content(box);
    auto accept = TagsRenameAccept(state, name);
    Keep(box, box.KeyDown(winrt::auto_revoke, [accept](Inspectable const& sender, mux::Input::KeyRoutedEventArgs const& args) {
        auto self = sender.try_as<muxc::TextBox>();
        WindowState* now = StateForThisThread(false);
        if (!self || !now || g_unloading || args.Key() != winrt::Windows::System::VirtualKey::Enter) {
            return;
        }
        args.Handled(true);
        std::wstring typed = LabelsTrim(std::wstring(self.Text()));
        if (typed.empty()) {
            return;
        }
        std::wstring wrong = accept(typed);
        if (!wrong.empty()) {
            muxc::ToolTipService::SetToolTip(self, winrt::box_value(winrt::hstring{wrong}));
            self.Header(winrt::box_value(winrt::hstring{wrong}));
            return;
        }
        TagsClosePrompt();
        HomeRefreshSoon(now);
    }));
    TagsShowFlyout(anchor, flyout);
    box.Focus(mux::FocusState::Programmatic);
    box.SelectAll();
}

// Open, Open in new tab, Rename, Colour, Hide, Delete: the sidebar's own menu of a tag.
void HomeTagMenu(WindowState* state, std::wstring const& name, mux::FrameworkElement const& anchor,
                 winrt::Windows::Foundation::Point at) {
    muxc::MenuFlyout menu;
    winrt::weak_ref<mux::FrameworkElement> weak = anchor;
    TagsMenuItemsFor(
        state, menu.Items(), TagsDefOf(name), true,
        [state, weak](std::wstring const& chosen) {
            HomeQueued([chosen, weak](WindowState* now) { HomePromptRename(now, chosen, weak.get()); });
        },
        [weak](std::wstring const& chosen) {
            HomeQueued([chosen, weak](WindowState* now) { TagsConfirmDelete(now, chosen, weak.get()); });
        });
    // A recolour or a hide is read back.
    Keep(menu, menu.Closed(winrt::auto_revoke, [](Inspectable const&, Inspectable const&) {
        HomeRefreshSoon(StateForThisThread(false));
    }));
    muxc::Primitives::FlyoutShowOptions options;
    options.Position(at);
    menu.ShowAt(anchor, options);
}

// The shell's menu of a file, folder or drive, with the mod's own rows. `host` is the island's window, null in the columns.
void HomeItemMenu(WindowState* state, HomeEntry const& entry, bool pinned, mux::FrameworkElement const& anchor,
                  winrt::Windows::Foundation::Point at, HWND host) {
    if (!entry.pidl || !anchor) {
        return;
    }
    MenuItemSet set;
    if (!MenuItemSetAdd(set, entry.pidl.get(), entry.path, entry.folder)) {
        return;
    }
    if (pinned) {
        set.hideVerbs = {L"unpinfromhome", L"pintohome"};
        MenuItemSet::Extra unpin;
        unpin.text = Str(L"sidebar.unpin");
        unpin.glyph = L"\uE77A";
        std::wstring path = entry.path;
        unpin.action = [path]() {
            FavoritesPinLater({path}, false);
            HomeRefreshSoon(StateForThisThread(false));
        };
        set.extras.push_back(std::move(unpin));
    }
    if (entry.path.size() == 3 && entry.path[1] == L':') {
        UINT type = GetDriveTypeW(entry.path.c_str());
        if (type == DRIVE_REMOVABLE || type == DRIVE_CDROM) {
            set.promoteVerbs = {L"eject"};
        }
    }
    set.after = []() { HomeRefreshSoon(StateForThisThread(false)); };
    set.anchor = anchor;
    set.position = at;
    set.rowBox = winrt::Windows::Foundation::Rect{0, 0, (float)anchor.ActualWidth(), (float)anchor.ActualHeight()};
    set.hostWindow = host;
    set.hostScale = anchor.XamlRoot() ? anchor.XamlRoot().RasterizationScale() : 1.0;
    ShowItemFlyoutFor(state, std::move(set));
}

