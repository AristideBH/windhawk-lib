// Home in Columns (SPEC-home.md, phase 2). When Explorer is on Home, the first column is not the shell's listing of it: it is a
// list of the mod's own, with the five sections of the Home page as groups. A folder, drive or network place chosen there opens
// in the next column as any folder does; a tag opens a second list of the mod's own, with the tag's files. These columns have no
// shell entries (rowToEntry and entries stay empty), so what walks the entries of a column does nothing on them.

constexpr int kHomeColumnRoot = 1;  // The Home sections.
constexpr int kHomeColumnTag = 2;   // The files of one tag.
constexpr size_t kHomeTagColumnLimit = 500;

struct HomeColumnRow {
    enum Kind { Header, Note, Item, Tag, Banner, Reveal } kind = Note;
    int section = -1;
    std::wstring text;  // A header's title, or a note.
    std::wstring key;   // What the selection is found again by.
    HomeEntry entry;
    int colour = 0;
    size_t count = 0;
};

struct HomeColumn {
    std::shared_ptr<HomeData> data[kHomeSections];  // A tag's column uses the first.
    std::vector<HomeColumnRow> rows;
    std::wstring signature;
    ULONGLONG loadedAt = 0;
    bool rendering = false;
    int dragSection = -1;  // The header the mouse is pressed on.
    float dragStartY = 0;
    bool dragging = false;
    ULONGLONG draggedAt = 0;
};

bool HomeColumnsFolder(PCIDLIST_ABSOLUTE folder) {
    return g_homeEnabled && HomeIsHomeFolder(folder);
}

// The keyboard or the last click is in the column of the Home sections: the details pane stays empty.
bool HomeColumnFocused(WindowState* state) {
    return state && state->on && !state->softHidden && state->active >= 0 && state->active < (int)state->columns.size() &&
           state->columns[state->active]->homeKind == kHomeColumnRoot;
}

// The file or folder selected in a tag's column, for the details pane (which reads it like a selection of the tag's list).
bool HomeColumnSelectedPaths(WindowState* state, std::vector<std::wstring>* paths) {
    if (!state || !state->on || state->softHidden || state->active < 0 || state->active >= (int)state->columns.size()) {
        return false;
    }
    Column* column = state->columns[state->active].get();
    if (column->homeKind != kHomeColumnTag || !column->homeColumn || !column->list) {
        return false;
    }
    int row = column->list.SelectedIndex();
    if (row < 0 || row >= (int)column->homeColumn->rows.size() || column->homeColumn->rows[row].kind != HomeColumnRow::Item) {
        return false;
    }
    paths->push_back(column->homeColumn->rows[row].entry.path);
    return true;
}

void HomeQueued(std::function<void(WindowState*)> work);  // 10k5.
void HomeColumnRender(WindowState* state, Column* column);

// ---- Rows ----

