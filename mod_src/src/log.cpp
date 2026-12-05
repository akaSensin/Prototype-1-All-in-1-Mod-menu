#include "log.h"

#include <tlhelp32.h>
#include <cstdio>
#include <cstdarg>
#include <cstring>

namespace ModLog {
namespace {

HANDLE  g_file    = INVALID_HANDLE_VALUE;
HMODULE g_self    = nullptr;
char    g_path[MAX_PATH] = {};
SRWLOCK g_lock    = SRWLOCK_INIT;
LONG    g_vehCount = 0;
bool    g_crashHandlersInstalled = false;
LPTOP_LEVEL_EXCEPTION_FILTER g_prevFilter = nullptr;
PVOID   g_veh = nullptr;
volatile LONG g_inCrash = 0;

void WriteRaw(const char* text, size_t len) {
    if (g_file == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    WriteFile(g_file, text, static_cast<DWORD>(len), &written, nullptr);
}

void WriteLine(const char* msg) {
    char line[1400];
    SYSTEMTIME st = {};
    GetLocalTime(&st);
    int n = _snprintf_s(line, sizeof(line), _TRUNCATE,
                        "[%02u:%02u:%02u.%03u] [T%05lu] %s\r\n",
                        st.wHour, st.wMinute, st.wSecond, st.wMilliseconds,
                        GetCurrentThreadId(), msg);
    if (n < 0) n = static_cast<int>(strlen(line));
    AcquireSRWLockExclusive(&g_lock);
    WriteRaw(line, static_cast<size_t>(n));
    ReleaseSRWLockExclusive(&g_lock);
}

bool TryOpen(const char* path) {
    g_file = CreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                         CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (g_file == INVALID_HANDLE_VALUE) return false;
    strncpy_s(g_path, path, _TRUNCATE);
    return true;
}

bool IsExecutableAddress(const void* p) {
    MEMORY_BASIC_INFORMATION mbi = {};
    if (!VirtualQuery(p, &mbi, sizeof(mbi))) return false;
    if (mbi.State != MEM_COMMIT) return false;
    const DWORD exec = PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
    return (mbi.Protect & exec) != 0;
}

const char* ExceptionName(DWORD code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:         return "ACCESS_VIOLATION";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:    return "ARRAY_BOUNDS_EXCEEDED";
    case EXCEPTION_DATATYPE_MISALIGNMENT:    return "DATATYPE_MISALIGNMENT";
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:       return "FLT_DIVIDE_BY_ZERO";
    case EXCEPTION_ILLEGAL_INSTRUCTION:      return "ILLEGAL_INSTRUCTION";
    case EXCEPTION_IN_PAGE_ERROR:            return "IN_PAGE_ERROR";
    case EXCEPTION_INT_DIVIDE_BY_ZERO:       return "INT_DIVIDE_BY_ZERO";
    case EXCEPTION_PRIV_INSTRUCTION:         return "PRIV_INSTRUCTION";
    case EXCEPTION_STACK_OVERFLOW:           return "STACK_OVERFLOW";
    case EXCEPTION_BREAKPOINT:               return "BREAKPOINT";
    case 0xC0000374:                         return "HEAP_CORRUPTION";
    case 0xC0000409:                         return "STACK_BUFFER_OVERRUN/FAILFAST";
    default:                                 return "OTHER";
    }
}

bool IsInteresting(DWORD code) {
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_PRIV_INSTRUCTION:
    case EXCEPTION_IN_PAGE_ERROR:
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_STACK_OVERFLOW:
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED:
    case 0xC0000374:
    case 0xC0000409:
        return true;
    }
    return false;
}

// Plain-C helper (uses __try, so no C++ objects with destructors here).
void DumpExceptionDetails(const char* tag, EXCEPTION_POINTERS* ep) {
    char desc[256];
    char buf[512];
    const EXCEPTION_RECORD* er = ep->ExceptionRecord;
    DescribeAddress(er->ExceptionAddress, desc, sizeof(desc));

    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%s: code=0x%08lX (%s) at %p = %s",
                tag, er->ExceptionCode, ExceptionName(er->ExceptionCode), er->ExceptionAddress, desc);
    WriteLine(buf);

