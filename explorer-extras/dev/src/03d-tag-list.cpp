// Sidebar: the user's list of tags. A tag here is a name and a palette colour, with whether the sidebar shows it
// and when it was last added to a file. The list is kept in a file of the mod's storage folder, one per user; the
// labels themselves stay in the NTFS streams of the files (03a-labels-store.cpp). A tag is told apart by its name, in any case.
//
// The operations that change a list take the list, so the self-test can run them on a list of its own. The
// functions without "In", "To" or "From" in their name act on the saved list and write it.
//
// The text of the file: a first line "v1", then one line per tag: a colour digit, a tab, 0 or 1 for hidden, a
// tab, the last-use time (a decimal number), a tab, and the name written with the escapes of the label streams.

struct TagDef {
    std::wstring name;
    uint8_t colour = 0;
    bool hidden = false;
    ULONGLONG lastUsed = 0;  // 0: never added through the mod. Otherwise a FILETIME as a number.
};

constexpr size_t kTagListMax = 500;

namespace {

// The SID of the user of this process, or a name made of letters, digits and "_" when it cannot be read.
std::wstring ModUserId() {
    std::wstring id;
    HANDLE token = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        DWORD bytes = 0;
        GetTokenInformation(token, TokenUser, nullptr, 0, &bytes);
        std::vector<BYTE> buffer(bytes);
        wchar_t* text = nullptr;
        if (bytes && GetTokenInformation(token, TokenUser, buffer.data(), bytes, &bytes) &&
            ConvertSidToStringSidW(((TOKEN_USER*)buffer.data())->User.Sid, &text) && text) {
            id = text;
            LocalFree(text);
        }
        CloseHandle(token);
    }
    if (id.empty()) {
        wchar_t name[257];
        DWORD length = GetEnvironmentVariableW(L"USERNAME", name, ARRAYSIZE(name));
        id = length && length < ARRAYSIZE(name) ? name : L"user";
        for (wchar_t& c : id) {
            if (!iswalnum(c)) {
                c = L'_';
            }
        }
    }
    return id;
}

}  // namespace

// The mod's storage folder (Windhawk makes it when it is asked for); empty when there is none.
std::wstring const& ModStorageDir() {
    [[clang::no_destroy]] static const std::wstring dir = [] {
        wchar_t buffer[1024];
        size_t length = Wh_GetModStoragePath(buffer, ARRAYSIZE(buffer));
        return std::wstring(buffer, length);
    }();
    return dir;
}

// The user's SID (see ModUserId), read once.
std::wstring const& ModUser() {
    [[clang::no_destroy]] static const std::wstring user = ModUserId();
    return user;
}

// <storage>\<stem>-<user><extension>: the storage folder is shared by every user of the computer.
std::wstring ModStorageFile(const wchar_t* stem, const wchar_t* extension) {
    std::wstring const& dir = ModStorageDir();
    return dir.empty() ? std::wstring() : dir + L"\\" + stem + L"-" + ModUser() + extension;
}

// The name of a value of this user's: Windhawk's values are shared by every user of the computer. What earlier versions
// wrote under the plain name is still read while this user has no value of their own.
std::wstring ModUserValue(std::wstring const& name) {
    return name + L"." + ModUser();
}