muxc::ListViewItem HomeColumnItem(HomeColumnRow const& row, bool collapsed, bool dark) {
    muxc::ListViewItem item;
    item.HorizontalContentAlignment(mux::HorizontalAlignment::Stretch);
    item.MinHeight(g_homeDensity == 1 ? 26 : 32);
    item.Padding(mux::Thickness{8, 0, 8, 0});
    mux::Automation::AutomationProperties::SetAutomationId(item, L"HomeColumn." + row.key);
    if (row.kind == HomeColumnRow::Note) {
        item.Content(HomeText(row.text, 12, false, true));
        item.IsHitTestVisible(false);
        item.IsTabStop(false);
        return item;
    }
    if (row.kind == HomeColumnRow::Reveal) {
        auto button = HomeButton(L"HomeColumnShowSections", true);
        button.Content(winrt::box_value(winrt::hstring(row.text)));
        button.HorizontalContentAlignment(mux::HorizontalAlignment::Center);
        button.Padding(mux::Thickness{8, 4, 8, 4});
        Keep(button, button.Click(winrt::auto_revoke, [](Inspectable const& sender, mux::RoutedEventArgs const&) {
            if (auto self = sender.try_as<muxc::Button>(); self && !g_unloading) {
                HomeSectionsMenu(self, winrt::Windows::Foundation::Point{0, (float)self.ActualHeight()});
            }
        }));
        item.Content(button);
        return item;
    }
    muxc::StackPanel line;
    line.Orientation(muxc::Orientation::Horizontal);
    line.Spacing(8);
    line.VerticalAlignment(mux::VerticalAlignment::Center);
    if (row.kind == HomeColumnRow::Header || row.kind == HomeColumnRow::Banner) {
        bool header = row.kind == HomeColumnRow::Header;
        muxc::Grid across;
        for (int i = 0; i < 2; i++) {
            muxc::ColumnDefinition part;
            part.Width(mux::GridLength{1.0, i == 0 ? mux::GridUnitType::Star : mux::GridUnitType::Auto});
            across.ColumnDefinitions().Append(part);
        }
        if (header) {
            line.Children().Append(SidebarGlyph(collapsed ? L"\uE76C" : L"\uE70D", 10));
            line.Children().Append(HomeText(row.text, 13, true, false));
            across.Children().Append(line);
        } else {
            auto text = MakeText(row.text, 12, false, true);
            text.TextWrapping(mux::TextWrapping::Wrap);
            text.VerticalAlignment(mux::VerticalAlignment::Center);
            across.Children().Append(text);
        }
        auto button = HomeButton((header ? L"HomeColumnMenu." : L"HomeColumnDisable.") + std::to_wstring(row.section), false);
        button.HorizontalAlignment(mux::HorizontalAlignment::Right);
        button.Padding(mux::Thickness{6, 2, 6, 2});
        if (header) {
            button.Content(SidebarGlyph(L"\uE712", 12));
        } else {
            button.Content(winrt::box_value(winrt::hstring(Str(L"home.disable"))));
            button.FontSize(12);
        }
        int section = row.section;
        Keep(button, button.Click(winrt::auto_revoke, [header, section](Inspectable const& sender, mux::RoutedEventArgs const&) {
            auto self = sender.try_as<muxc::Button>();
            if (!self || g_unloading) {
                return;
            }
            if (header) {
                HomeSectionMenu(section, self);
            } else {
                HomeQueued([](WindowState* now) { HomeShowSection(now, kHomeNetwork, false); });
            }
        }));
        muxc::Grid::SetColumn(button, 1);
        across.Children().Append(button);
        item.Content(across);
        return item;
    }
    if (row.kind == HomeColumnRow::Tag) {
        line.Children().Append(SidebarTagIcon(row.colour, dark));
        line.Children().Append(HomeText(row.text, 13, false, false));
        line.Children().Append(HomeText(std::to_wstring(row.count), 12, false, true));
        item.Content(line);
        return item;
    }
    muxc::Grid grid;
    for (int i = 0; i < 2; i++) {
        muxc::ColumnDefinition part;
        part.Width(mux::GridLength{i == 0 ? 24.0 : 1.0, i == 0 ? mux::GridUnitType::Pixel : mux::GridUnitType::Star});
        grid.ColumnDefinitions().Append(part);
    }
    auto image = HomeImage(row.entry, 16);
    image.HorizontalAlignment(mux::HorizontalAlignment::Left);
    grid.Children().Append(image);
    muxc::StackPanel stack;
    stack.VerticalAlignment(mux::VerticalAlignment::Center);
    stack.Children().Append(HomeText(row.entry.name, 13, false, false));
    if (row.entry.total) {
        muxc::ProgressBar bar;
        bar.Maximum(100);
        bar.Value(100.0 * (double)(row.entry.total - std::min(row.entry.free, row.entry.total)) / (double)row.entry.total);
        bar.MinHeight(2);
        bar.Margin(mux::Thickness{0, 2, 0, 2});
        stack.Children().Append(bar);
    }
    muxc::Grid::SetColumn(stack, 1);
    grid.Children().Append(stack);
    item.Content(grid);
    return item;
}

