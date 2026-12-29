// The Home page of the mod (SPEC-home.md): an island over Explorer's file area while the active tab is on Home. Explorer's own
// folder is never changed: the mod does not navigate to Home, it only covers it when the window is already there (so "Open File
// Explorer to" and folder launches keep working). The widgets are in 10k1.

constexpr int kHomeSections = 5;
const wchar_t* const kHomeSectionIds[kHomeSections] = {L"quickaccess", L"drives", L"network", L"tags", L"recent"};
enum HomeSectionIndex { kHomeQuickAccess, kHomeDrives, kHomeNetwork, kHomeTags, kHomeRecent };

struct HomeData;  // 10k1: what a section shows, read on a thread of the mod.
struct HomeEntry;

// What a drag can be let go on (10k2).
struct HomeZone {
    enum Kind { Pin, Folder, Tag };
    winrt::weak_ref<mux::FrameworkElement> element;
    Kind kind = Folder;
    std::shared_ptr<ITEMIDLIST> pidl;
    std::wstring tag;
};

struct HomeSection {
    muxc::StackPanel block{nullptr};
    muxc::StackPanel body{nullptr};
    muxc::Grid top{nullptr};  // The header row, as wide as the cards.
    muxc::FontIcon chevron{nullptr};
    muxc::VariableSizedWrapGrid wrap{nullptr};  // The cards, when the section has them.
    double cardWidth = 0;  // The narrowest a card may be.
    int cards = 0;
    bool share = false;  // Fewer cards than would fit: they share the row (not the Quick access ones).
    std::vector<HomeZone> zones;
    std::wstring signature;  // What the body was last made from.
    bool loading = false;
    ULONGLONG loadedAt = 0;
};

struct HomePanel {
    mud::DispatcherQueueTimer timer{nullptr};
    winrt::event_token token{};
    int tickMs = 60;
    unsigned ticks = 0;
    unsigned settingsVersion = 0;
    unsigned generation = 0;  // Of the island: results read for an earlier one are dropped.
    mux::Hosting::DesktopWindowXamlSource source{nullptr};
    winrt::Microsoft::UI::Content::DesktopChildSiteBridge bridge{nullptr};
    muxc::Grid root{nullptr};
    HomeSection sections[kHomeSections];
    RECT rect{};
    bool shown = false;
    int failures = 0;
    int bgMode = -1;
    bool bgDark = false;
    bool bgFallback = false;
    HWND bgFailedList = nullptr;
    Pidl lastFolder;  // The folder last looked at, so its name is asked only when it changes.
    bool onHome = false;
    winrt::weak_ref<muxc::Button> selected;
    std::wstring selectedKey;
    ULONGLONG clickedAt = 0;
    muxc::StackPanel stack{nullptr};  // Holds the sections, in the user's order.
    muxc::Button reveal{nullptr};  // Shows when every section is hidden.
    std::wstring orderShown;
    ULONGLONG reloadAt = 0;  // Read again then: a command changed something.
    IDropTarget* drop = nullptr;
    HWND dropWindow = nullptr;
    int dragSection = -1;  // The header the mouse is pressed on.
    double dragStartY = 0;
    bool dragging = false;
    int dragTarget = -1;
    ULONGLONG draggedAt = 0;  // The click of the release that ended a drag is not a click.
};

unsigned g_homeGenerations = 0;
std::mutex g_homeGenerationMutex;

void HomeBuildSections(WindowState* state, HomePanel* panel);  // 10k1.
void HomeRefresh(WindowState* state, HomePanel* panel, bool all);
void HomeApplyOrder(HomePanel* panel);
void HomeRegisterDrop(HomePanel* panel);  // 10k2.
void HomeRevokeDrop(HomePanel* panel);
void HomeRefreshSoon(WindowState* state);  // 10k5.
void HomeShowSection(WindowState* state, int section, bool show);
void HomeSectionsMenu(mux::FrameworkElement const& anchor, winrt::Windows::Foundation::Point at);
void HomeDropSection(WindowState* state, int section, int target);
void HomeSectionMenu(int section, mux::FrameworkElement const& anchor);
void HomeTagMenu(WindowState* state, std::wstring const& name, mux::FrameworkElement const& anchor,
                 winrt::Windows::Foundation::Point at);
