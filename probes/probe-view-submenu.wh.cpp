// ==WindhawkMod==
// @id              probe-view-submenu
// @name            Probe: Columns in the empty-space View submenu
// @description     Diagnostic only. Adds a test "Columns (probe)" entry to the View submenu of File Explorer's right-click menu, modern and classic, and logs what both menus hold.
// @version         0.4
// @author          AristideBH
// @github          https://github.com/AristideBH
// @include         explorer.exe
// @compilerOptions -lole32 -loleaut32 -lruntimeobject -lshlwapi
// @license         MIT
// ==/WindhawkMod==

// ==WindhawkModReadme==
/*
# Probe: Columns in the View submenu

Right-click the empty space of a folder, open View, and look for "Columns (probe)". Then click "Show more options"
(or press Shift+F10) and do the same in the classic menu. Click the test entry in each. The log is
`%LOCALAPPDATA%\ProbeLabel\view-submenu.log`.

Modern menu: hooks `MenuFlyoutControl::CreateMenuHelper` (submenus) and `AppendMenuItem` (top-level commands) in
`FileExplorerExtensions.dll`. Classic menu: hooks `TrackPopupMenuEx` and `TrackPopupMenu` in user32.
*/
// ==/WindhawkModReadme==

#include <windhawk_utils.h>
#include <windows.h>

#undef GetCurrentTime

#include <winrt/Microsoft.UI.Xaml.Controls.Primitives.h>
#include <winrt/Microsoft.UI.Xaml.Controls.h>
#include <winrt/Microsoft.UI.Xaml.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>

#include <cstdarg>
#include <mutex>
#include <set>
#include <string>

namespace mux = winrt::Microsoft::UI::Xaml;
namespace muxc = winrt::Microsoft::UI::Xaml::Controls;

