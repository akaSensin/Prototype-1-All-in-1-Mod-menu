#include <windows.h>
#include <stdint.h>

#include "mod_state.h"
#include "log.h"

namespace {
HMODULE g_realXInput = nullptr;
HANDLE  g_initThread = nullptr;

using FnXInputGetState = DWORD(WINAPI*)(DWORD, void*);
using FnXInputSetState = DWORD(WINAPI*)(DWORD, void*);
using FnXInputGetCaps  = DWORD(WINAPI*)(DWORD, DWORD, void*);
using FnXInputEnable   = void(WINAPI*)(BOOL);
using FnXInputDSound   = DWORD(WINAPI*)(DWORD, GUID*, GUID*);
using FnXInputBattery  = DWORD(WINAPI*)(DWORD, BYTE, void*);
using FnXInputKeystroke= DWORD(WINAPI*)(DWORD, DWORD, void*);
using FnOrd100         = DWORD(WINAPI*)(DWORD, void*);
using FnOrd101         = DWORD(WINAPI*)(DWORD);
using FnOrd102         = DWORD(WINAPI*)(DWORD);
using FnOrd103         = DWORD(WINAPI*)(DWORD);

FnXInputGetState  pGetState  = nullptr;
FnXInputSetState  pSetState  = nullptr;
FnXInputGetCaps   pGetCaps   = nullptr;
FnXInputEnable    pEnable    = nullptr;
FnXInputDSound    pDSound    = nullptr;
FnXInputBattery   pBattery   = nullptr;
FnXInputKeystroke pKeystroke = nullptr;
FnOrd100          pOrd100    = nullptr;
FnOrd101          pOrd101    = nullptr;
FnOrd102          pOrd102    = nullptr;
FnOrd103          pOrd103    = nullptr;

void EnsureRealXInputLoaded() {
    if (g_realXInput) return;

    wchar_t sysDir[MAX_PATH] = {};
    UINT len = GetSystemDirectoryW(sysDir, MAX_PATH);
    if (len == 0 || len + 24 >= MAX_PATH) {
        ModLog::Write("XInput: GetSystemDirectoryW failed (err=%lu)", GetLastError());
        return;
    }

    // Windows 8+ no longer ships xinput1_3.dll unless the DirectX June 2010 runtime is installed,
    // so fall back to the newer XInput versions (same exports 2..8) instead of losing controller support.
    static const wchar_t* kCandidates[] = { L"\\xinput1_3.dll", L"\\xinput1_4.dll", L"\\xinput9_1_0.dll" };
    for (const wchar_t* name : kCandidates) {
        wchar_t full[MAX_PATH] = {};
        wcscpy_s(full, sysDir);
        wcscat_s(full, name);
        g_realXInput = LoadLibraryW(full);
        if (g_realXInput) {
            ModLog::Write("XInput: forwarding to %ls", full);
            break;
        }
        ModLog::Write("XInput: could not load %ls (err=%lu)", full, GetLastError());
    }
    if (!g_realXInput) {
        ModLog::Write("XInput: no system XInput DLL available - controller input disabled (game still runs)");
        return;
    }
    pGetState  = reinterpret_cast<FnXInputGetState>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(2)));
    pSetState  = reinterpret_cast<FnXInputSetState>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(3)));
    pGetCaps   = reinterpret_cast<FnXInputGetCaps>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(4)));
    pEnable    = reinterpret_cast<FnXInputEnable>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(5)));
    pDSound    = reinterpret_cast<FnXInputDSound>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(6)));
    pBattery   = reinterpret_cast<FnXInputBattery>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(7)));
    pKeystroke = reinterpret_cast<FnXInputKeystroke>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(8)));
    pOrd100    = reinterpret_cast<FnOrd100>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(100)));
    pOrd101    = reinterpret_cast<FnOrd101>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(101)));
    pOrd102    = reinterpret_cast<FnOrd102>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(102)));
    pOrd103    = reinterpret_cast<FnOrd103>(GetProcAddress(g_realXInput, MAKEINTRESOURCEA(103)));
}

// Isolated in its own function: a crash in mod initialisation must never take the game down with it.
bool SafeInitializeAll() {
    __try {
        ModRuntime::InitializeAll();
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        ModLog::Write("FATAL: exception 0x%08lX during mod initialisation - mod disabled for this session", GetExceptionCode());
        return false;
    }
}

DWORD WINAPI ModInitThread(LPVOID) {
    ModLog::Write("Init thread started, waiting for prototypeenginef.dll and d3d9.dll ...");
    // Wait (up to 60 s) until the engine and Direct3D 9 are mapped. Slow launchers / repacks can take a while.
    bool ready = false;
    for (int i = 0; i < 2400; ++i) {
        if (GetModuleHandleA("prototypeenginef.dll") && GetModuleHandleA("d3d9.dll")) {
            ready = true;
            break;
        }
        Sleep(25);
    }
    ModLog::Write(ready ? "Engine and d3d9.dll are loaded" :
                          "WARNING: timed out waiting for prototypeenginef.dll / d3d9.dll - continuing anyway");
    ModLog::LogEnvironment();
    SafeInitializeAll();
    ModLog::LogLoadedModules();
    ModLog::Write("Init thread finished");
    return 0;
}} // namespace

