// The five widgets of the Home page (10k): Quick access, Drives, Network, Tags and Recent files. What they show is read on
// threads of the mod, never on the window's thread, and a section is made again only when what it shows changed.

struct HomeEntry {
    std::wstring name;
    std::wstring detail;  // The folder of a file.
    std::wstring path;
    std::shared_ptr<ITEMIDLIST> pidl;
    std::shared_ptr<IconBits> icon;
    ULONGLONG total = 0;  // A drive's size, 0 when not known.
    ULONGLONG free = 0;
    bool folder = true;  // Opened in this window; otherwise the file is opened with its program.
};

struct HomeTag {
    std::wstring name;
    int colour = 0;
    size_t count = 0;
    std::vector<HomeEntry> files;
};

struct HomeData {
    std::vector<HomeEntry> items;
    std::vector<HomeTag> tags;
    bool indexing = false;
};

// ---- Per-user state ----

std::wstring HomeCollapsedValue(std::wstring const& id) {
    return ModUserValue(L"home.collapsed." + id);
}

bool HomeSectionCollapsed(std::wstring const& id) {
    return Wh_GetIntValue(HomeCollapsedValue(id).c_str(), 0) != 0;
}

void HomeSetSectionCollapsed(std::wstring const& id, bool collapsed) {
    Wh_SetIntValue(HomeCollapsedValue(id).c_str(), collapsed ? 1 : 0);
}

// The sections the user hid from the page's own menus, a bit per section. Stored as a list of ids, like the order.
// With no saved list (nothing was ever hidden or shown from the page), Network and Recent start hidden.
unsigned HomeHiddenFrom(std::vector<std::wstring> const& saved, bool hasList) {
    unsigned hidden = hasList ? 0 : 1u << kHomeNetwork | 1u << kHomeRecent;
    for (auto const& id : saved) {
        for (int i = 0; i < kHomeSections; i++) {
            if (id == kHomeSectionIds[i]) {
                hidden |= 1u << i;
            }
        }
    }
    return hidden;
}

std::vector<std::wstring> HomeHiddenIds(unsigned hidden) {
    std::vector<std::wstring> ids;
    for (int i = 0; i < kHomeSections; i++) {
        if (hidden & (1u << i)) {
            ids.push_back(kHomeSectionIds[i]);
        }
    }
    return ids;
}

unsigned HomeHidden() {
    // An empty saved list is a choice too (everything shown), so the list's presence is asked apart from its items.
    bool hasList = Wh_GetIntValue((ModUserValue(L"home.hidden") + L".count").c_str(), -1) >= 0;
    return HomeHiddenFrom(ModListLoad(L"home.hidden"), hasList);
}

void HomeStoreHidden(int section, bool hide) {
    unsigned hidden = HomeHidden();
    hidden = hide ? hidden | (1u << section) : hidden & ~(1u << section);
    ModListSave(L"home.hidden", HomeHiddenIds(hidden));
}

// Windhawk's settings have the last word: a section they switch off cannot be shown from the page.
bool HomeSectionAllowed(int index) {
    switch (index) {
        case kHomeQuickAccess:
            return g_homeShowQuickAccess;
        case kHomeDrives:
            return g_homeShowDrives;
        case kHomeNetwork:
            return g_homeShowNetwork;
        case kHomeTags:
            return g_homeShowTags && g_labels;
        default:
            return g_homeShowRecent;
    }
}

bool HomeSectionWanted(int index) {
    return HomeSectionAllowed(index) && !(HomeHidden() & (1u << index));
}

bool HomeAnySectionWanted() {
    for (int i = 0; i < kHomeSections; i++) {
        if (HomeSectionWanted(i)) {
            return true;
        }
    }
    return false;
}

// ---- The order of the sections ----

// The saved ids first (each once, unknown ones ignored), then the sections that are not in the list, in their own order.
std::vector<int> HomeOrderFrom(std::vector<std::wstring> const& saved) {
    std::vector<int> order;
    auto add = [&](int section) {
        if (std::find(order.begin(), order.end(), section) == order.end()) {
            order.push_back(section);
        }
    };
    for (auto const& id : saved) {
        for (int i = 0; i < kHomeSections; i++) {
            if (id == kHomeSectionIds[i]) {
                add(i);
            }
        }
    }
    for (int i = 0; i < kHomeSections; i++) {
        add(i);
    }
    return order;
}

// `section` taken out and put at place `to`.
std::vector<int> HomeOrderMoved(std::vector<int> order, int section, int to) {
    auto from = std::find(order.begin(), order.end(), section);
    if (from == order.end() || to < 0 || to >= (int)order.size()) {
        return order;
    }
    order.erase(from);
    order.insert(order.begin() + to, section);
    return order;
}

// The place of the next section that shows, before (delta < 0) or after `section`, or -1.
int HomeOrderStep(std::vector<int> const& order, int section, int delta, bool (*wanted)(int)) {
    auto from = std::find(order.begin(), order.end(), section);
    if (from == order.end() || !delta) {
        return -1;
    }
    for (int i = (int)(from - order.begin()) + (delta < 0 ? -1 : 1); i >= 0 && i < (int)order.size(); i += delta < 0 ? -1 : 1) {
        if (wanted(order[i])) {
            return i;
        }
    }
    return -1;
}

std::vector<int> HomeOrder() {
    return HomeOrderFrom(ModListLoad(L"home.order"));
}

// Puts the page's sections in the user's order.
void HomeApplyOrder(HomePanel* panel) {
    if (!panel->stack) {
        return;
    }
    auto order = HomeOrder();
    std::wstring now;
    for (int section : order) {
        now += std::to_wstring(section);
    }
    if (now == panel->orderShown) {
        return;
    }
    panel->orderShown = now;
    panel->stack.Children().Clear();
    for (int section : order) {
        if (panel->sections[section].block) {
            panel->stack.Children().Append(panel->sections[section].block);
        }
    }
}

// ---- Reading (on a thread of the mod) ----

// Whether a shortcut of Windows' Recent folder is listed: an existing file, not a folder and not in the temporary folder.
bool HomeRecentAccepts(std::wstring const& path, DWORD attributes, std::wstring const& temp) {
    if (path.empty() || attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        return false;
    }
    return temp.empty() || _wcsnicmp(path.c_str(), temp.c_str(), temp.size()) != 0;
}