namespace {

constexpr UINT kProbeId = 0xEE01;
wchar_t g_path[MAX_PATH] = L"";
std::mutex g_mutex;
std::set<void*> g_seenBars;

void Out(const wchar_t* format, ...) {
    wchar_t text[700];
    va_list args;
    va_start(args, format);
    _vsnwprintf_s(text, ARRAYSIZE(text), _TRUNCATE, format, args);
    va_end(args);
    Wh_Log(L"%s", text);
    if (!g_path[0]) {
        return;
    }
    wchar_t line[800];
    SYSTEMTIME now;
    GetLocalTime(&now);
    int chars = _snwprintf_s(line, ARRAYSIZE(line), _TRUNCATE, L"%02d:%02d:%02d.%03d %s\r\n", now.wHour, now.wMinute,
                             now.wSecond, now.wMilliseconds, text);
    char utf8[1800];
    int bytes = WideCharToMultiByte(CP_UTF8, 0, line, chars > 0 ? chars : (int)wcslen(line), utf8, sizeof(utf8),
                                    nullptr, nullptr);
    if (bytes <= 0) {
        return;
    }
    std::lock_guard<std::mutex> lock(g_mutex);
    HANDLE file = CreateFileW(g_path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE) {
        DWORD written = 0;
        WriteFile(file, utf8, (DWORD)bytes, &written, nullptr);
        CloseHandle(file);
    }
}

std::wstring ItemText(mux::Controls::MenuFlyoutItemBase const& item) {
    if (auto plain = item.try_as<muxc::MenuFlyoutItem>()) {
        return std::wstring(plain.Text());
    }
    if (auto sub = item.try_as<muxc::MenuFlyoutSubItem>()) {
        return std::wstring(sub.Text());
    }
    return L"";
}

// ---- Modern menu ----

using CreateMenuHelper_t = void(WINAPI*)(void* self, void* flyout, void* items);
CreateMenuHelper_t CreateMenuHelper_Original;
void WINAPI CreateMenuHelper_Hook(void* self, void* flyout, void* items) {
    CreateMenuHelper_Original(self, flyout, items);
    try {
        auto& menu = *(muxc::MenuFlyout*)flyout;
        auto list = menu.Items();
        int radios = 0;
        int lastRadio = -1;
        std::wstring group;
        Out(L"MODERN submenu built, thread=%lu, %u items", GetCurrentThreadId(), list.Size());
        for (uint32_t i = 0; i < list.Size(); i++) {
            auto item = list.GetAt(i);
            auto radio = item.try_as<muxc::RadioMenuFlyoutItem>();
            if (radio) {
                radios++;
                lastRadio = (int)i;
                group = std::wstring(radio.GroupName());
            }
            std::wstring tag;
            try {
                if (auto plain = item.try_as<muxc::MenuFlyoutItem>()) {
                    auto value = plain.Tag();
                    tag = value ? std::wstring(winrt::unbox_value_or<winrt::hstring>(value, L"?")) : L"";
                }
            } catch (...) {
            }
            Out(L"  [%u] %s \"%s\" tag=\"%s\"%s", i, std::wstring(winrt::get_class_name(item)).c_str(),
                ItemText(item).c_str(), tag.c_str(), radio && radio.IsChecked() ? L" (checked)" : L"");
        }
        // View: its eight layouts come before the first separator (only the checked one is a radio item).
        int firstSeparator = -1;
        for (uint32_t i = 0; i < list.Size(); i++) {
            if (list.GetAt(i).try_as<muxc::MenuFlyoutSeparator>()) {
                firstSeparator = (int)i;
                break;
            }
        }
        if (firstSeparator == 8 && radios >= 1) {
            lastRadio = 7;
            muxc::RadioMenuFlyoutItem probe;
            probe.Text(L"Columns (probe)");
            probe.GroupName(group);
            probe.Click([](winrt::Windows::Foundation::IInspectable const&, mux::RoutedEventArgs const&) {
                Out(L"MODERN click on Columns (probe), thread=%lu", GetCurrentThreadId());
            });
            list.InsertAt((uint32_t)lastRadio + 1, probe);
            Out(L"  -> looks like View (%d radio item(s), group \"%s\"): test entry inserted at %d", radios,
                group.c_str(), lastRadio + 1);
        }
    } catch (winrt::hresult_error const& e) {
        Out(L"MODERN submenu failed: %08X %s", (unsigned)e.code().value, e.message().c_str());
    } catch (...) {
        Out(L"MODERN submenu failed");
    }
}

using AppendMenuItem_t = void(WINAPI*)(void* self, void* flyout, void* menuItem);
AppendMenuItem_t AppendMenuItem_Original;
void WINAPI AppendMenuItem_Hook(void* self, void* flyout, void* menuItem) {
    AppendMenuItem_Original(self, flyout, menuItem);
    try {
        auto& bar = *(muxc::CommandBarFlyout*)flyout;
        void* key = *(void**)flyout;
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            if (!g_seenBars.insert(key).second) {
                return;
            }
        }
        bar.Opening([](winrt::Windows::Foundation::IInspectable const& sender,
                       winrt::Windows::Foundation::IInspectable const&) {
            try {
                auto bar = sender.as<muxc::CommandBarFlyout>();
                auto secondary = bar.SecondaryCommands();
                Out(L"MODERN menu opening, primary=%u secondary=%u", bar.PrimaryCommands().Size(), secondary.Size());
                for (uint32_t i = 0; i < secondary.Size(); i++) {
                    auto button = secondary.GetAt(i).try_as<muxc::AppBarButton>();
                    if (!button) {
                        continue;
                    }
                    auto sub = button.Flyout() ? button.Flyout().try_as<muxc::MenuFlyout>() : nullptr;
                    Out(L"  [%u] \"%s\"%s", i, std::wstring(button.Label()).c_str(),
                        sub ? (L" submenu, " + std::to_wstring(sub.Items().Size()) + L" items").c_str() : L"");
                }
            } catch (...) {
            }
        });
        Out(L"MODERN menu seen, handler attached, thread=%lu", GetCurrentThreadId());
    } catch (...) {
    }
}

// ---- Classic menu ----

// The submenu holding Explorer's layouts: the one with six or more radio-check items. Returns it and where the last one is.
HMENU FindViewSubmenu(HMENU menu, int depth, int* lastRadio) {
    int count = GetMenuItemCount(menu);
    // View: its eight layouts come before the first separator (only the checked one is a radio item).
    int radios = 0;
    int firstSeparator = -1;
    for (int i = 0; i < count; i++) {
        MENUITEMINFOW info = {sizeof(info)};
        info.fMask = MIIM_FTYPE | MIIM_SUBMENU;
        if (!GetMenuItemInfoW(menu, i, TRUE, &info)) {
            continue;
        }
        if (info.fType & MFT_RADIOCHECK) {
            radios++;
        }
        if ((info.fType & MFT_SEPARATOR) && firstSeparator < 0) {
            firstSeparator = i;
        }
    }
    if (firstSeparator == 8 && radios >= 1) {
        *lastRadio = 7;
        return menu;
    }
    if (depth > 2) {
        return nullptr;
    }
    for (int i = 0; i < count; i++) {
        HMENU sub = GetSubMenu(menu, i);
        if (sub) {
            if (HMENU found = FindViewSubmenu(sub, depth + 1, lastRadio)) {
                return found;
            }
        }
    }
    return nullptr;
}

