#include "mod_state.h"

#include <d3d9.h>
#include <wincodec.h>
#include <MinHook.h>
#include <imgui.h>
#include <imgui_impl_dx9.h>
#include <imgui_impl_win32.h>

#include <chrono>
#include <cstdio>
#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace ModRuntime {
void InitializeEngineHooks();
void TickEnginePerFrame();
} // namespace ModRuntime

namespace {

using FnEndScene     = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*);
using FnPresent      = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
using FnReset        = HRESULT(STDMETHODCALLTYPE*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
using FnSetCursorPos = BOOL(WINAPI*)(int, int);
using FnClipCursor   = BOOL(WINAPI*)(const RECT*);

FnEndScene     oEndScene     = nullptr;
FnPresent      oPresent      = nullptr;
FnReset        oReset        = nullptr;
FnSetCursorPos oSetCursorPos = nullptr;
FnClipCursor   oClipCursor   = nullptr;
WNDPROC        oWndProc      = nullptr;

HWND              g_hwnd           = nullptr;
IDirect3DDevice9* g_device         = nullptr;
bool              g_imguiInit      = false;
bool              g_d3dHooked      = false;
bool              g_shuttingDown   = false;
bool              g_cursorWasShown = false;

std::chrono::steady_clock::time_point g_lastFpsTime;
int g_frameCounter = 0;

void UpdateFpsCounter() {
    ++g_frameCounter;
    auto now = std::chrono::steady_clock::now();
    if (g_lastFpsTime.time_since_epoch().count() == 0) {
        g_lastFpsTime = now;
        return;
    }
    double elapsed = std::chrono::duration<double>(now - g_lastFpsTime).count();
    if (elapsed >= 0.5) {
        ModRuntime::g_telemetry.currentFps = static_cast<float>(g_frameCounter / elapsed);
        g_frameCounter = 0;
        g_lastFpsTime  = now;
    }
}

void ApplyDarkNeutralTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding    = 3.0f;
    style.ChildRounding     = 2.0f;
    style.FrameRounding     = 2.0f;
    style.GrabRounding      = 2.0f;
    style.TabRounding       = 2.0f;
    style.ScrollbarRounding = 2.0f;
    style.WindowBorderSize  = 1.0f;
    style.ChildBorderSize   = 1.0f;
    style.FrameBorderSize   = 1.0f;
    style.PopupBorderSize   = 1.0f;
    style.WindowPadding     = ImVec2(12.0f, 12.0f);
    style.FramePadding      = ImVec2(8.0f, 4.0f);
    style.ItemSpacing       = ImVec2(8.0f, 6.0f);

    ImVec4* c = style.Colors;
    // Dark neutral charcoal palette (#09090B / #111214 / #27272A) with restrained crimson accent (#DC2626)
    c[ImGuiCol_Text]                 = ImVec4(0.96f, 0.96f, 0.96f, 1.00f);
    c[ImGuiCol_TextDisabled]         = ImVec4(0.58f, 0.58f, 0.62f, 1.00f);
    c[ImGuiCol_WindowBg]             = ImVec4(0.035f, 0.035f, 0.043f, 0.97f);
    c[ImGuiCol_ChildBg]              = ImVec4(0.067f, 0.071f, 0.078f, 1.00f);
    c[ImGuiCol_PopupBg]              = ImVec4(0.055f, 0.059f, 0.067f, 0.98f);
    c[ImGuiCol_Border]               = ImVec4(0.153f, 0.153f, 0.165f, 1.00f);
    c[ImGuiCol_BorderShadow]         = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);
    c[ImGuiCol_FrameBg]              = ImVec4(0.090f, 0.094f, 0.105f, 1.00f);
    c[ImGuiCol_FrameBgHovered]       = ImVec4(0.133f, 0.137f, 0.153f, 1.00f);
    c[ImGuiCol_FrameBgActive]        = ImVec4(0.165f, 0.169f, 0.188f, 1.00f);
    c[ImGuiCol_TitleBg]              = ImVec4(0.047f, 0.047f, 0.055f, 1.00f);
    c[ImGuiCol_TitleBgActive]        = ImVec4(0.067f, 0.071f, 0.078f, 1.00f);
    c[ImGuiCol_TitleBgCollapsed]     = ImVec4(0.035f, 0.035f, 0.043f, 1.00f);
    c[ImGuiCol_MenuBarBg]            = ImVec4(0.055f, 0.059f, 0.067f, 1.00f);
    c[ImGuiCol_ScrollbarBg]          = ImVec4(0.045f, 0.045f, 0.052f, 1.00f);
    c[ImGuiCol_ScrollbarGrab]        = ImVec4(0.20f, 0.20f, 0.22f, 1.00f);
    c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.28f, 0.28f, 0.31f, 1.00f);
    c[ImGuiCol_ScrollbarGrabActive]  = ImVec4(0.35f, 0.35f, 0.38f, 1.00f);
    c[ImGuiCol_CheckMark]            = ImVec4(0.863f, 0.149f, 0.149f, 1.00f);
    c[ImGuiCol_SliderGrab]           = ImVec4(0.863f, 0.149f, 0.149f, 0.90f);
    c[ImGuiCol_SliderGrabActive]     = ImVec4(0.937f, 0.267f, 0.267f, 1.00f);
    c[ImGuiCol_Button]               = ImVec4(0.118f, 0.122f, 0.137f, 1.00f);
    c[ImGuiCol_ButtonHovered]        = ImVec4(0.180f, 0.184f, 0.204f, 1.00f);
    c[ImGuiCol_ButtonActive]         = ImVec4(0.745f, 0.110f, 0.110f, 1.00f);
    c[ImGuiCol_Header]               = ImVec4(0.133f, 0.137f, 0.153f, 1.00f);
    c[ImGuiCol_HeaderHovered]        = ImVec4(0.190f, 0.195f, 0.215f, 1.00f);
    c[ImGuiCol_HeaderActive]         = ImVec4(0.745f, 0.110f, 0.110f, 0.85f);
    c[ImGuiCol_Separator]            = ImVec4(0.153f, 0.153f, 0.165f, 1.00f);
    c[ImGuiCol_Tab]                  = ImVec4(0.075f, 0.078f, 0.086f, 1.00f);
    c[ImGuiCol_TabHovered]           = ImVec4(0.165f, 0.169f, 0.188f, 1.00f);
    c[ImGuiCol_TabActive]            = ImVec4(0.745f, 0.110f, 0.110f, 0.90f);
    c[ImGuiCol_TabUnfocused]         = ImVec4(0.055f, 0.059f, 0.067f, 1.00f);
    c[ImGuiCol_TabUnfocusedActive]   = ImVec4(0.118f, 0.122f, 0.137f, 1.00f);
}

