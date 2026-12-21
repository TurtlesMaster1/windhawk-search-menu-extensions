// @name     Weather
// @about    Current conditions and a 5-day forecast
// @try      weather paris
// @try      tokyo weather
// @glyph    E706
// @default  off
// @online   sends the words next to "weather" or "forecast", or your city from the settings, to `geocoding-api.open-meteo.com` (answers kept for 24 hours), then the place's coordinates to `api.open-meteo.com` (kept for 10 minutes). Both are [Open-Meteo](https://open-meteo.com). Pressing Enter opens a Google search for that weather

/* @settings
- weatherCity: ""
  $name: Your city for weather
  $description: Used when you type just "weather". For example "London" or "Portland, Oregon"
- weatherUnits: auto
  $name: Weather units
  $options:
  - auto: Same as Windows
  - metric: Celsius, km/h
  - imperial: Fahrenheit, mph
*/

struct Sky { int upTo; const wchar_t* text; const wchar_t* emoji; wchar_t glyph; };
static const Sky kSkies[] = {  // WMO weather codes, in order
    {0, L"clear", L"☀️", 0xE706}, {1, L"mostly clear", L"🌤️", 0xE706}, {2, L"partly cloudy", L"⛅", 0xE753}, {3, L"cloudy", L"☁️", 0xE753},
    {48, L"fog", L"🌫️", 0xE753}, {57, L"drizzle", L"🌦️", 0xE9E2}, {67, L"rain", L"🌧️", 0xE9E2}, {77, L"snow", L"🌨️", 0xE9C8},
    {82, L"rain showers", L"🌧️", 0xE9E2}, {86, L"snow showers", L"🌨️", 0xE9C8}, {99, L"thunderstorms", L"⛈️", 0xE9C6}};
static const Sky& SkyFor(int code) {
    for (auto& s : kSkies)
        if (code <= s.upTo) return s;
    return kSkies[3];
}

// Is this text about the weather? *place stays empty for "weather" on its own.
static bool Parse(std::wstring const& text, std::wstring* place) {
    std::wstring t = Normalize(text), rest;
    for (auto w : {L" right now", L" today", L" now", L" tonight", L" tomorrow", L" this week", L" this weekend"})
        if (EndsWith(t, w)) t = Trim(t.substr(0, t.size() - wcslen(w)));
    if (t == L"weather" || t == L"forecast" || t == L"weather forecast") return true;
    if (!After(t, {L"weather forecast ", L"weather ", L"forecast ", L"temperature in "}, &rest) && !Before(t, {L" weather forecast", L" weather", L" forecast"}, &rest))
        return false;
    After(rest, {L"in ", L"for ", L"at "}, &rest);
    // Only what can be a place name is sent anywhere, so not "weather widget" or "msn weather".
    if (rest.size() < 2 || rest.size() > 60) return false;
    static const wchar_t kNotPlaces[] = L" in for at on app apps widget widgets setting settings radar map maps msn news taskbar desktop windows microsoft google bing edge "
                                        L"channel station report alert alerts warning warnings icon icons wallpaper api website site live hourly daily weekly my ";
    for (std::wstring words = rest + L" "; !words.empty();) {
        size_t end = words.find(L' ');
        if (end && wcsstr(kNotPlaces, (L" " + words.substr(0, end + 1)).c_str())) return false;
        words.erase(0, end + 1);
    }
    for (wchar_t c : rest)
        if (!iswalpha(c) && !wcschr(L" ,.'-", c)) return false;
    *place = rest;
    return true;
}

struct Place { std::wstring name; double lat, lon; };
// 1: found, 0: no such place, -1: couldn't ask.
static int FindPlace(std::wstring const& text, Place* out) {
    std::wstring name = text, region;
    if (size_t c = text.find(L','); c != std::wstring::npos) name = Trim(text.substr(0, c)), region = Trim(text.substr(c + 1));
    for (int pass = 0; pass < 2; pass++) {
        std::wstring body;
        if (!CachedGet(L"geocoding-api.open-meteo.com", L"/v1/search?count=10&language=en&format=json&name=" + UrlEncode(name), 24 * 3600 * 1000ULL, &body)) return -1;
        wdj::JsonObject o{nullptr};
        if (wdj::JsonObject::TryParse(body, o) && o.HasKey(L"results"))
            for (auto e : o.GetNamedArray(L"results")) {
                auto p = e.GetObject();
                std::wstring state = JStr(p, L"admin1"), country = JStr(p, L"country"), code = JStr(p, L"country_code");
                if (!region.empty() && !StartsWith(Lower(state), region.c_str()) && !StartsWith(Lower(country), region.c_str()) && Lower(code) != region &&
                    !(region == L"uk" && code == L"GB") && !(region == L"usa" && code == L"US"))
                    continue;
                std::wstring where = code == L"US" && !state.empty() ? state : country;
                out->name = JStr(p, L"name") + (where.empty() ? L"" : L", " + where);
                out->lat = p.GetNamedNumber(L"latitude");
                out->lon = p.GetNamedNumber(L"longitude");
                return 1;
            }
        size_t space = text.rfind(L' ');  // "paris texas": try the last word as the region
        if (pass || !region.empty() || space == std::wstring::npos) return 0;
        name = Trim(text.substr(0, space)), region = text.substr(space + 1);
    }
    return 0;
}