std::vector<HomeColumnRow> HomeColumnRows(Column* column) {
    std::vector<HomeColumnRow> rows;
    HomeColumn& home = *column->homeColumn;
    auto note = [&](int section, const wchar_t* text) {
        HomeColumnRow row;
        row.section = section;
        row.text = Str(text);
        row.key = std::to_wstring(section) + L".note";
        rows.push_back(std::move(row));
    };
    auto items = [&](int section, std::vector<HomeEntry> const& entries) {
        for (auto const& entry : entries) {
            HomeColumnRow row;
            row.kind = HomeColumnRow::Item;
            row.section = section;
            row.entry = entry;
            row.key = std::to_wstring(section) + L"." + entry.path;
            rows.push_back(std::move(row));
        }
    };
    if (column->homeKind == kHomeColumnTag) {
        HomeColumnRow title;
        title.kind = HomeColumnRow::Note;
        title.text = column->homeTag;
        title.key = L"title";
        rows.push_back(std::move(title));
        if (!home.data[0]) {
            note(0, L"home.loading");
        } else if (home.data[0]->items.empty()) {
            note(0, home.data[0]->indexing ? L"home.indexing" : L"home.empty");
        } else {
            items(0, home.data[0]->items);
        }
        return rows;
    }
    const wchar_t* titles[kHomeSections] = {L"home.quickaccess", L"home.drives", L"home.network", L"home.tags", L"home.recent"};
    for (int i : HomeOrder()) {
        if (!HomeSectionWanted(i)) {
            continue;
        }
        HomeColumnRow header;
        header.kind = HomeColumnRow::Header;
        header.section = i;
        header.text = Str(titles[i]);
        header.key = std::to_wstring(i) + L".header";
        rows.push_back(std::move(header));
        if (HomeSectionCollapsed(kHomeSectionIds[i])) {
            continue;
        }
        HomeData const* data = home.data[i].get();
        if (!data) {
            note(i, L"home.loading");
        } else if (i == kHomeTags) {
            for (auto const& tag : data->tags) {
                HomeColumnRow row;
                row.kind = HomeColumnRow::Tag;
                row.section = i;
                row.text = tag.name;
                row.colour = tag.colour;
                row.count = tag.count;
                row.key = L"tag." + tag.name;
                rows.push_back(std::move(row));
            }
            if (data->tags.empty()) {
                note(i, L"home.notags");
            }
        } else if (data->items.empty() && i == kHomeNetwork) {
            HomeColumnRow row;
            row.kind = HomeColumnRow::Banner;
            row.section = i;
            row.text = Str(L"home.network.empty");
            row.key = L"network.banner";
            rows.push_back(std::move(row));
        } else if (data->items.empty()) {
            note(i, L"home.empty");
        } else {
            items(i, data->items);
        }
    }
    if (rows.empty()) {  // Every section is hidden.
        HomeColumnRow row;
        row.kind = HomeColumnRow::Reveal;
        row.text = Str(L"home.showsections");
        row.key = L"reveal";
        rows.push_back(std::move(row));
    }
    return rows;
}

