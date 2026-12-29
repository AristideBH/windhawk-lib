#endif

// Explorer can start this mod before it has loaded the module the mod hooks.
// In that case, wait for the module and hook it when it arrives.
std::atomic<bool> g_extensionsHooked{false};
// The same for dui70.dll, which comes with the first folder view when the mod starts with Explorer: the labels' paint hook
// is installed when it arrives.
std::atomic<bool> g_labelsWaitDui{false};

using LoadLibraryExW_t = HMODULE(WINAPI*)(LPCWSTR, HANDLE, DWORD);
LoadLibraryExW_t LoadLibraryExW_Original;
HMODULE WINAPI LoadLibraryExW_Hook(LPCWSTR name, HANDLE file, DWORD flags) {
    HMODULE module = LoadLibraryExW_Original(name, file, flags);
    const DWORD dataOnly = LOAD_LIBRARY_AS_DATAFILE |
                           LOAD_LIBRARY_AS_DATAFILE_EXCLUSIVE |
                           LOAD_LIBRARY_AS_IMAGE_RESOURCE;
    if (module && !(flags & dataOnly) && g_labelsWaitDui && !g_unloading && GetModuleHandleW(L"dui70.dll")) {
        if (g_labelsWaitDui.exchange(false)) {
            Wh_Log(L"dui70.dll has loaded, installing the labels' paint hook now");
            if (LabelsInstallPaintHooks()) {
                Wh_ApplyHookOperations();
            }
        }
    }
    if (module && !(flags & dataOnly) && !g_extensionsHooked && !g_unloading) {
        HMODULE extensions = GetModuleHandleW(L"FileExplorerExtensions.dll");
        if (extensions && !g_extensionsHooked.exchange(true)) {
            Wh_Log(L"FileExplorerExtensions.dll has loaded, hooking it now");
            HookExtensions(extensions);
            Wh_ApplyHookOperations();
            if (g_hooked) {
                Wh_Log(L"ready. Open the View menu of a File Explorer window.");
            }
        }
    }
    return module;
}

// What the settings that need a rebuild added up to when they were last read.
unsigned long long g_rebuildSignature = 0;

// Everything a sidebar is made from: when it changes, the sidebars are made again.
auto SidebarSettingsNow() {
    std::wstring colours;  // The tags' menus hold the colour names.
    for (int i = 0; i < 8; i++) {
        colours += LabelsColourName(i) + L'\n';
    }
    return std::make_tuple(g_sidebar.load(), g_sidebarRecentTags.load(), g_sidebarHeaderHover.load(), g_sidebarTagsSort.load(),
                           g_sidebarKeyboard.load(), g_sidebarShortcut.load(), g_sidebarTagCounts.load(), g_sidebarDriveSpace.load(),
                           g_sidebarDriveEject.load(), g_sidebarDrivesCollapsible.load(), g_sidebarDrivesFlat.load(),
                           g_sidebarBackground.load(), g_sidebarRoot.load(), colours);
}

auto HomeSettingsNow() {
    return std::make_tuple(g_homeEnabled.load(), g_homeBackground.load(), g_homeShowQuickAccess.load(), g_homeShowDrives.load(),
                           g_homeShowNetwork.load(), g_homeShowTags.load(), g_homeShowRecent.load(), g_homeDensity.load(),
                           g_homeRecentLimit.load(), g_homeTagPreviewLimit.load());
}