std::shared_ptr<IconBits> HomeIcon(PCIDLIST_ABSOLUTE pidl, int side) {
    if (!pidl || g_unloading) {
        return nullptr;
    }
    auto bits = std::make_shared<IconBits>();
    bool ok = SidebarIconBits(pidl, side, bits.get());
    IShellItem* item = nullptr;
    if (!ok && SUCCEEDED(SHCreateItemFromIDList(pidl, IID_PPV_ARGS(&item))) && item) {
        IShellItemImageFactory* factory = nullptr;
        if (SUCCEEDED(item->QueryInterface(IID_PPV_ARGS(&factory))) && factory) {
            ok = GetItemBits(factory, side, SIIGBF_ICONONLY, bits.get(), true);
            factory->Release();
        }
        item->Release();
    }
    return ok ? bits : nullptr;
}

std::wstring HomeShellName(PCIDLIST_ABSOLUTE pidl, std::wstring const& fallback) {
    std::wstring name = fallback;
    PWSTR text = nullptr;
    if (pidl && SUCCEEDED(SHGetNameFromIDList(pidl, SIGDN_NORMALDISPLAY, &text)) && text) {
        name = text;
        CoTaskMemFree(text);
    }
    return name;
}

HomeEntry HomePathEntry(std::wstring const& path, bool folder, int side) {
    HomeEntry entry;
    entry.path = path;
    entry.folder = folder;
    size_t slash = path.find_last_of(L'\\');
    entry.name = slash == std::wstring::npos || slash + 1 >= path.size() ? path : path.substr(slash + 1);
    entry.detail = slash == std::wstring::npos ? std::wstring() : path.substr(0, slash);
    PIDLIST_ABSOLUTE pidl = nullptr;
    if (SUCCEEDED(SHParseDisplayName(path.c_str(), nullptr, &pidl, 0, nullptr)) && pidl) {
        entry.pidl = FavoritesPidl(pidl);
        entry.icon = HomeIcon(pidl, side);
    }
    return entry;
}

std::wstring HomeKnownFolder(REFKNOWNFOLDERID id) {
    std::wstring path;
    PWSTR text = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &text)) && text) {
        path = text;
    }
    CoTaskMemFree(text);
    return path;
}

// The target of a shortcut, as written in it: it is not searched for when it has moved.
bool HomeLinkTarget(std::wstring const& link, std::wstring* path, std::shared_ptr<ITEMIDLIST>* pidl) {
    IShellLinkW* shell = nullptr;
    if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&shell))) || !shell) {
        return false;
    }
    bool ok = false;
    IPersistFile* file = nullptr;
    if (SUCCEEDED(shell->QueryInterface(IID_PPV_ARGS(&file))) && file) {
        if (SUCCEEDED(file->Load(link.c_str(), STGM_READ))) {
            wchar_t text[MAX_PATH] = L"";
            if (path && shell->GetPath(text, MAX_PATH, nullptr, SLGP_RAWPATH) == S_OK) {
                wchar_t expanded[MAX_PATH] = L"";
                DWORD length = ExpandEnvironmentStringsW(text, expanded, MAX_PATH);
                *path = length && length <= MAX_PATH ? expanded : text;
                ok = true;
            }
            PIDLIST_ABSOLUTE target = nullptr;
            if (pidl && SUCCEEDED(shell->GetIDList(&target)) && target) {
                *pidl = FavoritesPidl(target);
                ok = true;
            }
        }
        file->Release();
    }
    shell->Release();
    return ok;
}

void HomeReadQuickAccess(HomeData* data, int side) {
    auto list = FavoritesLoad();
    FavoritesApplyOrder(list);
    for (auto const& pin : list) {
        if (!pin.exists || g_unloading) {
            continue;
        }
        HomeEntry entry;
        entry.name = pin.name;
        entry.path = pin.path;
        entry.pidl = pin.pidl;
        entry.icon = HomeIcon(pin.pidl.get(), side);
        data->items.push_back(std::move(entry));
    }
}

// The drives of this computer, or the mapped network drives when `remote`.
void HomeReadDrives(HomeData* data, int side, bool remote) {
    DWORD mask = GetLogicalDrives();
    for (int i = 0; i < 26 && !g_unloading; i++) {
        if (!(mask & (1u << i))) {
            continue;
        }
        wchar_t root[4] = {(wchar_t)(L'A' + i), L':', L'\\', 0};
        UINT type = GetDriveTypeW(root);
        if (remote ? type != DRIVE_REMOTE : type != DRIVE_FIXED && type != DRIVE_REMOVABLE) {
            continue;
        }
        HomeEntry entry = HomePathEntry(root, true, side);
        entry.name = HomeShellName(entry.pidl.get(), root);
        ULARGE_INTEGER freeBytes{}, total{};
        if (!remote && GetDiskFreeSpaceExW(root, &freeBytes, &total, nullptr)) {
            entry.total = total.QuadPart;
            entry.free = freeBytes.QuadPart;
        }
        data->items.push_back(std::move(entry));
    }
}

// Mapped drives, then the "network locations" of This PC (shortcuts in the NetHood folder, or folders holding a target.lnk).
void HomeReadNetwork(HomeData* data, int side) {
    HomeReadDrives(data, side, true);
    std::wstring hood = HomeKnownFolder(FOLDERID_NetHood);
    if (hood.empty()) {
        return;
    }
    WIN32_FIND_DATAW found{};
    HANDLE find = FindFirstFileW((hood + L"\\*").c_str(), &found);
    if (find == INVALID_HANDLE_VALUE) {
        return;
    }
    int seen = 0;
    do {
        std::wstring name = found.cFileName;
        if (name == L"." || name == L".." || _wcsicmp(name.c_str(), L"desktop.ini") == 0) {
            continue;
        }
        std::wstring link = hood + L"\\" + name;
        if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            link += L"\\target.lnk";
        } else if (name.size() > 4 && _wcsicmp(name.c_str() + name.size() - 4, L".lnk") == 0) {
            name.resize(name.size() - 4);
        } else {
            continue;
        }
        HomeEntry entry;
        entry.name = name;
        std::wstring path;
        if (!HomeLinkTarget(link, &path, &entry.pidl) || !entry.pidl) {
            continue;
        }
        entry.path = path.empty() ? link : path;
        entry.icon = HomeIcon(entry.pidl.get(), side);
        data->items.push_back(std::move(entry));
    } while (++seen < 64 && !g_unloading && FindNextFileW(find, &found));
    FindClose(find);
}