// Makes the list again when what it shows changed, keeping the selected row.
void HomeColumnRender(WindowState* state, Column* column) {
    if (!column->homeColumn || !column->list) {
        return;
    }
    HomeColumn& home = *column->homeColumn;
    auto rows = HomeColumnRows(column);
    bool dark = LabelsDarkTheme();
    std::wstring signature = dark ? L"d" : L"l";
    for (auto const& row : rows) {
        signature += L'|' + row.key + L'?' + row.text + L'?' + row.entry.name + L'?' + std::to_wstring(row.entry.free >> 26) +
                     L'?' + std::to_wstring(row.count) + L'?' + std::to_wstring(row.colour) +
                     (row.kind == HomeColumnRow::Header && HomeSectionCollapsed(kHomeSectionIds[row.section]) ? L"c" : L"");
    }
    if (signature == home.signature) {
        return;
    }
    home.signature = signature;
    int selected = column->list.SelectedIndex();
    std::wstring key = selected >= 0 && selected < (int)home.rows.size() ? home.rows[selected].key : std::wstring();
    bool focused = false;
    try {
        if (auto root = column->list.XamlRoot()) {
            mux::DependencyObject node = mux::Input::FocusManager::GetFocusedElement(root).try_as<mux::DependencyObject>();
            for (int i = 0; node && i < 20 && !focused; i++) {
                focused = node.try_as<muxc::ListView>() == column->list;
                node = mux::Media::VisualTreeHelper::GetParent(node);
            }
        }
    } catch (...) {
    }
    home.rendering = true;
    try {
        column->list.Items().Clear();
        home.rows = std::move(rows);
        int again = -1;
        for (size_t i = 0; i < home.rows.size(); i++) {
            auto const& row = home.rows[i];
            bool collapsed = row.kind == HomeColumnRow::Header && HomeSectionCollapsed(kHomeSectionIds[row.section]);
            column->list.Items().Append(HomeColumnItem(row, collapsed, dark));
            if (row.key == key) {
                again = (int)i;
            }
        }
        column->list.SelectedIndex(again);
        if (focused) {
            column->list.Focus(mux::FocusState::Programmatic);
        }
    } catch (...) {
        LogHresult(L"showing a Home column");
    }
    home.rendering = false;
    UpdatePill(state, false);
}

// ---- Loading ----

void HomeColumnLoad(WindowState* state, Column* column) {
    if (!column->homeColumn || !state->queue || column->loading || g_unloading) {
        return;
    }
    double scale = 1.0;
    try {
        if (state->xamlRoot) {
            scale = state->xamlRoot.RasterizationScale();
        }
    } catch (...) {
    }
    int small = (int)std::lround(16.0 * scale);
    size_t recentLimit = (size_t)g_homeRecentLimit;
    int kind = column->homeKind;
    std::wstring tag = column->homeTag;
    std::array<bool, kHomeSections> read{};
    int last = -1;  // The last section read: the column has loaded when it arrives.
    for (int i = 0; i < kHomeSections; i++) {
        read[i] = kind == kHomeColumnTag ? i == 0
                                         : HomeSectionWanted(i) && !HomeSectionCollapsed(kHomeSectionIds[i]);
        if (read[i]) {
            last = i;
        }
    }
    if (last < 0) {
        column->filled = true;
        column->homeColumn->loadedAt = GetTickCount64();
        HomeColumnRender(state, column);  // Hidden or shown in another window.
        return;
    }
    if (kind == kHomeColumnRoot && g_labels) {
        TagIndexStart();
    }
    unsigned generation = column->generation;
    mud::DispatcherQueue queue = state->queue;
    column->homeColumn->loadedAt = GetTickCount64();
    column->loading = StartModThread([state, queue, generation, kind, tag, read, last, small, recentLimit]() {
        HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        for (int i = 0; i <= last && !g_unloading; i++) {
            if (!read[i]) {
                continue;
            }
            auto data = std::make_shared<HomeData>();
            try {
                if (kind == kHomeColumnTag) {
                    data->indexing = !TagIndexReady();
                    auto files = TagIndexFiles(tag);
                    for (size_t f = 0; f < files.size() && f < kHomeTagColumnLimit && !g_unloading; f++) {
                        data->items.push_back(HomePathEntry(files[f].path, files[f].isFolder, small));
                    }
                } else if (i == kHomeQuickAccess) {
                    HomeReadQuickAccess(data.get(), small);
                } else if (i == kHomeDrives) {
                    HomeReadDrives(data.get(), small, false);
                } else if (i == kHomeNetwork) {
                    HomeReadNetwork(data.get(), small);
                } else if (i == kHomeTags) {
                    HomeReadTags(data.get(), small, 0);
                } else {
                    HomeReadRecent(data.get(), small, recentLimit);
                }
            } catch (...) {
                LogHresult(L"reading a Home column");
            }
            if (g_unloading) {
                break;
            }
            try {
                queue.TryEnqueue([state, generation, i, data, done = i == last]() {
                    if (g_unloading || StateForThisThread(false) != state) {
                        return;
                    }
                    for (auto& open : state->columns) {
                        if (open->homeKind && open->generation == generation && open->homeColumn) {
                            open->homeColumn->data[i] = data;
                            open->filled = true;
                            if (done) {
                                open->loading = false;
                            }
                            try {
                                HomeColumnRender(state, open.get());
                            } catch (...) {
                                LogHresult(L"filling a Home column");
                            }
                            return;
                        }
                    }
                });
            } catch (...) {
            }
        }
        if (SUCCEEDED(init)) {
            CoUninitialize();
        }
    });
}

