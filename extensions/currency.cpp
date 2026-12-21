// @name     Currency converter
// @about    Converts between 160 currencies at today's rate
// @try      100 usd in eur
// @try      $50 to pounds
// @glyph    E8C7
// @default  off
// @online   downloads a table of rates from `open.er-api.com` ([Exchange Rate API](https://www.exchangerate-api.com)), kept for 6 hours. It isn't told what you convert

/* @settings
- homeCurrency: ""
  $name: Your currency
  $description: Used when you type just an amount, like "$50". A code such as USD or EUR. Leave empty to use the one from Windows
*/

static const wchar_t kCodes[] =
    L"USD AED AFN ALL AMD ANG AOA ARS AUD AWG AZN BAM BBD BDT BGN BHD BIF BMD BND BOB BRL BSD BTN BWP BYN "
    L"BZD CAD CDF CHF CLF CLP CNH CNY COP CRC CUP CVE CZK DJF DKK DOP DZD EGP ERN ETB EUR FJD FKP FOK GBP "
    L"GEL GGP GHS GIP GMD GNF GTQ GYD HKD HNL HRK HTG HUF IDR ILS IMP INR IQD IRR ISK JEP JMD JOD JPY KES "
    L"KGS KHR KID KMF KRW KWD KYD KZT LAK LBP LKR LRD LSL LYD MAD MDL MGA MKD MMK MNT MOP MRU MUR MVR MWK "
    L"MXN MYR MZN NAD NGN NIO NOK NPR NZD OMR PAB PEN PGK PHP PKR PLN PYG QAR RON RSD RUB RWF SAR SBD SCR "
    L"SDG SEK SGD SHP SLE SLL SOS SRD SSP STN SYP SZL THB TJS TMT TND TOP TRY TTD TVD TWD TZS UAH UGX UYU "
    L"UZS VES VND VUV WST XAF XCD XCG XDR XOF XPF YER ZAR ZMW ZWG ZWL";
struct CurrencyName { const wchar_t* names; const wchar_t* code; };
static const CurrencyName kNames[] = {
    {L"|$|us$|dollar|dollars|buck|bucks|us dollar|us dollars|", L"USD"}, {L"|€|euro|euros|", L"EUR"},
    {L"|£|pound|pounds|quid|pound sterling|british pounds|", L"GBP"}, {L"|¥|yen|japanese yen|", L"JPY"},
    {L"|₹|rupee|rupees|indian rupees|", L"INR"}, {L"|₩|won|korean won|", L"KRW"}, {L"|yuan|rmb|renminbi|", L"CNY"},
    {L"|c$|ca$|canadian dollar|canadian dollars|", L"CAD"}, {L"|a$|au$|australian dollar|australian dollars|", L"AUD"},
    {L"|nz$|new zealand dollars|", L"NZD"}, {L"|hk$|hong kong dollars|", L"HKD"}, {L"|s$|singapore dollars|", L"SGD"},
    {L"|swiss franc|swiss francs|franc|francs|", L"CHF"}, {L"|mexican peso|mexican pesos|", L"MXN"}, {L"|r$|real|reais|", L"BRL"},
    {L"|₽|ruble|rubles|", L"RUB"}, {L"|₺|lira|", L"TRY"}, {L"|₪|shekel|shekels|", L"ILS"}, {L"|₴|hryvnia|", L"UAH"},
    {L"|₱|philippine pesos|", L"PHP"}, {L"|฿|baht|", L"THB"}, {L"|₫|dong|", L"VND"}, {L"|zł|zloty|", L"PLN"}, {L"|rand|", L"ZAR"}};
