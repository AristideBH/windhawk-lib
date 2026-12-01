// The Sort and Group by menus of the command bar list the Tags property under Windows' own name for it ("Mots clés" in French,
// "Tags" in English), where Explorer's other menus and this mod say "Étiquettes" / "Tags". Its entries are renamed to the mod's
// name each time the menu opens. The menu is found from the button named SortAndGroupButton on the ticks of a new window.

namespace {

// The display name Windows gives System.Keywords, or empty. The first call makes it, under the language's own thread safety, so
// several window threads asking at once is fine.
std::wstring const& LabelsKeywordsName() {
    static const std::wstring name = []() {
        std::wstring result;
        IPropertyDescription* description = nullptr;
        if (SUCCEEDED(PSGetPropertyDescription(PKEY_Keywords, IID_PPV_ARGS(&description))) && description) {
            PWSTR text = nullptr;
            if (SUCCEEDED(description->GetDisplayName(&text)) && text) {
                result = text;
                CoTaskMemFree(text);
            }
            description->Release();
        }
        return result;
    }();
    return name;
}

void LabelsRenameKeywords(winrt::Windows::Foundation::Collections::IVector<muxc::MenuFlyoutItemBase> const& items) {
    std::wstring const& original = LabelsKeywordsName();
    std::wstring ours = Str(L"labels.menu");
    if (original.empty()) {
        return;
    }
    // Explorer can list an entry twice in a folder that has several grouping types set: only the first of the Tags entries is shown.
    muxc::RadioMenuFlyoutItem firstTags{nullptr};
    for (auto const& base : items) {
        if (auto radio = base.try_as<muxc::RadioMenuFlyoutItem>()) {
            std::wstring text = std::wstring(radio.Text());
            bool on = g_labels && g_labelsGroup && !g_unloading;  // At unload the entry gets Windows' own name back.
            if (on && text == original) {
                LogVerbose(L"SORTMENU renamed '%s' to '%s'", text.c_str(), ours.c_str());
                radio.Text(ours);
                text = ours;
            } else if (!on && text == ours) {
                radio.Text(original);
                text = original;
            }
            if (text == ours || text == original) {
                if (!on || !firstTags) {
                    radio.Visibility(mux::Visibility::Visible);
                    if (on) {
                        firstTags = radio;
                    }
                } else {
                    if (radio.IsChecked() && !firstTags.IsChecked()) {
                        firstTags.IsChecked(true);
                    }
                    radio.Visibility(mux::Visibility::Collapsed);
                }
            }
        } else if (auto sub = base.try_as<muxc::MenuFlyoutSubItem>()) {
            LabelsRenameKeywords(sub.Items());
        }
    }
}

[[clang::no_destroy]] thread_local winrt::weak_ref<muxc::MenuFlyout> t_labelsSortMenu;  // This window's Sort and group menu.

#ifdef EXTRAS_VERBOSE
// The items of the menu as they are when it opens, for the log: kind, text, checked.
void LabelsDumpSortItems(winrt::Windows::Foundation::Collections::IVector<muxc::MenuFlyoutItemBase> const& items, int depth) {
    for (auto const& base : items) {
        std::wstring text;
        const wchar_t* kind = L"item";
        bool checked = false;
        if (auto radio = base.try_as<muxc::RadioMenuFlyoutItem>()) {
            text = radio.Text();
            kind = L"radio";
            checked = radio.IsChecked();
        } else if (auto sub = base.try_as<muxc::MenuFlyoutSubItem>()) {
            text = sub.Text();
            kind = L"sub";
        } else if (auto item = base.try_as<muxc::MenuFlyoutItem>()) {
            text = item.Text();
        }
        LogVerbose(L"SORTMENU %*s%s '%s'%s", depth * 2, L"", kind, text.c_str(), checked ? L" [checked]" : L"");
        if (auto sub = base.try_as<muxc::MenuFlyoutSubItem>()) {
            LabelsDumpSortItems(sub.Items(), depth + 1);
        }
    }
}
#endif

void LabelsOnSortMenuOpening(Inspectable const& sender) {
    if (g_unloading) {
        return;
    }
    try {
        if (auto menu = sender.try_as<muxc::MenuFlyout>()) {
            LabelsRenameKeywords(menu.Items());
#ifdef EXTRAS_VERBOSE
            LabelsDumpSortItems(menu.Items(), 0);
#endif
        }
    } catch (...) {
    }
}

}  // namespace

// The element with this x:Name under `node`, depth first.
mux::FrameworkElement LabelsFindByName(mux::DependencyObject const& node, const wchar_t* name, int depth) {
    if (!node || depth > 30) {
        return nullptr;
    }
    if (auto element = node.try_as<mux::FrameworkElement>(); element && element.Name() == name) {
        return element;
    }
    int count = mux::Media::VisualTreeHelper::GetChildrenCount(node);
    for (int i = 0; i < count; i++) {
        if (auto found = LabelsFindByName(mux::Media::VisualTreeHelper::GetChild(node, i), name, depth + 1)) {
            return found;
        }
    }
    return nullptr;
}