    if ((er->ExceptionCode == EXCEPTION_ACCESS_VIOLATION || er->ExceptionCode == EXCEPTION_IN_PAGE_ERROR) &&
        er->NumberParameters >= 2) {
        const char* op = er->ExceptionInformation[0] == 0 ? "READ" : (er->ExceptionInformation[0] == 1 ? "WRITE" : "EXECUTE");
        _snprintf_s(buf, sizeof(buf), _TRUNCATE, "  access violation: %s of address 0x%p", op,
                    reinterpret_cast<void*>(er->ExceptionInformation[1]));
        WriteLine(buf);
    }

#if defined(_M_IX86)
    const CONTEXT* c = ep->ContextRecord;
    _snprintf_s(buf, sizeof(buf), _TRUNCATE,
                "  EAX=%08lX EBX=%08lX ECX=%08lX EDX=%08lX ESI=%08lX EDI=%08lX EBP=%08lX ESP=%08lX EIP=%08lX",
                c->Eax, c->Ebx, c->Ecx, c->Edx, c->Esi, c->Edi, c->Ebp, c->Esp, c->Eip);
    WriteLine(buf);

    // Stack scan: print every dword that looks like a return address into code.
    WriteLine("  stack scan (return-address candidates):");
    const DWORD* sp = reinterpret_cast<const DWORD*>(c->Esp);
    int printed = 0;
    __try {
        for (int i = 0; i < 256 && printed < 24; ++i) {
            DWORD v = sp[i];
            if (v > 0x10000 && IsExecutableAddress(reinterpret_cast<void*>(v))) {
                DescribeAddress(reinterpret_cast<void*>(v), desc, sizeof(desc));
                _snprintf_s(buf, sizeof(buf), _TRUNCATE, "    [esp+%03X] %08lX = %s", i * 4, v, desc);
                WriteLine(buf);
                ++printed;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        WriteLine("    (stack unreadable)");
    }
#endif
}

LONG CALLBACK VectoredHandler(EXCEPTION_POINTERS* ep) {
    // First-chance exceptions. Many are handled by the game's / our own SEH guards,
    // so only log the interesting ones, and rate-limit hard.
    if (!IsInteresting(ep->ExceptionRecord->ExceptionCode)) return EXCEPTION_CONTINUE_SEARCH;
    if (g_inCrash) return EXCEPTION_CONTINUE_SEARCH;
    if (InterlockedIncrement(&g_vehCount) > 25) return EXCEPTION_CONTINUE_SEARCH;
    DumpExceptionDetails("FIRST-CHANCE exception (may be handled by a guard)", ep);
    return EXCEPTION_CONTINUE_SEARCH;
}

LONG WINAPI UnhandledFilter(EXCEPTION_POINTERS* ep) {
    if (InterlockedExchange(&g_inCrash, 1) == 0) {
        WriteLine("================ FATAL: UNHANDLED EXCEPTION (the game is about to crash) ================");
        DumpExceptionDetails("FATAL", ep);
        WriteLine("Please send this whole log file to the mod author.");
        if (g_file != INVALID_HANDLE_VALUE) FlushFileBuffers(g_file);
    }
    if (g_prevFilter) return g_prevFilter(ep);
    return EXCEPTION_CONTINUE_SEARCH;
}

typedef LONG(WINAPI* FnRtlGetVersion)(OSVERSIONINFOW*);

void LogFileInfo(const char* label, const char* path) {
    char buf[700];
    WIN32_FILE_ATTRIBUTE_DATA fad = {};
    if (!GetFileAttributesExA(path, GetFileExInfoStandard, &fad)) {
        _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%s: %s (cannot stat, err=%lu)", label, path, GetLastError());
        WriteLine(buf);
        return;
    }
    ULARGE_INTEGER size;
    size.LowPart = fad.nFileSizeLow;
    size.HighPart = fad.nFileSizeHigh;
    SYSTEMTIME st = {};
    FileTimeToSystemTime(&fad.ftLastWriteTime, &st);

    // PE header timestamp / image size (helps identify exact game build)
    DWORD peStamp = 0, peImage = 0;
    HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h != INVALID_HANDLE_VALUE) {
        BYTE hdr[1024] = {};
        DWORD got = 0;
        if (ReadFile(h, hdr, sizeof(hdr), &got, nullptr) && got >= 0x100 && hdr[0] == 'M' && hdr[1] == 'Z') {
            DWORD pe = *reinterpret_cast<DWORD*>(hdr + 0x3C);
            if (pe + 0x60 < got && hdr[pe] == 'P') {
                peStamp = *reinterpret_cast<DWORD*>(hdr + pe + 8);
                peImage = *reinterpret_cast<DWORD*>(hdr + pe + 24 + 56);
            }
        }
        CloseHandle(h);
    }
    _snprintf_s(buf, sizeof(buf), _TRUNCATE,
                "%s: %s | size=%llu | modified=%04u-%02u-%02u | PE timestamp=0x%08lX SizeOfImage=0x%08lX",
                label, path, size.QuadPart, st.wYear, st.wMonth, st.wDay, peStamp, peImage);
    WriteLine(buf);
}

} // namespace