static bool Imperial() {
    std::wstring units = Setting(L"weatherUnits");
    if (units == L"metric" || units == L"imperial") return units == L"imperial";
    wchar_t measure[4] = L"0";
    GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_IMEASURE, measure, 4);
    return measure[0] == L'1';
}
static std::wstring Degrees(double v) { return Num(std::round(v), 4) + L"°"; }

static bool Wants(std::wstring const& text) {
    std::wstring place;
    return Parse(text, &place);
}
static std::wstring Items(std::wstring const& text) {
    std::wstring want, body;
    if (!Parse(text, &want)) return kNothing;
    if (want.empty()) want = Lower(Setting(L"weatherCity"));
    if (want.empty())
        return L"[" + Item(L"setup", L"Weather where?", L"Type \"weather paris\", or set your city in the mod settings", Glyph(0xE706), kNoAction) + L"]";
    Place p;
    int found = FindPlace(want, &p);
    if (found < 0) return Offline(L"Weather");
    if (!found) return kNothing;
    bool us = Imperial();
    wchar_t path[512];
    swprintf(path, 512, L"/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,apparent_temperature,weather_code,wind_speed_10m"
                        L"&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max&timezone=auto&forecast_days=5%s",
             p.lat, p.lon, us ? L"&temperature_unit=fahrenheit&wind_speed_unit=mph" : L"");
    wdj::JsonObject o{nullptr};
    if (!CachedGet(L"api.open-meteo.com", path, 10 * 60 * 1000, &body) || !wdj::JsonObject::TryParse(body, o)) return Offline(L"Weather");
    auto now = o.GetNamedObject(L"current"), daily = o.GetNamedObject(L"daily");
    auto dates = daily.GetNamedArray(L"time"), codes = daily.GetNamedArray(L"weather_code"), highs = daily.GetNamedArray(L"temperature_2m_max"),
         lows = daily.GetNamedArray(L"temperature_2m_min"), rain = daily.GetNamedArray(L"precipitation_probability_max");
    auto num = [](wdj::JsonArray const& a, UINT32 i) { return a.GetAt(i).ValueType() == wdj::JsonValueType::Number ? a.GetNumberAt(i) : 0; };
    const Sky& sky = SkyFor((int)now.GetNamedNumber(L"weather_code"));
    std::wstring title = p.name + L": " + Degrees(now.GetNamedNumber(L"temperature_2m")) + (us ? L"F, " : L"C, ") + sky.text;
    std::wstring sub = L"Feels like " + Degrees(now.GetNamedNumber(L"apparent_temperature")) + L" · High " + Degrees(num(highs, 0)) + L", low " +
                       Degrees(num(lows, 0)) + L" · " + Num(num(rain, 0), 3) + L"% chance of rain · Wind " +
                       Num(std::round(now.GetNamedNumber(L"wind_speed_10m")), 4) + (us ? L" mph" : L" km/h");
    std::wstring columns;
    for (UINT32 i = 0; i < std::min({dates.Size(), codes.Size(), highs.Size(), lows.Size()}); i++) {
        int y, m, d;
        wchar_t day[32] = L"Today";
        if (i && swscanf(dates.GetStringAt(i).c_str(), L"%d-%d-%d", &y, &m, &d) == 3) {
            SYSTEMTIME st{(WORD)y, (WORD)m, 0, (WORD)d};
            GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &st, L"ddd", day, 32, nullptr);
        }
        columns += std::wstring(i ? L"," : L"") + L"{\"type\":\"Column\",\"width\":\"stretch\",\"items\":[" +
                   CardText(day, L",\"horizontalAlignment\":\"Center\",\"weight\":\"Bolder\"") + L"," +
                   CardText(SkyFor((int)num(codes, i)).emoji, L",\"horizontalAlignment\":\"Center\",\"size\":\"ExtraLarge\",\"spacing\":\"Small\"") + L"," +
                   CardText(Degrees(num(highs, i)), L",\"horizontalAlignment\":\"Center\",\"spacing\":\"Small\"") + L"," +
                   CardText(Degrees(num(lows, i)), L",\"horizontalAlignment\":\"Center\",\"isSubtle\":true,\"spacing\":\"None\"") + L"]}";
    }
    return L"[" + Item(L"weather", title, sub, Glyph(sky.glyph), OpenAction(L"https://www.google.com/search?q=" + UrlEncode(L"weather " + p.name)), 1.0,
                       Tag(L"Open-Meteo") + Card(L"{\"type\":\"ColumnSet\",\"columns\":[" + columns + L"]}")) + L"]";
}
