// Prepended to the mod source for the standalone test build only (see build.sh).
#include <windows.h>
// ---------------------------------------------------------------------------
// Standalone test build (injected DLL, no Windhawk engine).
// ---------------------------------------------------------------------------
#include <stdio.h>
#include <stdarg.h>
static SRWLOCK g_testLogLock = SRWLOCK_INIT;
static void TestLog(const wchar_t* fmt, ...) {
    wchar_t buf[4096];
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(buf, 4095, fmt, ap);
    va_end(ap);
    buf[4095] = 0;
    SYSTEMTIME st;
    GetLocalTime(&st);
    wchar_t logPath[MAX_PATH];
    GetTempPathW(MAX_PATH, logPath);
    wcscat_s(logPath, L"wse-test.log");
    AcquireSRWLockExclusive(&g_testLogLock);  // or lines from other threads get lost
    FILE* f = _wfopen(logPath, L"a, ccs=UTF-8");
    if (f) {
        fwprintf(f, L"%02d:%02d:%02d.%03d [%lu] %s\n", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
                 GetCurrentThreadId(), buf);
        fclose(f);
    }
    ReleaseSRWLockExclusive(&g_testLogLock);
}
#define Wh_Log(fmt, ...) TestLog(fmt, ##__VA_ARGS__)
static int Wh_GetIntSetting(const wchar_t* name, ...) {
    if (!wcscmp(name, L"developer.queryTimeoutMs")) return 4000;
    if (!wcscmp(name, L"developer.restartIfLate")) return 0;  // the harness injects late on purpose
    return 1;  // every extension, the demo, the pipe
}
static size_t Wh_GetModStoragePath(wchar_t* buf, size_t n) {
    GetTempPathW((DWORD)n, buf);
    wcscat_s(buf, n, L"wse-test-storage");
    return wcslen(buf);
}
static const wchar_t* Wh_GetStringSetting(const wchar_t* fmt, ...) {
    wchar_t name[128];
    va_list ap;
    va_start(ap, fmt);
    _vsnwprintf(name, 127, fmt, ap);
    va_end(ap);
    name[127] = 0;
    if (!wcscmp(name, L"commands[0].keyword")) return L"g";
    if (!wcscmp(name, L"commands[0].title")) return L"Search Google for {query}";
    if (!wcscmp(name, L"commands[0].command")) return L"https://www.google.com/search?q={query}";
    if (!wcscmp(name, L"commands[1].keyword")) return L"np";
    if (!wcscmp(name, L"commands[1].title")) return L"Notepad";
    if (!wcscmp(name, L"commands[1].command")) return L"notepad.exe";
    // Others from the environment: WSE_weatherCity=Paris ./build.sh try "weather"
    static thread_local wchar_t value[256];
    wchar_t var[140];
    swprintf(var, 140, L"WSE_%ls", name);
    return GetEnvironmentVariableW(var, value, 256) ? value : L"";
}
static void Wh_FreeStringSetting(const wchar_t*) {}

// Wh_SetFunctionHook stand-in. With no engine to patch code, it patches every pointer to the
// target found in OSClient.API.dll's non-executable sections (its vtables). The "original" is
// the target itself, which stays untouched.
#include <vector>
struct TestHook {
    void* target;
    void* hook;
    std::vector<void**> slots;
};
static std::vector<TestHook> g_testHooks;
static BOOL Wh_SetFunctionHook(void* target, void* hook, void** orig) {
    *orig = target;
    g_testHooks.push_back({target, hook, {}});
    return TRUE;
}
static void TestPatch(void** slot, void* value) {
    DWORD old;
    if (VirtualProtect(slot, sizeof(void*), PAGE_READWRITE, &old)) {
        *slot = value;
        VirtualProtect(slot, sizeof(void*), old, &old);
    }
}
static void TestApplyHooks() {
    auto base = (BYTE*)GetModuleHandleW(L"OSClient.API.dll");
    if (!base) return;
    auto nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    auto sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        if (sec->Characteristics & IMAGE_SCN_MEM_EXECUTE) continue;
        auto** p = (void**)(base + sec->VirtualAddress);
        auto** end = (void**)(base + sec->VirtualAddress + sec->Misc.VirtualSize) - 1;
        for (; p <= end; p++)
            for (auto& h : g_testHooks)
                if (*p == h.target) h.slots.push_back(p);
    }
    for (auto& h : g_testHooks) {
        for (auto** s : h.slots) TestPatch(s, h.hook);
        TestLog(L"[test] hooked %p in %zu slots", h.target, h.slots.size());
    }
}
static void TestRemoveHooks() {
    for (auto& h : g_testHooks)
        for (auto** s : h.slots) TestPatch(s, h.target);
    g_testHooks.clear();
}