void DumpMenu(HMENU menu, int depth) {
    int count = GetMenuItemCount(menu);
    for (int i = 0; i < count && i < 60; i++) {
        wchar_t text[128] = L"";
        MENUITEMINFOW info = {sizeof(info)};
        info.fMask = MIIM_FTYPE | MIIM_ID | MIIM_SUBMENU | MIIM_STATE | MIIM_STRING;
        info.dwTypeData = text;
        info.cch = ARRAYSIZE(text);
        if (!GetMenuItemInfoW(menu, i, TRUE, &info)) {
            continue;
        }
        Out(L"%*s[%d] id=0x%04X %s\"%s\"%s%s", depth * 2 + 2, L"", i, info.wID,
            (info.fType & MFT_SEPARATOR) ? L"separator " : L"", text, (info.fType & MFT_RADIOCHECK) ? L" radio" : L"",
            (info.fState & MFS_CHECKED) ? L" checked" : L"");
        if (info.hSubMenu && depth < 1) {
            DumpMenu(info.hSubMenu, depth + 1);
        }
    }
}

void PatchClassic(HMENU menu, const wchar_t* via, UINT flags) {
    wchar_t owner[64] = L"";
    Out(L"CLASSIC %s flags=0x%X, %d items:", via, flags, GetMenuItemCount(menu));
    DumpMenu(menu, 0);
    int lastRadio = -1;
    HMENU view = FindViewSubmenu(menu, 0, &lastRadio);
    if (!view) {
        Out(L"  -> no View submenu found");
        return;
    }
    if (GetMenuState(view, kProbeId, MF_BYCOMMAND) != (UINT)-1) {
        return;
    }
    MENUITEMINFOW item = {sizeof(item)};
    item.fMask = MIIM_FTYPE | MIIM_ID | MIIM_STRING;
    item.fType = MFT_STRING | MFT_RADIOCHECK;
    item.wID = kProbeId;
    item.dwTypeData = (LPWSTR)L"Columns (probe)";
    BOOL ok = InsertMenuItemW(view, lastRadio + 1, TRUE, &item);
    Out(L"  -> View submenu found, test entry inserted at %d: %d", lastRadio + 1, ok);
    (void)owner;
}

using TrackPopupMenuEx_t = BOOL(WINAPI*)(HMENU, UINT, int, int, HWND, LPTPMPARAMS);
TrackPopupMenuEx_t TrackPopupMenuEx_Original;
BOOL WINAPI TrackPopupMenuEx_Hook(HMENU menu, UINT flags, int x, int y, HWND owner, LPTPMPARAMS params) {
    PatchClassic(menu, L"TrackPopupMenuEx", flags);
    BOOL result = TrackPopupMenuEx_Original(menu, flags, x, y, owner, params);
    Out(L"CLASSIC TrackPopupMenuEx returned 0x%X%s", (UINT)result,
        (flags & TPM_RETURNCMD) && (UINT)result == kProbeId ? L" = Columns (probe)" : L"");
    if ((flags & TPM_RETURNCMD) && (UINT)result == kProbeId) {
        return 0;  // Explorer does not know this command.
    }
    return result;
}

using TrackPopupMenu_t = BOOL(WINAPI*)(HMENU, UINT, int, int, int, HWND, const RECT*);
TrackPopupMenu_t TrackPopupMenu_Original;
BOOL WINAPI TrackPopupMenu_Hook(HMENU menu, UINT flags, int x, int y, int reserved, HWND owner, const RECT* rect) {
    PatchClassic(menu, L"TrackPopupMenu", flags);
    BOOL result = TrackPopupMenu_Original(menu, flags, x, y, reserved, owner, rect);
    Out(L"CLASSIC TrackPopupMenu returned 0x%X", (UINT)result);
    if ((flags & TPM_RETURNCMD) && (UINT)result == kProbeId) {
        return 0;
    }
    return result;
}

using NtUserTrackPopupMenuEx_t = BOOL(WINAPI*)(HMENU, UINT, int, int, HWND, LPTPMPARAMS);
NtUserTrackPopupMenuEx_t NtUserTrackPopupMenuEx_Original;
BOOL WINAPI NtUserTrackPopupMenuEx_Hook(HMENU menu, UINT flags, int x, int y, HWND owner, LPTPMPARAMS params) {
    PatchClassic(menu, L"NtUserTrackPopupMenuEx", flags);
    BOOL result = NtUserTrackPopupMenuEx_Original(menu, flags, x, y, owner, params);
    Out(L"CLASSIC NtUserTrackPopupMenuEx returned 0x%X", (UINT)result);
    if ((flags & TPM_RETURNCMD) && (UINT)result == kProbeId) {
        return 0;
    }
    return result;
}