// Windows' Recent folder, newest first. Files on the network are left out: asking for one on a server that is off stalls.
void HomeReadRecent(HomeData* data, int side, size_t limit) {
    std::wstring recent = HomeKnownFolder(FOLDERID_Recent);
    if (recent.empty()) {
        return;
    }
    wchar_t tempText[MAX_PATH] = L"";
    DWORD length = GetTempPathW(MAX_PATH, tempText);
    std::wstring temp;
    if (length && length < MAX_PATH) {
        wchar_t longText[MAX_PATH] = L"";
        DWORD longLength = GetLongPathNameW(tempText, longText, MAX_PATH);
        temp = longLength && longLength < MAX_PATH ? longText : tempText;
    }
    std::vector<std::pair<ULONGLONG, std::wstring>> links;
    WIN32_FIND_DATAW found{};
    HANDLE find = FindFirstFileW((recent + L"\\*.lnk").c_str(), &found);
    if (find == INVALID_HANDLE_VALUE) {
        return;
    }
    do {
        ULONGLONG when = ((ULONGLONG)found.ftLastWriteTime.dwHighDateTime << 32) | found.ftLastWriteTime.dwLowDateTime;
        links.push_back({when, recent + L"\\" + found.cFileName});
    } while (!g_unloading && FindNextFileW(find, &found));
    FindClose(find);
    std::sort(links.begin(), links.end(), [](auto const& a, auto const& b) { return a.first > b.first; });
    std::set<std::wstring> seen;
    size_t looked = 0;
    for (auto const& link : links) {
        if (data->items.size() >= limit || ++looked > 500 || g_unloading) {
            break;
        }
        std::wstring path;
        if (!HomeLinkTarget(link.second, &path, nullptr) || path.size() < 3 || path[1] != L':') {
            continue;
        }
        wchar_t root[4] = {path[0], L':', L'\\', 0};
        if (GetDriveTypeW(root) == DRIVE_REMOTE || !HomeRecentAccepts(path, GetFileAttributesW(path.c_str()), temp)) {
            continue;
        }
        std::wstring key = path;
        CharLowerBuffW(key.data(), (DWORD)key.size());
        if (seen.insert(key).second) {
            data->items.push_back(HomePathEntry(path, false, side));
        }
    }
}

void HomeReadTags(HomeData* data, int side, size_t limit) {
    data->indexing = !TagIndexReady();
    for (auto const& def : TagListSnapshot()) {
        if (g_unloading) {
            return;
        }
        if (def.hidden) {
            continue;
        }
        HomeTag tag;
        tag.name = def.name;
        tag.colour = def.colour;
        auto files = TagIndexFiles(def.name);
        std::sort(files.begin(), files.end(), [](IndexedFile const& a, IndexedFile const& b) {
            return CompareFileTime(&a.modified, &b.modified) > 0;
        });
        tag.count = files.size();
        for (size_t i = 0; i < files.size() && i < limit; i++) {
            tag.files.push_back(HomePathEntry(files[i].path, files[i].isFolder, side));
        }
        data->tags.push_back(std::move(tag));
    }
}

// What a section was made from: when it is the same again, the section is left as it is (and keeps its selection).
std::wstring HomeSignature(HomeData const& data, bool dark, bool doubleClick) {
    std::wstring text = std::wstring(dark ? L"d" : L"l") + (doubleClick ? L"2" : L"1") + (data.indexing ? L"i" : L"");
    auto add = [&](HomeEntry const& entry) {
        text += L'|' + entry.name + L'?' + entry.path + L'?' + std::to_wstring(entry.total >> 26) + L'?' +
                std::to_wstring(entry.free >> 26);
    };
    for (auto const& entry : data.items) {
        add(entry);
    }
    for (auto const& tag : data.tags) {
        text += L'#' + tag.name + L'?' + std::to_wstring(tag.colour) + L'?' + std::to_wstring(tag.count);
        for (auto const& entry : tag.files) {
            add(entry);
        }
    }
    return text;
}

// ---- Cards and rows ----

// Windows' "single-click to open" or "double-click to open" (Folder Options).
bool HomeDoubleClick() {
    SHELLSTATEW shell{};
    SHGetSetSettings(&shell, SSF_DOUBLECLICKINWEBVIEW, FALSE);
    return shell.fDoubleClickInWebView != 0;
}

void HomeOpen(WindowState* state, HomeEntry const& entry) {
    if (entry.folder) {
        if (entry.pidl) {
            SidebarNavigate(state, entry.pidl.get());
        }
        return;
    }
    TagViewOpenItem(state, entry.path, false);
}

muxc::Button HomeButton(std::wstring const& automationId, bool card) {
    auto button = LoadXaml(std::wstring(L"<Button ") + kXamlNs +
                           (card ? L" Background='{ThemeResource CardBackgroundFillColorDefaultBrush}' "
                                   L"BorderBrush='{ThemeResource CardStrokeColorDefaultBrush}' BorderThickness='1' CornerRadius='8'"
                                 : L" Background='Transparent' BorderThickness='1' BorderBrush='Transparent' CornerRadius='4'") +
                           L" HorizontalAlignment='Stretch' HorizontalContentAlignment='Stretch' "
                           L"VerticalContentAlignment='Stretch' UseSystemFocusVisuals='True'/>")
                      .as<muxc::Button>();
    mux::Automation::AutomationProperties::SetAutomationId(button, automationId);  // Not in the markup: it holds a path.
    return button;
}

// The selected card keeps an accent border.
void HomeSelect(HomePanel* panel, muxc::Button const& button, std::wstring const& key) {
    if (auto previous = panel->selected.get()) {
        previous.BorderBrush(LoadXaml(std::wstring(L"<Border ") + kXamlNs + L" BorderBrush='{ThemeResource " +
                                      (previous.CornerRadius().TopLeft > 6 ? L"CardStrokeColorDefaultBrush" : L"SubtleFillColorTransparentBrush") +
                                      L"}'/>")
                                 .as<muxc::Border>()
                                 .BorderBrush());
    }
    button.BorderBrush(LoadXaml(std::wstring(L"<Border ") + kXamlNs + L" BorderBrush='{ThemeResource AccentFillColorDefaultBrush}'/>")
                           .as<muxc::Border>()
                           .BorderBrush());
    panel->selected = winrt::make_weak(button);
    panel->selectedKey = key;
}

