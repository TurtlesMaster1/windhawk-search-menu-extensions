// ---------------------------------------------------------------------------
// Helpers for the extensions in extensions/ (see CONTRIBUTING.md)
// ---------------------------------------------------------------------------
static std::wstring Lower(std::wstring s) {
    if (!s.empty()) CharLowerBuffW(s.data(), (DWORD)s.size());
    return s;
}
static std::wstring Trim(std::wstring const& s) {
    size_t a = 0, b = s.size();
    while (a < b && s[a] == L' ') a++;
    while (b > a && s[b - 1] == L' ') b--;
    return s.substr(a, b - a);
}
static std::wstring Num(double v, int sig) {
    if (v == 0) v = 0;  // no "-0"
    wchar_t b[64];
    if (v == std::floor(v) && std::fabs(v) <= 9007199254740992.0)  // whole numbers up to 2^53 in full
        swprintf(b, 64, L"%.0f", v);
    else
        swprintf(b, 64, L"%.*g", sig, v);
    return b;
}

// Recursive-descent arithmetic: + - * / ^ ( ), "%" as percent or modulo, a few functions.
struct Calc {
    const wchar_t* p;
    bool ok = true;
    int ops = 0;    // operators and function calls seen; 0 means it was just a number
    int depth = 0;
    bool pct = false;      // the operand just parsed was a postfix "N%"
    bool termPct = false;  // the term just parsed was a single "N%"

    void Ws() { while (*p == L' ') p++; }
    static bool StartsOperand(wchar_t c) { return iswalnum(c) || c == L'(' || c == L'.'; }
    // A "%" that isn't followed by another operand is a postfix percent ("10 % 3" is a remainder).
    bool PostfixPercent() {
        const wchar_t* s = p;
        while (*s == L' ') s++;
        if (*s != L'%') return false;
        const wchar_t* after = s + 1;
        while (*after == L' ') after++;
        if (StartsOperand(*after)) return false;
        p = s + 1;
        ops++;
        return true;
    }
    // "50 + 10%" is 55: a percentage on the right takes that share of the left side, like a pocket
    // calculator, unless the left side is a percentage too ("20% + 5%" is 0.25, not 0.21).
    double Expr() {
        double v = Term();
        bool lhsPct = termPct;
        double mag = 0;
        for (;;) {
            Ws();
            bool minus = *p == L'-' || *p == 0x2212;
            if (*p != L'+' && !minus) return v;
            p++; ops++;
            double t = Term();
            bool tp = termPct;
            if (tp && !lhsPct) t *= v;
            double nv = minus ? v - t : v + t;
            // A sum that cancels ("45.30-20.10-25.20") leaves binary noise: snap it to 0. Whole numbers
            // don't have any, so "1e15+1-1e15" stays 1.
            mag = std::max({mag, std::fabs(v), std::fabs(t)});
            bool whole = v == std::floor(v) && t == std::floor(t);
            if (!whole && std::fabs(nv) < mag * 1e-14 && std::fabs(nv) < std::max(std::fabs(v), std::fabs(t)) * 1e-3) nv = 0;
            v = nv;
            lhsPct = lhsPct && tp;
        }
    }
    double Term() {
        double v = Unary();
        termPct = pct;
        for (;;) {
            Ws();
            wchar_t c = *p;
            if (c == L'*' || c == 0xD7) { p++; ops++; v *= Unary(); termPct = false; }
            else if (c == L'/' || c == 0xF7) { p++; ops++; v /= Unary(); termPct = false; }
            else if (c == L'%') { p++; ops++; v = std::fmod(v, Unary()); termPct = false; }  // "10 % 3"
            else return v;
        }
    }
    double Unary() {
        Ws();
        if (++depth > 64) { ok = false; return 0; }
        double v;
        bool isPct = false;
        if (*p == L'-' || *p == 0x2212) { p++; v = -Unary(); isPct = pct; }
        else if (*p == L'+') { p++; v = Unary(); isPct = pct; }
        else {
            v = Primary();
            if (PostfixPercent()) { v /= 100; isPct = true; }  // binds to this operand, before ^ * /
            Ws();
            if (*p == L'^') { p++; ops++; v = std::pow(v, Unary()); isPct = false; }
        }
        depth--;
        pct = isPct;
        return v;
    }
    double Primary() {
        Ws();
        if (*p == L'(') {
            p++;
            double v = Expr();
            Ws();
            if (*p == L')') p++; else ok = false;
            return v;
        }
        if (iswdigit(*p) || *p == L'.') {
            wchar_t* end = nullptr;
            double v;
            if (p[0] == L'0' && (p[1] == L'x' || p[1] == L'X')) v = (double)wcstoull(p + 2, &end, 16);
            else v = wcstod(p, &end);
            if (!end || end == p || (end == p + 2 && p[1] != L'.' && !iswdigit(p[1]))) { ok = false; return 0; }
            p = end;
            return v;
        }
        std::wstring name;
        while (iswalpha(*p) || (!name.empty() && iswdigit(*p))) name += (wchar_t)towlower(*p++);
        if (name.empty()) { ok = false; return 0; }
        Ws();
        if (*p != L'(') {
            if (name == L"pi") return 3.14159265358979323846;
            if (name == L"e") return 2.71828182845904523536;
            ok = false;
            return 0;
        }
        p++; ops++;
        double a = Expr();
        Ws();
        if (*p == L')') p++; else ok = false;
        if (name == L"sqrt") return std::sqrt(a);
        if (name == L"cbrt") return std::cbrt(a);
        if (name == L"abs") return std::fabs(a);
        auto clean = [](double x) { return std::fabs(x) < 1e-15 ? 0 : x; };  // sin(pi) is 0, not 1.22e-16
        if (name == L"sin") return clean(std::sin(a));
        if (name == L"cos") return clean(std::cos(a));
        if (name == L"tan") return clean(std::tan(a));
        if (name == L"asin") return std::asin(a);
        if (name == L"acos") return std::acos(a);
        if (name == L"atan") return std::atan(a);
        if (name == L"ln") return std::log(a);
        if (name == L"log") return std::log10(a);
        if (name == L"log2") return std::log2(a);
        if (name == L"exp") return std::exp(a);
        if (name == L"round") return std::round(a);
        if (name == L"floor") return std::floor(a);
        if (name == L"ceil") return std::ceil(a);
        ok = false;
        return 0;
    }
};