// Shift held while right-clicking: Explorer is told the new menu is not there, so it shows the classic one
// (the trick of m417z's "Classic context menu on Windows 11").
using IUnknown_QueryService_t = HRESULT(WINAPI*)(IUnknown*, const GUID&, const IID&, void**);
IUnknown_QueryService_t IUnknown_QueryService_Original;
HRESULT WINAPI IUnknown_QueryService_Hook(IUnknown* punk, const GUID& service, const IID& riid, void** out) {
    constexpr GUID serviceTarget = {0xb306c5b1, 0xb4f2, 0x473c, {0xb6, 0xff, 0x70, 0x1b, 0x24, 0x6c, 0xe2, 0xd2}};
    constexpr GUID riid1 = {0x706461d1, 0xac5f, 0x4730, {0xbf, 0xe3, 0xca, 0xc6, 0xca, 0xd5, 0xef, 0x5e}};
    constexpr GUID riid2 = {0x37a472f7, 0x63cf, 0x4ccf, {0xa8, 0x8b, 0x52, 0x31, 0xa3, 0xc7, 0xd8, 0xb6}};
    if (IsEqualGUID(service, serviceTarget) && (IsEqualGUID(riid, riid1) || IsEqualGUID(riid, riid2)) &&
        GetKeyState(VK_SHIFT) < 0) {
        Out(L"Shift held: the classic menu is asked for");
        return E_FAIL;
    }
    return IUnknown_QueryService_Original(punk, service, riid, out);
}

}  // namespace

BOOL Wh_ModInit() {
    wchar_t local[MAX_PATH];
    DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", local, MAX_PATH);
    if (len && len < MAX_PATH - 40) {
        wchar_t dir[MAX_PATH];
        swprintf_s(dir, L"%s\\ProbeLabel", local);
        CreateDirectoryW(dir, nullptr);
        swprintf_s(g_path, L"%s\\view-submenu.log", dir);
        DeleteFileW(g_path);
    }
    WindhawkUtils::SetFunctionHook(TrackPopupMenuEx, TrackPopupMenuEx_Hook, &TrackPopupMenuEx_Original);
    WindhawkUtils::SetFunctionHook(TrackPopupMenu, TrackPopupMenu_Hook, &TrackPopupMenu_Original);
    if (HMODULE shcore = LoadLibraryW(L"shcore.dll")) {
        if (auto query = (IUnknown_QueryService_t)GetProcAddress(shcore, "IUnknown_QueryService")) {
            WindhawkUtils::SetFunctionHook(query, IUnknown_QueryService_Hook, &IUnknown_QueryService_Original);
            Out(L"shcore IUnknown_QueryService hooked");
        }
    }
    if (HMODULE win32u = GetModuleHandleW(L"win32u.dll")) {
        if (auto low = (NtUserTrackPopupMenuEx_t)GetProcAddress(win32u, "NtUserTrackPopupMenuEx")) {
            WindhawkUtils::SetFunctionHook(low, NtUserTrackPopupMenuEx_Hook, &NtUserTrackPopupMenuEx_Original);
            Out(L"win32u NtUserTrackPopupMenuEx hooked");
        }
    }
    HMODULE module = GetModuleHandleW(L"FileExplorerExtensions.dll");
    if (!module) {
        Out(L"FileExplorerExtensions.dll is not loaded: only the classic menu is probed. Open an Explorer window and reload the mod.");
        return TRUE;
    }
    WindhawkUtils::SYMBOL_HOOK hooks[] = {
        {{LR"(private: void __cdecl winrt::FileExplorerExtensions::implementation::MenuFlyoutControl::CreateMenuHelper(struct winrt::Microsoft::UI::Xaml::Controls::MenuFlyout &,struct winrt::Windows::Foundation::Collections::IVectorView<struct winrt::WindowsUdk::UI::MenuItem>))"},
         &CreateMenuHelper_Original,
         CreateMenuHelper_Hook,
         true},
        {{LR"(private: void __cdecl winrt::FileExplorerExtensions::implementation::MenuFlyoutControl::AppendMenuItem(struct winrt::Microsoft::UI::Xaml::Controls::CommandBarFlyout &,struct winrt::WindowsUdk::UI::MenuItem const &))"},
         &AppendMenuItem_Original,
         AppendMenuItem_Hook,
         true},
    };
    bool ok = WindhawkUtils::HookSymbols(module, hooks, ARRAYSIZE(hooks));
    Out(L"HookSymbols=%d CreateMenuHelper=%p AppendMenuItem=%p", ok ? 1 : 0, (void*)CreateMenuHelper_Original,
        (void*)AppendMenuItem_Original);
    return TRUE;
}

void Wh_ModUninit() {}