// A click selects; it opens at once with "single-click to open", else on the second click of a double click. Enter opens.
void HomeWire(WindowState* state, muxc::Button const& button, HomeEntry const& entry, std::wstring const& key, bool doubleClick) {
    auto item = std::make_shared<HomeEntry>(entry);
    item->icon = nullptr;
    Keep(button, button.Click(winrt::auto_revoke, [state, item, key, doubleClick](Inspectable const& sender, mux::RoutedEventArgs const&) {
        HomePanel* panel = state->home;
        auto self = sender.try_as<muxc::Button>();
        if (!panel || !self || g_unloading) {
            return;
        }
        ULONGLONG now = GetTickCount64();
        bool again = panel->selectedKey == key && now - panel->clickedAt <= GetDoubleClickTime();
        HomeSelect(panel, self, key);
        panel->clickedAt = again ? 0 : now;
        if (!doubleClick || again) {
            HomeOpen(state, *item);
        }
    }));
    bool pinned = key.rfind(L"quickaccess.", 0) == 0;
    Keep(button, button.RightTapped(winrt::auto_revoke, [state, item, pinned](Inspectable const& sender,
                                                                             mux::Input::RightTappedRoutedEventArgs const& args) {
        auto self = sender.try_as<muxc::Button>();
        HomePanel* panel = state->home;
        if (!self || !panel || !panel->bridge || g_unloading) {
            return;
        }
        args.Handled(true);
        HomeItemMenu(state, *item, pinned, self, args.GetPosition(self), (HWND)panel->bridge.WindowId().Value);
    }));
    Keep(button, button.PreviewKeyDown(winrt::auto_revoke,
                                       [state, item](Inspectable const&, mux::Input::KeyRoutedEventArgs const& args) {
                                           if (args.Key() == winrt::Windows::System::VirtualKey::Enter && !g_unloading) {
                                               args.Handled(true);
                                               HomeOpen(state, *item);
                                           }
                                       }));
}

muxc::TextBlock HomeText(std::wstring const& text, double size, bool semibold, bool secondary) {
    auto block = MakeText(text, size, semibold, secondary);
    block.TextWrapping(mux::TextWrapping::NoWrap);
    block.TextTrimming(mux::TextTrimming::CharacterEllipsis);
    return block;
}

// A card's name: up to `lines` lines, then an ellipsis. A word wider than the card breaks rather than being cut off.
muxc::TextBlock HomeName(std::wstring const& text, double size, int lines) {
    auto block = HomeText(text, size, false, false);
    if (lines > 1) {
        block.TextWrapping(mux::TextWrapping::Wrap);
        block.MaxLines(lines);
    }
    return block;
}

void HomeNameTip(muxc::Button const& button, std::wstring const& name) {
    muxc::ToolTipService::SetToolTip(button, winrt::box_value(winrt::hstring{name}));
}

mux::FrameworkElement HomeImage(HomeEntry const& entry, double size) {
    muxc::Image image;
    image.Width(size);
    image.Height(size);
    image.VerticalAlignment(mux::VerticalAlignment::Center);
    if (entry.icon) {
        try {
            image.Source(SidebarBitmap(*entry.icon));
        } catch (...) {
            LogHresult(L"an icon of the Home page");
        }
    }
    return image;
}

// An icon, a name and (optionally) a muted text, on one line.
muxc::Button HomeRow(WindowState* state, HomeEntry const& entry, std::wstring const& key, bool doubleClick, bool detail) {
    auto button = HomeButton(L"HomeItem." + key, false);
    muxc::Grid grid;
    for (int i = 0; i < 3; i++) {
        muxc::ColumnDefinition column;
        column.Width(mux::GridLength{i == 0 ? 24.0 : 1.0, i == 0 ? mux::GridUnitType::Pixel
                                                        : i == 1 || detail ? mux::GridUnitType::Star : mux::GridUnitType::Auto});
        grid.ColumnDefinitions().Append(column);
    }
    auto image = HomeImage(entry, 16);
    image.HorizontalAlignment(mux::HorizontalAlignment::Left);
    grid.Children().Append(image);
    auto name = HomeText(entry.name, 13, false, false);
    name.VerticalAlignment(mux::VerticalAlignment::Center);
    muxc::Grid::SetColumn(name, 1);
    grid.Children().Append(name);
    if (detail) {
        auto where = HomeText(entry.detail, 12, false, true);
        where.VerticalAlignment(mux::VerticalAlignment::Center);
        where.Margin(mux::Thickness{12, 0, 0, 0});
        muxc::Grid::SetColumn(where, 2);
        grid.Children().Append(where);
    }
    button.Content(grid);
    button.Padding(mux::Thickness{8, 4, 8, 4});
    button.MinHeight(g_homeDensity == 1 ? 24 : 32);
    if (g_homeDensity == 1) {
        button.Padding(mux::Thickness{8, 1, 8, 1});
    }
    HomeWire(state, button, entry, key, doubleClick);
    return button;
}

// Cards 8 px apart. The wrap's negative margin takes off the outer half gaps, so the cards line up with the header.
muxc::VariableSizedWrapGrid HomeWrap(double width, double height) {
    muxc::VariableSizedWrapGrid wrap;
    wrap.Orientation(muxc::Orientation::Horizontal);
    wrap.ItemWidth(width + 8);
    wrap.ItemHeight(height + 8);
    wrap.Margin(mux::Thickness{-4, -4, -4, -4});
    wrap.HorizontalAlignment(mux::HorizontalAlignment::Left);
    return wrap;
}

// How many columns a grid of `cards` uses when `fit` of them fit in a row. A last row of one or two cards is avoided: the same
// number of rows, filled evenly. With `share`, a few cards take the whole row between them (two at least).
int HomeColumnCount(int cards, int fit, bool share) {
    int columns = std::max(1, fit);
    if (share && cards > 0) {
        columns = std::min(columns, std::max(cards, 2));
    }
    if (cards > columns) {
        int last = cards % columns;
        if (last == 1 || last == 2) {
            int rows = (cards + columns - 1) / columns;
            columns = (cards + rows - 1) / rows;
        }
    }
    return columns;
}

// Shares the section's width between as many cards as fit. `width` is the section body's: it does not depend on the cards, so
// this cannot feed itself.
void HomeFitCards(HomeSection& section, double width) {
    if (!section.wrap || width <= 0 || section.cardWidth <= 0) {
        return;
    }
    double room = width + 8;
    int columns = HomeColumnCount(section.cards, (int)(room / (section.cardWidth + 8)), section.share);
    double cell = std::floor(room / columns);
    if (std::fabs(section.wrap.ItemWidth() - cell) >= 1 || section.wrap.MaximumRowsOrColumns() != columns) {
        section.wrap.ItemWidth(cell);
        section.wrap.MaximumRowsOrColumns(columns);
    }
    // The whole cells leave a few pixels at the right: the header's menu button ends where the last card does.
    if (section.top) {
        section.top.Margin(mux::Thickness{0, 0, std::max(0.0, room - columns * section.wrap.ItemWidth()), 0});
    }
}

