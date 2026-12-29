#ifdef EXTRAS_VERBOSE
// Test build only: a trace for "no click reaches the content of an Explorer window". A thread of the mod polls the mouse button,
// so it works while the window gets no input, and writes who is under the cursor. It only reads: no window is changed. Classes,
// process names and rectangles only: no title, no path.

std::wstring ClickTraceWindow(HWND hwnd) {
    if (!hwnd) {
        return L"none";
    }
    wchar_t name[96] = L"?";
    GetClassNameW(hwnd, name, ARRAYSIZE(name));
    DWORD pid = 0;
    DWORD tid = GetWindowThreadProcessId(hwnd, &pid);
    std::wstring exe = L"?";
    if (HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) {
        wchar_t path[MAX_PATH];
        DWORD length = ARRAYSIZE(path);
        if (QueryFullProcessImageNameW(process, 0, path, &length)) {
            const wchar_t* slash = wcsrchr(path, L'\\');
            exe = slash ? slash + 1 : L"?";
        }
        CloseHandle(process);
    }
    DWORD cloaked = 0;
    using DwmGet_t = HRESULT(WINAPI*)(HWND, DWORD, void*, DWORD);
    HMODULE dwm = GetModuleHandleW(L"dwmapi.dll");
    if (auto get = dwm ? (DwmGet_t)GetProcAddress(dwm, "DwmGetWindowAttribute") : nullptr) {
        get(hwnd, 14 /* DWMWA_CLOAKED */, &cloaked, sizeof(cloaked));
    }
    RECT r{};
    GetWindowRect(hwnd, &r);
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    wchar_t text[480];
    _snwprintf_s(text, ARRAYSIZE(text), _TRUNCATE,
                 L"%p class=%s exe=%s pid=%lu tid=%lu ours=%d ex=0x%08lX%s%s%s%s enabled=%d visible=%d cloaked=%lu "
                 L"rect=%ld,%ld,%ld,%ld",
                 hwnd, name, exe.c_str(), pid, tid, pid == GetCurrentProcessId() ? 1 : 0, (unsigned long)ex,
                 ex & WS_EX_TOPMOST ? L" topmost" : L"", ex & WS_EX_LAYERED ? L" layered" : L"",
                 ex & WS_EX_TRANSPARENT ? L" transparent" : L"", ex & WS_EX_NOACTIVATE ? L" noactivate" : L"",
                 IsWindowEnabled(hwnd) ? 1 : 0, IsWindowVisible(hwnd) ? 1 : 0, cloaked, r.left, r.top, r.right, r.bottom);
    return text;
}

// On the window's own thread: what the mod shows there. This line missing after a record means that thread took no work.
void ClickTraceSurfaces(HWND top, unsigned record) {
    if (g_unloading) {
        return;
    }
    WindowState* state = StateForThisThread(false);
    if (!state || state->topLevel != top) {
        return;
    }
    HomePanel* home = state->home;
    SidebarPanel* side = state->sidebar;
    RECT h = home ? home->rect : RECT{};
    RECT s = side ? side->rect : RECT{};
    RECT c = state->lastRect;
    Wh_Log(L"CLICKTRACE #%u mod: home shown=%d onHome=%d rect=%ld,%ld,%ld,%ld headerDrag=%d | sidebar shown=%d uncovered=%d "
           L"rect=%ld,%ld,%ld,%ld | columns on=%d softHidden=%d count=%zu rect=%ld,%ld,%ld,%ld drag=%d | paneDrag=%d "
           L"modalDepth=%d",
           record, home && home->shown, home && home->onHome, h.left, h.top, h.right, h.bottom, home && home->dragging,
           side && side->shown, side && side->uncovered, s.left, s.top, s.right, s.bottom, state->on, state->softHidden,
           state->columns.size(), c.left, c.top, c.right, c.bottom, state->drag.active,
           state->details && state->details->dragging, t_modalDepth);
}

void ClickTraceThreadInput(unsigned record, const wchar_t* which, DWORD thread) {
    GUITHREADINFO info{sizeof(info)};
    if (!GetGUIThreadInfo(thread, &info)) {
        Wh_Log(L"CLICKTRACE #%u %s thread: not readable (%lu)", record, which, GetLastError());
        return;
    }
    Wh_Log(L"CLICKTRACE #%u %s thread: flags=0x%lX (2 move/size, 4 menu, 16 popup menu)", record, which, info.flags);
    Wh_Log(L"CLICKTRACE #%u %s active: %s", record, which, ClickTraceWindow(info.hwndActive).c_str());
    Wh_Log(L"CLICKTRACE #%u %s focus: %s", record, which, ClickTraceWindow(info.hwndFocus).c_str());
    Wh_Log(L"CLICKTRACE #%u %s capture: %s", record, which, ClickTraceWindow(info.hwndCapture).c_str());
}

struct ClickTraceLast {
    std::wstring signature;
    ULONGLONG at = 0;
    unsigned records = 0;
    unsigned skipped = 0;
};