// needOps: a bare number isn't worth a result row.
static bool Evaluate(std::wstring const& text, bool needOps, double* out) {
    if (text.empty() || text.size() > 200) return false;
    Calc c{text.c_str()};
    double v = c.Expr();
    c.Ws();
    if (!c.ok || *c.p || (needOps && !c.ops) || !std::isfinite(v)) return false;
    *out = v;
    return true;
}

static std::wstring UrlEncode(std::wstring const& s) {
    int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    std::string u(n, 0);
    WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), u.data(), n, nullptr, nullptr);
    std::wstring r;
    for (unsigned char c : u) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') r += (wchar_t)c;
        else { wchar_t b[4]; swprintf(b, 4, L"%%%02X", c); r += b; }
    }
    return r;
}
static bool StartsWith(std::wstring const& s, const wchar_t* p) { return s.rfind(p, 0) == 0; }
static bool EndsWith(std::wstring const& s, const wchar_t* p) {
    size_t n = wcslen(p);
    return s.size() >= n && s.compare(s.size() - n, n, p) == 0;
}
// If s starts (After) or ends (Before) with one of the phrases, puts the rest in *rest and returns
// true, unless nothing is left. *rest may be s itself.
static bool After(std::wstring const& s, std::initializer_list<const wchar_t*> phrases, std::wstring* rest) {
    for (auto p : phrases)
        if (StartsWith(s, p)) {
            *rest = Trim(s.substr(wcslen(p)));
            return !rest->empty();
        }
    return false;
}
static bool Before(std::wstring const& s, std::initializer_list<const wchar_t*> phrases, std::wstring* rest) {
    for (auto p : phrases)
        if (EndsWith(s, p)) {
            *rest = Trim(s.substr(0, s.size() - wcslen(p)));
            return !rest->empty();
        }
    return false;
}
// Lowercase and trimmed. Curly apostrophes and a trailing question mark don't matter.
static std::wstring Normalize(std::wstring const& text) {
    std::wstring t = Lower(Trim(text));
    for (auto& c : t)
        if (c == 0x2019) c = L'\'';
    while (!t.empty() && (t.back() == L'?' || t.back() == L' ')) t.pop_back();
    return t;
}
static std::wstring TitleCase(std::wstring s) {
    for (size_t i = 0; i < s.size(); i++)
        if (i == 0 || s[i - 1] == L' ' || s[i - 1] == L'-') s[i] = (wchar_t)towupper(s[i]);
    return s;
}
static std::wstring Plural(long long n, const wchar_t* unit) { return std::to_wstring(n) + L" " + unit + (n == 1 ? L"" : L"s"); }

// A string setting, declared in an extension's settings block.
static std::wstring Setting(const wchar_t* name) {
    PCWSTR s = Wh_GetStringSetting(name);
    std::wstring r = Trim(s);
    Wh_FreeStringSetting(s);
    return r;
}

