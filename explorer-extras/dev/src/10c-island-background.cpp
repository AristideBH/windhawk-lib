// The background of the mod's islands other than the Columns panel: the sidebar and the details pane. Each has its own
// setting, which by default follows the Columns panel's (g_backgroundMode): 0 Explorer's list colour, 1 the theme colour,
// 2 acrylic, 3 Mica, 4 Mica Alt. Acrylic and Mica are the island's system backdrop, which samples what is behind the window and not
// Explorer's own controls under the island, so the island follows a translucent Explorer (issue 5).

// The mode an island uses: its own setting, or the Columns panel's when it is "same" (-1).
int IslandBackgroundMode(int own) {
    return own < 0 ? g_backgroundMode.load() : own;
}

// Sets the backdrop of `source` and the background of `grid` for `mode`. False when Explorer's list colour was wanted and could not
// be sampled from `fileList`: the background is then the theme's. With `fallbackShown` that theme background is already there and is
// not loaded again.
bool IslandBackgroundApply(mux::Hosting::DesktopWindowXamlSource const& source, muxc::Panel const& grid, int mode,
                           HWND fileList, bool fallbackShown) {
    SetPanelBackdrop(source, mode);
    if (mode >= 2) {
        grid.Background(Brush(0, 0, 0, 0));
        return true;
    }
    if (mode == 0) {
        COLORREF sampled = fileList ? SampleListBackground(fileList) : CLR_INVALID;
        if (sampled != CLR_INVALID) {
            grid.Background(Brush(255, GetRValue(sampled), GetGValue(sampled), GetBValue(sampled)));
            return true;
        }
        if (fallbackShown) {
            return false;
        }
    }
    grid.Background(LoadXaml(std::wstring(L"<Grid ") + kXamlNs + L" Background='{ThemeResource SolidBackgroundFillColorBaseBrush}'/>")
                        .as<muxc::Grid>()
                        .Background());
    return mode != 0;
}

// On an island's tick: applies the background again when its mode or the theme changed since it was last set. While the theme
// fallback stands in for Explorer's list colour (`fallback`), sampling is tried again only when a list other than `failedList`
// becomes visible.
void IslandBackgroundTick(mux::Hosting::DesktopWindowXamlSource const& source, muxc::Panel const& grid, int mode, HWND topLevel,
                          int* shownMode, bool* shownDark, bool* fallback, HWND* failedList) {
    if (!source || !grid) {
        return;
    }
    bool dark = IsDarkMode();
    bool same = *shownMode == mode && (*shownDark == dark || mode >= 2);
    if (same && !*fallback) {
        return;
    }
    HWND fileList = mode == 0 && topLevel ? FindVisibleChild(topLevel, L"SHELLDLL_DefView") : nullptr;
    if (same && (!fileList || fileList == *failedList)) {
        *failedList = fileList;  // Once no list is visible, the next one to show is tried.
        return;
    }
    try {
        // Recorded only once it is applied: a failed apply is tried again on the next tick.
        bool sampled = IslandBackgroundApply(source, grid, mode, fileList, same);
        *shownMode = mode;
        *shownDark = dark;
        *fallback = !sampled;
        *failedList = sampled ? nullptr : fileList;
    } catch (...) {
        LogHresult(L"island background");
    }
}