// Read again now and then while the window is in front.
void HomeColumnsRefresh(WindowState* state) {
    if (!state->on || state->softHidden || GetForegroundWindow() != state->topLevel) {
        return;
    }
    ULONGLONG now = GetTickCount64();
    for (auto& column : state->columns) {
        if (column->homeKind && column->homeColumn && now - column->homeColumn->loadedAt >= 10000) {
            HomeColumnLoad(state, column.get());
        }
    }
}

// ---- Choosing ----

void HomeColumnDropAfter(WindowState* state, int index) {
    state->building = true;
    RemoveColumnsFrom(state, index + 1);
    state->building = false;
}

// A row was chosen: what it leads to shows in the next column.
void HomeColumnChoose(WindowState* state, int index, int rowIndex) {
    Column* column = state->columns[index].get();
    if (!column->homeColumn || column->homeColumn->rendering || state->building) {
        return;
    }
    if (rowIndex < 0 || rowIndex >= (int)column->homeColumn->rows.size()) {
        return;
    }
    HomeColumnRow row = column->homeColumn->rows[rowIndex];  // A copy: the list may be made again below.
    state->pendingNav.reset();
    state->selectFolder.reset();
    state->selectChild.reset();
    state->selectExtra.clear();
    Column* next = index + 1 < (int)state->columns.size() ? state->columns[index + 1].get() : nullptr;
    if (row.kind == HomeColumnRow::Tag) {
        if (!next || next->homeKind != kHomeColumnTag || next->homeTag != row.text) {
            HomeColumnDropAfter(state, index);
            AddColumn(state, Pidl(ILClone(column->folder.get())), false, false, kHomeColumnTag, row.text);
        }
    } else if (row.kind == HomeColumnRow::Item && row.entry.folder && row.entry.pidl) {
        if (!next || next->homeKind || !ILIsEqual(next->folder.get(), row.entry.pidl.get())) {
            HomeColumnDropAfter(state, index);
            AddColumn(state, Pidl(ILClone(row.entry.pidl.get())));
        }
    } else if (row.kind == HomeColumnRow::Item) {
        HomeColumnDropAfter(state, index);
    }
    SetActiveColumn(state, index);
    if (column->homeKind == kHomeColumnRoot) {
        ScheduleNavigation(state, column->folder.get());  // Explorer's view comes back to Home when it was deeper.
    }
}

// The keyboard goes into the next column, on its first item.
void HomeColumnEnterNext(WindowState* state, int index) {
    if (index + 1 >= (int)state->columns.size()) {
        return;
    }
    Column* next = state->columns[index + 1].get();
    if (next->list.SelectedIndex() < 0) {
        if (next->homeKind && next->homeColumn) {
            for (size_t i = 0; i < next->homeColumn->rows.size(); i++) {
                if (next->homeColumn->rows[i].kind == HomeColumnRow::Item) {
                    next->list.SelectedIndex((int)i);
                    break;
                }
            }
        } else {
            for (size_t i = 0; i < next->rowToEntry.size(); i++) {
                if (next->rowToEntry[i] >= 0) {
                    next->list.SelectedIndex((int)i);
                    break;
                }
            }
        }
    }
    SetActiveColumn(state, index + 1);
    next->list.Focus(mux::FocusState::Keyboard);
    state->focusColumn = next;
    state->focusUntil = GetTickCount64() + 1500;
}

