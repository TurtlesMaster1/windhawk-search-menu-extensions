// @name     Unit converter
// @about    Length, weight, volume, temperature, speed, time and data sizes
// @try      5 km in mi
// @try      72 f to c
// @try      3 cups to ml
// @glyph    ECC6
// @default  on

// names: space-separated aliases (matched ignoring case), the first is shown. cat 'T' (temperature): f is 1=C, 2=F, 3=K.
struct Unit { const wchar_t* names; char cat; double f; };
static const Unit kUnits[] = {
    {L"mm millimeter millimeters millimetre millimetres", 'L', 0.001},
    {L"cm centimeter centimeters centimetre centimetres", 'L', 0.01},
    {L"m meter meters metre metres", 'L', 1},
    {L"km kilometer kilometers kilometre kilometres kms", 'L', 1000},
    {L"in inch inches \"", 'L', 0.0254},
    {L"ft foot feet '", 'L', 0.3048},
    {L"yd yard yards yds", 'L', 0.9144},
    {L"mi mile miles", 'L', 1609.344},
    {L"nmi", 'L', 1852},
    {L"mg milligram milligrams", 'M', 1e-6},
    {L"g gram grams", 'M', 0.001},
    {L"kg kilogram kilograms kilo kilos kgs", 'M', 1},
    {L"t tonne tonnes", 'M', 1000},
    {L"oz ounce ounces", 'M', 0.028349523125},
    {L"lb lbs pound pounds", 'M', 0.45359237},
    {L"st stone", 'M', 6.35029318},
    {L"ml milliliter milliliters millilitre millilitres", 'V', 0.001},
    {L"l liter liters litre litres", 'V', 1},
    {L"tsp teaspoon teaspoons", 'V', 0.00492892159375},
    {L"tbsp tablespoon tablespoons", 'V', 0.01478676478125},
    {L"floz", 'V', 0.0295735295625},
    {L"cup cups", 'V', 0.2365882365},
    {L"pt pint pints", 'V', 0.473176473},
    {L"qt quart quarts", 'V', 0.946352946},
    {L"gal gallon gallons", 'V', 3.785411784},
    {L"ms millisecond milliseconds", 'D', 0.001},
    {L"s sec secs second seconds", 'D', 1},
    {L"min mins minute minutes", 'D', 60},
    {L"h hr hrs hour hours", 'D', 3600},
    {L"d day days", 'D', 86400},
    {L"wk week weeks wks", 'D', 604800},
    {L"yr year years yrs", 'D', 31557600},
    {L"m/s", 'S', 1},
    {L"km/h kmh kph km/hr", 'S', 1 / 3.6},
    {L"mph", 'S', 0.44704},
    {L"kn knot knots", 'S', 1852.0 / 3600},
    {L"ft/s", 'S', 0.3048},
    // Bytes are binary, as File Explorer shows them (1 MB = 1048576 bytes). Bits are decimal (1 Mb =
    // 1000000 bits). The byte rows come first, so "mb" still means megabytes while "Mb" is megabits.
    {L"B byte bytes", 'B', 1},
    {L"KB kilobyte kilobytes", 'B', 1024.0},
    {L"MB megabyte megabytes", 'B', 1048576.0},
    {L"GB gigabyte gigabytes", 'B', 1073741824.0},
    {L"TB terabyte terabytes", 'B', 1099511627776.0},
    {L"bit b bits", 'B', 0.125},
    {L"Kb kbit kbits kilobit kilobits", 'B', 125.0},
    {L"Mb mbit mbits megabit megabits", 'B', 125000.0},
    {L"Gb gbit gbits gigabit gigabits", 'B', 125000000.0},
    {L"Tb tbit tbits terabit terabits", 'B', 125000000000.0},
    {L"\u00b0C c celsius \u2103", 'T', 1},
    {L"\u00b0F f fahrenheit \u2109", 'T', 2},
    {L"K kelvin", 'T', 3},
};