void LoadSettings() {
    auto sidebarBefore = SidebarSettingsNow();
    auto homeBefore = HomeSettingsNow();
    g_enabled = SettingBool(L"enabled");
    g_restore = SettingBool(L"restoreOnOpen");
    g_focusRect = SettingBool(L"focusRect");
    g_doubleClickUp = SettingBool(L"doubleClickUp");
    g_sidebarRoot = SettingBool(L"sidebarRoot");
    g_headerKeyboard = SettingBool(L"headerKeyboard");
    g_keepStale = SettingBool(L"keepStale");
    g_harmonize = SettingBool(L"harmonizeWidths");
    g_foldersFirst = SettingBool(L"foldersFirst");
    g_oddRows = SettingBool(L"oddRows");
    g_previewImages = SettingBool(L"previewImages");
    g_previewMedia = SettingBool(L"previewMedia");
    g_previewMaxMb = SettingInt(L"previewMaxMb");
    g_previewMaxMp = SettingInt(L"previewMaxMp");
    g_paneVolume = Wh_GetIntValue(L"ui.paneVolume", 100);
    g_paneMuted = Wh_GetIntValue(L"ui.paneMuted", 0) != 0;
    g_staleAccent = SettingBool(L"staleAccent");
    g_autoPreview = SettingBool(L"autoPreview");
    g_autoFolderSize = SettingBool(L"autoFolderSize");
    LabelsLoadSettings();
    g_labelsGroup = SettingBool(L"labelsGroup");
    g_rememberSort = SettingBool(L"rememberSort");
    g_rememberWidth = SettingBool(L"rememberWidth");
    g_rememberLayout = SettingBool(L"rememberLayout");
    g_desktopRealOnly = SettingBool(L"desktopRealOnly");
    {
        std::wstring mode = SettingText(L"background");
        g_backgroundMode = mode == L"theme" ? 1 : mode == L"acrylic" ? 2 : mode == L"mica" ? 3 : mode == L"micaAlt" ? 4 : 0;
        auto own = [](std::wstring const& m) { return m == L"explorer" ? 0 : m == L"theme" ? 1 : m == L"acrylic" ? 2 : m == L"mica" ? 3 : m == L"micaAlt" ? 4 : -1; };
        g_sidebarBackground = own(SettingText(L"sidebarBackground"));
        g_paneBackground = own(SettingText(L"paneBackground"));
        g_homeBackground = own(SettingText(L"homeBackground"));
    }
    g_styleVersion++;
    int minWidth = SettingInt(L"minWidth");
    int maxWidth = std::max(SettingInt(L"maxWidth"), minWidth);
    g_minWidth = minWidth;
    g_maxWidth = maxWidth;
    g_follow = true;
    g_maxItems = SettingInt(L"maxItems");
    g_detailsPane = SettingBool(L"detailsPane");
    g_sidebar = SettingBool(L"sidebarOn");
    g_sidebarRecentTags = SettingInt(L"sidebarRecentTags");
    g_sidebarHeaderHover = SettingBool(L"sidebarHeaderHover");
    {
        std::wstring sort = SettingText(L"sidebarTagsSort");
        g_sidebarTagsSort = sort == L"manual" ? 1 : sort == L"name" ? 2 : 0;
    }
    g_columnNotice = SettingBool(L"columnNotice");
    g_sidebarKeyboard = SettingBool(L"sidebarKeyboard");
    g_sidebarShortcut = SettingBool(L"sidebarShortcut");
    g_sidebarTagCounts = SettingBool(L"sidebarTagCounts");
    g_sidebarDriveSpace = SettingBool(L"sidebarDriveSpace");
    g_sidebarDriveEject = SettingBool(L"sidebarDriveEject");
#ifdef EXTRAS_VERBOSE
    {
        // Debug build: a file named sidebar-options-on in %LOCALAPPDATA%\\ExplorerExtras switches the sidebar's optional features on
        // (to try them without the settings page).
        wchar_t local[MAX_PATH];
        DWORD length = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
        if (length && length < MAX_PATH &&
            GetFileAttributesW((std::wstring(local) + L"\\ExplorerExtras\\sidebar-options-on").c_str()) != INVALID_FILE_ATTRIBUTES) {
            g_sidebarKeyboard = g_sidebarTagCounts = g_sidebarDriveSpace = g_sidebarDriveEject = true;
        }
    }
#endif
    g_sidebarDrivesCollapsible = SettingBool(L"sidebarDrivesCollapsible");
    g_sidebarDrivesFlat = SettingBool(L"sidebarDrivesFlat");
    if (SidebarSettingsNow() != sidebarBefore) {
        g_sidebarSettingsVersion++;
    }
    g_homeEnabled = SettingBool(L"homeEnabled");
    g_homeShowQuickAccess = SettingBool(L"homeShowQuickAccess");
    g_homeShowDrives = SettingBool(L"homeShowDrives");
    g_homeShowNetwork = SettingBool(L"homeShowNetwork");
    g_homeShowTags = SettingBool(L"homeShowTags");
    g_homeShowRecent = SettingBool(L"homeShowRecent");
    g_homeDensity = SettingText(L"homeDensity") == L"compact" ? 1 : 0;
    g_homeRecentLimit = std::clamp(SettingInt(L"homeRecentLimit"), 5, 50);
    g_homeTagPreviewLimit = std::clamp(SettingInt(L"homeTagPreviewLimit"), 0, 20);
    if (HomeSettingsNow() != homeBefore) {
        g_homeSettingsVersion++;
    }
    g_previewRedirect = SettingBool(L"previewRedirect");
    g_paneAnim = SettingBool(L"paneAnimation");
    g_panePreview = SettingBool(L"livePreview");
    {
        int height = Wh_GetIntValue(L"ui.paneHeight", 250);
        g_panePreviewHeight = height < 90 ? 90 : height > 520 ? 520 : height;
    }
}

}  // namespace