void HomeColumnToggle(WindowState* state, int index, int section) {
    Column* column = state->columns[index].get();
    bool collapse = !HomeSectionCollapsed(kHomeSectionIds[section]);
    HomeSetSectionCollapsed(kHomeSectionIds[section], collapse);
    HomeColumnRender(state, column);
    if (!collapse) {
        HomeColumnLoad(state, column);
    }
}

// Whether an event came from a button inside a row (the menu of a header, the banner's Disable).
bool HomeColumnOnButton(Inspectable const& source) {
    mux::DependencyObject node = source.try_as<mux::DependencyObject>();
    for (int i = 0; node && i < 20; i++) {
        if (node.try_as<muxc::ListViewItem>()) {
            return false;
        }
        if (node.try_as<muxc::Button>()) {
            return true;
        }
        node = mux::Media::VisualTreeHelper::GetParent(node);
    }
    return false;
}

// The row of a list that an event came from, or -1.
int HomeColumnRowAt(muxc::ListView const& list, Inspectable const& source) {
    mux::DependencyObject node = source.try_as<mux::DependencyObject>();
    for (int i = 0; node && i < 20; i++) {
        if (auto item = node.try_as<muxc::ListViewItem>()) {
            return list.IndexFromContainer(item);
        }
        node = mux::Media::VisualTreeHelper::GetParent(node);
    }
    return -1;
}

bool HomeColumnOf(Inspectable const& sender, WindowState** state, muxc::ListView* list, int* index) {
    *state = StateForThisThread(false);
    *list = sender.try_as<muxc::ListView>();
    if (g_unloading || !*state || !(*state)->on || !*list) {
        return false;
    }
    *index = ColumnIndexOfList(*state, *list);
    return *index >= 0 && (*state)->columns[*index]->homeKind && (*state)->columns[*index]->homeColumn;
}

// The row under a height of the list. By place, as the pressed row keeps the pointer until it is let go.
int HomeColumnRowUnder(muxc::ListView const& list, float y) {
    for (uint32_t i = 0; i < list.Items().Size(); i++) {
        auto item = list.ContainerFromIndex((int)i).try_as<mux::FrameworkElement>();
        if (!item) {
            continue;
        }
        float top = item.TransformToVisual(list).TransformPoint(winrt::Windows::Foundation::Point{0, 0}).Y;
        if (y >= top && y < top + item.ActualHeight()) {
            return (int)i;
        }
    }
    return -1;
}

// A section's header dragged with the mouse onto another section's rows moves it there.
void HomeColumnWireDrag(muxc::ListView const& list) {
    AddRouted(list, mux::UIElement::PointerPressedEvent(), winrt::box_value(mux::Input::PointerEventHandler(
        [](Inspectable const& sender, mux::Input::PointerRoutedEventArgs const& args) {
            WindowState* now;
            muxc::ListView from{nullptr};
            int index;
            if (!HomeColumnOf(sender, &now, &from, &index)) {
                return;
            }
            auto home = now->columns[index]->homeColumn;
            auto point = args.GetCurrentPoint(from);
            int row = HomeColumnRowAt(from, args.OriginalSource());
            home->dragging = false;
            home->dragSection = point.Properties().IsLeftButtonPressed() && row >= 0 && row < (int)home->rows.size() &&
                                        home->rows[row].kind == HomeColumnRow::Header
                                    ? home->rows[row].section
                                    : -1;
            home->dragStartY = point.Position().Y;
        })));
    AddRouted(list, mux::UIElement::PointerMovedEvent(), winrt::box_value(mux::Input::PointerEventHandler(
        [](Inspectable const& sender, mux::Input::PointerRoutedEventArgs const& args) {
            WindowState* now;
            muxc::ListView from{nullptr};
            int index;
            if (!HomeColumnOf(sender, &now, &from, &index)) {
                return;
            }
            auto home = now->columns[index]->homeColumn;
            auto point = args.GetCurrentPoint(from);
            if (home->dragSection >= 0 && point.Properties().IsLeftButtonPressed() &&
                std::fabs(point.Position().Y - home->dragStartY) >= 8) {
                home->dragging = true;
            }
        })));
    AddRouted(list, mux::UIElement::PointerReleasedEvent(), winrt::box_value(mux::Input::PointerEventHandler(
        [](Inspectable const& sender, mux::Input::PointerRoutedEventArgs const& args) {
            WindowState* now;
            muxc::ListView from{nullptr};
            int index;
            if (!HomeColumnOf(sender, &now, &from, &index)) {
                return;
            }
            auto home = now->columns[index]->homeColumn;
            int section = home->dragging ? home->dragSection : -1;
            if (home->dragging) {
                home->draggedAt = GetTickCount64();
            }
            home->dragSection = -1;
            home->dragging = false;
            int row = section >= 0 ? HomeColumnRowUnder(from, args.GetCurrentPoint(from).Position().Y) : -1;
            if (section >= 0 && row >= 0 && row < (int)home->rows.size() && home->rows[row].section >= 0) {
                int target = home->rows[row].section;
                HomeQueued([section, target](WindowState* state) { HomeDropSection(state, section, target); });
            }
        })));
}

