#ifdef EXTRAS_VERBOSE
// Checks of the Home page that need no window: how Home is recognised, the collapsed state kept per user, and which recent
// files are listed. The values it writes are under a name of its own.
void HomeSelfTest() {
    bool ok = true;
    auto check = [&](bool value, const wchar_t* what) {
        if (!value) {
            Wh_Log(L"HOME SELFTEST failed: %s", what);
            ok = false;
        }
    };
    check(HomeIsHomeName(L"::{F874310E-B6B7-47DC-BC84-B9E6B38F5903}"), L"Home's name");
    check(HomeIsHomeName(L"::{f874310e-b6b7-47dc-bc84-b9e6b38f5903}"), L"Home's name in lower case");
    check(!HomeIsHomeName(L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}"), L"This PC is not Home");
    check(!HomeIsHomeName(L"C:\\"), L"a drive is not Home");

    const wchar_t* id = L"selftest";
    HomeSetSectionCollapsed(id, true);
    check(HomeSectionCollapsed(id), L"collapsed is kept");
    HomeSetSectionCollapsed(id, false);
    check(!HomeSectionCollapsed(id), L"expanded is kept");
    check(HomeCollapsedValue(id) != L"home.collapsed.selftest", L"the value is per user");

    std::wstring temp = L"C:\\Users\\a\\AppData\\Local\\Temp\\";
    check(HomeRecentAccepts(L"C:\\Docs\\a.txt", FILE_ATTRIBUTE_ARCHIVE, temp), L"a file is listed");
    check(!HomeRecentAccepts(L"C:\\Docs\\gone.txt", INVALID_FILE_ATTRIBUTES, temp), L"a missing file");
    check(!HomeRecentAccepts(L"C:\\Docs", FILE_ATTRIBUTE_DIRECTORY, temp), L"a folder");
    check(!HomeRecentAccepts(L"c:\\users\\a\\appdata\\local\\temp\\x.tmp", FILE_ATTRIBUTE_NORMAL, temp), L"a temporary file");
    check(!HomeRecentAccepts(L"", FILE_ATTRIBUTE_NORMAL, temp), L"an empty path");
    std::vector<int> plain = {0, 1, 2, 3, 4};
    check(HomeOrderFrom({}) == plain, L"no saved order");
    check(HomeOrderFrom({L"recent", L"drives"}) == std::vector<int>({4, 1, 0, 2, 3}), L"a partial saved order");
    check(HomeOrderFrom({L"tags", L"bogus", L"tags"}) == std::vector<int>({3, 0, 1, 2, 4}), L"unknown and repeated ids");
    check(HomeOrderMoved(plain, 2, 0) == std::vector<int>({2, 0, 1, 3, 4}), L"a section moved up");
    check(HomeOrderMoved(plain, 0, 4) == std::vector<int>({1, 2, 3, 4, 0}), L"a section moved to the end");
    check(HomeOrderMoved(plain, 0, 9) == plain, L"a place that does not exist");
    auto notNetwork = [](int section) { return section != 2; };
    check(HomeOrderStep(plain, 3, -1, notNetwork) == 1, L"a hidden section is stepped over");
    check(HomeOrderStep(plain, 0, -1, notNetwork) == -1, L"nothing above the first");
    check(HomeOrderStep(plain, 4, 1, notNetwork) == -1, L"nothing below the last");
    check(HomeColumnCount(9, 7, false) == 5, L"9 cards in room for 7 make 5 + 4");
    check(HomeColumnCount(8, 7, false) == 4 && HomeColumnCount(15, 7, false) == 5, L"a short last row is balanced");
    check(HomeColumnCount(10, 7, false) == 7 && HomeColumnCount(14, 7, false) == 7, L"a fuller last row is left");
    check(HomeColumnCount(3, 2, true) == 2 && HomeColumnCount(4, 3, true) == 2, L"narrow windows");
    check(HomeColumnCount(2, 7, false) == 7 && HomeColumnCount(2, 7, true) == 2 && HomeColumnCount(1, 7, true) == 2, L"one row");
    check(HomeColumnCount(5, 0, false) == 1 && HomeColumnCount(0, 4, true) == 4, L"no room, no card");
    check(HomeHiddenFrom({}, false) == (1u << kHomeNetwork | 1u << kHomeRecent), L"Network and Recent are hidden at first");
    check(HomeHiddenFrom({}, true) == 0, L"an empty saved list shows everything");
    check(HomeHiddenFrom({L"recent", L"bogus", L"recent"}, true) == (1u << kHomeRecent), L"unknown and repeated hidden ids");
    check(HomeHiddenFrom(HomeHiddenIds(0x1F), true) == 0x1F && HomeHiddenIds(0).empty(), L"the hidden list is read back");
    check(HomeHiddenIds(1u << kHomeDrives) == std::vector<std::wstring>({L"drives"}), L"the hidden list holds ids");
    if (ok) {
        Wh_Log(L"HOME SELFTEST pass");
    }
}
#endif