void HomeItemMenu(WindowState* state, HomeEntry const& entry, bool pinned, mux::FrameworkElement const& anchor,
                  winrt::Windows::Foundation::Point at, HWND host);

// Explorer's Home, under the two names the shell knows it by.
bool HomeIsHomeName(const wchar_t* parsing) {
    return parsing && (_wcsicmp(parsing, L"::{F874310E-B6B7-47DC-BC84-B9E6B38F5903}") == 0 ||
                       _wcsicmp(parsing, L"::{679F85CB-0220-4080-B29B-5540CC05AAB6}") == 0);
}

bool HomeIsHomeFolder(PCIDLIST_ABSOLUTE folder) {
    PWSTR parsing = nullptr;
    if (!folder || FAILED(SHGetNameFromIDList(folder, SIGDN_DESKTOPABSOLUTEPARSING, &parsing)) || !parsing) {
        return false;
    }
    bool home = HomeIsHomeName(parsing);
    CoTaskMemFree(parsing);
    return home;
}

bool HomeTabOnHome(WindowState* state) {
    IShellBrowser* browser = BrowserOf(state->topLevel);
    Pidl folder = browser ? CurrentFolder(browser) : Pidl();
    return folder && HomeIsHomeFolder(folder.get());
}

bool HomeCovering(WindowState* state) {
    return state && state->home && state->home->shown;
}

// Whether the Home page is to be over the file area right now.
bool HomeWanted(WindowState* state, HomePanel* panel) {
    if (!g_homeEnabled || IsIconic(state->topLevel)) {
        return false;
    }
    if (state->on && state->bridge && IsWindowVisible((HWND)state->bridge.WindowId().Value)) {
        return false;  // Columns is over the file area.
    }
    if (state->tagView && state->tagView->active && !state->tagView->tabHidden) {
        return false;
    }
    IShellBrowser* browser = BrowserOf(state->topLevel);
    Pidl folder = browser ? CurrentFolder(browser) : Pidl();
    if (!folder) {
        return false;
    }
    if (!panel->lastFolder || !ILIsEqual(folder.get(), panel->lastFolder.get())) {
        panel->onHome = HomeIsHomeFolder(folder.get());
        panel->lastFolder = std::move(folder);
    }
    return panel->onHome;
}

// Explorer's file area in the window's client coordinates, widened over its details pane, which is not shown on Home.
bool HomeViewRect(WindowState* state, RECT* rect) {
    HWND view = FindVisibleChild(state->topLevel, L"SHELLDLL_DefView");
    if (!view) {
        view = FindVisibleChild(state->topLevel, L"FileExplorer_FolderViewIsland");
    }
    if (view) {
        if (!GetWindowRect(view, rect)) {
            return false;
        }
    } else {
        // No view window of either class: the tab, right of the navigation pane.
        HWND tab = FindVisibleChild(state->topLevel, L"ShellTabWindowClass");
        if (!tab || !GetWindowRect(tab, rect)) {
            return false;
        }
        HWND tree = nullptr;
        EnumChildWindows(state->topLevel, SidebarFindPaneProc, (LPARAM)&tree);
        RECT pane;
        if (tree && GetWindowRect(tree, &pane) && pane.right > rect->left && pane.right < rect->right) {
            rect->left = pane.right;
        }
    }
    HWND details = FindVisibleChild(state->topLevel, L"DetailsPaneHwndHostClass");
    RECT side;
    UINT dpi = GetDpiForWindow(state->topLevel);
    LONG gap = MulDiv(24, dpi ? (int)dpi : 96, 96);
    if (details && GetWindowRect(details, &side) && side.right > rect->right && side.left - rect->right <= gap &&
        side.top < rect->bottom && side.bottom > rect->top) {
        rect->right = side.right;
    }
    MapWindowPoints(nullptr, state->topLevel, (POINT*)rect, 2);
    return rect->right > rect->left && rect->bottom > rect->top;
}

