// Drops on the Home page. A folder on Quick access is pinned, files on a tag's card get the tag, and what is dropped on the card
// of a folder or a drive goes to that folder's own drop target, so the shell does the copy, move or link and writes the label.
// Over a card of Quick access a drag of folders only pins; a drag with files goes into the card's folder.

struct HomeDropHit {
    enum Kind { None, Pin, Folder, Tag } kind = None;
    std::shared_ptr<ITEMIDLIST> pidl;
    std::wstring tag;
};

// Whether the point (of the island, in XAML units) is over the element. An element of a collapsed section has no size.
bool HomeDropOver(HomePanel* panel, mux::FrameworkElement const& element, double x, double y) {
    if (!element || element.ActualWidth() <= 0 || element.ActualHeight() <= 0 || element.Visibility() != mux::Visibility::Visible) {
        return false;
    }
    auto at = element.TransformToVisual(panel->root).TransformPoint(winrt::Windows::Foundation::Point{0, 0});
    return x >= at.X && y >= at.Y && x < at.X + element.ActualWidth() && y < at.Y + element.ActualHeight();
}

HomeDropHit HomeDropHitAt(HomePanel* panel, POINTL pt, bool hasFiles, bool hasFolders) {
    HomeDropHit hit;
    if (!panel->bridge || !panel->root || !panel->root.XamlRoot()) {
        return hit;
    }
    POINT client = {pt.x, pt.y};
    ScreenToClient((HWND)panel->bridge.WindowId().Value, &client);
    double scale = panel->root.XamlRoot().RasterizationScale();
    scale = scale > 0 ? scale : 1.0;
    double x = client.x / scale, y = client.y / scale;
    for (int i = 0; i < kHomeSections; i++) {
        HomeSection& section = panel->sections[i];
        if (!section.block || !HomeDropOver(panel, section.block, x, y)) {
            continue;
        }
        if (section.body && section.body.Visibility() == mux::Visibility::Visible) {
            for (auto const& zone : section.zones) {
                if (!HomeDropOver(panel, zone.element.get(), x, y)) {
                    continue;
                }
                if (zone.kind == HomeZone::Tag) {
                    hit.kind = HomeDropHit::Tag;
                    hit.tag = zone.tag;
                } else if (zone.kind == HomeZone::Pin && hasFolders && !hasFiles) {
                    hit.kind = HomeDropHit::Pin;
                } else if (zone.pidl) {
                    hit.kind = HomeDropHit::Folder;
                    hit.pidl = zone.pidl;
                }
                return hit;
            }
        }
        if (i == kHomeQuickAccess) {
            hit.kind = HomeDropHit::Pin;
        }
        break;
    }
    return hit;
}

struct HomeDropTarget : IDropTarget {
    LONG refs = 1;
    IDataObject* data = nullptr;
    std::vector<std::wstring> folders;  // The folders of the drag, for pinning.
    std::vector<std::wstring> items;    // Everything on disk in the drag, for tagging.
    IDropTarget* folder = nullptr;      // A card's folder, between its DragEnter and DragLeave.
    std::shared_ptr<ITEMIDLIST> folderPidl;
    IDropTargetHelper* helper = nullptr;  // The shell's: draws the drag image and its label.
    bool helperActive = false;
    std::wstring described;

    // The label of the drag, a DROPDESCRIPTION put in the data object.
    void Describe(std::wstring const& which, int imageType, const wchar_t* message, const wchar_t* insert) {
        if (!data || described == which) {
            return;
        }
        described = which;
        static UINT format = RegisterClipboardFormatW(CFSTR_DROPDESCRIPTION);
        HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE | GMEM_ZEROINIT, sizeof(DROPDESCRIPTION));
        if (!memory) {
            return;
        }
        auto* description = (DROPDESCRIPTION*)GlobalLock(memory);
        description->type = (DROPIMAGETYPE)imageType;
        wcsncpy_s(description->szMessage, message, _TRUNCATE);
        wcsncpy_s(description->szInsert, insert, _TRUNCATE);
        GlobalUnlock(memory);
        FORMATETC wanted = {(CLIPFORMAT)format, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
        STGMEDIUM medium = {};
        medium.tymed = TYMED_HGLOBAL;
        medium.hGlobal = memory;
        if (FAILED(data->SetData(&wanted, &medium, TRUE))) {
            GlobalFree(memory);
        }
    }

