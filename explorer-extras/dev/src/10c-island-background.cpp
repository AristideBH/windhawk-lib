// The background of the mod's islands other than the Columns panel: the sidebar and the details pane. Each has its own
// setting, which by default follows the Columns panel's (g_backgroundMode): 0 Explorer's list colour, 1 the theme colour,
// 2 acrylic, 3 Mica, 4 Mica Alt. Acrylic and Mica are the island's system backdrop, which samples what is behind the window and not
// Explorer's own controls under the island, so the island follows a translucent Explorer (issue 5).

// The mode an island uses: its own setting, or the Columns panel's when it is "same" (-1).
int IslandBackgroundMode(int own) {
    return own < 0 ? g_backgroundMode.load() : own;
}

// Sets the backdrop of `source` and the background of `grid` for `mode`.
void IslandBackgroundApply(mux::Hosting::DesktopWindowXamlSource const& source, muxc::Panel const& grid, int mode,
                           HWND topLevel, bool dark) {
    SetPanelBackdrop(source, mode);
    if (mode >= 2) {
        grid.Background(Brush(0, 0, 0, 0));
        return;
    }
    if (mode == 0) {
        HWND fileList = topLevel ? FindVisibleChild(topLevel, L"SHELLDLL_DefView") : nullptr;
        COLORREF sampled = fileList ? SampleListBackground(fileList) : CLR_INVALID;
        if (sampled != CLR_INVALID) {
            grid.Background(Brush(255, GetRValue(sampled), GetGValue(sampled), GetBValue(sampled)));
            return;
        }
    }
    grid.Background(LoadXaml(std::wstring(L"<Grid ") + kXamlNs + L" Background='{ThemeResource SolidBackgroundFillColorBaseBrush}'/>")
                        .as<muxc::Grid>()
                        .Background());
}

// On an island's tick: applies the background again when its mode or the theme changed since it was last set.
void IslandBackgroundTick(mux::Hosting::DesktopWindowXamlSource const& source, muxc::Panel const& grid, int mode, HWND topLevel,
                          int* shownMode, bool* shownDark) {
    if (!source || !grid) {
        return;
    }
    bool dark = IsDarkMode();
    if (*shownMode == mode && (*shownDark == dark || mode >= 2)) {
        return;
    }
    *shownMode = mode;
    *shownDark = dark;
    try {
        IslandBackgroundApply(source, grid, mode, topLevel, dark);
    } catch (...) {
        LogHresult(L"island background");
    }
}
