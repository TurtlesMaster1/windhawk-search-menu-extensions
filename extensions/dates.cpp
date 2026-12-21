// @name     Dates
// @about    Countdowns, days between dates and dates from now. Knows the common holidays
// @try      days until christmas
// @try      90 days from now
// @try      week number
// @glyph    E787
// @default  on

// Days since 1970-01-01 in the Gregorian calendar, and back.
static long long DayNumber(int y, int m, int d) {
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    int yoe = (int)(y - era * 400), doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097 + (yoe * 365 + yoe / 4 - yoe / 100 + doy) - 719468;
}
static void FromDayNumber(long long z, int* y, int* m, int* d) {
    z += 719468;
    long long era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = (int)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    int doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    *d = doy - (153 * mp + 2) / 5 + 1;
    *m = mp < 10 ? mp + 3 : mp - 9;
    *y = (int)(yoe + era * 400) + (*m <= 2);
}
static int Weekday(long long n) { return (int)(((n + 4) % 7 + 7) % 7); }  // 0 = Sunday
static int DaysInMonth(int y, int m) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return days[m - 1] + (m == 2 && y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
}
static bool ValidDate(int y, int m, int d) { return y >= 1601 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= DaysInMonth(y, m); }
static long long Today() {
    SYSTEMTIME st;
    GetLocalTime(&st);
    return DayNumber(st.wYear, st.wMonth, st.wDay);
}
static std::wstring LongDate(long long n) {
    int y, m, d;
    FromDayNumber(n, &y, &m, &d);
    SYSTEMTIME st{(WORD)y, (WORD)m, (WORD)Weekday(n), (WORD)d};
    wchar_t b[96] = L"";
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_LONGDATE, &st, nullptr, b, 96, nullptr);
    return b;
}
static long long EasterDay(int y) {
    int a = y % 19, b = y / 100, c = y % 100, d = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3, h = (19 * a + b - d - g + 15) % 30;
    int i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7, m = (a + 11 * h + 22 * l) / 451, x = h + l - 7 * m + 114;
    return DayNumber(y, x / 31, x % 31 + 1);
}
static bool Holiday(std::wstring const& s, int y, long long* n) {
    struct Fixed { const wchar_t* names; int m, d; };
    static const Fixed fixed[] = {
        {L"|christmas|xmas|christmas day|", 12, 25}, {L"|christmas eve|", 12, 24}, {L"|boxing day|", 12, 26},
        {L"|new year|new years|new year's|new year's day|new years day|", 1, 1}, {L"|new year's eve|new years eve|", 12, 31},
        {L"|halloween|", 10, 31}, {L"|valentine's day|valentines day|valentines|valentine's|", 2, 14},
        {L"|st patrick's day|st patricks day|", 3, 17}, {L"|independence day|4th of july|fourth of july|", 7, 4}};
    for (auto& f : fixed)
        if (wcsstr(f.names, (L"|" + s + L"|").c_str())) return *n = DayNumber(y, f.m, f.d), true;
    if (s == L"easter" || s == L"easter sunday") return *n = EasterDay(y), true;
    if (s == L"thanksgiving" || s == L"thanksgiving day") {  // US: the fourth Thursday of November
        long long first = DayNumber(y, 11, 1);
        return *n = first + (4 - Weekday(first) + 7) % 7 + 21, true;
    }
    return false;
}
// A date without a year is its next occurrence (dir > 0) or its last one (dir < 0).
static bool ParseDate(std::wstring s, int dir, long long* out) {
    s = Trim(s);
    long long today = Today(), probe;
    int thisYear, tm, td;
    FromDayNumber(today, &thisYear, &tm, &td);
    if (s == L"today" || s == L"now") return *out = today, true;
    if (s == L"tomorrow") return *out = today + 1, true;
    if (s == L"yesterday") return *out = today - 1, true;
    auto nearest = [&](auto&& inYear) {  // inYear may fail for a year (Feb 29)
        for (int k = 0; k <= 8; k++) {
            long long n;
            if (inYear(thisYear + (dir > 0 ? k : -k), &n) && (dir > 0 ? n >= today : n <= today)) return *out = n, true;
        }
        return false;
    };
    if (Holiday(s, thisYear, &probe)) return nearest([&](int y, long long* n) { return Holiday(s, y, n); });
    static const wchar_t* const days[] = {L"sunday", L"monday", L"tuesday", L"wednesday", L"thursday", L"friday", L"saturday"};
    static const wchar_t* const months[] = {L"january", L"february", L"march", L"april", L"may", L"june",
                                            L"july", L"august", L"september", L"october", L"november", L"december"};
    auto isName = [](std::wstring const& w, const wchar_t* full) { return w == full || (w.size() == 3 && !wcsncmp(full, w.c_str(), 3)); };
    std::wstring w = StartsWith(s, L"next ") || StartsWith(s, L"last ") ? s.substr(5) : s;
    for (int i = 0; i < 7; i++)
        if (isName(w, days[i])) {
            int away = dir > 0 ? (i - Weekday(today) + 7) % 7 : (Weekday(today) - i + 7) % 7;
            return *out = today + dir * (away ? away : 7), true;
        }
    std::vector<int> nums;
    std::vector<size_t> digits;
    int month = 0;
    for (size_t i = 0; i < s.size();) {
        size_t b = i;
        if (iswdigit(s[i])) {
            while (i < s.size() && iswdigit(s[i])) i++;
            if (i - b > 4) return false;
            nums.push_back(_wtoi(s.substr(b, i - b).c_str()));
            digits.push_back(i - b);
            std::wstring suffix = s.substr(i, 2);  // "25th"
            if ((suffix == L"st" || suffix == L"nd" || suffix == L"rd" || suffix == L"th") && (i + 2 == s.size() || !iswalpha(s[i + 2]))) i += 2;
        } else if (iswalpha(s[i])) {
            while (i < s.size() && iswalpha(s[i])) i++;
            std::wstring word = s.substr(b, i - b);
            if (word == L"of" || word == L"the") continue;
            if (month) return false;
            for (int k = 0; k < 12; k++)
                if (isName(word, months[k]) || (k == 8 && word == L"sept")) month = k + 1;
            if (!month) return false;
        } else if (wcschr(L" ,-/.", s[i])) {
            i++;
        } else {
            return false;
        }
    }
    int y = 0, m = 0, d = 0;
    if (month) {  // "dec 25", "25 december 2026"
        if (nums.empty() || nums.size() > 2 || digits[0] > 2 || (nums.size() == 2 && digits[1] != 4)) return false;
        m = month, d = nums[0], y = nums.size() == 2 ? nums[1] : 0;
    } else if (nums.size() == 3 && digits[0] == 4) {  // 2026-12-25
        y = nums[0], m = nums[1], d = nums[2];
    } else if (nums.size() == 2 || (nums.size() == 3 && digits[2] == 4)) {  // 12/25 or 25/12, whichever the user's region uses
        wchar_t order[4] = L"0";
        GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_IDATE, order, 4);
        bool monthFirst = order[0] != L'1';
        m = nums[monthFirst ? 0 : 1], d = nums[monthFirst ? 1 : 0], y = nums.size() == 3 ? nums[2] : 0;
    } else {
        return false;
    }
    if (y) return ValidDate(y, m, d) && (*out = DayNumber(y, m, d), true);
    return nearest([&](int yy, long long* n) { return ValidDate(yy, m, d) && (*n = DayNumber(yy, m, d), true); });
}
static std::wstring WeeksAndDays(long long n) {
    if (n < 7) return L"";
    return L" · " + Plural(n / 7, L"week") + (n % 7 ? L" and " + Plural(n % 7, L"day") : L"");
}

