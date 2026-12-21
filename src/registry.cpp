// ---------------------------------------------------------------------------
// Extensions: one search provider each, switched on and off by the "features" settings
// ---------------------------------------------------------------------------
struct Ext {
    const wchar_t* id;
    const wchar_t* name;
    const wchar_t* about;
    const wchar_t* glyph;
    bool online;
    bool (*wants)(std::wstring const& text);          // is this text for the extension? (optional when offline)
    std::wstring (*items)(std::wstring const& text);  // the rows, as items JSON
    void (*invoke)(std::wstring const& item);         // optional
    std::atomic<UINT64> handle{0}, latest{0};
};
//@@EXTENSIONS@@

static void ExtQuery(Ext& e, UINT64 q, std::wstring const& text) {
    e.latest = q;
    std::wstring r = kNothing;
    bool wanted = !e.wants || e.wants(text);
    ULONGLONG start = GetTickCount64();
    // Windows only sends a query once typing has paused. Online, wait a little longer, and don't ask
    // if a newer query replaced this one.
    if (e.online && wanted) {
        Sleep(100);
        wanted = g_alive && e.latest == q && FindQuery(q);
    }
    if (wanted) {
        try {
            r = e.items(text);
        } catch (...) {  // such as an online answer in an unknown shape
            Wh_Log(L"[%s] failed on this query", e.id);
        }
    }
    SubmitResults(q, r, TRUE);
    // Now and then Windows leaves out an answer that comes in after its other results. When this one had
    // to be fetched, have Windows ask this extension again; the answer is remembered by now.
    if (e.online && r != kNothing && e.latest == q && GetTickCount64() - start > 250) NotifyChanged(e.handle);
}

static UINT64 RegisterBuiltIn(std::wstring const& id, const wchar_t* name, const wchar_t* about, const wchar_t* glyph, ProviderCallbacks cb) {
    std::wstring err;
    UINT64 h = RegisterProvider(L"{\"id\":" + JsonEscape(L"builtin." + id) + L",\"name\":" + JsonEscape(name) + L",\"description\":" + JsonEscape(about) +
                                    L",\"glyph\":" + JsonEscape(glyph) + L"}",
                                std::move(cb), &err);
    if (!h) Wh_Log(L"built-in %s failed: %s", id.c_str(), err.c_str());
    return h;
}
static void SyncExt(Ext& e, bool want) {
    if (want && !e.handle) {
        ProviderCallbacks cb;
        cb.onQuery = [&e](UINT64 q, std::wstring const& text, std::wstring const&) { ExtQuery(e, q, text); };
        if (e.invoke)
            cb.onInvoke = [&e](std::wstring const& item, std::wstring const&, std::wstring const&, std::wstring const&) { e.invoke(item); };
        e.handle = RegisterBuiltIn(e.id, e.name, e.about, e.glyph, std::move(cb));
    } else if (!want) {
        if (UINT64 h = e.handle.exchange(0)) UnregisterProvider(h);
    }
}
static std::atomic<UINT64> g_customHandle{0};
static void SyncCommands(bool want) {
    if (want && !g_customHandle) {
        ProviderCallbacks cb;
        cb.onQuery = [](UINT64 q, std::wstring const& text, std::wstring const&) { CommandsQuery(q, text); };
        static const wchar_t kIcon[] = {0xE756, 0};
        g_customHandle = RegisterBuiltIn(L"commands", L"Custom commands", L"Keywords from the mod settings", kIcon, std::move(cb));
    } else if (!want) {
        if (UINT64 h = g_customHandle.exchange(0)) UnregisterProvider(h);
    }
}