void HomeBuildIsland(WindowState* state, HomePanel* panel) {
    auto root = LoadXaml(std::wstring(L"<Grid ") + kXamlNs + L" Background='{ThemeResource SolidBackgroundFillColorBaseBrush}'/>")
                    .as<muxc::Grid>();
    mux::Automation::AutomationProperties::SetAutomationId(root, L"ExplorerExtrasHome");
    panel->root = root;
    {
        std::lock_guard<std::mutex> lock(g_homeGenerationMutex);
        panel->generation = ++g_homeGenerations;
    }
    HomeBuildSections(state, panel);
    mux::Hosting::DesktopWindowXamlSource source;
    source.Initialize(winrt::Microsoft::UI::WindowId{(uint64_t)state->topLevel});
    source.Content(root);
    panel->source = source;
    panel->bridge = source.SiteBridge();
    panel->bgMode = -1;
    IslandBackgroundTick(source, root, IslandBackgroundMode(g_homeBackground), state->topLevel, &panel->bgMode, &panel->bgDark,
                         &panel->bgFallback, &panel->bgFailedList);
    HomeRegisterDrop(panel);
}

void HomeDestroyIsland(HomePanel* panel) {
    try {
        HomeRevokeDrop(panel);
        panel->shown = false;
        panel->rect = RECT{};
        panel->stack = nullptr;
        panel->reveal = nullptr;
        panel->orderShown.clear();
        panel->dragSection = -1;
        panel->dragging = false;
        for (auto& section : panel->sections) {
            section = HomeSection{};
        }
        panel->selected = {};
        panel->selectedKey.clear();
        if (panel->bridge) {
            panel->bridge.Hide();
        }
        if (panel->source) {
            panel->source.Content(nullptr);
            panel->source.Close();
        }
        panel->bridge = nullptr;
        panel->source = nullptr;
        panel->root = nullptr;
    } catch (...) {
        LogHresult(L"releasing the Home page");
    }
}

void HomeHide(HomePanel* panel) {
    if (panel->shown && panel->bridge) {
        panel->bridge.Hide();
    }
    panel->shown = false;
}

