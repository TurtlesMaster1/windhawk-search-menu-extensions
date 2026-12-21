// @name     Dictionary
// @about    English definitions
// @try      define serendipity
// @try      ephemeral meaning
// @glyph    E82D
// @default  off
// @online   sends the word to `api.dictionaryapi.dev` ([Free Dictionary API](https://dictionaryapi.dev), definitions from Wiktionary, CC BY-SA). Answers are kept for 24 hours

static bool Parse(std::wstring const& text, std::wstring* word) {
    std::wstring t = Normalize(text);
    if (!After(t, {L"define ", L"definition of ", L"meaning of "}, word) && !Before(t, {L" definition", L" meaning"}, word)) return false;
    if (word->size() < 2 || word->size() > 40) return false;
    for (wchar_t c : *word)
        if (!iswalpha(c) && c != L'-' && c != L'\'' && c != L' ') return false;
    return true;
}

static bool Wants(std::wstring const& text) {
    std::wstring word;
    return Parse(text, &word);
}
static std::wstring Items(std::wstring const& text) {
    std::wstring word, body, json = L"[";
    if (!Parse(text, &word)) return kNothing;
    if (!CachedGet(L"api.dictionaryapi.dev", L"/api/v2/entries/en/" + UrlEncode(word), 24 * 3600 * 1000ULL, &body)) return Offline(L"The dictionary");
    wdj::JsonArray entries{nullptr};
    if (body.empty() || !wdj::JsonArray::TryParse(body, entries)) return kNothing;
    std::vector<std::wstring> kinds;  // one row per part of speech
    for (auto e : entries) {
        auto entry = e.GetObject();
        std::wstring phonetic = JStr(entry, L"phonetic");
        if (!entry.HasKey(L"meanings")) continue;
        for (auto me : entry.GetNamedArray(L"meanings")) {
            auto m = me.GetObject();
            std::wstring kind = JStr(m, L"partOfSpeech"), first, list;
            if (kinds.size() >= 3 || std::find(kinds.begin(), kinds.end(), kind) != kinds.end() || !m.HasKey(L"definitions")) continue;
            int n = 0;
            for (auto de : m.GetNamedArray(L"definitions")) {
                std::wstring def = JStr(de.GetObject(), L"definition");
                if (def.empty() || n == 4) continue;
                if (!n++) first = def;
                list += (n > 1 ? L"," : L"") + CardText(std::to_wstring(n) + L". " + def, L",\"wrap\":true,\"spacing\":\"Small\"");
            }
            if (!n) continue;
            if (!kinds.empty()) json += L",";
            json += Item(L"def" + std::to_wstring(kinds.size()), JStr(entry, L"word", word) + L" (" + kind + L")" + (phonetic.empty() ? L"" : L"  " + phonetic),
                         first, Glyph(0xE82D), CopyAction(first), 1.0 - kinds.size() * 0.01, Tag(L"Wiktionary") + Card(list));
            kinds.push_back(kind);
        }
    }
    return json + L"]";
}