// Exact case first, so "Mb" is megabits and "MB" megabytes; then any case, so "mb" or "KG" still work.
static const Unit* FindUnitAs(std::wstring const& name, std::wstring* shown, bool exactCase) {
    for (auto& u : kUnits) {
        const wchar_t* s = u.names;
        while (*s) {
            const wchar_t* e = wcschr(s, L' ');
            size_t n = e ? (size_t)(e - s) : wcslen(s);
            bool same = n == name.size() && (exactCase ? !wcsncmp(s, name.c_str(), n) : !_wcsnicmp(s, name.c_str(), n));
            if (same) {
                const wchar_t* fe = wcschr(u.names, L' ');
                *shown = fe ? std::wstring(u.names, fe) : std::wstring(u.names);
                return &u;
            }
            s += n;
            while (*s == L' ') s++;
        }
    }
    return nullptr;
}
static const Unit* FindUnit(std::wstring const& name, std::wstring* shown) {
    const Unit* u = FindUnitAs(name, shown, true);
    return u ? u : FindUnitAs(name, shown, false);
}

// Replaces every case-insensitive occurrence of from (lowercase) with to.
static void ReplaceCI(std::wstring& s, const wchar_t* from, const wchar_t* to) {
    size_t n = wcslen(from), m = wcslen(to);
    for (size_t i = Lower(s).find(from); i != std::wstring::npos; i = Lower(s).find(from, i + m)) s.replace(i, n, to);
}

// "<number or expression> <unit> to|in <unit>"
static bool ConvertUnits(std::wstring const& input, std::wstring* title, std::wstring* value) {
    std::wstring text = input;
    ReplaceCI(text, L"fl. oz", L"floz");  // "fl oz" is one unit
    ReplaceCI(text, L"fl oz", L"floz");
    std::wstring t = Lower(text);  // same length as text, so a position in t is a position in text
    size_t a = t.rfind(L" to "), b = t.rfind(L" in ");
    size_t pos = a == std::wstring::npos ? b : (b == std::wstring::npos ? a : std::max(a, b));
    if (pos == std::wstring::npos) return false;
    std::wstring left = Trim(text.substr(0, pos)), toName = Trim(text.substr(pos + 4));  // unit names keep their case
    size_t i = left.size();
    while (i > 0 && !iswdigit(left[i - 1]) && left[i - 1] != L')' && left[i - 1] != L'.' && left[i - 1] != L' ') i--;
    std::wstring fromName = left.substr(i), num = Trim(left.substr(0, i));
    if (fromName.empty() || toName.empty() || num.empty()) return false;
    std::wstring fromShown, toShown;
    const Unit* from = FindUnit(fromName, &fromShown);
    const Unit* to = FindUnit(toName, &toShown);
    double x;
    if (!from || !to || from->cat != to->cat || !Evaluate(num, false, &x)) return false;
    if (fromShown == L"floz") fromShown = L"fl oz";
    if (toShown == L"floz") toShown = L"fl oz";
    double y;
    if (from->cat == 'T') {
        double k = from->f == 1 ? x + 273.15 : from->f == 2 ? (x - 32) * 5 / 9 + 273.15 : x;
        y = to->f == 1 ? k - 273.15 : to->f == 2 ? (k - 273.15) * 9 / 5 + 32 : k;
        if (std::fabs(y) < 1e-9) y = 0;
    } else {
        y = x * from->f / to->f;
    }
    if (!std::isfinite(y)) return false;
    *value = Num(y, 12);  // copied in full, shown shorter
    *title = Num(x, 12) + L" " + fromShown + L" = " + (std::fabs(y) < 1e5 ? Num(y, 6) : *value) + L" " + toShown;
    return true;
}

static std::wstring Items(std::wstring const& text) {
    std::wstring t = Trim(text), title, value;
    if (!ConvertUnits(t, &title, &value)) return kNothing;
    return L"[" + Item(L"result", title, t + L" · Enter to copy", Glyph(0xECC6), CopyAction(value)) + L"]";
}