void HomeColumnAttach(WindowState* state, Column* column) {
    column->homeColumn = std::make_shared<HomeColumn>();
    column->generation = ++state->nextGeneration;
    auto list = column->list;
    Keep(list, list.SelectionChanged(winrt::auto_revoke, [](Inspectable const& sender, muxc::SelectionChangedEventArgs const&) {
        WindowState* now;
        muxc::ListView from{nullptr};
        int index;
        try {
            if (HomeColumnOf(sender, &now, &from, &index)) {
                HomeColumnChoose(now, index, from.SelectedIndex());
            }
        } catch (...) {
            LogHresult(L"choosing in a Home column");
        }
    }));
    Keep(list, list.Tapped(winrt::auto_revoke, [](Inspectable const& sender, mux::Input::TappedRoutedEventArgs const& args) {
        WindowState* now;
        muxc::ListView from{nullptr};
        int index;
        try {
            if (!HomeColumnOf(sender, &now, &from, &index) || HomeColumnOnButton(args.OriginalSource())) {
                return;
            }
            int row = HomeColumnRowAt(from, args.OriginalSource());
            auto home = now->columns[index]->homeColumn;
            if (row < 0 || row >= (int)home->rows.size()) {
                SetActiveColumn(now, index);
                return;
            }
            HomeColumnRow chosen = home->rows[row];
            if (chosen.kind == HomeColumnRow::Header) {
                if (GetTickCount64() - home->draggedAt < 300) {
                    return;  // The end of a drag of this header.
                }
                SetActiveColumn(now, index);
                HomeColumnToggle(now, index, chosen.section);
                return;
            }
            HomeColumnChoose(now, index, row);  // Also a row that was selected already.
            // A recent file, with "single-click to open". A tag's files open on a double click, as in any column.
            if (now->columns[index]->homeKind == kHomeColumnRoot && chosen.kind == HomeColumnRow::Item && !chosen.entry.folder &&
                !HomeDoubleClick()) {
                HomeOpen(now, chosen.entry);
            }
        } catch (...) {
            LogHresult(L"a click in a Home column");
        }
    }));
    Keep(list, list.DoubleTapped(winrt::auto_revoke,
                                 [](Inspectable const& sender, mux::Input::DoubleTappedRoutedEventArgs const& args) {
        WindowState* now;
        muxc::ListView from{nullptr};
        int index;
        try {
            if (!HomeColumnOf(sender, &now, &from, &index)) {
                return;
            }
            args.Handled(true);
            int row = HomeColumnRowAt(from, args.OriginalSource());
            auto home = now->columns[index]->homeColumn;
            if (row < 0 || row >= (int)home->rows.size()) {
                return;
            }
            HomeColumnRow chosen = home->rows[row];
            if (chosen.kind == HomeColumnRow::Item && !chosen.entry.folder &&
                (now->columns[index]->homeKind == kHomeColumnTag || HomeDoubleClick())) {
                HomeOpen(now, chosen.entry);
            }
        } catch (...) {
            LogHresult(L"a double click in a Home column");
        }
    }));
    Keep(list, list.PreviewKeyDown(winrt::auto_revoke,
                                   [](Inspectable const& sender, mux::Input::KeyRoutedEventArgs const& args) {
        using winrt::Windows::System::VirtualKey;
        WindowState* now;
        muxc::ListView from{nullptr};
        int index;
        try {
            if (!HomeColumnOf(sender, &now, &from, &index)) {
                return;
            }
            auto key = args.Key();
            if (key == VirtualKey::Left) {
                args.Handled(true);
                if (index > 0) {
                    SetActiveColumn(now, index - 1);
                    now->columns[index - 1]->list.Focus(mux::FocusState::Keyboard);
                    now->focusColumn = now->columns[index - 1].get();
                    now->focusUntil = GetTickCount64() + 1500;
                }
                return;
            }
            if (key != VirtualKey::Right && key != VirtualKey::Enter) {
                return;
            }
            args.Handled(true);
            int row = from.SelectedIndex();
            auto home = now->columns[index]->homeColumn;
            if (row < 0 || row >= (int)home->rows.size()) {
                return;
            }
            HomeColumnRow chosen = home->rows[row];
            if (chosen.kind == HomeColumnRow::Note || chosen.kind == HomeColumnRow::Banner) {
                return;
            }
            if (chosen.kind == HomeColumnRow::Reveal) {
                if (auto item = from.ContainerFromIndex(row).try_as<mux::FrameworkElement>()) {
                    HomeSectionsMenu(item, winrt::Windows::Foundation::Point{0, (float)item.ActualHeight()});
                }
                return;
            }
            if (chosen.kind == HomeColumnRow::Header) {
                HomeColumnToggle(now, index, chosen.section);
            } else if (chosen.kind == HomeColumnRow::Item && !chosen.entry.folder) {
                if (key == VirtualKey::Enter) {
                    HomeOpen(now, chosen.entry);
                }
            } else {
                HomeColumnChoose(now, index, row);
                HomeColumnEnterNext(now, index);
            }
        } catch (...) {
            LogHresult(L"a key in a Home column");
        }
    }));
    Keep(list, list.RightTapped(winrt::auto_revoke,
                                [](Inspectable const& sender, mux::Input::RightTappedRoutedEventArgs const& args) {
        WindowState* now;
        muxc::ListView from{nullptr};
        int index;
        try {
            if (!HomeColumnOf(sender, &now, &from, &index)) {
                return;
            }
            args.Handled(true);
            SetActiveColumn(now, index);
            int row = HomeColumnRowAt(from, args.OriginalSource());
            auto home = now->columns[index]->homeColumn;
            if (row < 0 || row >= (int)home->rows.size()) {
                if (now->columns[index]->homeKind == kHomeColumnRoot) {
                    HomeSectionsMenu(from, args.GetPosition(from));  // The empty space under the rows.
                }
                return;
            }
            HomeColumnRow chosen = home->rows[row];
            auto item = from.ContainerFromIndex(row).try_as<mux::FrameworkElement>();
            if (!item) {
                return;
            }
            if (chosen.kind == HomeColumnRow::Header) {
                HomeSectionMenu(chosen.section, item);
            } else if (chosen.kind == HomeColumnRow::Tag) {
                HomeTagMenu(now, chosen.text, item, args.GetPosition(item));
            } else if (chosen.kind == HomeColumnRow::Item) {
                HomeItemMenu(now, chosen.entry, chosen.section == kHomeQuickAccess && now->columns[index]->homeKind == kHomeColumnRoot,
                             item, args.GetPosition(item), nullptr);
            }
        } catch (...) {
            LogHresult(L"the menu of a Home column");
        }
    }));
    HomeColumnWireDrag(list);
    HomeColumnRender(state, column);
    HomeColumnLoad(state, column);
}

