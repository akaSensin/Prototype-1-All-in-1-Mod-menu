#include "mod_state.h"
#include "log.h"

#include <windows.h>
#include <setupapi.h>
#include <objbase.h>
#include <initguid.h>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <MinHook.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <string>

namespace {

// {25E609E4-B259-11CF-BFC7-444553540000} CLSID_DirectInput8
const GUID kClsidDirectInput8 = {
    0x25E609E4, 0xB259, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 }
};

// {BF798030-483A-4DA2-AA99-5D64ED369700} IID_IDirectInput8A
const GUID kIidIDirectInput8A = {
    0xBF798030, 0x483A, 0x4DA2, { 0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00 }
};

// {4D1E55B2-F16F-11CF-88CB-001111000030} GUID_DEVINTERFACE_HID
const GUID kGuidDevInterfaceHid = {
    0x4D1E55B2, 0xF16F, 0x11CF, { 0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30 }
};

using FnCoCreateInstance = HRESULT(WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);
using FnDICreateDeviceA  = HRESULT(STDMETHODCALLTYPE*)(IDirectInput8A*, REFGUID, LPDIRECTINPUTDEVICE8A*, LPUNKNOWN);
using FnDIEnumDevicesA   = HRESULT(STDMETHODCALLTYPE*)(IDirectInput8A*, DWORD, LPDIENUMDEVICESCALLBACKA, LPVOID, DWORD);
using FnDIGetDeviceState = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8A*, DWORD, LPVOID);
using FnDIGetDeviceData  = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8A*, DWORD, LPDIDEVICEOBJECTDATA, LPDWORD, DWORD);
using FnSetupDiEnumDevIf = BOOL(WINAPI*)(HDEVINFO, PSP_DEVINFO_DATA, const GUID*, DWORD, PSP_DEVICE_INTERFACE_DATA);
using FnSetupDiGetDetailA= BOOL(WINAPI*)(HDEVINFO, PSP_DEVICE_INTERFACE_DATA, PSP_DEVICE_INTERFACE_DETAIL_DATA_A, DWORD, PDWORD, PSP_DEVINFO_DATA);
using FnSetupDiGetRegPropA = BOOL(WINAPI*)(HDEVINFO, PSP_DEVINFO_DATA, DWORD, PDWORD, PBYTE, DWORD, PDWORD);

FnCoCreateInstance   oCoCreateInstance   = nullptr;
FnDICreateDeviceA    oDICreateDeviceA    = nullptr;
FnDIEnumDevicesA     oDIEnumDevicesA     = nullptr;
FnDIGetDeviceState   oDIGetDeviceState   = nullptr;
FnDIGetDeviceData    oDIGetDeviceData    = nullptr;
FnSetupDiEnumDevIf   oSetupDiEnumDevIf   = nullptr;
FnSetupDiGetDetailA  oSetupDiGetDetailA  = nullptr;
FnSetupDiGetRegPropA oSetupDiGetRegPropA = nullptr;

bool g_fpsFixHooked = false;
bool g_diHooked     = false;
bool g_diDevHooked  = false;

