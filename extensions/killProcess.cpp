// @name     Kill process
// @about    Lists matching processes. Enter ends the selected one at once, so unsaved work in it is lost
// @try      kill notepad
// @glyph    E71A
// @default  on

static ULONGLONG ProcessCreated(HANDLE h) {
    FILETIME c{}, e, k, u;
    return GetProcessTimes(h, &c, &e, &k, &u) ? ((ULONGLONG)c.dwHighDateTime << 32) | c.dwLowDateTime : 0;
}

// "kill <part of a process name>": Enter ends that process. Nothing is listed until two letters are
// typed, so "kill" + Enter can't end something by accident, and "kill e" doesn't list half the machine.
static std::wstring Items(std::wstring const& text) {
    std::wstring t = Lower(Trim(text));
    std::wstring filter = t.rfind(L"kill ", 0) == 0 ? Trim(t.substr(5)) : L"";
    if (filter.size() > 4 && filter.compare(filter.size() - 4, 4, L".exe") == 0) filter.resize(filter.size() - 4);
    if (filter.size() < 2) {
        return kNothing;
    }
    struct Proc { DWORD pid; ULONGLONG created; std::wstring name, path; SIZE_T mem; int tier; };
    std::vector<Proc> procs;
    DWORD self = GetCurrentProcessId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32W pe{sizeof(pe)};
        for (BOOL ok = Process32FirstW(snap, &pe); ok; ok = Process32NextW(snap, &pe)) {
            if (pe.th32ProcessID <= 4 || pe.th32ProcessID == self) continue;  // never the search host itself
            // Match the name without ".exe", so "exe" or "." doesn't match every process.
            std::wstring base = Lower(pe.szExeFile);
            if (size_t dot = base.rfind(L'.'); dot != std::wstring::npos && dot > 0) base.resize(dot);
            size_t at = base.find(filter);
            if (at == std::wstring::npos) continue;
            // The exact name first, then names that start with it, then matches after a separator.
            int tier = base.size() == filter.size() ? 0 : at == 0 ? 1 : (wcschr(L"-_. ", base[at - 1]) ? 2 : 3);
            // Only list what we could actually end.
            HANDLE h = OpenProcess(PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
            if (!h) continue;
            Proc p{pe.th32ProcessID, ProcessCreated(h), pe.szExeFile, L"", 0, tier};
            PROCESS_MEMORY_COUNTERS pmc{sizeof(pmc)};
            if (K32GetProcessMemoryInfo(h, &pmc, sizeof(pmc))) p.mem = pmc.WorkingSetSize;
            wchar_t path[MAX_PATH];
            DWORD n = MAX_PATH;
            if (QueryFullProcessImageNameW(h, 0, path, &n)) p.path = path;
            CloseHandle(h);
            procs.push_back(std::move(p));
        }
        CloseHandle(snap);
    }
    std::stable_sort(procs.begin(), procs.end(), [](Proc const& a, Proc const& b) {
        return a.tier != b.tier ? a.tier < b.tier : a.mem > b.mem;  // the best name match first, then the biggest
    });
    if (procs.size() > 8) procs.resize(8);
    std::wstring json = L"[";
    double score = 0.9;  // in that order
    for (auto& p : procs) {
        wchar_t sub[128];
        swprintf(sub, 128, L"PID %lu \u00b7 %.0f MB \u00b7 Enter to end it", p.pid, p.mem / 1048576.0);
        if (json.size() > 1) json += L",";
        json += L"{\"id\":\"" + std::to_wstring(p.pid) + L":" + std::to_wstring(p.created) + L"\",\"title\":" + JsonEscape(L"End " + p.name) +
                L",\"subtitle\":" + JsonEscape(sub) + L",\"icon\":" +
                (p.path.empty() ? std::wstring(L"{\"glyph\":\"\\uE71A\"}") : L"{\"path\":" + JsonEscape(p.path) + L"}") +
                L",\"score\":" + Num(score, 3) + L"}";
        score -= 0.01;
    }
    return json + L"]";
}
// The id is "<pid>:<creation time>": PIDs are reused, so make sure it's still the listed process.
static void Invoke(std::wstring const& item) {
    wchar_t* end = nullptr;
    DWORD pid = wcstoul(item.c_str(), &end, 10);
    ULONGLONG created = end && *end == L':' ? wcstoull(end + 1, nullptr, 10) : 0;
    if (pid <= 4 || pid == GetCurrentProcessId() || !created) return;
    HANDLE h = OpenProcess(PROCESS_TERMINATE | PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return;
    bool same = ProcessCreated(h) == created;
    BOOL ok = same && TerminateProcess(h, 1);
    CloseHandle(h);
    Wh_Log(L"kill %lu: %s", pid, ok ? L"ok" : same ? L"failed" : L"process changed");
}