namespace {

// False when there is nothing under the name. A list is <name>.count and <name>.0, <name>.1... (a portable Windhawk keeps
// values in an INI file, which has no room for line breaks), or the single newline-joined value of earlier versions.
bool ModListRead(std::wstring const& name, std::vector<std::wstring>* items) {
    std::vector<wchar_t> buffer(32768);
    int count = Wh_GetIntValue((name + L".count").c_str(), -1);
    if (count >= 0) {
        for (int i = 0; i < std::min(count, 10000); i++) {
            size_t length = Wh_GetStringValue((name + L"." + std::to_wstring(i)).c_str(), buffer.data(), buffer.size());
            if (length && length < buffer.size()) {
                items->emplace_back(buffer.data(), length);
            }
        }
        return true;
    }
    size_t length = Wh_GetStringValue(name.c_str(), buffer.data(), buffer.size());
    if (!length || length >= buffer.size()) {
        return false;
    }
    std::wstring all(buffer.data(), length);
    size_t start = 0;
    while (start <= all.size()) {
        size_t end = all.find(L'\n', start);
        if (end == std::wstring::npos) {
            end = all.size();
        }
        if (end > start) {
            items->push_back(all.substr(start, end - start));
        }
        start = end + 1;
    }
    return true;
}

// The lists already read, by name: the sidebar asks for them again and again.
std::mutex g_modListMutex;
[[clang::no_destroy]] std::map<std::wstring, std::vector<std::wstring>> g_modLists;

}  // namespace

std::vector<std::wstring> ModListLoad(const wchar_t* name) {
    std::lock_guard<std::mutex> lock(g_modListMutex);
    auto found = g_modLists.find(name);
    if (found != g_modLists.end()) {
        return found->second;
    }
    std::vector<std::wstring> items;
    if (!ModListRead(ModUserValue(name), &items)) {
        ModListRead(name, &items);
    }
    g_modLists[name] = items;
    return items;
}

void ModListSave(const wchar_t* name, std::vector<std::wstring> const& items) {
    std::lock_guard<std::mutex> lock(g_modListMutex);
    std::wstring base = ModUserValue(name);
    int before = Wh_GetIntValue((base + L".count").c_str(), 0);
    for (size_t i = 0; i < items.size(); i++) {
        Wh_SetStringValue((base + L"." + std::to_wstring(i)).c_str(), items[i].c_str());
    }
    Wh_SetIntValue((base + L".count").c_str(), (int)items.size());
    for (int i = (int)items.size(); i < std::min(before, 10000); i++) {
        Wh_DeleteValue((base + L"." + std::to_wstring(i)).c_str());
    }
    g_modLists[name] = items;
}

namespace {

std::mutex g_tagListMutex;
std::vector<TagDef> g_tagList;
bool g_tagListLoaded = false;
ULONGLONG g_tagListStamp = 0;  // The write time of the file as it was last read or written; 0: read it.

std::wstring TagTrim(std::wstring const& name) {
    size_t first = name.find_first_not_of(L' ');
    if (first == std::wstring::npos) {
        return L"";
    }
    return name.substr(first, name.find_last_not_of(L' ') - first + 1);
}

bool TagNamesEqual(std::wstring const& a, std::wstring const& b) {
    return CompareStringOrdinal(a.c_str(), (int)a.size(), b.c_str(), (int)b.size(), TRUE) == CSTR_EQUAL;
}

size_t TagFindIn(std::vector<TagDef> const& list, std::wstring const& name) {
    for (size_t i = 0; i < list.size(); i++) {
        if (TagNamesEqual(list[i].name, name)) {
            return i;
        }
    }
    return std::wstring::npos;
}

uint8_t TagColour(int colour) {
    return (uint8_t)std::clamp(colour, 0, 7);
}

}  // namespace

// A name the user can give: not blank, at most kLabelsMaxName characters, no control character (a tab or a line
// break would not survive the list).
bool TagNameValid(std::wstring const& name) {
    std::wstring trimmed = TagTrim(name);
    if (trimmed.empty() || trimmed.size() > kLabelsMaxName) {
        return false;
    }
    for (wchar_t c : trimmed) {
        if (c < 0x20) {
            return false;
        }
    }
    return true;
}

bool TagListAddTo(std::vector<TagDef>& list, std::wstring const& name, int colour) {
    if (!TagNameValid(name) || list.size() >= kTagListMax) {
        return false;
    }
    std::wstring trimmed = TagTrim(name);
    if (TagFindIn(list, trimmed) != std::wstring::npos) {
        return false;
    }
    TagDef tag;
    tag.name = trimmed;
    tag.colour = TagColour(colour);
    list.push_back(tag);
    return true;
}