std::string ToLowerAscii(const char* s) {
    if (!s) return {};
    std::string out(s);
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

bool IsFilteredHidText(const std::string& lower) {
    if (lower.find("hid-compliant consumer control device") != std::string::npos) {
        return true;
    }
    if (ModRuntime::g_config.fpsFixAlsoVendor &&
        lower.find("hid-compliant vendor-defined device") != std::string::npos) {
        return true;
    }
    return false;
}

volatile LONG g_filterLogCount = 0;
bool ShouldLogFilter() { return InterlockedIncrement(&g_filterLogCount) <= 24; }

struct EnumWrapperCtx {
    LPDIENUMDEVICESCALLBACKA origCb;
    LPVOID origRef;
};

BOOL CALLBACK FilteredDIEnumCallback(LPCDIDEVICEINSTANCEA lpddi, LPVOID pvRef) {
    auto* ctx = static_cast<EnumWrapperCtx*>(pvRef);
    if (!lpddi) return DIENUM_CONTINUE;

    if (ModRuntime::g_config.fpsFixEnabled) {
        const DWORD devType = lpddi->dwDevType & 0xFF;
        // Keep Mouse (0x12) and Keyboard (0x13) and real Gamepads/Joysticks (0x14..0x18).
        // Skip generic supplemental/consumer HID devices (DI8DEVTYPE_SUPPLEMENTAL = 0x1C,
        // DI8DEVTYPE_DEVICE = 0x11, remote controls, etc.) that stall polling on Win8/10/11.
        if (devType == DI8DEVTYPE_DEVICE || devType == DI8DEVTYPE_SUPPLEMENTAL) {
            InterlockedIncrement(&ModRuntime::g_telemetry.diFilteredCount);
            if (ShouldLogFilter()) ModLog::Write("  DirectInput filter: skipped '%s' (devType=0x%02lX)", lpddi->tszProductName, devType);
            return DIENUM_CONTINUE;
        }
        // Also check usage page: Consumer Control (0x0C) or Vendor-Defined (>= 0xFF00)
        if (lpddi->wUsagePage == 0x0C ||
            (ModRuntime::g_config.fpsFixAlsoVendor && lpddi->wUsagePage >= 0xFF00)) {
            InterlockedIncrement(&ModRuntime::g_telemetry.diFilteredCount);
            if (ShouldLogFilter()) ModLog::Write("  DirectInput filter: skipped '%s' (usagePage=0x%04X)", lpddi->tszProductName, lpddi->wUsagePage);
            return DIENUM_CONTINUE;
        }
    }

    return ctx->origCb ? ctx->origCb(lpddi, ctx->origRef) : DIENUM_CONTINUE;
}

HRESULT STDMETHODCALLTYPE Hook_DIEnumDevicesA(
    IDirectInput8A* self,
    DWORD dwDevType,
    LPDIENUMDEVICESCALLBACKA lpCallback,
    LPVOID pvRef,
    DWORD dwFlags)
{
    if (!lpCallback || !ModRuntime::g_config.fpsFixEnabled) {
        return oDIEnumDevicesA(self, dwDevType, lpCallback, pvRef, dwFlags);
    }

    EnumWrapperCtx ctx{ lpCallback, pvRef };
    return oDIEnumDevicesA(self, dwDevType, FilteredDIEnumCallback, &ctx, dwFlags);
}

HRESULT STDMETHODCALLTYPE Hook_DIGetDeviceState(IDirectInputDevice8A* self, DWORD cbData, LPVOID lpvData) {
    HRESULT hr = oDIGetDeviceState(self, cbData, lpvData);
    if (SUCCEEDED(hr) && ModRuntime::g_config.menuOpen && lpvData && cbData > 0) {
        std::memset(lpvData, 0, cbData);
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE Hook_DIGetDeviceData(IDirectInputDevice8A* self, DWORD cbObjectData,
                                               LPDIDEVICEOBJECTDATA rgdod, LPDWORD pdwInOut, DWORD dwFlags) {
    HRESULT hr = oDIGetDeviceData(self, cbObjectData, rgdod, pdwInOut, dwFlags);
    if (SUCCEEDED(hr) && ModRuntime::g_config.menuOpen && pdwInOut) {
        *pdwInOut = 0;
    }
    return hr;
}

void HookDirectInputDeviceVtable(IDirectInputDevice8A* dev) {
    if (g_diDevHooked || !dev) return;
    void** vtable = *reinterpret_cast<void***>(dev);
    if (!vtable) return;

    // IDirectInputDevice8A: GetDeviceState = slot 9, GetDeviceData = slot 10
    bool okState = (MH_CreateHook(vtable[9], reinterpret_cast<void*>(&Hook_DIGetDeviceState),
                                  reinterpret_cast<void**>(&oDIGetDeviceState)) == MH_OK &&
                    MH_EnableHook(vtable[9]) == MH_OK);
    bool okData  = (MH_CreateHook(vtable[10], reinterpret_cast<void*>(&Hook_DIGetDeviceData),
                                  reinterpret_cast<void**>(&oDIGetDeviceData)) == MH_OK &&
                    MH_EnableHook(vtable[10]) == MH_OK);
    if (okState || okData) {
        g_diDevHooked = true;
        ModLog::Write("  DirectInput8 device input-block hooks installed (state=%d data=%d)",
                      okState ? 1 : 0, okData ? 1 : 0);
    }
}

HRESULT STDMETHODCALLTYPE Hook_DICreateDeviceA(IDirectInput8A* self, REFGUID rguid,
                                               LPDIRECTINPUTDEVICE8A* lplpDirectInputDevice, LPUNKNOWN pUnkOuter) {
    HRESULT hr = oDICreateDeviceA(self, rguid, lplpDirectInputDevice, pUnkOuter);
    if (SUCCEEDED(hr) && lplpDirectInputDevice && *lplpDirectInputDevice) {
        HookDirectInputDeviceVtable(*lplpDirectInputDevice);
    }
    return hr;
}

void HookDirectInputVtable(IDirectInput8A* di) {
    if (g_diHooked || !di) return;
    void** vtable = *reinterpret_cast<void***>(di);
    if (!vtable) return;

    // IDirectInput8A::CreateDevice is vtable slot 3, EnumDevices is vtable slot 4
    if (MH_CreateHook(vtable[3], reinterpret_cast<void*>(&Hook_DICreateDeviceA),
                      reinterpret_cast<void**>(&oDICreateDeviceA)) == MH_OK) {
        MH_EnableHook(vtable[3]);
    }
    if (MH_CreateHook(vtable[4], reinterpret_cast<void*>(&Hook_DIEnumDevicesA),
                      reinterpret_cast<void**>(&oDIEnumDevicesA)) == MH_OK) {
        MH_EnableHook(vtable[4]);
        g_diHooked = true;
        ModLog::Write("  DirectInput8 CreateDevice + EnumDevices hooks installed");
    }
}

HRESULT WINAPI Hook_CoCreateInstance(
    REFCLSID rclsid,
    LPUNKNOWN pUnkOuter,
    DWORD dwClsContext,
    REFIID riid,
    LPVOID* ppv)
{
    HRESULT hr = oCoCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, ppv);
    if (SUCCEEDED(hr) && ppv && *ppv &&
        IsEqualGUID(rclsid, kClsidDirectInput8) &&
        IsEqualGUID(riid, kIidIDirectInput8A)) {
        HookDirectInputVtable(reinterpret_cast<IDirectInput8A*>(*ppv));
    }
    return hr;
}

BOOL WINAPI Hook_SetupDiEnumDeviceInterfaces(
    HDEVINFO DeviceInfoSet,
    PSP_DEVINFO_DATA DeviceInfoData,
    const GUID* InterfaceClassGuid,
    DWORD MemberIndex,
    PSP_DEVICE_INTERFACE_DATA DeviceInterfaceData)
{
    if (!ModRuntime::g_config.fpsFixEnabled || !InterfaceClassGuid ||
        !IsEqualGUID(*InterfaceClassGuid, kGuidDevInterfaceHid)) {
        return oSetupDiEnumDevIf(DeviceInfoSet, DeviceInfoData, InterfaceClassGuid, MemberIndex, DeviceInterfaceData);
    }

    // Prototype scans HID devices by incrementing MemberIndex 0, 1, 2... until FALSE.
    // We still return TRUE so the loop completes cleanly, but let SetupDiGetDeviceInterfaceDetailA /
    // SetupDiGetDeviceRegistryPropertyA reject consumer/vendor HID devices when queried!
    BOOL ok = oSetupDiEnumDevIf(DeviceInfoSet, DeviceInfoData, InterfaceClassGuid, MemberIndex, DeviceInterfaceData);
    if (!ok || !DeviceInterfaceData) return ok;

    if (oSetupDiGetDetailA && oSetupDiGetRegPropA) {
        SP_DEVINFO_DATA devInfo = {};
        devInfo.cbSize = sizeof(devInfo);
        char buf[512] = {};
        auto* detail = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_A>(buf);
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A);
        if (oSetupDiGetDetailA(DeviceInfoSet, DeviceInterfaceData, detail, sizeof(buf), nullptr, &devInfo)) {
            char friendly[256] = {};
            if (oSetupDiGetRegPropA(DeviceInfoSet, &devInfo, SPDRP_DEVICEDESC, nullptr,
                                    reinterpret_cast<PBYTE>(friendly), sizeof(friendly), nullptr) ||
                oSetupDiGetRegPropA(DeviceInfoSet, &devInfo, SPDRP_FRIENDLYNAME, nullptr,
                                    reinterpret_cast<PBYTE>(friendly), sizeof(friendly), nullptr)) {
                if (IsFilteredHidText(ToLowerAscii(friendly))) {
                    InterlockedIncrement(&ModRuntime::g_telemetry.hidFilteredCount);
                    if (ShouldLogFilter()) ModLog::Write("  HID filter: hiding '%s'", friendly);
                    // Mark interface data invalid / skip by clearing flags; caller checks detail/property next.
                    DeviceInterfaceData->Flags = 0;
                }
            }
        }
    }
    return ok;
}

BOOL WINAPI Hook_SetupDiGetDeviceInterfaceDetailA(
    HDEVINFO DeviceInfoSet,
    PSP_DEVICE_INTERFACE_DATA DeviceInterfaceData,
    PSP_DEVICE_INTERFACE_DETAIL_DATA_A DeviceInterfaceDetailData,
    DWORD DeviceInterfaceDetailDataSize,
    PDWORD RequiredSize,
    PSP_DEVINFO_DATA DeviceInfoData)
{
    if (ModRuntime::g_config.fpsFixEnabled && DeviceInterfaceData && DeviceInterfaceData->Flags == 0) {
        SetLastError(ERROR_NO_MORE_ITEMS);
        return FALSE;
    }

    SP_DEVINFO_DATA localDev = {};
    localDev.cbSize = sizeof(localDev);
    PSP_DEVINFO_DATA pDev = DeviceInfoData ? DeviceInfoData : &localDev;

    BOOL ok = oSetupDiGetDetailA(
        DeviceInfoSet, DeviceInterfaceData, DeviceInterfaceDetailData,
        DeviceInterfaceDetailDataSize, RequiredSize, pDev);

    if (ok && ModRuntime::g_config.fpsFixEnabled && oSetupDiGetRegPropA) {
        char desc[256] = {};
        if (oSetupDiGetRegPropA(DeviceInfoSet, pDev, SPDRP_DEVICEDESC, nullptr,
                                reinterpret_cast<PBYTE>(desc), sizeof(desc), nullptr) ||
            oSetupDiGetRegPropA(DeviceInfoSet, pDev, SPDRP_FRIENDLYNAME, nullptr,
                                reinterpret_cast<PBYTE>(desc), sizeof(desc), nullptr)) {
            if (IsFilteredHidText(ToLowerAscii(desc))) {
                InterlockedIncrement(&ModRuntime::g_telemetry.hidFilteredCount);
                if (ShouldLogFilter()) ModLog::Write("  HID filter: rejecting '%s' at detail query", desc);
                if (DeviceInterfaceDetailData && DeviceInterfaceDetailDataSize >= sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A)) {
                    DeviceInterfaceDetailData->DevicePath[0] = '\0';
                }
                SetLastError(ERROR_ACCESS_DENIED);
                return FALSE;
            }
        }
    }
    return ok;
}

} // namespace

