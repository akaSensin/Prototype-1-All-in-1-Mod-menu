#include "mod_state.h"
#include "log.h"

#include <d3d9.h>
#include <wincodec.h>
#include <mmsystem.h>
#include <intrin.h>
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
using FnCreateDevice = HRESULT(STDMETHODCALLTYPE*)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
using FnSetCursorPos = BOOL(WINAPI*)(int, int);
using FnClipCursor   = BOOL(WINAPI*)(const RECT*);

FnEndScene     oEndScene     = nullptr;
FnPresent      oPresent      = nullptr;
FnReset        oReset        = nullptr;
FnCreateDevice oCreateDevice = nullptr;
FnSetCursorPos oSetCursorPos = nullptr;
FnClipCursor   oClipCursor   = nullptr;
WNDPROC        oWndProc      = nullptr;

HWND              g_hwnd           = nullptr;
IDirect3DDevice9* g_device         = nullptr;
ImFont*           g_titleFont      = nullptr;
bool              g_imguiInit      = false;
bool              g_d3dHooked      = false;
bool              g_shuttingDown   = false;
bool              g_imguiFailed    = false;
bool              g_createDevHooked = false;
bool              g_cursorHooked   = false;
volatile LONG     g_modFaults      = 0;
bool              g_modDisabled    = false;
ULONGLONG         g_lastHeartbeat  = 0;
bool              g_firstFrameLogged = false;
int               g_menuToggleLogs = 0;
bool              g_cursorWasShown = false;

std::chrono::steady_clock::time_point g_lastFpsTime;
int g_frameCounter = 0;

// FPS Unlocker: 1-frame-in-flight GPU event sync + Precision Hybrid QPC Frame Pacer
IDirect3DQuery9* g_syncQueries[2] = { nullptr, nullptr };
bool             g_syncIssued[2]  = { false, false };
int              g_syncSlot       = 0;
bool             g_timerPeriodSet = false;
LARGE_INTEGER    g_qpcFreq        = {};
LONGLONG         g_nextFrameQpc   = 0;

void ReleaseSyncQueries() {
    for (int i = 0; i < 2; ++i) {
        if (g_syncQueries[i]) {
            g_syncQueries[i]->Release();
            g_syncQueries[i] = nullptr;
        }
        g_syncIssued[i] = false;
    }
    g_syncSlot = 0;
    g_nextFrameQpc = 0;
}

