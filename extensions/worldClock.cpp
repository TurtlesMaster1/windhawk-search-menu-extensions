// @name     World clock
// @about    The time in cities, countries and time zones around the world
// @try      time in tokyo
// @try      london time
// @glyph    E823
// @default  on

// Places by Windows time zone. To add a city, put it in the right row.
struct ZoneNames { const wchar_t* zone; const wchar_t* names; };
static const ZoneNames kZones[] = {
    {L"UTC", L"utc|gmt|zulu"},
    {L"GMT Standard Time", L"london|uk|england|scotland|wales|edinburgh|manchester|dublin|ireland|lisbon|portugal|united kingdom"},
    {L"Greenwich Standard Time", L"reykjavik|iceland|accra|ghana|dakar|senegal"},
    {L"Morocco Standard Time", L"casablanca|morocco|marrakesh|rabat"},
    {L"Romance Standard Time", L"paris|france|madrid|spain|barcelona|brussels|belgium|copenhagen|denmark|cet|lyon|nice"},
    {L"W. Europe Standard Time", L"berlin|germany|munich|frankfurt|hamburg|amsterdam|netherlands|rome|italy|milan|venice|florence|vienna|austria|"
                                 L"zurich|geneva|bern|switzerland|stockholm|sweden|oslo|norway|luxembourg|monaco|malta"},
    {L"Central Europe Standard Time", L"prague|czech republic|czechia|budapest|hungary|belgrade|serbia|bratislava|slovakia|ljubljana|slovenia"},
    {L"Central European Standard Time", L"warsaw|poland|krakow|zagreb|croatia|sarajevo|bosnia|skopje"},
    {L"W. Central Africa Standard Time", L"lagos|nigeria|algiers|algeria|tunis|tunisia"},
    {L"GTB Standard Time", L"athens|greece|bucharest|romania|eet"},
    {L"FLE Standard Time", L"helsinki|finland|kyiv|kiev|ukraine|riga|latvia|tallinn|estonia|vilnius|lithuania|sofia|bulgaria"},
    {L"Egypt Standard Time", L"cairo|egypt"},
    {L"Israel Standard Time", L"jerusalem|tel aviv|israel"},
    {L"Middle East Standard Time", L"beirut|lebanon"},
    {L"South Africa Standard Time", L"johannesburg|cape town|south africa|harare|zimbabwe"},
    {L"Turkey Standard Time", L"istanbul|turkey|ankara"},
    {L"Russian Standard Time", L"moscow|russia|saint petersburg|st petersburg"},
    {L"Arab Standard Time", L"riyadh|saudi arabia|kuwait|doha|qatar|bahrain"},
    {L"Arabic Standard Time", L"baghdad|iraq"},
    {L"E. Africa Standard Time", L"nairobi|kenya|addis ababa|ethiopia|tanzania|uganda"},
    {L"Iran Standard Time", L"tehran|iran"},
    {L"Arabian Standard Time", L"dubai|abu dhabi|uae|united arab emirates|muscat|oman"},
    {L"Pakistan Standard Time", L"karachi|lahore|islamabad|pakistan"},
    {L"India Standard Time", L"mumbai|delhi|new delhi|bangalore|bengaluru|chennai|kolkata|hyderabad|pune|india|ist"},
    {L"Sri Lanka Standard Time", L"colombo|sri lanka"},
    {L"Nepal Standard Time", L"kathmandu|nepal"},
    {L"Bangladesh Standard Time", L"dhaka|bangladesh"},
    {L"SE Asia Standard Time", L"bangkok|thailand|jakarta|indonesia|hanoi|vietnam|ho chi minh city|saigon|phnom penh|cambodia"},
    {L"China Standard Time", L"beijing|shanghai|china|shenzhen|guangzhou|hong kong|macau|chongqing|chengdu"},
    {L"Taipei Standard Time", L"taipei|taiwan"},
    {L"Singapore Standard Time", L"singapore|kuala lumpur|malaysia|manila|philippines|bali"},
    {L"W. Australia Standard Time", L"perth"},
    {L"Tokyo Standard Time", L"tokyo|japan|osaka|kyoto|sapporo|jst"},
    {L"Korea Standard Time", L"seoul|korea|south korea|busan|kst"},
    {L"Cen. Australia Standard Time", L"adelaide"},
    {L"AUS Central Standard Time", L"darwin"},
    {L"AUS Eastern Standard Time", L"sydney|melbourne|canberra|australia|aest"},
    {L"E. Australia Standard Time", L"brisbane|gold coast|queensland"},
    {L"Tasmania Standard Time", L"hobart|tasmania"},
    {L"New Zealand Standard Time", L"auckland|wellington|christchurch|new zealand"},
    {L"Fiji Standard Time", L"fiji|suva"},
    {L"Hawaiian Standard Time", L"honolulu|hawaii|hst"},
    {L"Alaskan Standard Time", L"anchorage|alaska|juneau"},
    {L"Pacific Standard Time", L"los angeles|la|san francisco|sf|seattle|san diego|san jose|sacramento|portland|las vegas|vancouver|california|oregon|"
                               L"nevada|pst|pt|pacific"},
    {L"US Mountain Standard Time", L"phoenix|arizona|tucson"},
    {L"Mountain Standard Time", L"denver|colorado|salt lake city|utah|boise|calgary|edmonton|albuquerque|new mexico|montana|mst|mt|mountain"},
    {L"Central Standard Time", L"chicago|houston|dallas|austin|san antonio|texas|minneapolis|new orleans|nashville|memphis|st louis|kansas city|"
                               L"milwaukee|winnipeg|cst|ct|central"},
    {L"Central Standard Time (Mexico)", L"mexico city|mexico|guadalajara|monterrey"},
    {L"Canada Central Standard Time", L"regina|saskatchewan"},
    {L"Central America Standard Time", L"guatemala|costa rica|san salvador|honduras|nicaragua"},
    {L"Eastern Standard Time", L"new york|nyc|ny|boston|washington dc|washington|dc|miami|orlando|florida|atlanta|philadelphia|detroit|pittsburgh|"
                               L"charlotte|cleveland|toronto|montreal|ottawa|quebec|est|et|eastern"},
    {L"SA Pacific Standard Time", L"bogota|colombia|lima|peru|quito|ecuador|panama|jamaica|kingston"},
    {L"Cuba Standard Time", L"havana|cuba"},
    {L"Venezuela Standard Time", L"caracas|venezuela"},
    {L"SA Western Standard Time", L"puerto rico|san juan|la paz|bolivia"},
    {L"Atlantic Standard Time", L"halifax|nova scotia|bermuda"},
    {L"Newfoundland Standard Time", L"newfoundland|st john's"},
    {L"Pacific SA Standard Time", L"santiago|chile"},
    {L"Argentina Standard Time", L"buenos aires|argentina"},
    {L"E. South America Standard Time", L"sao paulo|rio de janeiro|rio|brazil|brasilia"},
    {L"Montevideo Standard Time", L"montevideo|uruguay"},
};
static const wchar_t* FindZone(std::wstring const& place) {
    for (auto& z : kZones)
        for (const wchar_t* s = z.names; *s;) {
            const wchar_t* e = wcschr(s, L'|');
            size_t n = e ? (size_t)(e - s) : wcslen(s);
            if (n == place.size() && !wcsncmp(s, place.c_str(), n)) return z.zone;
            s += n + (e ? 1 : 0);
        }
    return nullptr;
}
static long long Minutes(SYSTEMTIME const& st) {
    FILETIME ft{};
    SystemTimeToFileTime(&st, &ft);
    return (long long)((((ULONGLONG)ft.dwHighDateTime << 32) | ft.dwLowDateTime) / 600000000ULL);
}