// Called on the ticks of a new window until it returns true: the Sort and group menu gets its handler.
bool LabelsSortMenuTick(WindowState* state) {
    auto content = state->xamlRoot ? state->xamlRoot.Content() : nullptr;
    auto root = content ? content.try_as<mux::DependencyObject>() : nullptr;
    if (!root) {
        return false;
    }
    auto button = LabelsFindByName(root, L"SortAndGroupButton", 0).try_as<muxc::AppBarButton>();
    if (!button) {
        return false;
    }
    auto menu = button.Flyout().try_as<muxc::MenuFlyout>();
    if (!menu) {
        return false;
    }
    t_labelsSortMenu = winrt::make_weak(menu);
    Keep(menu, menu.Opening(winrt::auto_revoke, [](Inspectable const& sender, Inspectable const&) { LabelsOnSortMenuOpening(sender); }));
    LabelsRenameKeywords(menu.Items());
    return true;
}

// At unload, on each thread that renamed the entry: Windows' own name is put back (the handler that would do it is revoked).
void LabelsRestoreSortMenu() {
    try {
        if (auto menu = t_labelsSortMenu.get()) {
            LabelsRenameKeywords(menu.Items());
        }
    } catch (...) {
    }
    t_labelsSortMenu = nullptr;
}

// The Sort by and Group by lists of the menu of a column's empty space (08) come from Explorer's own menu, which lists Tags only
// when that column is shown; the toolbar's always do. A Tags entry is put in, under the mod's name, checked when it is the sort or
// the grouping now, and choosing it sorts or groups Explorer's view by it, which the columns follow.
void LabelsAddTagsEntry(WindowState* state, winrt::Windows::Foundation::Collections::IVector<muxc::MenuFlyoutItemBase> const& items,
                        bool group) {
    if (!g_labels || !g_labelsGroup || g_unloading) {
        return;
    }
    std::wstring const& original = LabelsKeywordsName();
    std::wstring ours = Str(L"labels.menu");
    for (auto const& base : items) {
        if (auto item = base.try_as<muxc::MenuFlyoutItem>()) {
            std::wstring text(item.Text());
            if ((!original.empty() && text == original) || text == ours) {
                item.Text(ours);  // Explorer listed it: only its name changes.
                return;
            }
        }
    }
    bool on = false;
    if (IShellBrowser* browser = BrowserOf(state->topLevel)) {
        SortSpec spec;
        if (ReadSortSpec(browser, &spec)) {
            on = group ? spec.grouped && IsEqualPropertyKey(spec.groupKey, PKEY_Keywords)
                       : !spec.columns.empty() && IsEqualPropertyKey(spec.columns[0].propkey, PKEY_Keywords);
        }
    }
    muxc::MenuFlyoutItem entry{nullptr};
    if (on) {
        muxc::RadioMenuFlyoutItem radio;
        radio.GroupName(L"ee-tags");
        radio.IsChecked(true);
        entry = radio;
    } else {
        entry = muxc::MenuFlyoutItem();
    }
    entry.Text(ours);
    Keep(entry, entry.Click(winrt::auto_revoke, [group](Inspectable const&, mux::RoutedEventArgs const&) {
        WindowState* now = StateForThisThread(false);
        if (!now || g_unloading) {
            return;
        }
        if (now->context && now->context->flyout) {
            now->context->flyout.Hide();
        }
        IShellBrowser* browser = BrowserOf(now->topLevel);
        IFolderView* view = browser ? FolderViewOf(browser) : nullptr;
        if (!view) {
            return;
        }
        now->specBeforeMenu = SortSpec{};
        ReadSortSpec(browser, &now->specBeforeMenu);
        IFolderView2* view2 = nullptr;
        if (SUCCEEDED(view->QueryInterface(IID_PPV_ARGS(&view2))) && view2) {
            HRESULT hr;
            if (group) {
                hr = view2->SetGroupBy(PKEY_Keywords, TRUE);
            } else {
                SORTCOLUMN column = {PKEY_Keywords, SORT_ASCENDING};
                hr = view2->SetSortColumns(&column, 1);
            }
            Wh_Log(L"%s by tags from the column menu, hr=0x%08lX", group ? L"grouped" : L"sorted", hr);
            view2->Release();
        }
        view->Release();
        if (now->on) {
            ULONGLONG at = GetTickCount64();
            now->specCheckAt = at + 300;
            now->postActionAt = at + 150;
        }
    }));
    // With the properties, before the first separator (the order and "More..." come after).
    uint32_t at = items.Size();
    for (uint32_t i = 0; i < items.Size(); i++) {
        if (items.GetAt(i).try_as<muxc::MenuFlyoutSeparator>()) {
            at = i;
            break;
        }
    }
    items.InsertAt(at, entry);
}