// *common: a name, a symbol or a big currency, so "50 usd" is safe to answer without "to ...".
static std::wstring Code(std::wstring const& name, bool* common = nullptr) {
    if (common) *common = true;
    if (name.empty() || name.find(L'|') != std::wstring::npos) return L"";
    for (auto& c : kNames)
        if (wcsstr(c.names, (L"|" + name + L"|").c_str())) return c.code;
    std::wstring up = name;
    CharUpperBuffW(up.data(), (DWORD)up.size());
    if (name.size() != 3 || name.find(L' ') != std::wstring::npos || !wcsstr(kCodes, up.c_str())) return L"";
    if (common) *common = wcsstr(L"USD EUR GBP JPY CAD AUD CHF CNY INR KRW MXN BRL NZD SEK NOK DKK SGD HKD", up.c_str()) != nullptr;
    return up;
}
// "$1,200", "50 eur", "usd 20", "10k yen", or just "usd" (one of it).
static bool ParseMoney(std::wstring const& s, double* amount, std::wstring* code, bool* common, bool* hasNumber) {
    size_t a = s.find_first_of(L"0123456789.");
    *hasNumber = a != std::wstring::npos;
    std::wstring name = s, num = L"1";
    double scale = 1;
    if (*hasNumber) {
        size_t b = s.find_last_of(L"0123456789.") + 1;
        num = s.substr(a, b - a);
        std::wstring before = Trim(s.substr(0, a)), after = Trim(s.substr(b));
        if (!after.empty() && (after[0] == L'k' || after[0] == L'm') && (after.size() == 1 || after[1] == L' ')) {  // "10k usd", "$10k"
            scale = after[0] == L'k' ? 1e3 : 1e6;
            after = Trim(after.substr(1));
        }
        if (!before.empty() && !after.empty()) return false;
        name = before.empty() ? after : before;
    }
    for (size_t i = 0; (i = num.find(L',', i)) != std::wstring::npos;) {  // thousands separators
        size_t e = i + 1;
        while (e < num.size() && iswdigit(num[e])) e++;
        if (e - i != 4) return false;
        num.erase(i, 1);
    }
    *code = Code(name, common);
    if (code->empty() || !Evaluate(num, false, amount)) return false;
    *amount *= scale;
    return *amount >= 0 && std::isfinite(*amount);
}
struct Ask { double amount; std::wstring from, to; };
static bool Parse(std::wstring const& text, Ask* ask) {
    std::wstring t = Normalize(text), left = t, right;
    for (auto sep : {L" to ", L" into ", L" in "})
        if (size_t at = t.rfind(sep); at != std::wstring::npos) {
            left = Trim(t.substr(0, at)), right = Trim(t.substr(at + wcslen(sep)));
            break;
        }
    bool common, hasNumber;
    if (left.empty() || !ParseMoney(left, &ask->amount, &ask->from, &common, &hasNumber)) return false;
    if (!right.empty()) {
        ask->to = Code(right);
    } else {  // "$50": into the user's own currency
        if (!hasNumber || !common) return false;
        ask->to = Code(Lower(Setting(L"homeCurrency")));
        if (ask->to.empty()) {
            wchar_t b[16] = L"";
            GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SINTLSYMBOL, b, 16);
            ask->to = Code(Lower(b));
        }
    }
    return !ask->to.empty() && ask->to != ask->from;
}
// In the user's number format when shown, plain when copied.
static std::wstring Money(double v, bool shown) {
    int digits = v != 0 && v < 0.1 ? 6 : shown && v == std::floor(v) ? 0 : 2;
    wchar_t b[400], out[512], dec[8] = L".", thou[8] = L",";
    swprintf(b, 400, L"%.*f", digits, v);
    if (!shown) return b;
    GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SDECIMAL, dec, 8);
    GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_STHOUSAND, thou, 8);
    NUMBERFMTW f{(UINT)digits, 1, 3, dec, thou, 1};
    return GetNumberFormatEx(LOCALE_NAME_USER_DEFAULT, 0, b, &f, out, 512) ? out : b;
}

static bool Wants(std::wstring const& text) {
    Ask ask;
    return Parse(text, &ask);
}
static std::wstring Items(std::wstring const& text) {
    Ask ask;
    std::wstring body;
    wdj::JsonObject o{nullptr};
    if (!Parse(text, &ask)) return kNothing;
    // The whole table for one base, so what's being converted never leaves the PC.
    if (!CachedGet(L"open.er-api.com", L"/v6/latest/USD", 6 * 3600 * 1000, &body) || !wdj::JsonObject::TryParse(body, o) || !o.HasKey(L"rates"))
        return Offline(L"Currency conversion");
    auto rates = o.GetNamedObject(L"rates");
    if (!rates.HasKey(ask.from) || !rates.HasKey(ask.to)) return kNothing;
    double from = rates.GetNamedNumber(ask.from), to = rates.GetNamedNumber(ask.to);
    if (from <= 0) return kNothing;
    double v = ask.amount * to / from;
    return L"[" + Item(L"money", Money(ask.amount, true) + L" " + ask.from + L" = " + Money(v, true) + L" " + ask.to,
                       L"1 " + ask.from + L" = " + Num(to / from, 5) + L" " + ask.to + L" · Daily rate · Enter to copy", Glyph(0xE8C7),
                       CopyAction(Money(v, false)), 1.0, Tag(L"Exchange Rate API")) + L"]";
}
