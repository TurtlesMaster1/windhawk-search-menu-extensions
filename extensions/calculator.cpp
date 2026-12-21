// @name     Calculator
// @about    Sums, percentages, powers and functions. Enter copies the result
// @try      12*7.5
// @try      sqrt(2)
// @try      18% of 250
// @glyph    E8EF
// @default  on

// Digit groups joined by - or /, like "2026-11-11", "11/10/2026", "555-123-4567" or "0800-123-456":
// dates, phone numbers and IDs, not sums. Two or more separators, or a group with a leading zero.
static bool IsDateLike(std::wstring const& t) {
    size_t start = !t.empty() && t[0] == L'+' ? 1 : 0, seps = 0;
    for (size_t k = start; k <= t.size(); k++) {
        if (k == t.size() || t[k] == L'-' || t[k] == L'/') {
            size_t len = k - start;
            if (len == 0) return false;
            if (len > 1 && t[start] == L'0') return true;
            if (k < t.size()) seps++;
            start = k + 1;
        } else if (t[k] < L'0' || t[k] > L'9') {
            return false;
        }
    }
    return seps >= 2;
}

static std::wstring Items(std::wstring const& text) {
    std::wstring t = Trim(text);
    bool forced = !t.empty() && t[0] == L'=';  // "=2026-11-11" is always a sum
    if (forced) t = Trim(t.substr(1));
    if (!t.empty() && t.back() == L'=') t = Trim(t.substr(0, t.size() - 1));  // "1+1="
    std::wstring sum = t;
    if (size_t of = Lower(sum).find(L"% of "); of != std::wstring::npos) sum.replace(of + 1, 4, L" * ");  // "18% of 250"
    double v;
    if ((!forced && IsDateLike(t)) || !Evaluate(sum, true, &v)) return kNothing;
    std::wstring value = Num(v, 12);
    return L"[" + Item(L"result", L"= " + value, t + L" · Enter to copy", Glyph(0xE8EF), CopyAction(value)) + L"]";
}