BOOL WINAPI Hook_SetCursorPos(int X, int Y) {
    if (ModRuntime::g_config.menuOpen) {
        return TRUE;
    }
    return oSetCursorPos(X, Y);
}

BOOL WINAPI Hook_ClipCursor(const RECT* lpRect) {
    if (ModRuntime::g_config.menuOpen && lpRect != nullptr) {
        return oClipCursor(nullptr);
    }
    return oClipCursor(lpRect);
}

LRESULT CALLBACK Hook_WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN && static_cast<int>(wParam) == ModRuntime::g_config.toggleHotkey) {
        if ((lParam & 0x40000000) == 0) { // ignore key repeat
            ModRuntime::g_config.menuOpen = !ModRuntime::g_config.menuOpen;
            if (ModRuntime::g_config.menuOpen) {
                g_cursorWasShown = (ShowCursor(TRUE) >= 1);
                if (oClipCursor) oClipCursor(nullptr);
                else ClipCursor(nullptr);
            } else {
                if (!g_cursorWasShown) {
                    while (ShowCursor(FALSE) >= 0) {}
                }
            }
        }
        return 0;
    }

    if (ModRuntime::g_config.menuOpen) {
        if (msg == WM_SETCURSOR) {
            SetCursor(LoadCursorA(nullptr, IDC_ARROW));
            return TRUE;
        }
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) {
            return 1;
        }
        // Block mouse & keyboard events from reaching the game while menu is open
        switch (msg) {
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_LBUTTONDBLCLK:
        case WM_RBUTTONDOWN:
        case WM_RBUTTONUP:
        case WM_RBUTTONDBLCLK:
        case WM_MBUTTONDOWN:
        case WM_MBUTTONUP:
        case WM_MOUSEWHEEL:
        case WM_KEYDOWN:
        case WM_KEYUP:
        case WM_CHAR:
        case WM_INPUT:
            return 0;
        }
    }

    return CallWindowProcA(oWndProc, hWnd, msg, wParam, lParam);
}