namespace ModRuntime {

void InitializeEarlyFpsFix() {
    if (g_fpsFixHooked) return;
    g_fpsFixHooked = true;   // set first: never run this twice (DllMain + init thread)
    LoadConfig();
    ModLog::Write("Config loaded: HID/DirectInput fix %s (also vendor devices: %s)",
                  g_config.fpsFixEnabled ? "ENABLED" : "disabled", g_config.fpsFixAlsoVendor ? "yes" : "no");

    MH_STATUS init = MH_Initialize();
    if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) {
        ModLog::Write("ERROR: MH_Initialize failed: %s - hooks (FPS fix, overlay, cheats) will be unavailable", MH_StatusToString(init));
        return;
    }

    auto hookApi = [](const char* label, void* target, void* detour, void** orig) {
        if (!target) {
            ModLog::Write("  FPS-fix hook skipped (function not found): %s", label);
            return;
        }
        MH_STATUS st = MH_CreateHook(target, detour, orig);
        if (st == MH_OK) st = MH_EnableHook(target);
        ModLog::Write("  FPS-fix hook %-34s %s", label, st == MH_OK ? "OK" : MH_StatusToString(st));
    };

    // NOTE: these modules are already loaded in every normal Windows process, so GetModuleHandle
    // succeeds and we never call LoadLibrary while holding the loader lock unless truly necessary.
    HMODULE hOle32 = GetModuleHandleA("ole32.dll");
    if (!hOle32) hOle32 = LoadLibraryA("ole32.dll");
    if (hOle32) {
        hookApi("ole32!CoCreateInstance",
                reinterpret_cast<void*>(GetProcAddress(hOle32, "CoCreateInstance")),
                reinterpret_cast<void*>(&Hook_CoCreateInstance), reinterpret_cast<void**>(&oCoCreateInstance));
    }