// --- Building results ---
static const wchar_t kNothing[] = L"[]";
// An icon from Segoe Fluent Icons.
static std::wstring Glyph(wchar_t code) {
    wchar_t b[32];
    swprintf(b, 32, L"{\"glyph\":\"\\u%04X\"}", code);
    return b;
}
// secret keeps the text out of clipboard history and cloud sync.
static std::wstring CopyAction(std::wstring const& text, bool secret = false) {
    return L"{\"type\":\"copy\",\"text\":" + JsonEscape(text) + (secret ? L",\"secret\":true}" : L"}");
}
static std::wstring OpenAction(std::wstring const& url) { return L"{\"type\":\"uri\",\"uri\":" + JsonEscape(url) + L"}"; }
static const wchar_t kNoAction[] = L"{\"type\":\"none\"}";
[[maybe_unused]] static const wchar_t kInvokeAction[] = L"{\"type\":\"callback\"}";  // calls the extension's Invoke(id)
// One row. extra is more item JSON, starting with a comma (tags, card: see docs/developers.md).
static std::wstring Item(std::wstring const& id, std::wstring const& title, std::wstring const& subtitle, std::wstring const& icon,
                         std::wstring const& action, double score = 1.0, std::wstring const& extra = L"") {
    return L"{\"id\":" + JsonEscape(id) + L",\"title\":" + JsonEscape(title) + L",\"subtitle\":" + JsonEscape(subtitle) +
           L",\"icon\":" + icon + L",\"score\":" + Num(score, 3) + L",\"action\":" + action + extra + L"}";
}
// An Adaptive Card shown under the selected row; body is its elements, comma-separated.
static std::wstring Card(std::wstring const& body) {
    return L",\"card\":{\"template\":{\"type\":\"AdaptiveCard\",\"version\":\"1.5\",\"body\":[" + body + L"]},\"data\":{}}";
}
static std::wstring CardText(std::wstring const& text, const wchar_t* more = L"") {
    return L"{\"type\":\"TextBlock\",\"text\":" + JsonEscape(text) + more + L"}";
}
// A small label at the end of the row, such as where the data came from.
static std::wstring Tag(std::wstring const& text) { return L",\"tags\":[{\"text\":" + JsonEscape(text) + L"}]"; }
static std::wstring Offline(const wchar_t* what) {
    return L"[" + Item(L"offline", std::wstring(what) + L" isn't available right now", L"Couldn't reach the service", Glyph(0xE783), kNoAction, 0.5) + L"]";
}

// --- Going online (only for extensions marked @online) ---
struct Http {
    HINTERNET h;
    explicit Http(HINTERNET x) : h(x) {}
    Http(Http const&) = delete;
    ~Http() { if (h) WinHttpCloseHandle(h); }
    operator HINTERNET() const { return h; }
};
static std::mutex g_cacheLock;
static HINTERNET g_session;  // shared, so connections are reused. Closed at uninit
// HTTPS GET, returns the status or 0. The timeouts are short because unloading the mod waits for it.
static int HttpGet(const wchar_t* host, std::wstring const& path, std::wstring* body) {
    if (!g_alive) return 0;  // unloading: don't start another request
    HINTERNET s;
    {
        std::lock_guard l(g_cacheLock);
        if (!g_session && (g_session = WinHttpOpen(L"WindhawkSearchExtensions", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, nullptr, nullptr, 0)))
            WinHttpSetTimeouts(g_session, 2000, 2000, 2000, 3000);
        s = g_session;
    }
    if (!s) return 0;
    Http c(WinHttpConnect(s, host, INTERNET_DEFAULT_HTTPS_PORT, 0));
    Http r(c ? WinHttpOpenRequest(c, L"GET", path.c_str(), nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE) : nullptr);
    DWORD status = 0, size = sizeof(status);
    if (!r || !WinHttpSendRequest(r, nullptr, 0, nullptr, 0, 0, 0) || !WinHttpReceiveResponse(r, nullptr) ||
        !WinHttpQueryHeaders(r, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &status, &size, nullptr)) {
        Wh_Log(L"%s: request failed (%lu)", host, GetLastError());
        return 0;
    }
    std::string data;
    ULONGLONG start = GetTickCount64();
    char buf[8192];
    for (DWORD n = 0;; data.append(buf, n)) {
        if (!WinHttpReadData(r, buf, sizeof(buf), &n)) return 0;
        if (!n) break;
        if (!g_alive || data.size() > 1024 * 1024 || GetTickCount64() - start > 5000) return 0;
    }
    *body = FromUtf8(data);
    return (int)status;
}
struct CacheEntry { ULONGLONG at; bool failed; std::wstring body; };
static std::map<std::wstring, CacheEntry> g_cache;  // plain strings; emptied at uninit
// HttpGet that remembers answers for maxAgeMs. A 404 is remembered too, as an empty body. After a
// failure it fails at once for 30 seconds, so a service that hangs isn't asked over and over.
static bool CachedGet(const wchar_t* host, std::wstring const& path, ULONGLONG maxAgeMs, std::wstring* body) {
    std::wstring key = host + path;
    {
        std::lock_guard l(g_cacheLock);
        auto it = g_cache.find(key);
        if (it != g_cache.end() && GetTickCount64() - it->second.at <= (it->second.failed ? 30000 : maxAgeMs)) {
            *body = it->second.body;
            return !it->second.failed;
        }
    }
    int status = HttpGet(host, path, body);
    bool failed = status != 200 && status != 404;
    if (status != 200) body->clear();
    std::lock_guard l(g_cacheLock);
    if (g_cache.size() > 200) g_cache.clear();
    g_cache[key] = {GetTickCount64(), failed, *body};
    return !failed;
}
static void ClearCache() {
    std::lock_guard l(g_cacheLock);
    if (g_session) WinHttpCloseHandle(g_session);
    g_session = nullptr;
    std::map<std::wstring, CacheEntry>().swap(g_cache);
}