// A name found on a file. It is added as it is (it may hold what the user could not type), cut to the limit.
bool TagListEnsureIn(std::vector<TagDef>& list, std::wstring const& name, int colour) {
    if (name.empty() || list.size() >= kTagListMax || TagFindIn(list, name) != std::wstring::npos) {
        return false;
    }
    TagDef tag;
    tag.name = LabelsClip(name);
    tag.colour = TagColour(colour);
    list.push_back(tag);
    return true;
}

// A rename keeps the place, the colour and the rest. A name another tag has is refused; the same tag in another
// case is a rename.
bool TagListRenameIn(std::vector<TagDef>& list, std::wstring const& oldName, std::wstring const& newName) {
    size_t index = TagFindIn(list, oldName);
    if (index == std::wstring::npos || !TagNameValid(newName)) {
        return false;
    }
    std::wstring trimmed = TagTrim(newName);
    size_t other = TagFindIn(list, trimmed);
    if (other != std::wstring::npos && other != index) {
        return false;
    }
    list[index].name = trimmed;
    return true;
}

void TagListRecolorIn(std::vector<TagDef>& list, std::wstring const& name, int colour) {
    size_t index = TagFindIn(list, name);
    if (index != std::wstring::npos) {
        list[index].colour = TagColour(colour);
    }
}

void TagListSetHiddenIn(std::vector<TagDef>& list, std::wstring const& name, bool hidden) {
    size_t index = TagFindIn(list, name);
    if (index != std::wstring::npos) {
        list[index].hidden = hidden;
    }
}

bool TagListRemoveFrom(std::vector<TagDef>& list, std::wstring const& name) {
    size_t index = TagFindIn(list, name);
    if (index == std::wstring::npos) {
        return false;
    }
    list.erase(list.begin() + (ptrdiff_t)index);
    return true;
}

void TagListTouchIn(std::vector<TagDef>& list, std::wstring const& name, ULONGLONG now) {
    size_t index = TagFindIn(list, name);
    if (index != std::wstring::npos) {
        list[index].lastUsed = now;
    }
}

// The tags the sidebar shows: not hidden, the most recently used first; those never used come after, by name.
std::vector<TagDef> TagListRecentOf(std::vector<TagDef> const& list, int count) {
    std::vector<TagDef> shown;
    for (auto const& tag : list) {
        if (!tag.hidden) {
            shown.push_back(tag);
        }
    }
    std::stable_sort(shown.begin(), shown.end(), [](TagDef const& a, TagDef const& b) {
        if (a.lastUsed != b.lastUsed) {
            return a.lastUsed > b.lastUsed;
        }
        return CompareStringOrdinal(a.name.c_str(), (int)a.name.size(), b.name.c_str(), (int)b.name.size(), TRUE) ==
               CSTR_LESS_THAN;
    });
    if (count < 0) {
        count = 0;
    }
    if (shown.size() > (size_t)count) {
        shown.resize((size_t)count);
    }
    return shown;
}

// Takes in the tags of the old recent-tags store, given newest first: those the list lacks are added, oldest first, with
// last-use times just under `base` so their order stays; a tag the list has keeps its colour and a later last-use time.
void TagListImportInto(std::vector<TagDef>& list, std::vector<LabelTag> const& newestFirst, ULONGLONG base) {
    for (size_t i = newestFirst.size(); i-- > 0;) {
        LabelTag const& tag = newestFirst[i];
        TagListEnsureIn(list, tag.name, tag.colour);
        size_t index = TagFindIn(list, tag.name);
        ULONGLONG stamp = base > i ? base - i : 1;
        if (index != std::wstring::npos && list[index].lastUsed < stamp) {
            list[index].lastUsed = stamp;
        }
    }
}

