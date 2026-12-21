// @name     Colors
// @about    Shows a color and converts it between HEX, RGB and HSL
// @try      #3399ff
// @try      rgb 255 136 0
// @glyph    E790
// @default  on

// A small picture of the color for the row's icon, in the mod's storage folder. Empty if it can't be made.
static std::wstring SwatchFile(int r, int g, int b) {
    wchar_t dir[MAX_PATH], name[32];
    if (!Wh_GetModStoragePath(dir, MAX_PATH)) return L"";
    CreateDirectoryW(dir, nullptr);
    static std::atomic<bool> cleaned{false};
    if (!cleaned.exchange(true)) {  // pictures left from last time
        WIN32_FIND_DATAW fd;
        HANDLE h = FindFirstFileW((std::wstring(dir) + L"\\color-*.bmp").c_str(), &fd);
        if (h != INVALID_HANDLE_VALUE) {
            do DeleteFileW((std::wstring(dir) + L"\\" + fd.cFileName).c_str());
            while (FindNextFileW(h, &fd));
            FindClose(h);
        }
    }
    constexpr int kSide = 32;  // a multiple of 4, so rows need no padding
    std::vector<BYTE> px(54 + kSide * kSide * 3);
    BITMAPFILEHEADER fh{0x4D42, (DWORD)px.size(), 0, 0, 54};
    BITMAPINFOHEADER ih{sizeof(ih), kSide, kSide, 1, 24, BI_RGB};
    memcpy(px.data(), &fh, sizeof(fh));
    memcpy(px.data() + sizeof(fh), &ih, sizeof(ih));
    for (size_t i = 54; i < px.size(); i += 3) px[i] = (BYTE)b, px[i + 1] = (BYTE)g, px[i + 2] = (BYTE)r;
    // One file per color, or Windows could show a cached picture of the previous one.
    swprintf(name, 32, L"\\color-%02X%02X%02X.bmp", r, g, b);
    std::wstring path = std::wstring(dir) + name;
    HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_EXISTS ? path : L"";
    DWORD w = 0;
    bool ok = WriteFile(f, px.data(), (DWORD)px.size(), &w, nullptr) && w == px.size();
    CloseHandle(f);
    if (!ok) DeleteFileW(path.c_str());
    return ok ? path : L"";
}

static std::wstring Items(std::wstring const& text) {
    std::wstring t = Normalize(text);
    int r, g, b;
    if (t.size() > 1 && t[0] == L'#') {
        std::wstring h = t.substr(1);
        for (wchar_t c : h)
            if (!iswxdigit(c)) return kNothing;
        if (h.size() == 3) h = {h[0], h[0], h[1], h[1], h[2], h[2]};
        if (h.size() != 6) return kNothing;
        unsigned long v = wcstoul(h.c_str(), nullptr, 16);
        r = v >> 16 & 255, g = v >> 8 & 255, b = v & 255;
    } else if (StartsWith(t, L"rgb")) {  // "rgb(51, 153, 255)" or "rgb 51 153 255"
        std::vector<int> v;
        for (size_t i = 3; i < t.size();) {
            if (iswdigit(t[i])) {
                wchar_t* end;
                unsigned long n = wcstoul(t.c_str() + i, &end, 10);
                if (n > 255) return kNothing;
                v.push_back((int)n);
                i = end - t.c_str();
            } else if (wcschr(L"(), ", t[i])) {
                i++;
            } else {
                return kNothing;
            }
        }
        if (v.size() != 3) return kNothing;
        r = v[0], g = v[1], b = v[2];
    } else {
        return kNothing;
    }
    double R = r / 255.0, G = g / 255.0, B = b / 255.0, hi = std::max({R, G, B}), lo = std::min({R, G, B}), d = hi - lo, l = (hi + lo) / 2;
    double s = d == 0 ? 0 : d / (1 - std::fabs(2 * l - 1)), h = 0;
    if (d > 0) h = 60 * (hi == R ? std::fmod((G - B) / d + 6, 6) : hi == G ? (B - R) / d + 2 : (R - G) / d + 4);
    wchar_t hex[16], rgb[32], hsl[32];
    swprintf(hex, 16, L"#%02X%02X%02X", r, g, b);
    swprintf(rgb, 32, L"rgb(%d, %d, %d)", r, g, b);
    swprintf(hsl, 32, L"hsl(%.0f, %.0f%%, %.0f%%)", h, s * 100, l * 100);
    std::wstring file = SwatchFile(r, g, b), icon = file.empty() ? Glyph(0xE790) : L"{\"path\":" + JsonEscape(file) + L"}";
    return L"[" + Item(L"hex", hex, L"HEX · Enter to copy", icon, CopyAction(hex), 1.0) + L"," +
           Item(L"rgb", rgb, L"RGB · Enter to copy", icon, CopyAction(rgb), 0.99) + L"," +
           Item(L"hsl", hsl, L"HSL · Enter to copy", icon, CopyAction(hsl), 0.98) + L"]";
}
