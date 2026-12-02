// What the details pane shows for This PC, in place of a Tags section that makes no sense there: a few more rows in its table, after
// "Contains" (the device, its model, Windows, the processor, the memory, the graphics, how long it has been on), like the About
// page of Settings. Read from the registry and Windows' own calls, nothing that identifies the machine beyond its name: no serial
// number, no address. The values are read once, with the rest of the page; only the uptime is worked out when the page is made.

namespace {

std::wstring DeviceRegistryText(HKEY root, const wchar_t* key, const wchar_t* name) {
    wchar_t buffer[256] = L"";
    DWORD size = sizeof(buffer);
    if (RegGetValueW(root, key, name, RRF_RT_REG_SZ, nullptr, buffer, &size) != ERROR_SUCCESS) {
        return std::wstring();
    }
    std::wstring text = buffer;
    // The trademark marks make a name long for nothing ("Snapdragon(R) X Elite", "Qualcomm(R) Adreno(TM) GPU").
    for (const wchar_t* mark : {L"(R)", L"(TM)", L"(r)", L"(tm)"}) {
        for (size_t at; (at = text.find(mark)) != std::wstring::npos;) {
            text.erase(at, wcslen(mark));
        }
    }
    // Stray blanks at the ends and runs of them inside ("Intel Core i7   CPU").
    std::wstring tidy;
    for (wchar_t c : text) {
        if (c == L' ' && (tidy.empty() || tidy.back() == L' ')) {
            continue;
        }
        tidy += c;
    }
    while (!tidy.empty() && tidy.back() == L' ') {
        tidy.pop_back();
    }
    return tidy;
}

DWORD DeviceRegistryNumber(HKEY root, const wchar_t* key, const wchar_t* name) {
    DWORD value = 0;
    DWORD size = sizeof(value);
    if (RegGetValueW(root, key, name, RRF_RT_REG_DWORD, nullptr, &value, &size) != ERROR_SUCCESS) {
        return 0;
    }
    return value;
}

// A model name a maker left as a placeholder is no model.
bool DeviceNameIsGeneric(std::wstring const& text) {
    static const wchar_t* const generic[] = {L"System Product Name", L"To be filled by O.E.M.", L"Default string", L"System manufacturer",
                                             L"Not Applicable", L"None", L"O.E.M.", L"To Be Filled By O.E.M."};
    for (const wchar_t* name : generic) {
        if (_wcsicmp(text.c_str(), name) == 0) {
            return true;
        }
    }
    return text.empty();
}

const wchar_t* DeviceArchitecture() {
    SYSTEM_INFO info = {};
    GetNativeSystemInfo(&info);
    switch (info.wProcessorArchitecture) {
        case PROCESSOR_ARCHITECTURE_ARM64:
            return L"ARM64";
        case PROCESSOR_ARCHITECTURE_AMD64:
            return L"x64";
        case PROCESSOR_ARCHITECTURE_INTEL:
            return L"x86";
    }
    return L"";
}

// The display adapters that are present, from DXGI (the registry class key also keeps those of a card that was taken out), without
// the software ones (the basic render driver). Empty when DXGI does not answer.
std::vector<std::wstring> DeviceGraphicsFromDxgi() {
    std::vector<std::wstring> names;
    IDXGIFactory1* factory = nullptr;
    if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) || !factory) {
        return names;
    }
    IDXGIAdapter1* adapter = nullptr;
    for (UINT i = 0; factory->EnumAdapters1(i, &adapter) != DXGI_ERROR_NOT_FOUND; i++) {
        DXGI_ADAPTER_DESC1 desc = {};
        if (SUCCEEDED(adapter->GetDesc1(&desc)) && !(desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
            std::wstring name = desc.Description;
            for (const wchar_t* mark : {L"(R)", L"(TM)", L"(r)", L"(tm)"}) {
                for (size_t at; (at = name.find(mark)) != std::wstring::npos;) {
                    name.erase(at, wcslen(mark));
                }
            }
            if (!name.empty() && std::find(names.begin(), names.end(), name) == names.end()) {
                names.push_back(name);
            }
        }
        adapter->Release();
    }
    factory->Release();
    return names;
}