void HomeTick() {
    if (g_unloading) {
        return;
    }
    WindowState* state = StateForThisThread(false);
    if (!state || !state->home || !state->topLevel || !IsWindow(state->topLevel)) {
        return;
    }
    HomePanel* panel = state->home;
    try {
        panel->ticks++;
        // With no sidebar, nobody else keeps the tag list that "See all" opened.
        if (!state->sidebar && state->tagView) {
            if (!g_labels) {
                TagViewLeave(state);
            }
            TagViewTick(state);
        }
        if (panel->settingsVersion != g_homeSettingsVersion) {
            panel->settingsVersion = g_homeSettingsVersion;
            panel->failures = 0;
            HomeDestroyIsland(panel);  // Made again below.
            // A first column on Home is made again, as the mod's list or as the shell's.
            if (state->on && !state->softHidden && !state->columns.empty() && HomeIsHomeFolder(state->columns[0]->folder.get())) {
                state->building = true;
                RemoveColumnsFrom(state, 0);
                state->building = false;
                RebuildFromExplorer(state);
                SetActiveColumn(state, 0);
            }
        }
        if (g_homeEnabled) {
            HomeColumnsRefresh(state);
        }
        if (!g_homeEnabled) {
            if (panel->source) {
                HomeDestroyIsland(panel);
            }
            RetimeTick(panel->timer, &panel->tickMs, 500);
            return;
        }
        RetimeTick(panel->timer, &panel->tickMs, TickIntervalMs(state->topLevel, false));
        if (!HomeWanted(state, panel)) {
            HomeHide(panel);
            return;
        }
        RECT r{};
        if (!HomeViewRect(state, &r)) {
            HomeHide(panel);
            return;
        }
        if (!panel->source) {
            if (panel->failures >= 3) {
                return;
            }
            panel->failures++;  // Stays counted if it throws.
            HomeBuildIsland(state, panel);
            panel->failures = 0;
        }
        bool appearing = !panel->shown;
        HWND window = (HWND)panel->bridge.WindowId().Value;
        if (appearing || memcmp(&r, &panel->rect, sizeof(r)) != 0) {
            panel->bridge.MoveAndResize(winrt::Windows::Graphics::RectInt32{r.left, r.top, r.right - r.left, r.bottom - r.top});
            panel->bridge.Show();
            SetWindowPos(window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
            panel->rect = r;
            panel->shown = true;
        } else if (window && GetWindow(window, GW_HWNDPREV)) {
            SetWindowPos(window, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);  // A tab made later covers it.
        }
        if (g_labels) {
            TagIndexStart();  // Does nothing once started.
        }
        if (appearing || panel->ticks % 20 == 0) {
            IslandBackgroundTick(panel->source, panel->root, IslandBackgroundMode(g_homeBackground), state->topLevel,
                                 &panel->bgMode, &panel->bgDark, &panel->bgFallback, &panel->bgFailedList);
        }
        HomeRefresh(state, panel, appearing);
    } catch (...) {
        static int logged = 0;
        if (logged++ < 5) {
            LogHresult(L"the Home page's tick");
        }
    }
}

void StartHome(WindowState* state) {
    if (state->home || !state->queue) {
        return;
    }
    try {
        auto* panel = new HomePanel();
        panel->settingsVersion = g_homeSettingsVersion;
        state->home = panel;
        auto timer = state->queue.CreateTimer();
        timer.Interval(std::chrono::milliseconds(60));
        panel->token = timer.Tick([](mud::DispatcherQueueTimer const&, Inspectable const&) { HomeTick(); });
        timer.Start();
        panel->timer = timer;
    } catch (...) {
        LogHresult(L"StartHome");
    }
}

// The mod unloads or the window goes: everything is released, on the window's thread.
void ReleaseHome(WindowState* state) {
    HomePanel* panel = state->home;
    if (!panel) {
        return;
    }
    state->home = nullptr;
    if (!state->sidebar) {
        ReleaseTagView(state);
    }
    try {
        if (panel->timer) {
            panel->timer.Stop();
            panel->timer.Tick(panel->token);
        }
        panel->timer = nullptr;
    } catch (...) {
        LogHresult(L"stopping the Home page's timer");
    }
    HomeDestroyIsland(panel);
    delete panel;
}

// The window closed: the objects are let go, never released (they belong to a window that is gone).
void AbandonHome(WindowState* state) {
    HomePanel* panel = state->home;
    if (!panel) {
        return;
    }
    state->home = nullptr;
    if (!state->sidebar) {
        AbandonTagView(state);
    }
    try {
        if (panel->timer) {
            panel->timer.Stop();
            panel->timer.Tick(panel->token);
        }
    } catch (...) {
    }
    (void)winrt::detach_abi(panel->timer);
    (void)winrt::detach_abi(panel->source);
    (void)winrt::detach_abi(panel->bridge);
    (void)winrt::detach_abi(panel->root);
    (void)winrt::detach_abi(panel->stack);
    (void)winrt::detach_abi(panel->reveal);
    for (auto& section : panel->sections) {
        (void)winrt::detach_abi(section.block);
        (void)winrt::detach_abi(section.body);
        (void)winrt::detach_abi(section.chevron);
        (void)winrt::detach_abi(section.top);
        (void)winrt::detach_abi(section.wrap);
    }
    // The panel itself is leaked on purpose, like the sidebar's.
}

