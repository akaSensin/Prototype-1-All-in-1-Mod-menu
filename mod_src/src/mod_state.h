#pragma once
#include <windows.h>
#include <stdint.h>
#include <string>

struct TimeCycleState {
    bool enabled = false;

    // SkyParameters (todMgr + 0x98, size 0x88)
    bool overrideSky = true;
    float skyColour[4]      = { 0.35f, 0.55f, 0.85f, 1.0f };
    float fogColour[4]      = { 0.55f, 0.65f, 0.78f, 1.0f };
    float decayColour[4]    = { 0.45f, 0.52f, 0.65f, 1.0f };
    float horizonColour[4]  = { 0.75f, 0.68f, 0.58f, 1.0f };
    float sunColour[4]      = { 1.00f, 0.92f, 0.78f, 1.0f };
    float starStrength      = 0.0f;
    float horizonSize       = 0.25f;
    float sunSize           = 0.04f;
    float sunStrength       = 1.5f;
    float glowSize          = 0.35f;
    float glowStrength      = 1.0f;
    float fogDensity        = 0.0025f;
    float fogMaxDensity     = 0.85f;
    float skyHalfHeight     = 1000.0f;
    float decayDensity      = 0.001f;
    float decayHalfHeight   = 500.0f;
    float fogHalfHeight     = 300.0f;
    float scatterDensity    = 0.5f;
    float scatterDistance   = 1500.0f;

    // GlobalLightParameters (todMgr + 0x120, size 0x60)
    bool overrideGlobalLight = true;
    float hemiLightUpper[4]  = { 0.65f, 0.72f, 0.85f, 1.0f };
    float hemiLightLower[4]  = { 0.28f, 0.26f, 0.24f, 1.0f };
    float clearColour[4]     = { 0.10f, 0.12f, 0.18f, 1.0f };
    float midgroundColour[4] = { 0.40f, 0.45f, 0.55f, 1.0f };
    float desatStartDist     = 250.0f;
    float desatRange         = 800.0f;
    float desatMin           = 0.15f;

    // Primary Sun / Directional Lights (TimeOfDayLightInfo array at todMgr + 0x2D4)
    bool overrideLightData = true;
    float lightColour[4]    = { 1.00f, 0.94f, 0.82f, 1.0f };
    float sunEuler[3]       = { -0.65f, 0.75f, 0.0f };
    float propIntensity     = 1.0f;
    float specIntensity     = 1.0f; // Specular / reflection intensity
    float shadowIntensity   = 0.85f;

    // CloudParameters (todMgr + 0x180)
    bool overrideClouds     = false;
    float cloudLowColour[4]  = { 0.75f, 0.78f, 0.85f, 1.0f };
    float cloudHighColour[4] = { 1.00f, 0.96f, 0.90f, 1.0f };
    float cloudSunColour[4]  = { 1.00f, 0.92f, 0.78f, 1.0f };
    float cloudLowOpacity    = 0.6f;
    float cloudHighOpacity   = 0.8f;

    // GlobalFBEffectsRig (Bloom + Tonemap + ColourMatrix)
    bool overridePostFX     = false;
    float bloomStrength     = 0.65f;
    float backbufferStrength= 1.0f;
    float bloomCutoff       = 0.75f;
    float bloomPower        = 1.0f;
    float bloomBrightness   = 0.0f;
    float bloomContrast     = 1.0f;
    float bloomSaturation   = 1.0f;
    float bloomHue          = 0.0f;
    float bloomMidpoint     = 0.5f;
    float bloomTint[4]      = { 1.0f, 1.0f, 1.0f, 1.0f };
    float tonemapExposure   = 1.0f;
    float tonemapAvgLum     = 0.5f;
    float tonemapAdaptRate  = 2.0f;
    float tonemapMin        = 0.1f;
    float tonemapMax        = 4.0f;
    float cmBrightness      = 0.0f;
    float cmContrast        = 1.0f;
    float cmMidpoint        = 0.5f;
    float cmSaturation      = 1.0f;
    float cmHue             = 0.0f;
    float cmTint[4]         = { 1.0f, 1.0f, 1.0f, 1.0f };
    float grainIntensity    = 0.0f;
};

struct ModConfig {
    // Player & Weapons
    bool godMode                = false;
    bool unlimitedCriticalMass  = false;
    bool instantPowerCharge     = false; // Instant Charged Attacks (No Hold Delay)
    bool unlimitedAmmo          = false;
    float jumpHeightMult        = 1.0f;  // 1.0 .. 100.0x
    float punchPowerMult        = 1.0f;  // 1.0 .. 500.0x