void LoadFontsWithArabic(ImGuiIO& io) {
    io.Fonts->AddFontDefault();
    const char* candidates[] = {
        "C:\\Windows\\Fonts\\tahoma.ttf",
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arial.ttf"
    };
    static const ImWchar kArabicRanges[] = {
        0x0600, 0x06FF,
        0xFE70, 0xFEFF,
        0
    };
    for (const char* fontPath : candidates) {
        if (GetFileAttributesA(fontPath) != INVALID_FILE_ATTRIBUTES) {
            ImFontConfig cfg;
            cfg.MergeMode = true;
            cfg.PixelSnapH = true;
            io.Fonts->AddFontFromFileTTF(fontPath, 15.0f, &cfg, kArabicRanges);
            break;
        }
    }
}

void CaptureScreenshotPng(IDirect3DDevice9* device) {
    if (!device) return;

    IDirect3DSurface9* backBuf = nullptr;
    if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuf)) || !backBuf) {
        return;
    }

    D3DSURFACE_DESC desc = {};
    if (FAILED(backBuf->GetDesc(&desc))) {
        backBuf->Release();
        return;
    }

    // Resolve MSAA backbuffer onto a non-MSAA render target if needed
    IDirect3DSurface9* srcSurf = backBuf;
    IDirect3DSurface9* resolvedRt = nullptr;
    if (desc.MultiSampleType != D3DMULTISAMPLE_NONE) {
        if (SUCCEEDED(device->CreateRenderTarget(desc.Width, desc.Height, desc.Format,
                                                 D3DMULTISAMPLE_NONE, 0, FALSE, &resolvedRt, nullptr)) && resolvedRt) {
            if (SUCCEEDED(device->StretchRect(backBuf, nullptr, resolvedRt, nullptr, D3DTEXF_NONE))) {
                srcSurf = resolvedRt;
            }
        }
    }

    IDirect3DSurface9* sysSurf = nullptr;
    HRESULT hr = device->CreateOffscreenPlainSurface(
        desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &sysSurf, nullptr);
    if (FAILED(hr) || !sysSurf) {
        if (resolvedRt) resolvedRt->Release();
        backBuf->Release();
        return;
    }

    if (FAILED(device->GetRenderTargetData(srcSurf, sysSurf))) {
        sysSurf->Release();
        if (resolvedRt) resolvedRt->Release();
        backBuf->Release();
        return;
    }
    if (resolvedRt) resolvedRt->Release();
    backBuf->Release();

    D3DLOCKED_RECT locked = {};
    if (FAILED(sysSurf->LockRect(&locked, nullptr, D3DLOCK_READONLY))) {
        sysSurf->Release();
        return;
    }

    // Repack into tight 32-bpp BGRA (alpha=0xFF) so stride & pixel format always match PNG
    UINT width  = desc.Width;
    UINT height = desc.Height;
    UINT stride = width * 4;
    std::vector<BYTE> bgra(static_cast<size_t>(stride) * height);
    const auto* srcRows = static_cast<const BYTE*>(locked.pBits);
    for (UINT y = 0; y < height; ++y) {
        const BYTE* s = srcRows + static_cast<size_t>(y) * locked.Pitch;
        BYTE* d       = bgra.data() + static_cast<size_t>(y) * stride;
        if (desc.Format == D3DFMT_A2R10G10B10) {
            const auto* s32 = reinterpret_cast<const uint32_t*>(s);
            for (UINT x = 0; x < width; ++x) {
                uint32_t p = s32[x];
                d[x * 4 + 0] = static_cast<BYTE>(((p >>  0) & 0x3FF) >> 2); // B
                d[x * 4 + 1] = static_cast<BYTE>(((p >> 10) & 0x3FF) >> 2); // G
                d[x * 4 + 2] = static_cast<BYTE>(((p >> 20) & 0x3FF) >> 2); // R
                d[x * 4 + 3] = 0xFF;
            }
        } else {
            // D3DFMT_A8R8G8B8 / D3DFMT_X8R8G8B8 -> memory bytes are B,G,R,A
            std::memcpy(d, s, stride);
            for (UINT x = 0; x < width; ++x) {
                d[x * 4 + 3] = 0xFF;
            }
        }
    }

    sysSurf->UnlockRect();
    sysSurf->Release();

    std::string dir = ModRuntime::GetModDirectory() + "\\Screenshots";
    CreateDirectoryA(dir.c_str(), nullptr);

    SYSTEMTIME st = {};
    GetLocalTime(&st);
    char filename[MAX_PATH] = {};
    snprintf(filename, sizeof(filename),
             "%s\\Prototype_%04u%02u%02u_%02u%02u%02u_%03u.png",
             dir.c_str(),
             st.wYear, st.wMonth, st.wDay,
             st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);

    wchar_t wPath[MAX_PATH] = {};
    MultiByteToWideChar(CP_ACP, 0, filename, -1, wPath, MAX_PATH);

    HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IWICImagingFactory* factory = nullptr;
    IWICStream* stream = nullptr;
    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;

    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&factory))) && factory) {
        if (SUCCEEDED(factory->CreateStream(&stream)) && stream &&
            SUCCEEDED(stream->InitializeFromFilename(wPath, GENERIC_WRITE)) &&
            SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) && encoder &&
            SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
            SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && frame &&
            SUCCEEDED(frame->Initialize(nullptr)) &&
            SUCCEEDED(frame->SetSize(width, height))) {

            WICPixelFormatGUID fmt = GUID_WICPixelFormat32bppBGRA;
            if (SUCCEEDED(frame->SetPixelFormat(&fmt)) &&
                IsEqualGUID(fmt, GUID_WICPixelFormat32bppBGRA) &&
                SUCCEEDED(frame->WritePixels(height, stride, static_cast<UINT>(bgra.size()), bgra.data()))) {
                frame->Commit();
                encoder->Commit();
                snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                         "Saved screenshot: Screenshots\\Prototype_%04u%02u%02u_%02u%02u%02u.png",
                         st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
            }
        }
    }

    if (frame)   frame->Release();
    if (encoder) encoder->Release();
    if (stream)  stream->Release();
    if (factory) factory->Release();
    if (comHr == S_OK || comHr == S_FALSE) CoUninitialize();
}