void ClickTracePress(ClickTraceLast& last) {
    POINT at{};
    if (!GetCursorPos(&at)) {
        return;
    }
    struct Ours {
        HWND top;
        DWORD thread;
        mud::DispatcherQueue queue;
    };
    std::vector<Ours> ours;
    {
        std::lock_guard<std::mutex> lock(g_statesMutex);
        for (auto& state : g_states) {
            if (state->topLevel) {
                ours.push_back({state->topLevel, state->thread, state->queue});
            }
        }
    }
    // From the top of the z-order down to the first Explorer window of this process under the cursor, keeping what is above it:
    // a window that lets clicks through, or one that takes them without being seen, is in this list.
    std::vector<HWND> above;
    Ours const* target = nullptr;
    int steps = 0;
    for (HWND w = GetTopWindow(nullptr); w && !target && steps < 3000; w = GetWindow(w, GW_HWNDNEXT), steps++) {
        RECT r{};
        if (!IsWindowVisible(w) || IsIconic(w) || !GetWindowRect(w, &r) || !PtInRect(&r, at)) {
            continue;
        }
        for (auto const& one : ours) {
            if (one.top == w) {
                target = &one;
            }
        }
        if (!target && above.size() < 8) {
            above.push_back(w);
        }
    }
    if (!target) {
        return;
    }
    HWND top = target->top;
    HWND hit = WindowFromPoint(at);
    HWND foreground = GetForegroundWindow();
    GUITHREADINFO info{sizeof(info)};
    GetGUIThreadInfo(target->thread, &info);
    wchar_t key[200];
    _snwprintf_s(key, ARRAYSIZE(key), _TRUNCATE, L"%p %p %d %p %p %p", top, hit, IsWindowEnabled(top) ? 1 : 0,
                 info.hwndCapture, info.hwndFocus, foreground);
    std::wstring signature = key;
    for (HWND w : above) {
        signature += L' ' + std::to_wstring((ULONG_PTR)w);
    }
    ULONGLONG now = GetTickCount64();
    // At most one record a second, and the same situation again only after ten.
    if (now - last.at < 1000 || (signature == last.signature && now - last.at < 10000)) {
        last.skipped++;
        return;
    }
    unsigned record = ++last.records;
    POINT client = at;
    ScreenToClient(top, &client);
    Wh_Log(L"CLICKTRACE #%u button down at screen %ld,%ld client %ld,%ld, inside an Explorer window, foreground=%d, "
           L"presses not written since the last record=%u",
           record, at.x, at.y, client.x, client.y, foreground == top ? 1 : 0, last.skipped);
    last.signature = signature;
    last.at = now;
    last.skipped = 0;
    Wh_Log(L"CLICKTRACE #%u explorer: %s", record, ClickTraceWindow(top).c_str());
    Wh_Log(L"CLICKTRACE #%u under cursor: %s", record, ClickTraceWindow(hit).c_str());
    HWND parent = hit ? GetAncestor(hit, GA_PARENT) : nullptr;
    for (int i = 1; parent && parent != GetDesktopWindow() && i <= 8; i++, parent = GetAncestor(parent, GA_PARENT)) {
        Wh_Log(L"CLICKTRACE #%u parent %d: %s", record, i, ClickTraceWindow(parent).c_str());
    }
    for (size_t i = 0; i < above.size(); i++) {
        Wh_Log(L"CLICKTRACE #%u above explorer %zu: %s", record, i + 1, ClickTraceWindow(above[i]).c_str());
    }
    // What Explorer itself has at that point, disabled and click-through children included.
    HWND walk = top;
    for (int i = 1; i <= 8; i++) {
        POINT p = at;
        ScreenToClient(walk, &p);
        HWND child = ChildWindowFromPointEx(walk, p, CWP_SKIPINVISIBLE);
        if (!child || child == walk) {
            break;
        }
        Wh_Log(L"CLICKTRACE #%u explorer child %d: %s", record, i, ClickTraceWindow(child).c_str());
        walk = child;
    }
    ClickTraceThreadInput(record, L"explorer", target->thread);
    ClickTraceThreadInput(record, L"foreground", 0);
    if (target->queue) {
        try {
            target->queue.TryEnqueue([top, record]() { ClickTraceSurfaces(top, record); });
        } catch (...) {
            LogHresult(L"the click trace's surfaces");
        }
    }
}

void ClickTraceRun() {
    ClickTraceLast last;
    bool wasDown = false;
    while (!g_unloading && WaitForSingleObject(g_stopEvent, 30) == WAIT_TIMEOUT) {
        int button = GetSystemMetrics(SM_SWAPBUTTON) ? VK_RBUTTON : VK_LBUTTON;
        bool down = (GetAsyncKeyState(button) & 0x8000) != 0;
        if (down && !wasDown) {
            try {
                ClickTracePress(last);
            } catch (...) {
                LogHresult(L"the click trace");
            }
        }
        wasDown = down;
    }
}
#endif