    // Time Changer
    bool overrideTimeOfDay      = false;
    float timeOfDayHours        = 12.0f; // 0..24
    bool freezeTime             = false;
    float timeSpeed             = 1.0f;

    // World & AI
    bool noPolice               = false;
    bool noVehicles             = false;
    bool noNpcs                 = false;

    // Remote Vehicle Control (Cars & Tanks)
    bool remoteVehicleToggleReq = false;
    bool remoteVehicleActive    = false;
    bool remoteVehicleCamFollow = true;
    float remoteVehicleMaxSpeed = 28.0f; // m/s
    float remoteVehicleTurnRate = 2.2f;  // rad/s

    // FOV, FPS Camera, Photo Mode & Camera Angle
    bool overrideFov            = false;
    float fovDegrees            = 65.0f; // 40..120
    bool fpsCamera              = false;
    bool fpsHidePlayerBody      = true;
    float fpsEyeHeight          = 1.66f; // meters above player root
    float fpsForwardOffset      = 0.16f; // meters forward past face
    bool photoMode              = false;
    bool photoHideGameHud       = true;
    bool captureScreenshotRequest = false;
    int  photoModeHotkey        = VK_F9;
    bool bindingPhotoHotkey     = false;
    float photoMoveSpeed        = 12.0f; // m/s
    float photoMouseSens        = 0.0035f;
    bool overrideCameraAngle    = false;
    float camPitchOffsetDeg     = 0.0f;  // -60..+60
    float camYawOffsetDeg       = 0.0f;  // -180..+180
    float camDistance           = 4.0f;  // Base distance
    float camHeightOffset       = 1.5f;
    float camAvatarOffset[3]    = { 0.0f, 0.0f, 0.0f };

    // FPS Fix (HID / DirectInput) & High-FPS Mouse Input Fix
    bool fpsFixEnabled          = true;
    bool fpsFixAlsoVendor       = true;
    bool mouseInputFixEnabled   = true;  // 1-frame-in-flight GPU sync (fixes high-FPS mouse lag/delay/stutter)
    int  fpsLimit               = 0;     // 0 = Off (Uncapped), 30..300 = Smooth QPC frame cap

    // TimeCycle Editor
    TimeCycleState timeCycle;

    // UI
    bool menuOpen               = false;
    int toggleHotkey            = VK_INSERT;
    int language                = 0;     // 0=EN, 1=AR(EG), 2=RU, 3=DE, 4=ES, 5=HI(IN), 6=PT
    int uiStyle                 = 0;     // 0=Trainer Sidebar (Default), 1=Classic Window
    float uiScale               = 1.0f;  // 0.75 .. 1.75
    int fontColorPreset         = 0;     // 0=White, 1=Crimson, 2=Amber, 3=Green, 4=Cyan, 5=Silver, 6=Custom
    float customFontColor[4]    = { 0.96f, 0.96f, 0.97f, 1.0f };
};

struct RuntimeTelemetry {
    bool engineAttached         = false;
    bool playerFound            = false;
    float playerHealth          = 0.0f;
    float playerMaxHealth       = 0.0f;
    bool timeManagerFound       = false;
    float currentGameTime       = 0.0f;
    float currentGameTimeSpeed  = 0.0f;
    bool cameraFound            = false;
    float currentGameFovDeg     = 0.0f;
    int lightCount              = 0;
    long hidFilteredCount       = 0;
    long diFilteredCount        = 0;
    float currentFps            = 0.0f;
    char statusMessage[256]     = "Initialized";
    ULONGLONG toastUntilMs      = 0;
};

namespace ModRuntime {
extern ModConfig g_config;
extern RuntimeTelemetry g_telemetry;

void SetModuleHandle(HMODULE hMod);
HMODULE GetModuleHandleSelf();
std::string GetModDirectory();

void InitializeEarlyFpsFix();
void InitializeAll();
void ShutdownAll();

// Config & Presets
void LoadConfig();
void SaveConfig();
void FormatVirtualKeyName(int vk, char* buf, size_t cap);
bool SaveTimeCyclePreset(const char* name);
bool LoadTimeCyclePreset(const char* name);

// Engine actions
void CaptureCurrentTimeCycleFromGame();
void ResetCameraOverrides();

// Overlay rendering (called from D3D9 hook)
void RenderImGuiOverlay();
void* GetTitleFontPtr();
} // namespace ModRuntime