const char* GetLogPath() { return g_path; }

void DescribeAddress(const void* addr, char* out, size_t outSize) {
    HMODULE mod = nullptr;
    if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCSTR>(addr), &mod) && mod) {
        char path[MAX_PATH] = {};
        GetModuleFileNameA(mod, path, MAX_PATH);
        const char* name = strrchr(path, '\\');
        name = name ? name + 1 : path;
        _snprintf_s(out, outSize, _TRUNCATE, "%s+0x%lX",
                    name, static_cast<unsigned long>(reinterpret_cast<const BYTE*>(addr) - reinterpret_cast<const BYTE*>(mod)));
    } else {
        _snprintf_s(out, outSize, _TRUNCATE, "<unknown module / dynamic memory>");
    }
}

void Init(HMODULE self) {
    g_self = self;
    char dir[MAX_PATH] = {};
    GetModuleFileNameA(self, dir, MAX_PATH);
    char* slash = strrchr(dir, '\\');
    if (slash) *slash = 0;

    char path[MAX_PATH] = {};
    char oldPath[MAX_PATH] = {};
    _snprintf_s(path, sizeof(path), _TRUNCATE, "%s\\PrototypeModMenu.log", dir);
    _snprintf_s(oldPath, sizeof(oldPath), _TRUNCATE, "%s\\PrototypeModMenu.previous.log", dir);

    // Keep the previous session's log (so a crash log isn't wiped by the next launch).
    MoveFileExA(path, oldPath, MOVEFILE_REPLACE_EXISTING);

    if (!TryOpen(path)) {
        char tmp[MAX_PATH] = {};
        if (GetTempPathA(MAX_PATH, tmp)) {
            _snprintf_s(path, sizeof(path), _TRUNCATE, "%sPrototypeModMenu.log", tmp);
            TryOpen(path);
        }
    }

    Write("=== Prototype All-in-1 Mod Menu v%s - log started ===", kModVersion);
    Write("Log file: %s", g_path[0] ? g_path : "(could not create log file)");

    SYSTEMTIME st = {};
    GetLocalTime(&st);
    Write("Local time: %04u-%02u-%02u %02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    Write("Process: %s (pid %lu)", exe, GetCurrentProcessId());
    Write("Mod DLL: %s", dir);
}

void Shutdown() {
    if (g_file != INVALID_HANDLE_VALUE) {
        FlushFileBuffers(g_file);
    }
}

void Write(const char* fmt, ...) {
    if (g_file == INVALID_HANDLE_VALUE) return;
    char msg[1100];
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(msg, sizeof(msg), _TRUNCATE, fmt, ap);
    va_end(ap);
    WriteLine(msg);
}

void LogEnvironment() {
    // OS version (RtlGetVersion is not subject to manifest-based version lies)
    HMODULE ntdll = GetModuleHandleA("ntdll.dll");
    if (ntdll) {
        auto rtlGetVersion = reinterpret_cast<FnRtlGetVersion>(GetProcAddress(ntdll, "RtlGetVersion"));
        OSVERSIONINFOW vi = {};
        vi.dwOSVersionInfoSize = sizeof(vi);
        if (rtlGetVersion && rtlGetVersion(&vi) == 0) {
            Write("Windows version: %lu.%lu build %lu", vi.dwMajorVersion, vi.dwMinorVersion, vi.dwBuildNumber);
        }
        if (GetProcAddress(ntdll, "wine_get_version")) {
            auto wineVer = reinterpret_cast<const char*(__cdecl*)()>(GetProcAddress(ntdll, "wine_get_version"));
            Write("Running under WINE/Proton: %s", wineVer ? wineVer() : "?");
        }
    }
    SYSTEM_INFO si = {};
    GetNativeSystemInfo(&si);
    Write("CPU cores: %lu | 64-bit OS: %s", si.dwNumberOfProcessors,
          si.wProcessorArchitecture == PROCESSOR_ARCHITECTURE_AMD64 ? "yes" : "no/other");

    MEMORYSTATUSEX ms = {};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        Write("RAM: %llu MB total, %llu MB free", ms.ullTotalPhys / (1024 * 1024), ms.ullAvailPhys / (1024 * 1024));
    }

    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    LogFileInfo("Game exe", exe);

    if (HMODULE eng = GetModuleHandleA("prototypeenginef.dll")) {
        char p[MAX_PATH] = {};
        GetModuleFileNameA(eng, p, MAX_PATH);
        LogFileInfo("Engine DLL", p);
        Write("Engine DLL loaded at %p", static_cast<void*>(eng));
    } else {
        Write("Engine DLL (prototypeenginef.dll) is NOT loaded yet");
    }

    if (HMODULE d3d = GetModuleHandleA("d3d9.dll")) {
        char p[MAX_PATH] = {};
        GetModuleFileNameA(d3d, p, MAX_PATH);
        LogFileInfo("d3d9.dll", p);
        char lower[MAX_PATH] = {};
        for (size_t i = 0; i < MAX_PATH && p[i]; ++i) {
            lower[i] = (p[i] >= 'A' && p[i] <= 'Z') ? static_cast<char>(p[i] + ('a' - 'A')) : p[i];
        }
        bool isSystemD3D = strstr(lower, "\\system32\\") != nullptr || strstr(lower, "\\syswow64\\") != nullptr;
        Write("d3d9.dll source: %s", isSystemD3D ? "Windows system d3d9" :
                                                   "game folder / injected wrapper (likely DXVK / dgVoodoo / ReShade)");
    } else {
        Write("d3d9.dll is NOT loaded yet");
    }
}

void LogLoadedModules() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetCurrentProcessId());
    if (snap == INVALID_HANDLE_VALUE) {
        Write("Module list unavailable (err=%lu)", GetLastError());
        return;
    }
    MODULEENTRY32 me = {};
    me.dwSize = sizeof(me);
    Write("--- loaded modules ---");
    if (Module32First(snap, &me)) {
        do {
            Write("  %p  %8lu  %s", me.modBaseAddr, me.modBaseSize, me.szExePath);
        } while (Module32Next(snap, &me));
    }
    Write("--- end of module list ---");
    CloseHandle(snap);
}

void InstallCrashHandlers() {
    if (g_crashHandlersInstalled) return;
    g_crashHandlersInstalled = true;
    g_veh = AddVectoredExceptionHandler(1, VectoredHandler);
    g_prevFilter = SetUnhandledExceptionFilter(UnhandledFilter);
    Write("Crash handlers installed (exceptions will be written to this log)");
}

} // namespace ModLog