// What the "Add a tag" flyout and the label menus take: name and colour.
std::vector<LabelTag> TagListAsLabels(std::vector<TagDef> const& list) {
    std::vector<LabelTag> tags;
    for (auto const& tag : list) {
        tags.push_back(LabelTag{tag.colour, tag.name});
    }
    return tags;
}

std::wstring TagListSerialize(std::vector<TagDef> const& list) {
    std::wstring text = L"v1\n";
    for (auto const& tag : list) {
        text += static_cast<wchar_t>(L'0' + std::min<int>(tag.colour, 7));
        text += L'\t';
        text += tag.hidden ? L'1' : L'0';
        text += L'\t';
        text += std::to_wstring(tag.lastUsed);
        text += L'\t';
        text += LabelsEscape(tag.name);
        text += L'\n';
    }
    return text;
}

// False for text that is not ours (no version line, a newer version, a field that is not what it should be).
bool TagListParse(std::wstring const& text, std::vector<TagDef>* out) {
    out->clear();
    size_t lineEnd = text.find(L'\n');
    if (text.substr(0, lineEnd) != L"v1") {
        return false;
    }
    size_t start = lineEnd == std::wstring::npos ? text.size() : lineEnd + 1;
    while (start < text.size()) {
        size_t end = text.find(L'\n', start);
        if (end == std::wstring::npos) {
            end = text.size();
        }
        std::wstring line = text.substr(start, end - start);
        start = end + 1;
        if (line.empty()) {
            continue;
        }
        size_t a = line.find(L'\t');
        size_t b = a == std::wstring::npos ? a : line.find(L'\t', a + 1);
        size_t c = b == std::wstring::npos ? b : line.find(L'\t', b + 1);
        if (a != 1 || c == std::wstring::npos || b != 3 || line[0] < L'0' || line[0] > L'7' ||
            (line[2] != L'0' && line[2] != L'1') || c <= b + 1) {
            return false;
        }
        TagDef tag;
        tag.colour = (uint8_t)(line[0] - L'0');
        tag.hidden = line[2] == L'1';
        for (size_t i = b + 1; i < c; i++) {
            if (line[i] < L'0' || line[i] > L'9') {
                return false;
            }
        }
        tag.lastUsed = wcstoull(line.substr(b + 1, c - b - 1).c_str(), nullptr, 10);
        if (!LabelsUnescape(std::wstring_view(line).substr(c + 1), &tag.name) || tag.name.empty()) {
            return false;
        }
        out->push_back(tag);
    }
    return true;
}

namespace {

bool g_tagListWritable = false;  // False when the file is there but could not be read: do not write over it.

// The write time of a file; 0 when it cannot be read.
ULONGLONG TagListFileStamp(std::wstring const& path) {
    WIN32_FILE_ATTRIBUTE_DATA info;
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &info)) {
        return 0;
    }
    return ((ULONGLONG)info.ftLastWriteTime.dwHighDateTime << 32) | info.ftLastWriteTime.dwLowDateTime;
}

// Writes the list to a file of its own, then puts it in the place of the saved one. The temporary file carries the process
// id: several Explorer processes may save at the same moment.
bool TagListSaveLocked() {
    std::wstring path = ModStorageFile(L"taglist", L".txt");
    if (path.empty() || !g_tagListWritable) {
        return false;
    }
    std::wstring text = TagListSerialize(g_tagList);
    int bytes = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0, nullptr, nullptr);
    std::string utf8((size_t)bytes, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), utf8.data(), bytes, nullptr, nullptr);
    std::wstring temp = path + L"." + std::to_wstring(GetCurrentProcessId()) + L".tmp";
    HANDLE file = CreateFileW(temp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return false;
    }
    DWORD written = 0;
    bool ok = WriteFile(file, utf8.data(), (DWORD)utf8.size(), &written, nullptr) && written == utf8.size();
    CloseHandle(file);
    ULONGLONG stamp = TagListFileStamp(temp);  // Before the move: after it, another process may already have written.
    for (int attempt = 0; ok && attempt < 5; attempt++) {
        if (MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            g_tagListStamp = stamp;
            return true;
        }
        Sleep(5);  // Another process is reading the file.
    }
    DeleteFileW(temp.c_str());
    g_tagListStamp = 0;  // The list held is not what the file has: read it again.
    return false;
}