BOOL Wh_ModInit() {
    g_stopEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    LoadSettings();
    g_rebuildSignature = RebuildSignature();
#if defined(_M_ARM64) || defined(__aarch64__)
    const wchar_t* arch = L"arm64";
#elif defined(_M_X64) || defined(__x86_64__)
    const wchar_t* arch = L"x64";
#else
    const wchar_t* arch = L"x86";
#endif
    Wh_Log(L"explorer-extras v%s start, compiled as %s, pid=%lu, columns=%d width=%d..%d follow=%d",
        WH_MOD_VERSION, arch, GetCurrentProcessId(), g_enabled ? 1 : 0, g_minWidth.load(),
        g_maxWidth.load(), g_follow ? 1 : 0);

#ifdef EXTRAS_VERBOSE
    LabelsSelfTest();
    LabelsDotsSelfTest();
    LabelsCacheSelfTest();
    LabelsPlaceSelfTest();
    LabelsPaneSelfTest();
    LabelsGroupSelfTest();
    LabelsRecentSelfTest();
    TagListSelfTest();
    TagIndexSelfTest();
    SidebarLocationsSelfTest();
    FavoritesSelfTest();
    TagsUiSelfTest();
    TagResultsSelfTest();
    HomeSelfTest();
    StartModThread([]() { ClickTraceRun(); });
    TagIndexStart();  // The debug build runs the index for real (the release build starts it with the sidebar, Task 4).
#endif

    LabelsInstallGroupHook();
    if (!LabelsInstallPaintHooks() && !GetModuleHandleW(L"dui70.dll")) {
        g_labelsWaitDui = true;
    }

    HMODULE module = GetModuleHandleW(L"FileExplorerExtensions.dll");
    if (!module || g_labelsWaitDui) {
        HMODULE kernelBase = GetModuleHandleW(L"kernelbase.dll");
        auto loadLibrary = kernelBase
            ? (decltype(&LoadLibraryExW))GetProcAddress(kernelBase, "LoadLibraryExW")
            : nullptr;
        BOOL waiting = loadLibrary &&
            WindhawkUtils::SetFunctionHook(loadLibrary, LoadLibraryExW_Hook, &LoadLibraryExW_Original);
        Wh_Log(L"waiting for FileExplorerExtensions.dll (%d) or dui70.dll (%d): %d", module ? 0 : 1,
            g_labelsWaitDui ? 1 : 0, waiting ? 1 : 0);
        if (!module) {
            return TRUE;
        }
    }
    g_extensionsHooked = true;
    HookExtensions(module);
    if (g_hooked) {
        Wh_Log(L"ready. Open the View menu of a File Explorer window.");
    } else {
        Wh_Log(L"no hook could be installed. The mod does nothing.");
    }
    return TRUE;
}

void Wh_ModSettingsChanged() {
    LoadSettings();
    LabelsSettingsChanged();  // Show labels on or off, or a colour name changed.
    Wh_Log(L"settings changed: columns=%d details=%d width=%d..%d maxItems=%d",
        g_enabled ? 1 : 0, g_detailsPane ? 1 : 0, g_minWidth.load(), g_maxWidth.load(), g_maxItems.load());
    if (!g_enabled) {
        // Off means gone: the Columns entry and the panel go from every window. The details pane and the labels
        // stay, as does the sidebar: closing the windows' state would take their handlers with it.
        if (g_detailsPane || g_labels || g_sidebar || g_homeEnabled) {
            ColumnsOffEverywhere();
        } else {
            CloseEverything();
        }
    } else if (RebuildSignature() != g_rebuildSignature) {
        RebuildEverywhere();  // Widths, shading, names or limits changed: the columns are fitted and read again.
    }
    g_rebuildSignature = RebuildSignature();
}

void Wh_ModBeforeUninit() {
    g_unloading = true;
    // Every thread of the mod ends first, so no result is queued after the windows are cleaned.
    LabelsRemovePaintHooks();
    LabelsCancelAll();
    TagIndexStop();
    JoinModThreads();
    StopWorker();
    CloseEverything();
    RevokeKeptThreads();
    LabelsReleaseDots();
    LabelsClearCache();
}

void Wh_ModUninit() {
    UnregisterNotifyClass();
    if (g_stopEvent) {
        CloseHandle(g_stopEvent);
        g_stopEvent = nullptr;
    }
    Wh_Log(L"explorer-extras end");
}