// A card of Quick access: the icon centred, the name under it, the pin at the top right.
muxc::Button HomePinCard(WindowState* state, HomeEntry const& entry, std::wstring const& key, bool doubleClick, bool compact) {
    auto button = HomeButton(L"HomeItem." + key, true);
    button.Margin(mux::Thickness{4, 4, 4, 4});
    button.Padding(mux::Thickness{6, 6, 6, 6});
    button.VerticalAlignment(mux::VerticalAlignment::Stretch);  // Fills its cell: the gap is the margin.
    muxc::Grid grid;
    muxc::StackPanel stack;
    stack.VerticalAlignment(mux::VerticalAlignment::Center);
    stack.Spacing(6);
    auto image = HomeImage(entry, compact ? 28 : 40);
    image.HorizontalAlignment(mux::HorizontalAlignment::Center);
    stack.Children().Append(image);
    auto name = HomeName(entry.name, 12, 2);
    name.HorizontalAlignment(mux::HorizontalAlignment::Center);
    name.TextAlignment(mux::TextAlignment::Center);
    stack.Children().Append(name);
    grid.Children().Append(stack);
    auto pin = SidebarGlyph(L"\uE718", 10);
    pin.HorizontalAlignment(mux::HorizontalAlignment::Right);
    pin.VerticalAlignment(mux::VerticalAlignment::Top);
    grid.Children().Append(pin);
    button.Content(grid);
    HomeNameTip(button, entry.name);
    HomeWire(state, button, entry, key, doubleClick);
    return button;
}

// A card of a drive or of a network place: the icon, the name, and a drive's usage bar and free space.
muxc::Button HomeDriveCard(WindowState* state, HomeEntry const& entry, std::wstring const& key, bool doubleClick) {
    auto button = HomeButton(L"HomeItem." + key, true);
    button.Margin(mux::Thickness{4, 4, 4, 4});
    button.Padding(mux::Thickness{10, 6, 10, 6});
    button.VerticalAlignment(mux::VerticalAlignment::Stretch);  // Fills its cell: the gap is the margin.
    muxc::Grid grid;
    for (int i = 0; i < 2; i++) {
        muxc::ColumnDefinition column;
        column.Width(mux::GridLength{i == 0 ? 44.0 : 1.0, i == 0 ? mux::GridUnitType::Pixel : mux::GridUnitType::Star});
        grid.ColumnDefinitions().Append(column);
    }
    auto image = HomeImage(entry, 32);
    image.HorizontalAlignment(mux::HorizontalAlignment::Left);
    grid.Children().Append(image);
    muxc::StackPanel stack;
    stack.VerticalAlignment(mux::VerticalAlignment::Center);
    stack.Spacing(4);
    stack.Children().Append(HomeName(entry.name, 13, entry.total && g_homeDensity == 1 ? 1 : 2));
    if (entry.total) {
        muxc::ProgressBar bar;
        bar.Minimum(0);
        bar.Maximum(100);
        bar.Value(100.0 * (double)(entry.total - std::min(entry.free, entry.total)) / (double)entry.total);
        stack.Children().Append(bar);
        wchar_t freeText[64] = L"", totalText[64] = L"", line[200] = L"";
        StrFormatByteSizeW((LONGLONG)entry.free, freeText, ARRAYSIZE(freeText));
        StrFormatByteSizeW((LONGLONG)entry.total, totalText, ARRAYSIZE(totalText));
        swprintf_s(line, ARRAYSIZE(line), Str(L"home.freeof"), freeText, totalText);
        stack.Children().Append(HomeText(line, 11, false, true));
    }
    muxc::Grid::SetColumn(stack, 1);
    grid.Children().Append(stack);
    button.Content(grid);
    HomeNameTip(button, entry.name);
    HomeWire(state, button, entry, key, doubleClick);
    return button;
}

mux::UIElement HomeNote(const wchar_t* text) {
    auto block = MakeText(Str(text), 13, false, true);
    block.TextWrapping(mux::TextWrapping::Wrap);
    block.Margin(mux::Thickness{4, 4, 4, 4});
    return block;
}

mux::UIElement HomeNetworkBanner(WindowState* state) {
    auto border = LoadXaml(std::wstring(L"<Border ") + kXamlNs +
                           L" Background='{ThemeResource CardBackgroundFillColorDefaultBrush}' "
                           L"BorderBrush='{ThemeResource CardStrokeColorDefaultBrush}' BorderThickness='1' CornerRadius='8' "
                           L"Padding='12,8,12,8' Margin='0,4'/>")
                      .as<muxc::Border>();
    muxc::Grid grid;
    for (int i = 0; i < 2; i++) {
        muxc::ColumnDefinition column;
        column.Width(mux::GridLength{1.0, i == 0 ? mux::GridUnitType::Star : mux::GridUnitType::Auto});
        grid.ColumnDefinitions().Append(column);
    }
    auto text = MakeText(Str(L"home.network.empty"), 13, false, false);
    text.TextWrapping(mux::TextWrapping::Wrap);
    text.VerticalAlignment(mux::VerticalAlignment::Center);
    grid.Children().Append(text);
    muxc::Button disable;
    mux::Automation::AutomationProperties::SetAutomationId(disable, L"HomeNetworkDisable");
    disable.Content(winrt::box_value(winrt::hstring(Str(L"home.disable"))));
    Keep(disable, disable.Click(winrt::auto_revoke, [state](Inspectable const&, mux::RoutedEventArgs const&) {
        HomePanel* panel = state->home;
        if (!panel || g_unloading) {
            return;
        }
        HomeShowSection(state, kHomeNetwork, false);
    }));
    muxc::Grid::SetColumn(disable, 1);
    grid.Children().Append(disable);
    border.Child(grid);
    return border;
}

// Opens the list of a tag's files. Queued: the list takes the place of the page whose button was clicked.
void HomeShowTag(WindowState* state, std::wstring const& name) {
    if (!state->queue) {
        return;
    }
    state->queue.TryEnqueue([state, name]() {
        if (g_unloading || StateForThisThread(false) != state) {
            return;
        }
        TagResultsShow(state, name);
    });
}

