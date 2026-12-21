// ---------------------------------------------------------------------------
// Custom commands
// ---------------------------------------------------------------------------
// Custom commands from the settings: keyword -> program, file or URL. "{query}" stands for
// whatever is typed after the keyword.
struct CustomCommand { std::wstring keyword, title, command, args; };
static std::mutex g_commandsLock;
static std::vector<CustomCommand> g_commands;  // plain strings

static std::wstring FillQuery(std::wstring s, std::wstring const& query) {
    for (size_t i = 0; (i = s.find(L"{query}", i)) != std::wstring::npos; i += query.size()) s.replace(i, 7, query);
    return s;
}
static bool HasQuery(std::wstring const& s) { return s.find(L"{query}") != std::wstring::npos; }
// {query} in the arguments goes in as typed, so several words are several arguments, as on a command
// line (wrap it in quotes, "{query}", to keep them together). Inside a URL it is percent-encoded.
static std::wstring FillArgs(std::wstring s, std::wstring const& query) {
    for (size_t i = 0; (i = s.find(L"{query}", i)) != std::wstring::npos;) {
        std::wstring with = s.substr(0, i).find(L"://") != std::wstring::npos ? UrlEncode(query) : query;
        s.replace(i, 7, with);
        i += with.size();
    }
    return s;
}

static void CommandsQuery(UINT64 q, std::wstring const& text) {
    std::wstring t = Trim(text), lt = Lower(t), json = L"[";
    std::vector<CustomCommand> cmds;
    {
        std::lock_guard l(g_commandsLock);
        cmds = g_commands;
    }
    for (size_t i = 0; i < cmds.size() && !lt.empty(); i++) {
        auto& c = cmds[i];
        std::wstring kw = Lower(c.keyword), rest;
        if (HasQuery(c.command) || HasQuery(c.args)) {
            // "g cats": the keyword, then the text to pass on. The bare keyword shows nothing.
            if (lt.rfind(kw + L" ", 0) != 0) continue;
            rest = Trim(t.substr(kw.size()));
            if (rest.empty()) continue;
        } else {
            // No {query}: the keyword, or the start of it, or part of the title (its placeholder doesn't count).
            std::wstring plainTitle = Lower(FillQuery(c.title, L""));
            if (lt != kw && (lt.size() < 2 || (kw.rfind(lt, 0) != 0 && plainTitle.find(lt) == std::wstring::npos))) continue;
        }
        bool url = c.command.find(L"://") != std::wstring::npos;
        std::wstring command = FillQuery(c.command, url ? UrlEncode(rest) : rest), args = FillArgs(c.args, rest);
        std::wstring title = Trim(FillQuery(c.title.empty() ? c.command : c.title, rest));
        if (json.size() > 1) json += L",";
        json += L"{\"id\":\"c" + std::to_wstring(i) + L"\",\"title\":" + JsonEscape(title) + L",\"subtitle\":" +
                JsonEscape(args.empty() ? command : command + L" " + args) + L",\"icon\":{\"glyph\":\"" +
                (url ? L"\\uE774" : L"\\uE756") + L"\"},\"score\":1.0,\"action\":{\"type\":\"run\",\"command\":" +
                JsonEscape(command) + L",\"args\":" + JsonEscape(args) + L"}}";
    }
    SubmitResults(q, json + L"]", TRUE);
}

static std::wstring StringSetting(const wchar_t* fmt, int i) {
    PCWSTR s = Wh_GetStringSetting(fmt, i);
    std::wstring r = s;
    Wh_FreeStringSetting(s);
    return r;
}
static void LoadCommands() {
    std::vector<CustomCommand> cmds;
    int blanks = 0;  // a cleared entry keeps its place in the settings list: skip it, and a long run ends the list
    for (int i = 0; i < 200 && blanks < 16; i++) {
        CustomCommand c{Trim(StringSetting(L"commands[%d].keyword", i)), StringSetting(L"commands[%d].title", i),
                        Trim(StringSetting(L"commands[%d].command", i)), StringSetting(L"commands[%d].args", i)};
        if (c.keyword.empty() && c.command.empty()) {
            blanks++;
            continue;
        }
        blanks = 0;
        if (!c.keyword.empty() && !c.command.empty()) cmds.push_back(std::move(c));
    }
    std::lock_guard l(g_commandsLock);
    g_commands.swap(cmds);
}