static std::wstring Items(std::wstring const& text) {
    std::wstring t = Normalize(text), place;
    if (!After(t, {L"what time is it in ", L"what's the time in ", L"current time in ", L"time in ", L"time at "}, &place) &&
        !Before(t, {L" time now", L" time"}, &place))
        return kNothing;
    const wchar_t* zone = FindZone(place);
    if (!zone) return kNothing;
    // Straight from the registry: EnumDynamicTimeZoneInformation loads the display names of every zone.
    struct { LONG bias, standardBias, daylightBias; SYSTEMTIME standardDate, daylightDate; } tzi;
    DWORD size = sizeof(tzi);
    std::wstring key = L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Time Zones\\" + std::wstring(zone);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, key.c_str(), L"TZI", RRF_RT_REG_BINARY, nullptr, &tzi, &size) != ERROR_SUCCESS || size != sizeof(tzi)) return kNothing;
    DYNAMIC_TIME_ZONE_INFORMATION tz{};
    tz.Bias = tzi.bias, tz.StandardBias = tzi.standardBias, tz.DaylightBias = tzi.daylightBias;
    tz.StandardDate = tzi.standardDate, tz.DaylightDate = tzi.daylightDate;
    wcscpy_s(tz.TimeZoneKeyName, zone);
    SYSTEMTIME utc, there, here;
    GetSystemTime(&utc);
    if (!SystemTimeToTzSpecificLocalTimeEx(&tz, &utc, &there) || !SystemTimeToTzSpecificLocalTimeEx(nullptr, &utc, &here)) return kNothing;
    wchar_t clock[64] = L"", day[96] = L"";
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT, TIME_NOSECONDS, &there, nullptr, clock, 64);
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, DATE_LONGDATE, &there, nullptr, day, 96, nullptr);
    std::wstring diff = L"same time as you";
    if (long long mins = Minutes(there) - Minutes(here)) {
        double h = std::llabs(mins) / 60.0;
        diff = Num(h, 4) + (h == 1 ? L" hour " : L" hours ") + (mins > 0 ? L"ahead of you" : L"behind you");
    }
    std::wstring shown = TitleCase(place);
    if (place.size() <= 3 && place != L"rio") CharUpperBuffW(shown.data(), (DWORD)shown.size());  // "NYC", "EST"
    return L"[" + Item(L"time", std::wstring(clock) + L" in " + shown, std::wstring(day) + L" · " + diff, Glyph(0xE823), CopyAction(clock)) + L"]";
}