mux::UIElement HomeTagCard(WindowState* state, HomeTag const& tag, bool doubleClick, bool dark) {
    auto border = LoadXaml(std::wstring(L"<Border ") + kXamlNs +
                           L" Background='{ThemeResource CardBackgroundFillColorDefaultBrush}' "
                           L"BorderBrush='{ThemeResource CardStrokeColorDefaultBrush}' BorderThickness='1' CornerRadius='8' "
                           L"Padding='6' Margin='4' VerticalAlignment='Stretch' HorizontalAlignment='Stretch'/>")
                      .as<muxc::Border>();
    muxc::StackPanel stack;
    muxc::Grid header;
    for (int i = 0; i < 3; i++) {
        muxc::ColumnDefinition column;
        column.Width(mux::GridLength{1.0, i == 0 ? mux::GridUnitType::Star : mux::GridUnitType::Auto});
        header.ColumnDefinitions().Append(column);
    }
    std::wstring name = tag.name;
    auto show = [state, name](Inspectable const&, mux::RoutedEventArgs const&) { HomeShowTag(state, name); };
    auto title = HomeButton(L"HomeTag." + name, false);
    title.Padding(mux::Thickness{6, 4, 6, 4});
    muxc::StackPanel line;
    line.Orientation(muxc::Orientation::Horizontal);
    line.Spacing(8);
    line.Children().Append(SidebarTagIcon(tag.colour, dark));
    auto label = HomeText(name, 13, true, false);
    label.MaxWidth(140);
    line.Children().Append(label);
    line.Children().Append(HomeText(std::to_wstring(tag.count), 12, false, true));
    title.Content(line);
    HomeNameTip(title, name);
    Keep(title, title.Click(winrt::auto_revoke, show));
    header.Children().Append(title);
    auto all = HomeButton(L"HomeTagAll." + name, false);
    all.Padding(mux::Thickness{6, 4, 6, 4});
    all.Content(winrt::box_value(winrt::hstring(Str(L"home.seeall"))));
    all.FontSize(12);
    Keep(all, all.Click(winrt::auto_revoke, show));
    muxc::Grid::SetColumn(all, 1);
    header.Children().Append(all);
    auto more = HomeButton(L"HomeTagMenu." + name, false);
    more.Padding(mux::Thickness{6, 4, 6, 4});
    more.Content(SidebarGlyph(L"\uE712", 12));
    Keep(more, more.Click(winrt::auto_revoke, [state, name](Inspectable const& sender, mux::RoutedEventArgs const&) {
        if (auto self = sender.try_as<muxc::Button>(); self && !g_unloading) {
            HomeTagMenu(state, name, self, winrt::Windows::Foundation::Point{0, (float)self.ActualHeight()});
        }
    }));
    muxc::Grid::SetColumn(more, 2);
    header.Children().Append(more);
    Keep(title, title.RightTapped(winrt::auto_revoke, [state, name](Inspectable const& sender,
                                                                    mux::Input::RightTappedRoutedEventArgs const& args) {
        if (auto self = sender.try_as<muxc::Button>(); self && !g_unloading) {
            args.Handled(true);
            HomeTagMenu(state, name, self, args.GetPosition(self));
        }
    }));
    stack.Children().Append(header);
    for (auto const& file : tag.files) {
        stack.Children().Append(HomeRow(state, file, L"tag." + name + L"." + file.path, doubleClick, false));
    }
    border.Child(stack);
    return border;
}

void HomeRender(WindowState* state, HomePanel* panel, int index, HomeData const& data) {
    HomeSection& section = panel->sections[index];
    if (!section.body) {
        return;
    }
    bool dark = LabelsDarkTheme();
    bool doubleClick = HomeDoubleClick();
    bool compact = g_homeDensity == 1;
    std::wstring signature = HomeSignature(data, dark, doubleClick);
    if (signature == section.signature) {
        return;
    }
    section.signature = signature;
    section.body.Children().Clear();
    section.wrap = nullptr;
    section.zones.clear();
    if (section.top) {
        section.top.Margin(mux::Thickness{0, 0, 0, 0});
    }
    std::wstring prefix = std::wstring(kHomeSectionIds[index]) + L".";
    if (index == kHomeTags) {
        if (data.indexing) {
            section.body.Children().Append(HomeNote(L"home.indexing"));
        }
        if (data.tags.empty()) {
            section.body.Children().Append(HomeNote(L"home.notags"));
            return;
        }
        size_t rows = 0;
        for (auto const& tag : data.tags) {
            rows = std::max(rows, tag.files.size());
        }
        auto wrap = HomeWrap(280, 46 + (compact ? 25.0 : 32.0) * (double)rows);
        for (auto const& tag : data.tags) {
            auto card = HomeTagCard(state, tag, doubleClick, dark);
            section.zones.push_back({card.as<mux::FrameworkElement>(), HomeZone::Tag, nullptr, tag.name});
            wrap.Children().Append(card);
        }
        section.wrap = wrap;
        section.cardWidth = 280;
        section.cards = (int)data.tags.size();
        section.share = true;
        HomeFitCards(section, section.body.ActualWidth());
        section.body.Children().Append(wrap);
        return;
    }
    if (data.items.empty()) {
        section.body.Children().Append(index == kHomeNetwork ? HomeNetworkBanner(state) : HomeNote(L"home.empty"));
        return;
    }
    if (index == kHomeRecent) {
        for (auto const& entry : data.items) {
            section.body.Children().Append(HomeRow(state, entry, prefix + entry.path, doubleClick, true));
        }
        return;
    }
    bool pins = index == kHomeQuickAccess;
    auto wrap = pins ? HomeWrap(compact ? 108 : 132, compact ? 88 : 108) : HomeWrap(compact ? 220 : 260, compact ? 68 : 80);
    for (auto const& entry : data.items) {
        auto card = pins ? HomePinCard(state, entry, prefix + entry.path, doubleClick, compact)
                         : HomeDriveCard(state, entry, prefix + entry.path, doubleClick);
        section.zones.push_back({card, pins ? HomeZone::Pin : HomeZone::Folder, entry.pidl, std::wstring()});
        wrap.Children().Append(card);
    }
    section.wrap = wrap;
    section.cardWidth = wrap.ItemWidth() - 8;
    section.cards = (int)data.items.size();
    section.share = !pins;  // A few pins keep their size.
    HomeFitCards(section, section.body.ActualWidth());
    section.body.Children().Append(wrap);
}

