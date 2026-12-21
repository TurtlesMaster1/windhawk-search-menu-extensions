// @name     Passwords, dice and coins
// @about    Strong passwords, random numbers, dice rolls, coin flips and GUIDs
// @try      new password
// @try      roll 2d6
// @try      flip a coin
// @try      random 1-50
// @glyph    E8B1
// @default  on

// Uniform in [0, n), from the system's cryptographic generator, without modulo bias.
static bool RandomBelow(UINT32 n, UINT32* out) {
    UINT32 limit = 0xFFFFFFFFu - 0xFFFFFFFFu % n, v;
    do {
        if (BCryptGenRandom(nullptr, (PUCHAR)&v, sizeof(v), BCRYPT_USE_SYSTEM_PREFERRED_RNG) < 0) return false;
    } while (v >= limit);
    *out = v % n;
    return true;
}
static bool IsNumber(std::wstring const& s, size_t maxDigits) {
    return !s.empty() && s.size() <= maxDigits && s.find_first_not_of(L"0123456789") == std::wstring::npos;
}
static std::wstring Row(const wchar_t* id, std::wstring const& result, std::wstring const& sub) {
    return L"[" + Item(id, result, sub + L" · Enter to copy", Glyph(0xE8B1), CopyAction(result)) + L"]";
}
static std::wstring Password(size_t length) {
    // No look-alikes (0/O, 1/l/I), and at least one of each kind.
    static const wchar_t kChars[] = L"abcdefghijkmnopqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789!#$%&*+-=?@_";
    for (int tries = 0; tries < 1000; tries++) {
        std::wstring pw;
        bool lower = false, upper = false, digit = false, sign = false;
        while (pw.size() < length) {
            UINT32 v;
            if (!RandomBelow(ARRAYSIZE(kChars) - 1, &v)) return L"";
            wchar_t c = kChars[v];
            pw += c;
            (c >= L'a' && c <= L'z' ? lower : c >= L'A' && c <= L'Z' ? upper : c >= L'0' && c <= L'9' ? digit : sign) = true;
        }
        if (lower && upper && digit && sign) return pw;
    }
    return L"";
}

static std::wstring Items(std::wstring const& text) {
    std::wstring t = Normalize(text), rest;
    UINT32 v;
    if (t == L"flip a coin" || t == L"flip coin" || t == L"coin flip" || t == L"coin toss" || t == L"heads or tails")
        return RandomBelow(2, &v) ? Row(L"coin", v ? L"Heads" : L"Tails", L"Coin flip") : kNothing;
    if (t == L"guid" || t == L"uuid" || t == L"new guid" || t == L"new uuid") {
        GUID g;
        wchar_t s[64];
        if (FAILED(CoCreateGuid(&g)) || !StringFromGUID2(g, s, 64)) return kNothing;
        return Row(L"guid", Lower(std::wstring(s + 1, wcslen(s) - 2)), L"New GUID");
    }
    // A bare "password" is left alone: that's someone looking for a setting or an app.
    bool named = t == L"new password" || t == L"generate password" || t == L"random password" || t == L"password generator";
    if (named || After(t, {L"new password ", L"generate password ", L"random password ", L"password "}, &rest)) {
        if (!named && !IsNumber(rest, 3)) return kNothing;
        int n = named ? 20 : _wtoi(rest.c_str());
        if (n < 8 || n > 128) return kNothing;
        std::wstring pw = Password(n);
        if (pw.empty()) return kNothing;
        return L"[" + Item(L"password", pw, L"New password, " + std::to_wstring(n) + L" characters · Enter to copy, kept out of clipboard history",
                           Glyph(0xE8D7), CopyAction(pw, true)) + L"]";
    }
    // "roll a die", "roll 2d6", "d20"
    std::wstring dice = t;
    if (After(t, {L"roll a ", L"roll "}, &rest)) dice = rest == L"die" || rest == L"dice" ? L"1d6" : rest;
    if (size_t d = dice.find(L'd'); d != std::wstring::npos && (d == 0 || IsNumber(dice.substr(0, d), 2)) && IsNumber(dice.substr(d + 1), 4)) {
        int count = d ? _wtoi(dice.c_str()) : 1, sides = _wtoi(dice.c_str() + d + 1), sum = 0;
        if (count < 1 || count > 20 || sides < 2) return kNothing;
        std::wstring each;
        for (int i = 0; i < count; i++) {
            if (!RandomBelow(sides, &v)) return kNothing;
            sum += v + 1;
            each += (i ? L" + " : L"") + std::to_wstring(v + 1);
        }
        std::wstring name = L"Rolled " + std::to_wstring(count) + L"d" + std::to_wstring(sides);
        return Row(L"dice", std::to_wstring(sum), count > 1 ? name + L": " + each : name);
    }
    // "random number", "random 1-50", "random number between 1 and 50"
    long long lo = 1, hi = 100;
    if (t != L"random number") {
        if (!After(t, {L"random number between ", L"random number from ", L"random number ", L"random "}, &rest)) return kNothing;
        size_t at = rest.find_first_not_of(L"0123456789");
        std::wstring second;
        if (at == std::wstring::npos || at == 0 || !After(rest.substr(at), {L" and ", L" to ", L" - ", L"-", L" "}, &second)) return kNothing;
        std::wstring first = rest.substr(0, at);
        if (!IsNumber(first, 9) || !IsNumber(second, 9)) return kNothing;
        lo = _wtoi64(first.c_str()), hi = _wtoi64(second.c_str());
        if (lo > hi) std::swap(lo, hi);
    }
    if (!RandomBelow((UINT32)(hi - lo + 1), &v)) return kNothing;
    return Row(L"number", std::to_wstring(lo + v), L"Random number from " + std::to_wstring(lo) + L" to " + std::to_wstring(hi));
}