// False when the file could not be read; `missing` says it is not there.
bool TagListReadFile(std::wstring const& path, std::wstring* text, bool* missing) {
    *missing = false;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        DWORD error = GetLastError();
        *missing = error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
        return false;
    }
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(file, &size) && size.QuadPart >= 0 && size.QuadPart < (1 << 20);
    std::string raw(ok ? (size_t)size.QuadPart : 0, '\0');
    DWORD read = 0;
    ok = ok && (raw.empty() || (ReadFile(file, raw.data(), (DWORD)raw.size(), &read, nullptr) && read == raw.size()));
    CloseHandle(file);
    if (!ok) {
        return false;
    }
    int wide = raw.empty() ? 0 : MultiByteToWideChar(CP_UTF8, 0, raw.data(), (int)raw.size(), nullptr, 0);
    text->assign((size_t)wide, L'\0');
    if (wide) {
        MultiByteToWideChar(CP_UTF8, 0, raw.data(), (int)raw.size(), text->data(), wide);
    }
    return true;
}

ULONGLONG TagListNow() {
    FILETIME time;
    GetSystemTimeAsFileTime(&time);
    ULARGE_INTEGER value;
    value.LowPart = time.dwLowDateTime;
    value.HighPart = time.dwHighDateTime;
    return value.QuadPart;
}

// The file is read again whenever its write time changed: several Explorer processes load the mod, each one writes the whole list,
// and a copy
// that was read once would write over what another process changed since (and its sidebar would never show a new tag).
void TagListLoadLocked() {
    g_tagListWritable = false;
    std::wstring path = ModStorageFile(L"taglist", L".txt");
    std::wstring text;
    bool missing = false;
    std::vector<TagDef> loaded;
    ULONGLONG stamp = path.empty() ? 0 : TagListFileStamp(path);
    if (g_tagListLoaded && stamp && stamp == g_tagListStamp) {
        g_tagListWritable = true;
        return;
    }
    if (!path.empty() && TagListReadFile(path, &text, &missing)) {
        g_tagListWritable = true;
        if (TagListParse(text, &loaded)) {
            g_tagList = std::move(loaded);
            g_tagListStamp = stamp;
        }
    } else if (missing) {
        // The list of earlier versions was a Windhawk value: it moves to the file, then the value goes.
        g_tagListWritable = true;
        std::vector<wchar_t> buffer(60000);
        size_t length = Wh_GetStringValue(L"tagList", buffer.data(), buffer.size());
        if (length && length < buffer.size() && TagListParse(std::wstring(buffer.data(), length), &loaded)) {
            g_tagList = std::move(loaded);
            if (TagListSaveLocked()) {
                Wh_DeleteValue(L"tagList");
            }
        }
    }
    if (g_tagListLoaded) {
        return;
    }
    g_tagListLoaded = true;
#ifdef EXTRAS_VERBOSE
    // Debug build only: a file named reset-taglist in %LOCALAPPDATA%\ExplorerExtras empties the list (after saving a copy of it as
    // taglist.backup.txt there), for a list that the self-tests of a test build filled with their own names.
    {
        wchar_t local[MAX_PATH];
        DWORD localLength = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
        if (localLength && localLength < MAX_PATH) {
            std::wstring flag = std::wstring(local) + L"\\ExplorerExtras\\reset-taglist";
            if (GetFileAttributesW(flag.c_str()) != INVALID_FILE_ATTRIBUTES && DeleteFileW(flag.c_str())) {
                std::wstring text = TagListSerialize(g_tagList);
                int bytes = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0, nullptr, nullptr);
                std::string utf8((size_t)bytes, '\0');
                WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), utf8.data(), bytes, nullptr, nullptr);
                HANDLE backup = CreateFileW((std::wstring(local) + L"\\ExplorerExtras\\taglist.backup.txt").c_str(), GENERIC_WRITE, 0,
                                            nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
                if (backup != INVALID_HANDLE_VALUE) {
                    DWORD written = 0;
                    WriteFile(backup, utf8.data(), (DWORD)utf8.size(), &written, nullptr);
                    CloseHandle(backup);
                }
                g_tagList.clear();
                TagListSaveLocked();
                Wh_Log(L"TAGS the tag list was reset (copy in taglist.backup.txt)");
            }
        }
    }