extern "C" {
DWORD WINAPI Proxy_XInputGetState(DWORD dwUserIndex, void* pState) {
    EnsureRealXInputLoaded();
    if (!pGetState) return ERROR_DEVICE_NOT_CONNECTED;
    DWORD res = pGetState(dwUserIndex, pState);
    if (res == ERROR_SUCCESS && ModRuntime::g_config.menuOpen && pState) {
        // Zero out XINPUT_GAMEPAD (bytes 4..15 of XINPUT_STATE) so controller cannot move player while menu is open
        ZeroMemory(static_cast<uint8_t*>(pState) + 4, 12);
    }
    return res;
}

DWORD WINAPI Proxy_XInputSetState(DWORD dwUserIndex, void* pVibration) {
    EnsureRealXInputLoaded();
    return pSetState ? pSetState(dwUserIndex, pVibration) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI Proxy_XInputGetCapabilities(DWORD dwUserIndex, DWORD dwFlags, void* pCaps) {
    EnsureRealXInputLoaded();
    return pGetCaps ? pGetCaps(dwUserIndex, dwFlags, pCaps) : ERROR_DEVICE_NOT_CONNECTED;
}

void WINAPI Proxy_XInputEnable(BOOL enable) {
    EnsureRealXInputLoaded();
    if (pEnable) pEnable(enable);
}

DWORD WINAPI Proxy_XInputGetDSoundAudioDeviceGuids(DWORD dwUserIndex, GUID* pRender, GUID* pCapture) {
    EnsureRealXInputLoaded();
    return pDSound ? pDSound(dwUserIndex, pRender, pCapture) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI Proxy_XInputGetBatteryInformation(DWORD dwUserIndex, BYTE devType, void* pInfo) {
    EnsureRealXInputLoaded();
    return pBattery ? pBattery(dwUserIndex, devType, pInfo) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI Proxy_XInputGetKeystroke(DWORD dwUserIndex, DWORD dwReserved, void* pKey) {
    EnsureRealXInputLoaded();
    return pKeystroke ? pKeystroke(dwUserIndex, dwReserved, pKey) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI Proxy_XInputOrd100(DWORD dwUserIndex, void* pState) {
    EnsureRealXInputLoaded();
    if (!pOrd100) return ERROR_DEVICE_NOT_CONNECTED;
    DWORD res = pOrd100(dwUserIndex, pState);
    if (res == ERROR_SUCCESS && ModRuntime::g_config.menuOpen && pState) {
        ZeroMemory(static_cast<uint8_t*>(pState) + 4, 12);
    }
    return res;
}

DWORD WINAPI Proxy_XInputOrd101(DWORD dwUserIndex) {
    EnsureRealXInputLoaded();
    return pOrd101 ? pOrd101(dwUserIndex) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI Proxy_XInputOrd102(DWORD dwUserIndex) {
    EnsureRealXInputLoaded();
    return pOrd102 ? pOrd102(dwUserIndex) : ERROR_DEVICE_NOT_CONNECTED;
}

DWORD WINAPI Proxy_XInputOrd103(DWORD dwUserIndex) {
    EnsureRealXInputLoaded();
    return pOrd103 ? pOrd103(dwUserIndex) : ERROR_DEVICE_NOT_CONNECTED;
}
} // extern "C"

BOOL APIENTRY DllMain(HMODULE hModule, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hModule);
        ModRuntime::SetModuleHandle(hModule);
        ModLog::Init(hModule);
        ModLog::InstallCrashHandlers();
        EnsureRealXInputLoaded();
        // Install early API/FPS hooks before prototypeenginef.dll enumerates HID devices
        ModRuntime::InitializeEarlyFpsFix();
        g_initThread = CreateThread(nullptr, 0, ModInitThread, nullptr, 0, nullptr);
        if (!g_initThread) {
            ModLog::Write("ERROR: CreateThread for init failed (err=%lu)", GetLastError());
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        if (reserved != nullptr) {
            // Process is terminating: other threads are already gone and the loader lock is held.
            // Tearing down ImGui / D3D / hooks here is unsafe (this was a possible crash-on-exit),
            // so only persist settings and flush the log.
            ModLog::Write("Process terminating - saving settings and exiting cleanly");
            ModRuntime::SaveConfig();
            ModLog::Shutdown();
            return TRUE;
        }
        ModLog::Write("DLL unloaded by FreeLibrary - shutting down");
        ModRuntime::ShutdownAll();
        if (g_initThread) {
            CloseHandle(g_initThread);
            g_initThread = nullptr;
        }
        if (g_realXInput) {
            FreeLibrary(g_realXInput);
            g_realXInput = nullptr;
        }
        ModLog::Shutdown();
    }
    return TRUE;
}