void EnsureImGuiInitialized(IDirect3DDevice9* device) {
    if (g_imguiInit || !device) return;

    D3DDEVICE_CREATION_PARAMETERS params = {};
    if (FAILED(device->GetCreationParameters(&params)) || !params.hFocusWindow) return;

    g_device = device;
    g_hwnd   = params.hFocusWindow;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // We manage PrototypeModMenu.ini explicitly

    LoadFontsWithArabic(io);
    ApplyDarkNeutralTheme();

    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX9_Init(device);

    oWndProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(g_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(Hook_WndProc)));

    g_imguiInit = true;
}

HRESULT STDMETHODCALLTYPE Hook_EndScene(IDirect3DDevice9* device) {
    if (!g_shuttingDown) {
        EnsureImGuiInitialized(device);
        UpdateFpsCounter();
        ModRuntime::TickEnginePerFrame();

        // Capture clean PNG screenshot (on F8 or UI button) BEFORE rendering ImGui menu
        static bool s_prevF8 = false;
        bool f8Down = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
        if ((f8Down && !s_prevF8) || ModRuntime::g_config.captureScreenshotRequest) {
            ModRuntime::g_config.captureScreenshotRequest = false;
            CaptureScreenshotPng(device);
        }
        s_prevF8 = f8Down;

        bool showToast = (GetTickCount64() < ModRuntime::g_telemetry.toastUntilMs) ||
                         ModRuntime::g_config.remoteVehicleActive;
        if (g_imguiInit && (ModRuntime::g_config.menuOpen || showToast)) {
            ImGuiIO& io = ImGui::GetIO();
            io.MouseDrawCursor = ModRuntime::g_config.menuOpen;

            ImGui_ImplWin32_NewFrame();
            ImGui_ImplDX9_NewFrame();

            if (ModRuntime::g_config.menuOpen) {
                // Fallback sync in case DirectInput exclusive mode / fullscreen swallows Win32 mouse messages
                POINT pt = {};
                if (GetCursorPos(&pt) && g_hwnd) {
                    ScreenToClient(g_hwnd, &pt);
                    io.AddMousePosEvent(static_cast<float>(pt.x), static_cast<float>(pt.y));
                }
                io.AddMouseButtonEvent(0, (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0);
                io.AddMouseButtonEvent(1, (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
            }

            ImGui::NewFrame();

            if (ModRuntime::g_config.menuOpen) {
                ModRuntime::RenderImGuiOverlay();
            } else if (showToast) {
                ImGui::SetNextWindowPos(ImVec2(18.0f, 18.0f), ImGuiCond_Always);
                ImGui::SetNextWindowBgAlpha(0.75f);
                ImGuiWindowFlags toastFlags = ImGuiWindowFlags_NoDecoration |
                                              ImGuiWindowFlags_AlwaysAutoResize |
                                              ImGuiWindowFlags_NoSavedSettings |
                                              ImGuiWindowFlags_NoFocusOnAppearing |
                                              ImGuiWindowFlags_NoNav |
                                              ImGuiWindowFlags_NoInputs;
                if (ImGui::Begin("##ProtoToast", nullptr, toastFlags)) {
                    ImGui::TextUnformatted(ModRuntime::g_telemetry.statusMessage);
                }
                ImGui::End();
            }

            ImGui::EndFrame();
            ImGui::Render();
            ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
        }
    }
    return oEndScene(device);
}

HRESULT STDMETHODCALLTYPE Hook_Reset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* pPresentationParameters) {
    if (g_imguiInit) {
        ImGui_ImplDX9_InvalidateDeviceObjects();
    }
    HRESULT hr = oReset(device, pPresentationParameters);
    if (SUCCEEDED(hr) && g_imguiInit) {
        ImGui_ImplDX9_CreateDeviceObjects();
    }
    return hr;
}

bool InstallD3D9VtableHooks() {
    if (g_d3dHooked) return true;

    HMODULE hD3D9 = GetModuleHandleA("d3d9.dll");
    if (!hD3D9) return false;

    using FnDirect3DCreate9 = IDirect3D9*(WINAPI*)(UINT);
    auto pCreate9 = reinterpret_cast<FnDirect3DCreate9>(GetProcAddress(hD3D9, "Direct3DCreate9"));
    if (!pCreate9) return false;

    IDirect3D9* d3d = pCreate9(D3D_SDK_VERSION);
    if (!d3d) return false;

    WNDCLASSEXA wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = DefWindowProcA;
    wc.hInstance     = GetModuleHandleA(nullptr);
    wc.lpszClassName = "ProtoDummyDX9Class";
    RegisterClassExA(&wc);

    HWND dummyHwnd = CreateWindowExA(
        0, wc.lpszClassName, "Dummy", WS_OVERLAPPEDWINDOW,
        0, 0, 100, 100, nullptr, nullptr, wc.hInstance, nullptr);

    if (!dummyHwnd) {
        d3d->Release();
        UnregisterClassA(wc.lpszClassName, wc.hInstance);
        return false;
    }

    D3DPRESENT_PARAMETERS d3dpp = {};
    d3dpp.Windowed         = TRUE;
    d3dpp.SwapEffect       = D3DSWAPEFFECT_DISCARD;
    d3dpp.hDeviceWindow    = dummyHwnd;
    d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;

    IDirect3DDevice9* dummyDev = nullptr;
    HRESULT hr = d3d->CreateDevice(
        D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, dummyHwnd,
        D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_DISABLE_DRIVER_MANAGEMENT,
        &d3dpp, &dummyDev);

    if (FAILED(hr) || !dummyDev) {
        DestroyWindow(dummyHwnd);
        UnregisterClassA(wc.lpszClassName, wc.hInstance);
        d3d->Release();
        return false;
    }

    void** vtable = *reinterpret_cast<void***>(dummyDev);
    // IDirect3DDevice9: Reset = slot 16, Present = slot 17, EndScene = slot 42
    void* pReset    = vtable[16];
    void* pEndScene = vtable[42];

    dummyDev->Release();
    d3d->Release();
    DestroyWindow(dummyHwnd);
    UnregisterClassA(wc.lpszClassName, wc.hInstance);

    if (MH_CreateHook(pReset, reinterpret_cast<void*>(&Hook_Reset), reinterpret_cast<void**>(&oReset)) == MH_OK) {
        MH_EnableHook(pReset);
    }
    if (MH_CreateHook(pEndScene, reinterpret_cast<void*>(&Hook_EndScene), reinterpret_cast<void**>(&oEndScene)) == MH_OK) {
        MH_EnableHook(pEndScene);
    }

    HMODULE hUser32 = GetModuleHandleA("user32.dll");
    if (hUser32) {
        void* pSetCursorPos = reinterpret_cast<void*>(GetProcAddress(hUser32, "SetCursorPos"));
        void* pClipCursor   = reinterpret_cast<void*>(GetProcAddress(hUser32, "ClipCursor"));
        if (pSetCursorPos && MH_CreateHook(pSetCursorPos, reinterpret_cast<void*>(&Hook_SetCursorPos), reinterpret_cast<void**>(&oSetCursorPos)) == MH_OK) {
            MH_EnableHook(pSetCursorPos);
        }
        if (pClipCursor && MH_CreateHook(pClipCursor, reinterpret_cast<void*>(&Hook_ClipCursor), reinterpret_cast<void**>(&oClipCursor)) == MH_OK) {
            MH_EnableHook(pClipCursor);
        }
    }

    g_d3dHooked = true;
    return true;
}

} // namespace

namespace ModRuntime {

void InitializeAll() {
    InitializeEarlyFpsFix();
    InitializeEngineHooks();
    for (int i = 0; i < 60 && !InstallD3D9VtableHooks(); ++i) {
        Sleep(100);
    }
}

void ShutdownAll() {
    g_shuttingDown = true;
    SaveConfig();

    if (g_hwnd && oWndProc) {
        SetWindowLongPtrA(g_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(oWndProc));
        oWndProc = nullptr;
    }
    if (g_imguiInit) {
        ImGui_ImplDX9_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        g_imguiInit = false;
    }

    MH_DisableHook(MH_ALL_HOOKS);
    MH_Uninitialize();
}

} // namespace ModRuntime