    void HelperOver(POINTL pt, DWORD effect, bool enter) {
        WindowState* state = StateForThisThread(false);
        HomePanel* panel = state ? state->home : nullptr;
        if (!panel || !panel->dropWindow || !data) {
            return;
        }
        if (!helper) {
            CoCreateInstance(CLSID_DragDropHelper, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&helper));
        }
        if (!helper) {
            return;
        }
        POINT p = {pt.x, pt.y};
        if (enter) {
            helperActive = SUCCEEDED(helper->DragEnter(panel->dropWindow, data, &p, effect));
        } else if (helperActive) {
            helper->DragOver(&p, effect);
        }
    }

    void LeaveFolder(bool dropped) {
        if (folder) {
            if (!dropped) {
                folder->DragLeave();
            }
            folder->Release();
            folder = nullptr;
        }
        folderPidl.reset();
    }

    void Finish() {
        if (!described.empty()) {
            Describe(L"reset", DROPIMAGE_INVALID, L"", L"");  // Our hint must not stay over the next target.
        }
        described.clear();
        if (data) {
            data->Release();
            data = nullptr;
        }
        folders.clear();
        items.clear();
    }

    void Over(DWORD keys, POINTL pt, DWORD* effect) {
        DWORD wanted = *effect;
        *effect = DROPEFFECT_NONE;
        WindowState* state = StateForThisThread(false);
        HomePanel* panel = state ? state->home : nullptr;
        if (!panel || !data || g_unloading) {
            LeaveFolder(false);
            return;
        }
        HomeDropHit hit;
        try {
            hit = HomeDropHitAt(panel, pt, items.size() > folders.size(), !folders.empty());
        } catch (...) {
            LogHresult(L"finding the Home page's drop target");
        }
        if (hit.kind == HomeDropHit::Folder) {
            if (!folder || !folderPidl || !ILIsEqual(folderPidl.get(), hit.pidl.get())) {
                LeaveFolder(false);
                IShellFolder* shellFolder = nullptr;
                IDropTarget* created = nullptr;
                if (SUCCEEDED(SHBindToObject(nullptr, hit.pidl.get(), nullptr, IID_PPV_ARGS(&shellFolder))) && shellFolder) {
                    shellFolder->CreateViewObject(state->topLevel, IID_PPV_ARGS(&created));
                    shellFolder->Release();
                }
                described.clear();  // The folder's target writes the label.
                DWORD offered = wanted;
                if (created && SUCCEEDED(created->DragEnter(data, keys, pt, &offered))) {
                    folder = created;
                    folderPidl = hit.pidl;
                    *effect = offered;
                } else if (created) {
                    created->Release();
                }
            } else {
                DWORD offered = wanted;
                if (SUCCEEDED(folder->DragOver(keys, pt, &offered))) {
                    *effect = offered;
                }
            }
            return;
        }
        LeaveFolder(false);
        if (hit.kind == HomeDropHit::Pin && !folders.empty()) {
            *effect = DROPEFFECT_LINK;
            Describe(L"pin", DROPIMAGE_LINK, Str(L"sidebar.drop.pin"), Str(L"home.quickaccess"));
        } else if (hit.kind == HomeDropHit::Tag && !items.empty()) {
            *effect = DROPEFFECT_LINK;
            Describe(L"tag." + hit.tag, DROPIMAGE_LABEL, Str(L"sidebar.drop.tag"), hit.tag.c_str());
        } else {
            Describe(L"none", DROPIMAGE_NONE, L"", L"");
        }
    }

    STDMETHODIMP QueryInterface(REFIID id, void** out) override {
        if (id == IID_IUnknown || id == IID_IDropTarget) {
            *out = static_cast<IDropTarget*>(this);
            AddRef();
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return (ULONG)InterlockedIncrement(&refs); }
    STDMETHODIMP_(ULONG) Release() override {
        LONG now = InterlockedDecrement(&refs);
        if (now == 0) {
            delete this;
        }
        return (ULONG)now;
    }

    STDMETHODIMP DragEnter(IDataObject* object, DWORD keys, POINTL pt, DWORD* effect) override {
        Finish();
        data = object;
        if (data) {
            data->AddRef();
        }
        folders = FavoritesFoldersOf(data);
        items = TagsItemsOf(data);
        Over(keys, pt, effect);
        HelperOver(pt, *effect, true);
        return S_OK;
    }
    STDMETHODIMP DragOver(DWORD keys, POINTL pt, DWORD* effect) override {
        Over(keys, pt, effect);
        HelperOver(pt, *effect, false);
        return S_OK;
    }
    STDMETHODIMP DragLeave() override {
        LeaveFolder(false);
        Finish();  // Clears the DropDescription while the data object is still held.
        if (helper && helperActive) {
            helper->DragLeave();
        }
        helperActive = false;
        return S_OK;
    }
    STDMETHODIMP Drop(IDataObject* object, DWORD keys, POINTL pt, DWORD* effect) override {
        DWORD wanted = *effect;
        Over(keys, pt, effect);  // The target under the point where it is let go.
        WindowState* state = StateForThisThread(false);
        HomePanel* panel = state ? state->home : nullptr;
        HomeDropHit hit;
        if (panel) {
            try {
                hit = HomeDropHitAt(panel, pt, items.size() > folders.size(), !folders.empty());
            } catch (...) {
                LogHresult(L"finding the Home page's drop target");
            }
        }
        if (helper && helperActive) {
            POINT p = {pt.x, pt.y};
            helper->Drop(object, &p, *effect);
            helperActive = false;
        }
        if (hit.kind == HomeDropHit::Pin && !folders.empty()) {
            FavoritesPinLater(folders, true);
            HomeRefreshSoon(state);
        } else if (hit.kind == HomeDropHit::Tag && !items.empty()) {
            TagsDropLater(hit.tag, items);
            HomeRefreshSoon(state);
        } else if (hit.kind == HomeDropHit::Folder && folder) {
            // The shell may ask something (a file that is there already): the window's cleanup waits for it.
            ModalScope modal;
            IDropTarget* into = folder;
            folder = nullptr;
            folderPidl.reset();
            DWORD offered = wanted;
            *effect = SUCCEEDED(into->Drop(object, keys, pt, &offered)) ? offered : DROPEFFECT_NONE;
            into->Release();
        } else {
            *effect = DROPEFFECT_NONE;
        }
        LeaveFolder(false);
        Finish();
        return S_OK;
    }
};

void HomeRegisterDrop(HomePanel* panel) {
    if (panel->drop || !panel->bridge) {
        return;
    }
    HWND window = (HWND)panel->bridge.WindowId().Value;
    auto* target = new HomeDropTarget();
    HRESULT hr = RegisterDragDrop(window, target);
    if (hr == DRAGDROP_E_ALREADYREGISTERED) {
        RevokeDragDrop(window);  // The XAML island's own, which nothing here uses.
        hr = RegisterDragDrop(window, target);
    }
    if (FAILED(hr)) {
        Wh_Log(L"the Home page could not take drops, hr=0x%08lX", hr);
        target->Release();
        return;
    }
    panel->drop = target;
    panel->dropWindow = window;
}

void HomeRevokeDrop(HomePanel* panel) {
    if (!panel->drop) {
        return;
    }
    auto* target = static_cast<HomeDropTarget*>(panel->drop);
    panel->drop = nullptr;
    if (IsWindow(panel->dropWindow)) {
        RevokeDragDrop(panel->dropWindow);
    }
    panel->dropWindow = nullptr;
    target->LeaveFolder(false);
    target->Finish();
    if (target->helper) {
        target->helper->Release();
        target->helper = nullptr;
    }
    target->helperActive = false;
    target->Release();
}