void RunLowLatencySyncAndFramePacer(IDirect3DDevice9* device) {
    const auto& cfg = ModRuntime::g_config;

    // 1. High-FPS Mouse Fix: keep max 1 frame in flight on GPU so mouse never feels delayed/stuttery
    if (cfg.mouseInputFixEnabled && device) {
        if (!g_syncQueries[0] && !g_syncQueries[1]) {
            device->CreateQuery(D3DQUERYTYPE_EVENT, &g_syncQueries[0]);
            device->CreateQuery(D3DQUERYTYPE_EVENT, &g_syncQueries[1]);
        }
        int cur = g_syncSlot;
        int prev = cur ^ 1;
        if (g_syncQueries[cur]) {
            g_syncQueries[cur]->Issue(D3DISSUE_END);
            g_syncIssued[cur] = true;
        }
        if (g_syncQueries[prev] && g_syncIssued[prev]) {
            if (g_qpcFreq.QuadPart == 0) QueryPerformanceFrequency(&g_qpcFreq);
            LARGE_INTEGER waitStart = {};
            QueryPerformanceCounter(&waitStart);
            const LONGLONG maxWaitTicks = (g_qpcFreq.QuadPart > 0) ? (g_qpcFreq.QuadPart / 40) : 0; // 25ms safety cap
            while (g_syncQueries[prev]->GetData(nullptr, 0, D3DGETDATA_FLUSH) == S_FALSE) {
                _mm_pause();
                if (maxWaitTicks > 0) {
                    LARGE_INTEGER now = {};
                    QueryPerformanceCounter(&now);
                    if (now.QuadPart - waitStart.QuadPart >= maxWaitTicks) break;
                }
            }
            g_syncIssued[prev] = false;
        }
        g_syncSlot = prev;
    }

    // 2. Optional Smooth QPC Frame Cap (0 = Off, 30..300 = flat frametimes without Sleep() stutter)
    int limit = cfg.fpsLimit;
    if (limit <= 0) {
        g_nextFrameQpc = 0;
        return;
    }
    if (limit < 30) limit = 30;
    if (limit > 300) limit = 300;

    if (g_qpcFreq.QuadPart == 0) {
        QueryPerformanceFrequency(&g_qpcFreq);
    }
    if (g_qpcFreq.QuadPart <= 0) return;

    const LONGLONG targetTicks = g_qpcFreq.QuadPart / limit;
    const LONGLONG spinMargin  = (g_qpcFreq.QuadPart * 2) / 1000; // 2.0 ms spin window

    LARGE_INTEGER now = {};
    QueryPerformanceCounter(&now);
    if (g_nextFrameQpc == 0 || now.QuadPart > g_nextFrameQpc + targetTicks) {
        g_nextFrameQpc = now.QuadPart + targetTicks;
        return;
    }

    // Coarse 1ms sleep while well ahead of deadline, then spin-wait with _mm_pause() for sub-0.05ms accuracy
    while (now.QuadPart + spinMargin < g_nextFrameQpc) {
        Sleep(1);
        QueryPerformanceCounter(&now);
    }
    while (now.QuadPart < g_nextFrameQpc) {
        _mm_pause();
        QueryPerformanceCounter(&now);
    }
    g_nextFrameQpc += targetTicks;
}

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
    if (ModRuntime::g_config.bindingPhotoHotkey) {
        if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN || msg == WM_KEYUP || msg == WM_SYSKEYUP || msg == WM_CHAR) {
            return 0;
        }
    }

    if (msg == WM_KEYDOWN && static_cast<int>(wParam) == ModRuntime::g_config.toggleHotkey) {
        if ((lParam & 0x40000000) == 0) { // ignore key repeat
            ModRuntime::g_config.menuOpen = !ModRuntime::g_config.menuOpen;
            if (g_menuToggleLogs++ < 10) ModLog::Write("Menu %s", ModRuntime::g_config.menuOpen ? "opened" : "closed");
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

void LoadUnicodeFonts(ImGuiIO& io) {
    static const ImWchar kBaseRanges[] = {
        0x0020, 0x00FF, // Basic Latin + Latin-1 Supplement (EN, DE, ES, PT)
        0x0400, 0x052F, // Cyrillic (RU)
        0x2010, 0x2026, // Punctuation / dashes
        0
    };
    static const ImWchar kArabicRanges[] = {
        0x0600, 0x06FF,
        0xFE70, 0xFEFF,
        0
    };
    static const ImWchar kDevanagariRanges[] = {
        0x0900, 0x097F, // Hindi / Devanagari
        0
    };

    const char* baseCandidates[] = {
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\tahoma.ttf",
        "C:\\Windows\\Fonts\\arial.ttf"
    };
    bool baseLoaded = false;
    for (const char* fontPath : baseCandidates) {
        if (GetFileAttributesA(fontPath) != INVALID_FILE_ATTRIBUTES) {
            ImFontConfig cfg;
            cfg.OversampleH = 2;
            cfg.OversampleV = 1;
            cfg.PixelSnapH  = true;
            if (io.Fonts->AddFontFromFileTTF(fontPath, 16.0f, &cfg, kBaseRanges) != nullptr) {
                baseLoaded = true;
                break;
            }
        }
    }
    if (!baseLoaded) {
        io.Fonts->AddFontDefault();
    }

    // Merge Arabic glyphs
    const char* arabicCandidates[] = {
        "C:\\Windows\\Fonts\\tahoma.ttf",
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\arial.ttf"
    };
    for (const char* fontPath : arabicCandidates) {
        if (GetFileAttributesA(fontPath) != INVALID_FILE_ATTRIBUTES) {
            ImFontConfig cfg;
            cfg.MergeMode  = true;
            cfg.PixelSnapH = true;
            io.Fonts->AddFontFromFileTTF(fontPath, 16.0f, &cfg, kArabicRanges);
            break;
        }
    }

    // Merge Devanagari (Hindi) glyphs
    const char* hindiCandidates[] = {
        "C:\\Windows\\Fonts\\Nirmala.ttf",
        "C:\\Windows\\Fonts\\mangal.ttf"
    };
    for (const char* fontPath : hindiCandidates) {
        if (GetFileAttributesA(fontPath) != INVALID_FILE_ATTRIBUTES) {
            ImFontConfig cfg;
            cfg.MergeMode  = true;
            cfg.PixelSnapH = true;
            io.Fonts->AddFontFromFileTTF(fontPath, 17.0f, &cfg, kDevanagariRanges);
            break;
        }
    }

    // Load bold title font for Trainer Sidebar header banner
    g_titleFont = nullptr;
    const char* boldCandidates[] = {
        "C:\\Windows\\Fonts\\segoeuib.ttf",
        "C:\\Windows\\Fonts\\tahomabd.ttf",
        "C:\\Windows\\Fonts\\arialbd.ttf"
    };
    for (const char* fontPath : boldCandidates) {
        if (GetFileAttributesA(fontPath) != INVALID_FILE_ATTRIBUTES) {
            ImFontConfig cfg;
            cfg.OversampleH = 2;
            cfg.OversampleV = 1;
            cfg.PixelSnapH  = true;
            g_titleFont = io.Fonts->AddFontFromFileTTF(fontPath, 24.0f, &cfg, kBaseRanges);
            if (g_titleFont) break;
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
    if (g_imguiInit || g_imguiFailed || !device) return;

    D3DDEVICE_CREATION_PARAMETERS params = {};
    if (FAILED(device->GetCreationParameters(&params)) || !params.hFocusWindow) return;

    g_device = device;
    g_hwnd   = params.hFocusWindow;

    char cls[128] = {};
    GetClassNameA(g_hwnd, cls, sizeof(cls));
    ModLog::Write("ImGui init: device=%p hwnd=%p class='%s' unicode=%d", static_cast<void*>(device),
                  static_cast<void*>(g_hwnd), cls, IsWindowUnicode(g_hwnd) ? 1 : 0);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // We manage PrototypeModMenu.ini explicitly

    LoadUnicodeFonts(io);
    ApplyDarkNeutralTheme();

    if (!ImGui_ImplWin32_Init(g_hwnd)) {
        ModLog::Write("ERROR: ImGui_ImplWin32_Init failed - overlay disabled");
        ImGui::DestroyContext();
        g_imguiFailed = true;
        return;
    }
    if (!ImGui_ImplDX9_Init(device)) {
        ModLog::Write("ERROR: ImGui_ImplDX9_Init failed - overlay disabled");
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        g_imguiFailed = true;
        return;
    }

    oWndProc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrA(g_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(Hook_WndProc)));
    if (!oWndProc) {
        ModLog::Write("WARNING: SetWindowLongPtr (WndProc hook) failed, err=%lu - hotkeys/menu input may not work", GetLastError());
    }

    g_imguiInit = true;
    ModLog::Write("ImGui initialised OK. Press INSERT in-game to open the menu.");
}

void LogHeartbeat() {
    ULONGLONG now = GetTickCount64();
    if (now - g_lastHeartbeat < 30000) return;
    g_lastHeartbeat = now;
    const auto& c = ModRuntime::g_config;
    const auto& t = ModRuntime::g_telemetry;
    ModLog::Write("heartbeat: fps=%.0f engine=%d player=%d camera=%d menu=%d | god=%d ammo=%d crit=%d charge=%d jump=%.1f punch=%.1f "
                  "time=%d fov=%d(%.0f) fpsCam=%d photo=%d remote=%d police=%d veh=%d npc=%d timecycle=%d",
                  t.currentFps, t.engineAttached, t.playerFound, t.cameraFound, c.menuOpen,
                  c.godMode, c.unlimitedAmmo, c.unlimitedCriticalMass, c.instantPowerCharge,
                  c.jumpHeightMult, c.punchPowerMult,
                  c.overrideTimeOfDay, c.overrideFov, c.fovDegrees, c.fpsCamera, c.photoMode, c.remoteVehicleActive,
                  c.noPolice, c.noVehicles, c.noNpcs, c.timeCycle.enabled);
}

void HandlePhotoModeHotkey() {
    static bool s_prevPhotoKeyDown = false;
    static bool s_wasBinding = false;
    static bool s_bindPrevDown[256] = {};

    HWND fg = GetForegroundWindow();
    HWND root = g_hwnd ? GetAncestor(g_hwnd, GA_ROOT) : nullptr;
    bool focused = (g_hwnd && (fg == g_hwnd || (root && fg == root)));
    if (!focused) {
        if (ModRuntime::g_config.bindingPhotoHotkey) {
            ModRuntime::g_config.bindingPhotoHotkey = false;
        }
        s_wasBinding = false;
        s_prevPhotoKeyDown = false;
        return;
    }

    if (ModRuntime::g_config.bindingPhotoHotkey) {
        if (!s_wasBinding) {
            for (int k = 0; k < 256; ++k) {
                s_bindPrevDown[k] = (GetAsyncKeyState(k) & 0x8000) != 0;
            }
            s_wasBinding = true;
            return;
        }
        for (int k = 0x08; k <= 0xFE; ++k) {
            if (k == VK_SHIFT || k == VK_CONTROL || k == VK_MENU ||
                k == VK_LWIN || k == VK_RWIN || k == VK_APPS) {
                continue;
            }
            bool down = (GetAsyncKeyState(k) & 0x8000) != 0;
            if (down && !s_bindPrevDown[k]) {
                if (k == VK_ESCAPE) {
                    ModRuntime::g_config.bindingPhotoHotkey = false;
                    s_wasBinding = false;
                    s_prevPhotoKeyDown = true;
                    snprintf(ModRuntime::g_telemetry.statusMessage,
                             sizeof(ModRuntime::g_telemetry.statusMessage),
                             "Photo Mode keybind cancelled");
                    ModRuntime::g_telemetry.toastUntilMs = GetTickCount64() + 1500;
                    return;
                }
                if (k == ModRuntime::g_config.toggleHotkey || k == VK_F8) {
                    snprintf(ModRuntime::g_telemetry.statusMessage,
                             sizeof(ModRuntime::g_telemetry.statusMessage),
                             "Key already reserved (pick another key)");
                    ModRuntime::g_telemetry.toastUntilMs = GetTickCount64() + 1800;
                } else {
                    ModRuntime::g_config.photoModeHotkey = k;
                    ModRuntime::g_config.bindingPhotoHotkey = false;
                    s_wasBinding = false;
                    s_prevPhotoKeyDown = true;
                    ModRuntime::SaveConfig();
                    char keyBuf[32] = {};
                    ModRuntime::FormatVirtualKeyName(k, keyBuf, sizeof(keyBuf));
                    snprintf(ModRuntime::g_telemetry.statusMessage,
                             sizeof(ModRuntime::g_telemetry.statusMessage),
                             "Photo Mode hotkey set to [%s] (saved)", keyBuf);
                    ModRuntime::g_telemetry.toastUntilMs = GetTickCount64() + 2000;
                    return;
                }
            }
            s_bindPrevDown[k] = down;
        }
        return;
    }

    s_wasBinding = false;
    int hk = ModRuntime::g_config.photoModeHotkey;
    bool down = (hk >= 8 && hk <= 254) && ((GetAsyncKeyState(hk) & 0x8000) != 0);
    bool typing = (g_imguiInit && ImGui::GetIO().WantTextInput);
    if (down && !s_prevPhotoKeyDown && !typing && hk != ModRuntime::g_config.toggleHotkey) {
        ModRuntime::g_config.photoMode = !ModRuntime::g_config.photoMode;
        snprintf(ModRuntime::g_telemetry.statusMessage,
                 sizeof(ModRuntime::g_telemetry.statusMessage),
                 ModRuntime::g_config.photoMode ? "Photo Mode: ON" : "Photo Mode: OFF");
        ModRuntime::g_telemetry.toastUntilMs = GetTickCount64() + 1600;
    }
    s_prevPhotoKeyDown = down;
}

// All mod work done inside the game's EndScene. Kept separate from the SEH wrapper below.
void ModEndSceneBody(IDirect3DDevice9* device) {
    EnsureImGuiInitialized(device);
    if (!g_firstFrameLogged) {
        g_firstFrameLogged = true;
        ModLog::Write("First frame rendered through the EndScene hook");
    }
    LogHeartbeat();
    UpdateFpsCounter();
    HandlePhotoModeHotkey();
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

LONG LogEndSceneFault(EXCEPTION_POINTERS* ep) {
    LONG n = InterlockedIncrement(&g_modFaults);
    char where[256] = {};
    ModLog::DescribeAddress(ep->ExceptionRecord->ExceptionAddress, where, sizeof(where));
    ModLog::Write("ERROR: exception 0x%08lX at %s inside the mod's per-frame code (fault #%ld)",
                  ep->ExceptionRecord->ExceptionCode, where, n);
    return EXCEPTION_EXECUTE_HANDLER;
}

// SEH firewall: a bug in the mod must never be able to crash the game. After repeated faults the
// mod's per-frame code switches itself off and the game keeps running untouched.
void SafeModEndScene(IDirect3DDevice9* device) {
    __try {
        ModEndSceneBody(device);
    } __except (LogEndSceneFault(GetExceptionInformation())) {
        if (g_modFaults >= 3 && !g_modDisabled) {
            g_modDisabled = true;
            ModLog::Write("Mod per-frame code DISABLED after repeated faults to keep the game running. Please send this log to the author.");
        }
    }
}

HRESULT STDMETHODCALLTYPE Hook_EndScene(IDirect3DDevice9* device) {
    if (!g_shuttingDown && !g_modDisabled && (g_device == nullptr || device == g_device)) {
        SafeModEndScene(device);
    }
    return oEndScene(device);
}

HRESULT STDMETHODCALLTYPE Hook_Present(IDirect3DDevice9* device, const RECT* pSourceRect, const RECT* pDestRect,
                                       HWND hDestWindowOverride, const RGNDATA* pDirtyRegion) {
    HRESULT hr = oPresent(device, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
    if (!g_shuttingDown && !g_modDisabled && (g_device == nullptr || device == g_device)) {
        RunLowLatencySyncAndFramePacer(device);
    }
    return hr;
}

HRESULT STDMETHODCALLTYPE Hook_Reset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* pPresentationParameters) {
    if (pPresentationParameters) {
        ModLog::Write("Device Reset: %ux%u windowed=%d fmt=%d msaa=%d interval=0x%lX", pPresentationParameters->BackBufferWidth,
                      pPresentationParameters->BackBufferHeight, pPresentationParameters->Windowed,
                      static_cast<int>(pPresentationParameters->BackBufferFormat),
                      static_cast<int>(pPresentationParameters->MultiSampleType),
                      static_cast<unsigned long>(pPresentationParameters->PresentationInterval));
    }
    ReleaseSyncQueries();
    if (g_imguiInit) {
        ImGui_ImplDX9_InvalidateDeviceObjects();
    }
    HRESULT hr = oReset(device, pPresentationParameters);
    if (SUCCEEDED(hr) && g_imguiInit) {
        ImGui_ImplDX9_CreateDeviceObjects();
    }
    if (FAILED(hr)) ModLog::Write("Device Reset returned 0x%08lX", static_cast<unsigned long>(hr));
    return hr;
}

void InstallCursorHooks() {
    if (g_cursorHooked) return;
    g_cursorHooked = true;
    HMODULE hUser32 = GetModuleHandleA("user32.dll");
    if (!hUser32) return;
    void* pSetCursorPos = reinterpret_cast<void*>(GetProcAddress(hUser32, "SetCursorPos"));
    void* pClipCursor   = reinterpret_cast<void*>(GetProcAddress(hUser32, "ClipCursor"));
    if (pSetCursorPos && MH_CreateHook(pSetCursorPos, reinterpret_cast<void*>(&Hook_SetCursorPos), reinterpret_cast<void**>(&oSetCursorPos)) == MH_OK) {
        MH_EnableHook(pSetCursorPos);
    }
    if (pClipCursor && MH_CreateHook(pClipCursor, reinterpret_cast<void*>(&Hook_ClipCursor), reinterpret_cast<void**>(&oClipCursor)) == MH_OK) {
        MH_EnableHook(pClipCursor);
    }
}

// Hooks Reset + EndScene of the game's REAL device (by vtable address). Runs once.
void HookDeviceVtable(IDirect3DDevice9* dev, const char* origin) {
    if (g_d3dHooked || !dev) return;
    void** vtable = *reinterpret_cast<void***>(dev);
    if (!vtable) return;
    // IDirect3DDevice9: Reset = slot 16, Present = slot 17, EndScene = slot 42
    void* pReset    = vtable[16];
    void* pPresent  = vtable[17];
    void* pEndScene = vtable[42];

    char d1[256] = {}, d2[256] = {};
    ModLog::DescribeAddress(pReset, d1, sizeof(d1));
    ModLog::DescribeAddress(pEndScene, d2, sizeof(d2));
    ModLog::Write("D3D9 (%s): hooking device %p  Reset=%s  EndScene=%s", origin, static_cast<void*>(dev), d1, d2);

    MH_STATUS s1 = MH_CreateHook(pReset, reinterpret_cast<void*>(&Hook_Reset), reinterpret_cast<void**>(&oReset));
    if (s1 == MH_OK) s1 = MH_EnableHook(pReset);
    MH_STATUS sp = MH_CreateHook(pPresent, reinterpret_cast<void*>(&Hook_Present), reinterpret_cast<void**>(&oPresent));
    if (sp == MH_OK) sp = MH_EnableHook(pPresent);
    MH_STATUS s2 = MH_CreateHook(pEndScene, reinterpret_cast<void*>(&Hook_EndScene), reinterpret_cast<void**>(&oEndScene));
    if (s2 == MH_OK) s2 = MH_EnableHook(pEndScene);
    ModLog::Write("D3D9: Reset hook -> %s, Present hook -> %s, EndScene hook -> %s",
                  MH_StatusToString(s1), MH_StatusToString(sp), MH_StatusToString(s2));

    if (s2 != MH_OK) {
        ModLog::Write("ERROR: EndScene hook failed - the in-game menu cannot be shown");
        return;
    }
    InstallCursorHooks();
    g_d3dHooked = true;
}

// Called by the game itself when it creates its Direct3D device - no second (dummy) device is
// ever created on this path, so we cannot disturb the game's own device creation / fullscreen mode.
HRESULT STDMETHODCALLTYPE Hook_CreateDevice(IDirect3D9* self, UINT adapter, D3DDEVTYPE type, HWND focus, DWORD flags,
                                            D3DPRESENT_PARAMETERS* pp, IDirect3DDevice9** out) {
    HRESULT hr = oCreateDevice(self, adapter, type, focus, flags, pp, out);
    if (pp) {
        ModLog::Write("Game called IDirect3D9::CreateDevice -> 0x%08lX  (%ux%u windowed=%d backbufferFmt=%d msaa=%d interval=0x%lX flags=0x%lX)",
                      static_cast<unsigned long>(hr), pp->BackBufferWidth, pp->BackBufferHeight, pp->Windowed,
                      static_cast<int>(pp->BackBufferFormat), static_cast<int>(pp->MultiSampleType),
                      static_cast<unsigned long>(pp->PresentationInterval), flags);
    }
    if (SUCCEEDED(hr) && out && *out) {
        HookDeviceVtable(*out, "game CreateDevice");
    }
    return hr;
}

bool HookCreateDevice() {
    if (g_createDevHooked) return true;

    HMODULE hD3D9 = GetModuleHandleA("d3d9.dll");
    if (!hD3D9) return false;

    using FnDirect3DCreate9 = IDirect3D9*(WINAPI*)(UINT);
    auto pCreate9 = reinterpret_cast<FnDirect3DCreate9>(GetProcAddress(hD3D9, "Direct3DCreate9"));
    if (!pCreate9) {
        ModLog::Write("D3D9: Direct3DCreate9 export not found in d3d9.dll");
        return false;
    }

    IDirect3D9* d3d = pCreate9(D3D_SDK_VERSION);   // object only - NO device is created
    if (!d3d) {
        ModLog::Write("D3D9: Direct3DCreate9 returned null");
        return false;
    }
    void** vtable = *reinterpret_cast<void***>(d3d);
    void* pCreateDevice = vtable ? vtable[16] : nullptr;   // IDirect3D9::CreateDevice = slot 16
    d3d->Release();
    if (!pCreateDevice) return false;

    MH_STATUS st = MH_CreateHook(pCreateDevice, reinterpret_cast<void*>(&Hook_CreateDevice), reinterpret_cast<void**>(&oCreateDevice));
    if (st == MH_OK) st = MH_EnableHook(pCreateDevice);
    char desc[256] = {};
    ModLog::DescribeAddress(pCreateDevice, desc, sizeof(desc));
    ModLog::Write("D3D9: IDirect3D9::CreateDevice (%s) hook -> %s", desc, MH_StatusToString(st));
    g_createDevHooked = (st == MH_OK);
    return g_createDevHooked;
}

// Fallback for when the game created its device BEFORE we could hook CreateDevice:
// build a throw-away device purely to read the (shared) vtable addresses.
bool InstallViaDummyDevice() {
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
        D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_DISABLE_DRIVER_MANAGEMENT | D3DCREATE_MULTITHREADED,
        &d3dpp, &dummyDev);

    if (FAILED(hr) || !dummyDev) {
        ModLog::Write("D3D9: dummy-device CreateDevice failed: 0x%08lX (will retry)", static_cast<unsigned long>(hr));
        DestroyWindow(dummyHwnd);
        UnregisterClassA(wc.lpszClassName, wc.hInstance);
        d3d->Release();
        return false;
    }

    void** vtable = *reinterpret_cast<void***>(dummyDev);
    void* pReset    = vtable[16];
    void* pEndScene = vtable[42];
    (void)pReset; (void)pEndScene;

    // Hook by address (shared by all devices of this d3d9 implementation), then discard the dummy.
    HookDeviceVtable(dummyDev, "dummy device fallback");

    dummyDev->Release();
    d3d->Release();
    DestroyWindow(dummyHwnd);
    UnregisterClassA(wc.lpszClassName, wc.hInstance);
    return g_d3dHooked;
}

} // namespace

namespace ModRuntime {

void* GetTitleFontPtr() {
    return static_cast<void*>(g_titleFont);
}

void InitializeAll() {
    ModLog::Write("InitializeAll: begin");
    if (!g_timerPeriodSet) {
        timeBeginPeriod(1);
        g_timerPeriodSet = true;
    }
    InitializeEarlyFpsFix();

    // Hook IDirect3D9::CreateDevice BEFORE engine hooks so we catch the game's initial
    // CreateDevice call (needed for FPS Unlocker VSync override from frame 1).
    bool createHooked = false;
    for (int i = 0; i < 40 && !createHooked; ++i) {
        createHooked = HookCreateDevice();
        if (!createHooked) Sleep(25);
    }

    InitializeEngineHooks();

    // Wait for the game to create its device (up to 20 s).
    for (int i = 0; i < 200 && !g_d3dHooked; ++i) Sleep(100);

    if (!g_d3dHooked) {
        ModLog::Write("D3D9: game's CreateDevice was not observed (device probably created before the mod loaded) - using fallback");
        for (int i = 0; i < 60 && !g_d3dHooked; ++i) {
            if (InstallViaDummyDevice()) break;
            Sleep(100);
        }
    }
    ModLog::Write("InitializeAll: done. D3D9 hooked=%d engine hooks ready=%d mouseFix=%d fpsLimit=%d",
                  g_d3dHooked ? 1 : 0, g_telemetry.engineAttached ? 1 : 0,
                  g_config.mouseInputFixEnabled ? 1 : 0, g_config.fpsLimit);
    if (!g_d3dHooked) {
        ModLog::Write("ERROR: Direct3D 9 could not be hooked - the in-game menu will not appear.");
    }
}

void ShutdownAll() {
    g_shuttingDown = true;
    SaveConfig();
    ReleaseSyncQueries();
    if (g_timerPeriodSet) {
        timeEndPeriod(1);
        g_timerPeriodSet = false;
    }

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
