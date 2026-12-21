// Appended to the mod source for "./build.sh try" and "./build.sh check": runs the extensions in a
// console program, without Windhawk or the new search box.
#include <fstream>
#include <io.h>
#include <fcntl.h>
static std::vector<std::wstring> Titles(std::wstring const& text, bool print, bool online) {
    std::vector<std::wstring> titles;
    for (auto& e : g_exts) {
        if (e.wants && !e.wants(text)) continue;
        if (e.online && !online) {  // --check: only whether it would have asked
            titles.push_back(L"(online: " + std::wstring(e.id) + L")");
            continue;
        }
        std::wstring json;
        try {
            json = e.items(text);
        } catch (...) {
            json = L"(threw an exception)";
        }
        wdj::JsonArray rows{nullptr};
        if (!wdj::JsonArray::TryParse(json, rows)) {
            wprintf(L"  %ls: invalid items JSON: %ls\n", e.id, json.c_str());
            titles.push_back(L"(invalid)");
            continue;
        }
        for (auto r : rows) {
            auto o = r.GetObject();
            titles.push_back(JStr(o, L"title"));
            if (print)
                wprintf(L"  [%ls] %ls\n      %ls\n      Enter: %ls%ls\n", e.id, titles.back().c_str(), JStr(o, L"subtitle").c_str(),
                        JStr(o, L"action").c_str(), o.HasKey(L"card") ? L"  (+ card)" : L"");
        }
    }
    return titles;
}
int wmain(int argc, wchar_t** argv) {
    _setmode(_fileno(stdout), _O_U8TEXT);
    winrt::init_apartment();
    g_alive = true;
    if (argc == 3 && !wcscmp(argv[1], L"--check")) {
        // Lines of "query => start of the first title", or "query =>" when nothing should answer.
        // Online extensions answer "(online: id)" here, without going online.
        std::ifstream f(argv[2]);
        int bad = 0, n = 0;
        for (std::string line; std::getline(f, line);) {
            std::wstring w = FromUtf8(line);
            if (!w.empty() && w.back() == L'\r') w.pop_back();
            size_t at = w.find(L"=>");
            if (w.empty() || w[0] == L';' || at == std::wstring::npos) continue;
            std::wstring query = Trim(w.substr(0, at)), want = Trim(w.substr(at + 2));
            auto got = Titles(query, false, false);
            n++;
            if (want.empty() ? got.empty() : !got.empty() && StartsWith(got[0], want.c_str())) continue;
            bad++;
            wprintf(L"FAIL  %ls\n      wanted \"%ls\", got \"%ls\"\n", query.c_str(), want.c_str(), got.empty() ? L"" : got[0].c_str());
        }
        wprintf(L"%d of %d passed\n", n - bad, n);
        return bad || !n ? 1 : 0;
    }
    for (int i = 1; i < argc; i++) {
        wprintf(L"%ls\n", argv[i]);
        if (Titles(argv[i], true, true).empty()) wprintf(L"  (nothing)\n");
    }
    return 0;
}