// The display adapters Windows lists in the registry, without the ones that are not a card or a chip (the basic and remote drivers):
// the fallback when DXGI does not answer.
std::vector<std::wstring> DeviceGraphicsNames() {
    std::vector<std::wstring> names = DeviceGraphicsFromDxgi();
    if (!names.empty()) {
        return names;
    }
    const wchar_t* classKey = L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}";
    for (int i = 0; i < 12; i++) {
        wchar_t sub[400];
        swprintf_s(sub, L"%s\\%04d", classKey, i);
        std::wstring name = DeviceRegistryText(HKEY_LOCAL_MACHINE, sub, L"DriverDesc");
        if (name.empty() || StrStrIW(name.c_str(), L"Basic") || StrStrIW(name.c_str(), L"Remote") || StrStrIW(name.c_str(), L"Virtual") ||
            StrStrIW(name.c_str(), L"Mirror") || StrStrIW(name.c_str(), L"Indirect")) {
            continue;
        }
        if (std::find(names.begin(), names.end(), name) == names.end()) {
            names.push_back(name);
        }
    }
    return names;
}

}  // namespace

// The rows of the "This device" table, for the page of This PC.
std::vector<PaneRow> DeviceInfoRows() {
    std::vector<PaneRow> rows;
    const wchar_t* biosKey = L"HARDWARE\\DESCRIPTION\\System\\BIOS";
    const wchar_t* versionKey = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";

    // The device: its name, and its model when the maker gave one.
    wchar_t host[256] = L"";
    DWORD hostLength = ARRAYSIZE(host);
    if (GetComputerNameExW(ComputerNameDnsHostname, host, &hostLength) && host[0]) {
        rows.push_back({Str(L"pane.device"), host});
    }
    std::wstring maker = DeviceRegistryText(HKEY_LOCAL_MACHINE, biosKey, L"SystemManufacturer");
    std::wstring product = DeviceRegistryText(HKEY_LOCAL_MACHINE, biosKey, L"SystemProductName");
    if (!DeviceNameIsGeneric(product)) {
        std::wstring model = product;
        // "Microsoft Corporation" + "Surface Laptop 7" reads better as the model alone; a maker not in the name is put in front.
        std::wstring firstWord = maker.substr(0, maker.find(L' '));
        if (!DeviceNameIsGeneric(maker) && !firstWord.empty() && !StrStrIW(product.c_str(), firstWord.c_str())) {
            model = maker + L" " + product;
        }
        rows.push_back({Str(L"pane.model"), model});
    }

    // Windows: the edition and version, and the build. The registry still says "Windows 10" in the edition of Windows 11.
    std::wstring edition = DeviceRegistryText(HKEY_LOCAL_MACHINE, versionKey, L"ProductName");
    std::wstring display = DeviceRegistryText(HKEY_LOCAL_MACHINE, versionKey, L"DisplayVersion");
    std::wstring build = DeviceRegistryText(HKEY_LOCAL_MACHINE, versionKey, L"CurrentBuildNumber");
    DWORD revision = DeviceRegistryNumber(HKEY_LOCAL_MACHINE, versionKey, L"UBR");
    if (_wtoi(build.c_str()) >= 22000) {
        size_t at = edition.find(L"Windows 10");
        if (at != std::wstring::npos) {
            edition.replace(at, 10, L"Windows 11");
        }
    }
    if (!edition.empty()) {
        std::wstring text = edition;
        if (!display.empty()) {
            text += L" " + display;
        }
        if (!build.empty()) {
            text += L", " + build + (revision ? L"." + std::to_wstring(revision) : std::wstring());
        }
        text += std::wstring(L", ") + DeviceArchitecture();
        rows.push_back({Str(L"pane.windows"), text});
    }

    // The processor, with its cores.
    std::wstring processor = DeviceRegistryText(HKEY_LOCAL_MACHINE, L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0", L"ProcessorNameString");
    int cores = 0, threads = 0;
    DWORD length = 0;
    GetLogicalProcessorInformationEx(RelationProcessorCore, nullptr, &length);
    if (length) {
        std::vector<uint8_t> buffer(length);
        if (GetLogicalProcessorInformationEx(RelationProcessorCore, (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)buffer.data(), &length)) {
            for (DWORD at = 0; at < length;) {
                auto* entry = (PSYSTEM_LOGICAL_PROCESSOR_INFORMATION_EX)(buffer.data() + at);
                if (entry->Relationship == RelationProcessorCore) {
                    cores++;
                    for (WORD g = 0; g < entry->Processor.GroupCount; g++) {
                        threads += (int)__builtin_popcountll((unsigned long long)entry->Processor.GroupMask[g].Mask);
                    }
                }
                at += entry->Size;
            }
        }
    }
    if (!processor.empty()) {
        std::wstring text = processor;
        if (cores > 0) {
            wchar_t count[64];
            swprintf_s(count, ARRAYSIZE(count), cores == 1 ? Str(L"pane.core") : Str(L"pane.cores"), cores);
            text += L", ";
            text += count;
            if (threads > cores) {
                swprintf_s(count, ARRAYSIZE(count), Str(L"pane.threads"), threads);
                text += L", ";
                text += count;
            }
        }
        rows.push_back({Str(L"pane.processor"), text});
    }

    // The memory that is installed (what the maker counts), else what Windows can use.
    ULONGLONG kilobytes = 0;
    double gigabytes = 0;
    if (GetPhysicallyInstalledSystemMemory(&kilobytes) && kilobytes) {
        gigabytes = kilobytes / 1048576.0;
    } else {
        MEMORYSTATUSEX status = {sizeof(status)};
        if (GlobalMemoryStatusEx(&status)) {
            gigabytes = status.ullTotalPhys / 1073741824.0;
        }
    }
    if (gigabytes > 0) {
        wchar_t text[48];
        double rounded = std::floor(gigabytes + 0.5);
        if (std::fabs(gigabytes - rounded) < 0.05 * rounded) {
            swprintf_s(text, ARRAYSIZE(text), L"%.0f GB", rounded);
        } else {
            swprintf_s(text, ARRAYSIZE(text), L"%.1f GB", gigabytes);
        }
        rows.push_back({Str(L"pane.memory"), text});
    }

    // The graphics: one line for each adapter.
    std::wstring graphics;
    for (auto const& name : DeviceGraphicsNames()) {
        graphics += (graphics.empty() ? L"" : L"\n") + name;
    }
    if (!graphics.empty()) {
        rows.push_back({Str(L"pane.graphics"), graphics});
    }
#ifdef EXTRAS_VERBOSE
    for (auto const& row : rows) {
        LogVerbose(L"device info: %s = %s", row.label.c_str(), row.value.c_str());
    }
#endif
    return rows;
}

// How long Windows has been running, short: "3 d 4 h", "4 h 12 min", "9 min".
std::wstring DeviceUptimeText() {
    ULONGLONG minutes = GetTickCount64() / 60000;
    ULONGLONG days = minutes / 1440, hours = (minutes / 60) % 24, rest = minutes % 60;
    wchar_t text[64];
    if (days > 0) {
        swprintf_s(text, ARRAYSIZE(text), Str(L"pane.up.days"), (unsigned long long)days, (unsigned long long)hours);
    } else if (hours > 0) {
        swprintf_s(text, ARRAYSIZE(text), Str(L"pane.up.hours"), (unsigned long long)hours, (unsigned long long)rest);
    } else {
        swprintf_s(text, ARRAYSIZE(text), Str(L"pane.up.minutes"), (unsigned long long)rest);
    }
    return text;
}