    HMODULE hSetup = GetModuleHandleA("setupapi.dll");
    if (!hSetup) hSetup = LoadLibraryA("setupapi.dll");
    if (hSetup) {
        void* pRegProp = reinterpret_cast<void*>(GetProcAddress(hSetup, "SetupDiGetDeviceRegistryPropertyA"));
        oSetupDiGetRegPropA = reinterpret_cast<FnSetupDiGetRegPropA>(pRegProp);

        hookApi("setupapi!SetupDiEnumDeviceInterfaces",
                reinterpret_cast<void*>(GetProcAddress(hSetup, "SetupDiEnumDeviceInterfaces")),
                reinterpret_cast<void*>(&Hook_SetupDiEnumDeviceInterfaces), reinterpret_cast<void**>(&oSetupDiEnumDevIf));
        hookApi("setupapi!SetupDiGetDeviceInterfaceDetailA",
                reinterpret_cast<void*>(GetProcAddress(hSetup, "SetupDiGetDeviceInterfaceDetailA")),
                reinterpret_cast<void*>(&Hook_SetupDiGetDeviceInterfaceDetailA), reinterpret_cast<void**>(&oSetupDiGetDetailA));
    } else {
        ModLog::Write("  FPS-fix: setupapi.dll unavailable (err=%lu)", GetLastError());
    }
}

} // namespace ModRuntime