#endif
    // Once: the recent tags the first builds stored on their own become part of the list.
    if (g_tagListWritable && Wh_GetIntValue(L"tagList.legacyImported", 0) == 0) {
        TagListImportInto(g_tagList, LabelsRecentLegacyTake(), TagListNow());
        TagListSaveLocked();
        Wh_SetIntValue(L"tagList.legacyImported", 1);
    }
}

}  // namespace

std::vector<TagDef> TagListSnapshot() {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    return g_tagList;
}

bool TagListAdd(std::wstring const& name, int colour) {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    bool changed = TagListAddTo(g_tagList, name, colour);
    if (changed) {
        TagListSaveLocked();
    }
    return changed;
}

bool TagListRename(std::wstring const& oldName, std::wstring const& newName) {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    bool changed = TagListRenameIn(g_tagList, oldName, newName);
    if (changed) {
        TagListSaveLocked();
    }
    return changed;
}

void TagListRecolor(std::wstring const& name, int colour) {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    TagListRecolorIn(g_tagList, name, colour);
    TagListSaveLocked();
}

void TagListSetHidden(std::wstring const& name, bool hidden) {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    TagListSetHiddenIn(g_tagList, name, hidden);
    TagListSaveLocked();
}

void TagListRemove(std::wstring const& name) {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    if (TagListRemoveFrom(g_tagList, name)) {
        TagListSaveLocked();
    }
}

void TagListTouch(std::wstring const& name) {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    TagListTouchIn(g_tagList, name, TagListNow());
    TagListSaveLocked();
}

// A name the index found on a file: added when the list does not have it.
bool TagListEnsure(std::wstring const& name, int colour) {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    bool changed = TagListEnsureIn(g_tagList, name, colour);
    if (changed) {
        TagListSaveLocked();
    }
    return changed;
}

// The names the index found, with their colours: one load, and one save only when one of them was new.
void TagListEnsureBatch(std::map<std::wstring, int> const& names) {
    if (names.empty()) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    bool changed = false;
    for (auto const& [name, colour] : names) {
        changed = TagListEnsureIn(g_tagList, name, colour) || changed;
    }
    if (changed) {
        TagListSaveLocked();
    }
}

std::vector<TagDef> TagListRecent(int count) {
    std::lock_guard<std::mutex> lock(g_tagListMutex);
    TagListLoadLocked();
    return TagListRecentOf(g_tagList, count);
}

// The labels' own entry points (they used to keep a store of their own, 03c-labels-recent.cpp): the tags offered again in the
// "Add a tag" flyout, and a named tag that was just used, added to the list when it is new and marked as the latest.
std::vector<LabelTag> LabelsRecentGet() {
    return TagListAsLabels(TagListRecent((int)kLabelsRecentMax));
}

void LabelsRecentRemember(LabelTag const& tag) {
    if (tag.name.empty()) {
        return;
    }
    TagListEnsure(tag.name, tag.colour);
    TagListTouch(tag.name);
}