void HomeLoad(WindowState* state, HomePanel* panel, int index) {
    HomeSection& section = panel->sections[index];
    if (section.loading || !state->queue) {
        return;
    }
    double scale = 1.0;
    try {
        if (panel->root && panel->root.XamlRoot()) {
            scale = panel->root.XamlRoot().RasterizationScale();
        } else if (state->xamlRoot) {
            scale = state->xamlRoot.RasterizationScale();
        }
    } catch (...) {
    }
    int large = (int)std::lround(32.0 * scale), small = (int)std::lround(16.0 * scale);
    int pinSide = (int)std::lround((g_homeDensity == 1 ? 28.0 : 40.0) * scale);  // The Quick access cards' bigger icons.
    size_t recentLimit = (size_t)g_homeRecentLimit, tagLimit = (size_t)g_homeTagPreviewLimit;
    unsigned generation = panel->generation;
    mud::DispatcherQueue queue = state->queue;
    section.loading = StartModThread([state, queue, generation, index, large, small, pinSide, recentLimit, tagLimit]() {
        HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        auto data = std::make_shared<HomeData>();
        try {
            if (index == kHomeQuickAccess) {
                HomeReadQuickAccess(data.get(), pinSide);
            } else if (index == kHomeDrives) {
                HomeReadDrives(data.get(), large, false);
            } else if (index == kHomeNetwork) {
                HomeReadNetwork(data.get(), large);
            } else if (index == kHomeTags) {
                HomeReadTags(data.get(), small, tagLimit);
            } else {
                HomeReadRecent(data.get(), small, recentLimit);
            }
        } catch (...) {
            LogHresult(L"reading a section of the Home page");
        }
        if (SUCCEEDED(init)) {
            CoUninitialize();
        }
        if (g_unloading) {
            return;
        }
        try {
            queue.TryEnqueue([state, generation, index, data]() {
                if (g_unloading || StateForThisThread(false) != state) {
                    return;
                }
                HomePanel* now = state->home;
                if (!now || now->generation != generation || !now->root) {
                    return;
                }
                now->sections[index].loading = false;
                now->sections[index].loadedAt = GetTickCount64();
                try {
                    HomeRender(state, now, index, *data);
                } catch (...) {
                    LogHresult(L"showing a section of the Home page");
                }
            });
        } catch (...) {
        }
    });
}

// At every tick the page shows: reads again what is old (all of it when the page comes back).
void HomeRefresh(WindowState* state, HomePanel* panel, bool all) {
    ULONGLONG now = GetTickCount64();
    bool front = GetForegroundWindow() == state->topLevel;
    if (panel->reveal) {
        auto reveal = HomeAnySectionWanted() ? mux::Visibility::Collapsed : mux::Visibility::Visible;
        if (panel->reveal.Visibility() != reveal) {
            panel->reveal.Visibility(reveal);
        }
    }
    if (panel->reloadAt && now >= panel->reloadAt) {
        panel->reloadAt = 0;
        all = true;
    }
    if (panel->ticks % 10 == 0 && !panel->dragging) {
        HomeApplyOrder(panel);  // Changed in another window.
    }
    for (int i = 0; i < kHomeSections; i++) {
        HomeSection& section = panel->sections[i];
        if (!section.block) {
            continue;
        }
        auto wanted = HomeSectionWanted(i) ? mux::Visibility::Visible : mux::Visibility::Collapsed;
        if (section.block.Visibility() != wanted) {
            section.block.Visibility(wanted);
        }
        if (wanted != mux::Visibility::Visible || HomeSectionCollapsed(kHomeSectionIds[i])) {
            continue;
        }
        if (all || !section.loadedAt || (front && now - section.loadedAt >= 10000)) {
            HomeLoad(state, panel, i);
        }
    }
}

// The section whose block is under `y` (of the stack): the last one that starts above it.
int HomeSectionAt(HomePanel* panel, double y) {
    int found = -1;
    double best = -1e9;
    for (int i = 0; i < kHomeSections; i++) {
        auto block = panel->sections[i].block;
        if (!block || block.Visibility() != mux::Visibility::Visible) {
            continue;
        }
        double top = block.TransformToVisual(panel->stack).TransformPoint(winrt::Windows::Foundation::Point{0, 0}).Y;
        if (y >= top && top > best) {
            best = top;
            found = i;
        }
    }
    return found;
}

void HomeDragMark(HomePanel* panel, int source, int target) {
    for (int i = 0; i < kHomeSections; i++) {
        auto block = panel->sections[i].block;
        if (!block) {
            continue;
        }
        block.Opacity(i == source ? 0.5 : 1.0);
        if (i == target && target != source) {
            block.BorderBrush(LoadXaml(std::wstring(L"<Border ") + kXamlNs +
                                       L" BorderBrush='{ThemeResource AccentFillColorDefaultBrush}'/>")
                                  .as<muxc::Border>()
                                  .BorderBrush());
            block.BorderThickness(mux::Thickness{0, 2, 0, 0});
        } else {
            block.BorderThickness(mux::Thickness{0, 0, 0, 0});
        }
    }
}

// A header dragged with the mouse moves its section. Pointer events, not XAML's drag and drop: the page has a drop target of
// its own on the island's window (10k2). The button handles these events itself, so handled ones are heard too.
void HomeWireDrag(muxc::Button const& header, int index) {
    AddRouted(header, mux::UIElement::PointerPressedEvent(), winrt::box_value(mux::Input::PointerEventHandler(
        [index](Inspectable const&, mux::Input::PointerRoutedEventArgs const& args) {
            WindowState* state = StateForThisThread(false);
            HomePanel* panel = state ? state->home : nullptr;
            if (!panel || !panel->stack || g_unloading) {
                return;
            }
            auto point = args.GetCurrentPoint(panel->stack);
            panel->dragging = false;
            panel->dragSection = point.Properties().IsLeftButtonPressed() ? index : -1;
            panel->dragStartY = point.Position().Y;
        })));
    AddRouted(header, mux::UIElement::PointerMovedEvent(), winrt::box_value(mux::Input::PointerEventHandler(
        [index](Inspectable const&, mux::Input::PointerRoutedEventArgs const& args) {
            WindowState* state = StateForThisThread(false);
            HomePanel* panel = state ? state->home : nullptr;
            if (!panel || !panel->stack || panel->dragSection != index || g_unloading) {
                return;
            }
            auto point = args.GetCurrentPoint(panel->stack);
            if (!point.Properties().IsLeftButtonPressed()) {
                return;
            }
            if (!panel->dragging && std::fabs(point.Position().Y - panel->dragStartY) < 8) {
                return;
            }
            panel->dragging = true;
            panel->dragTarget = HomeSectionAt(panel, point.Position().Y);
            HomeDragMark(panel, index, panel->dragTarget);
        })));
    auto end = [index](bool drop) {
        WindowState* state = StateForThisThread(false);
        HomePanel* panel = state ? state->home : nullptr;
        if (!panel || panel->dragSection != index || g_unloading) {
            return;
        }
        bool was = panel->dragging;
        int target = panel->dragTarget;
        panel->dragSection = -1;
        panel->dragTarget = -1;
        panel->dragging = false;
        if (was) {
            panel->draggedAt = GetTickCount64();
            HomeDragMark(panel, -1, -1);
            if (drop && target >= 0) {
                HomeDropSection(state, index, target);
            }
        }
    };
    AddRouted(header, mux::UIElement::PointerReleasedEvent(), winrt::box_value(mux::Input::PointerEventHandler(
        [end](Inspectable const&, mux::Input::PointerRoutedEventArgs const&) { end(true); })));
    Keep(header, header.PointerCaptureLost(winrt::auto_revoke, [end](Inspectable const&, mux::Input::PointerRoutedEventArgs const&) {
        // The button lets its capture go on the release too: then this is the drop.
        end(!(GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON) & 0x8000));
    }));
}