static std::wstring Items(std::wstring const& text) {
    std::wstring t = Normalize(text), rest;
    long long a, b;
    auto answer = [](std::wstring const& title, std::wstring const& sub, std::wstring const& copy) {
        return L"[" + Item(L"date", title, sub, Glyph(0xE787), CopyAction(copy)) + L"]";
    };
    if (After(t, {L"how many days until ", L"how many days till ", L"how many days to ", L"how long until ", L"days until ", L"days till ", L"days to "}, &rest)) {
        if (!ParseDate(rest, 1, &a)) return kNothing;
        long long n = a - Today();
        if (n < 0) return answer(Plural(-n, L"day") + L" ago", LongDate(a) + WeeksAndDays(-n), std::to_wstring(-n));
        return answer(n == 0 ? L"That's today" : Plural(n, L"day") + L" to go", LongDate(a) + WeeksAndDays(n), std::to_wstring(n));
    }
    if (After(t, {L"how many days since ", L"how long since ", L"days since "}, &rest)) {
        if (!ParseDate(rest, -1, &a) || a > Today()) return kNothing;
        long long n = Today() - a;
        return answer(Plural(n, L"day"), L"Since " + LongDate(a) + WeeksAndDays(n), std::to_wstring(n));
    }
    if (After(t, {L"how many days between ", L"days between "}, &rest)) {
        size_t at = rest.find(L" and ");
        if (at == std::wstring::npos || !ParseDate(rest.substr(0, at), 1, &a) || !ParseDate(rest.substr(at + 5), 1, &b)) return kNothing;
        long long n = std::llabs(b - a);
        return answer(Plural(n, L"day"), LongDate(std::min(a, b)) + L" – " + LongDate(std::max(a, b)) + WeeksAndDays(n), std::to_wstring(n));
    }
    if (After(t, {L"what day is ", L"what day was ", L"what day of the week is "}, &rest))
        return ParseDate(rest, 1, &a) ? answer(LongDate(a), L"Enter to copy", LongDate(a)) : kNothing;
    if (t == L"week number" || t == L"what week is it") {
        long long n = Today(), thursday = n - (Weekday(n) + 6) % 7 + 3;  // ISO 8601: a week belongs to the year of its Thursday
        int y, m, d;
        FromDayNumber(thursday, &y, &m, &d);
        long long week = (thursday - DayNumber(y, 1, 1)) / 7 + 1;
        return answer(L"Week " + std::to_wstring(week), LongDate(n) + L" · ISO week of " + std::to_wstring(y), std::to_wstring(week));
    }
    // "90 days from now", "3 weeks ago", "in 6 months"
    int sign = Before(t, {L" from now", L" from today"}, &rest) || After(t, {L"in "}, &rest) ? 1 : Before(t, {L" ago"}, &rest) ? -1 : 0;
    if (!sign) return kNothing;
    wchar_t* end = nullptr;
    long long n = wcstol(rest.c_str(), &end, 10);
    if (end == rest.c_str() || n < 0 || n > 100000) return kNothing;
    std::wstring unit = Trim(end);
    if (unit.size() > 1 && unit.back() == L's') unit.pop_back();
    long long r;
    if (unit == L"day") {
        r = Today() + sign * n;
    } else if (unit == L"week") {
        r = Today() + sign * 7 * n;
    } else if (unit == L"month" || unit == L"year") {
        int y, m, d;
        FromDayNumber(Today(), &y, &m, &d);
        long long total = y * 12LL + (m - 1) + sign * (unit == L"year" ? 12 * n : n);
        if (total < 1601 * 12 || total >= 9999 * 12) return kNothing;
        y = (int)(total / 12), m = (int)(total % 12) + 1;
        r = DayNumber(y, m, std::min(d, DaysInMonth(y, m)));  // Jan 31 + 1 month = Feb 28
    } else {
        return kNothing;
    }
    if (r < DayNumber(1601, 1, 1) || r > DayNumber(9999, 12, 31)) return kNothing;
    return answer(LongDate(r), Plural(n, unit.c_str()) + (sign > 0 ? L" from today" : L" ago"), LongDate(r));
}