void HomeBuildSections(WindowState* state, HomePanel* panel) {
    muxc::ScrollViewer scroller;
    scroller.HorizontalScrollMode(muxc::ScrollMode::Disabled);
    scroller.HorizontalScrollBarVisibility(muxc::ScrollBarVisibility::Disabled);
    muxc::StackPanel stack;
    stack.Spacing(g_homeDensity == 1 ? 14 : 16);
    stack.Margin(mux::Thickness{24, 16, 24, 24});
    const wchar_t* titles[kHomeSections] = {L"home.quickaccess", L"home.drives", L"home.network", L"home.tags", L"home.recent"};
    for (int i = 0; i < kHomeSections; i++) {
        HomeSection& section = panel->sections[i];
        section = HomeSection{};
        muxc::StackPanel block;
        block.Spacing(5);
        bool collapsed = HomeSectionCollapsed(kHomeSectionIds[i]);
        auto header = HomeButton(std::wstring(L"HomeSection.") + kHomeSectionIds[i], false);
        header.HorizontalAlignment(mux::HorizontalAlignment::Left);
        header.Padding(mux::Thickness{4, 4, 8, 4});
        muxc::StackPanel line;
        line.Orientation(muxc::Orientation::Horizontal);
        line.Spacing(8);
        auto chevron = SidebarGlyph(collapsed ? L"\uE70D" : L"\uE70E", 11);
        line.Children().Append(chevron);
        line.Children().Append(HomeText(Str(titles[i]), 15, true, false));
        header.Content(line);
        Keep(header, header.Click(winrt::auto_revoke, [state, i](Inspectable const&, mux::RoutedEventArgs const&) {
            HomePanel* now = state->home;
            if (!now || g_unloading || !now->sections[i].body || now->dragging || GetTickCount64() - now->draggedAt < 300) {
                return;
            }
            bool collapse = !HomeSectionCollapsed(kHomeSectionIds[i]);
            HomeSetSectionCollapsed(kHomeSectionIds[i], collapse);
            now->sections[i].body.Visibility(collapse ? mux::Visibility::Collapsed : mux::Visibility::Visible);
            now->sections[i].chevron.Glyph(collapse ? L"\uE70D" : L"\uE70E");
            if (!collapse) {
                HomeLoad(state, now, i);
            }
        }));
        muxc::Grid top;  // The title at the left, the menu at the right edge of the section.
        for (int part = 0; part < 2; part++) {
            muxc::ColumnDefinition across;
            across.Width(mux::GridLength{1.0, part == 0 ? mux::GridUnitType::Star : mux::GridUnitType::Auto});
            top.ColumnDefinitions().Append(across);
        }
        top.Children().Append(header);
        auto more = HomeButton(std::wstring(L"HomeSectionMenu.") + kHomeSectionIds[i], false);
        more.Padding(mux::Thickness{6, 4, 6, 4});
        more.Content(SidebarGlyph(L"\uE712", 12));
        Keep(more, more.Click(winrt::auto_revoke, [i](Inspectable const& sender, mux::RoutedEventArgs const&) {
            if (auto self = sender.try_as<muxc::Button>(); self && !g_unloading) {
                HomeSectionMenu(i, self);
            }
        }));
        muxc::Grid::SetColumn(more, 1);
        top.Children().Append(more);
        HomeWireDrag(header, i);
        block.Children().Append(top);
        muxc::StackPanel body;
        body.Visibility(collapsed ? mux::Visibility::Collapsed : mux::Visibility::Visible);
        block.Children().Append(body);
        Keep(body, body.SizeChanged(winrt::auto_revoke, [state, i](Inspectable const&, mux::SizeChangedEventArgs const& args) {
            HomePanel* now = state->home;
            if (now && !g_unloading && args.NewSize().Width != args.PreviousSize().Width) {
                HomeFitCards(now->sections[i], args.NewSize().Width);
            }
        }));
        block.Visibility(HomeSectionWanted(i) ? mux::Visibility::Visible : mux::Visibility::Collapsed);
        section.block = block;
        section.body = body;
        section.chevron = chevron;
        section.top = top;
    }
    panel->stack = stack;
    panel->orderShown.clear();
    HomeApplyOrder(panel);
    scroller.Content(stack);
    panel->root.Children().Append(scroller);
    muxc::Button reveal;  // With every section hidden, the way back.
    mux::Automation::AutomationProperties::SetAutomationId(reveal, L"HomeShowSections");
    reveal.Content(winrt::box_value(winrt::hstring(Str(L"home.showsections"))));
    reveal.HorizontalAlignment(mux::HorizontalAlignment::Center);
    reveal.VerticalAlignment(mux::VerticalAlignment::Center);
    reveal.Visibility(HomeAnySectionWanted() ? mux::Visibility::Collapsed : mux::Visibility::Visible);
    Keep(reveal, reveal.Click(winrt::auto_revoke, [](Inspectable const& sender, mux::RoutedEventArgs const&) {
        if (auto self = sender.try_as<muxc::Button>(); self && !g_unloading) {
            HomeSectionsMenu(self, winrt::Windows::Foundation::Point{0, (float)self.ActualHeight()});
        }
    }));
    panel->root.Children().Append(reveal);
    panel->reveal = reveal;
    // A right click that no card, row or title took opens the list of sections.
    Keep(panel->root, panel->root.RightTapped(winrt::auto_revoke, [](Inspectable const& sender,
                                                                     mux::Input::RightTappedRoutedEventArgs const& args) {
        auto self = sender.try_as<muxc::Grid>();
        if (!self || g_unloading) {
            return;
        }
        mux::DependencyObject node = args.OriginalSource().try_as<mux::DependencyObject>();
        for (int i = 0; node && i < 30; i++) {
            if (node.try_as<muxc::Button>()) {
                return;
            }
            node = mux::Media::VisualTreeHelper::GetParent(node);
        }
        args.Handled(true);
        HomeSectionsMenu(self, args.GetPosition(self));
    }));
}

