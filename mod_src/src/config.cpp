#include "mod_state.h"
#include "log.h"

#include <cstdio>
#include <cstring>
#include <filesystem>

namespace ModRuntime {

ModConfig g_config;
RuntimeTelemetry g_telemetry;

namespace {
HMODULE g_hModule = nullptr;

std::string GetIniPath() {
    return GetModDirectory() + "\\PrototypeModMenu.ini";
}

std::string GetPresetsDir() {
    return GetModDirectory() + "\\TimeCyclePresets";
}

void WriteFloat(const char* section, const char* key, float val, const char* path) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%.6f", val);
    WritePrivateProfileStringA(section, key, buf, path);
}

void WriteBool(const char* section, const char* key, bool val, const char* path) {
    WritePrivateProfileStringA(section, key, val ? "1" : "0", path);
}

void WriteInt(const char* section, const char* key, int val, const char* path) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", val);
    WritePrivateProfileStringA(section, key, buf, path);
}

float ReadFloat(const char* section, const char* key, float def, const char* path) {
    char buf[64];
    char defBuf[64];
    snprintf(defBuf, sizeof(defBuf), "%.6f", def);
    GetPrivateProfileStringA(section, key, defBuf, buf, sizeof(buf), path);
    return static_cast<float>(atof(buf));
}

bool ReadBool(const char* section, const char* key, bool def, const char* path) {
    return GetPrivateProfileIntA(section, key, def ? 1 : 0, path) != 0;
}

int ReadInt(const char* section, const char* key, int def, const char* path) {
    return static_cast<int>(GetPrivateProfileIntA(section, key, def, path));
}

void SaveVec(const char* section, const char* prefix, const float* v, int count, const char* path) {
    const char* comps[4] = { "R", "G", "B", "A" };
    for (int i = 0; i < count; ++i) {
        char key[64];
        snprintf(key, sizeof(key), "%s_%s", prefix, comps[i]);
        WriteFloat(section, key, v[i], path);
    }
}

void LoadVec(const char* section, const char* prefix, float* v, int count, const char* path) {
    const char* comps[4] = { "R", "G", "B", "A" };
    for (int i = 0; i < count; ++i) {
        char key[64];
        snprintf(key, sizeof(key), "%s_%s", prefix, comps[i]);
        v[i] = ReadFloat(section, key, v[i], path);
    }
}

void SaveTimeCycleSection(const TimeCycleState& tc, const char* path) {
    const char* sec = "TimeCycle";
    WriteBool(sec, "Enabled", tc.enabled, path);
    WriteBool(sec, "OverrideSky", tc.overrideSky, path);
    SaveVec(sec, "SkyColour", tc.skyColour, 4, path);
    SaveVec(sec, "FogColour", tc.fogColour, 4, path);
    SaveVec(sec, "DecayColour", tc.decayColour, 4, path);
    SaveVec(sec, "HorizonColour", tc.horizonColour, 4, path);
    SaveVec(sec, "SunColour", tc.sunColour, 4, path);
    WriteFloat(sec, "StarStrength", tc.starStrength, path);
    WriteFloat(sec, "HorizonSize", tc.horizonSize, path);
    WriteFloat(sec, "SunSize", tc.sunSize, path);
    WriteFloat(sec, "SunStrength", tc.sunStrength, path);
    WriteFloat(sec, "GlowSize", tc.glowSize, path);
    WriteFloat(sec, "GlowStrength", tc.glowStrength, path);
    WriteFloat(sec, "FogDensity", tc.fogDensity, path);
    WriteFloat(sec, "FogMaxDensity", tc.fogMaxDensity, path);
    WriteFloat(sec, "SkyHalfHeight", tc.skyHalfHeight, path);
    WriteFloat(sec, "DecayDensity", tc.decayDensity, path);
    WriteFloat(sec, "DecayHalfHeight", tc.decayHalfHeight, path);
    WriteFloat(sec, "FogHalfHeight", tc.fogHalfHeight, path);
    WriteFloat(sec, "ScatterDensity", tc.scatterDensity, path);
    WriteFloat(sec, "ScatterDistance", tc.scatterDistance, path);

    WriteBool(sec, "OverrideGlobalLight", tc.overrideGlobalLight, path);
    SaveVec(sec, "HemiLightUpper", tc.hemiLightUpper, 4, path);
    SaveVec(sec, "HemiLightLower", tc.hemiLightLower, 4, path);
    SaveVec(sec, "ClearColour", tc.clearColour, 4, path);
    SaveVec(sec, "MidgroundColour", tc.midgroundColour, 4, path);
    WriteFloat(sec, "DesatStartDist", tc.desatStartDist, path);
    WriteFloat(sec, "DesatRange", tc.desatRange, path);
    WriteFloat(sec, "DesatMin", tc.desatMin, path);

    WriteBool(sec, "OverrideLightData", tc.overrideLightData, path);
    SaveVec(sec, "LightColour", tc.lightColour, 4, path);
    WriteFloat(sec, "SunEulerX", tc.sunEuler[0], path);
    WriteFloat(sec, "SunEulerY", tc.sunEuler[1], path);
    WriteFloat(sec, "SunEulerZ", tc.sunEuler[2], path);
    WriteFloat(sec, "PropIntensity", tc.propIntensity, path);
    WriteFloat(sec, "SpecIntensity", tc.specIntensity, path);
    WriteFloat(sec, "ShadowIntensity", tc.shadowIntensity, path);

    WriteBool(sec, "OverrideClouds", tc.overrideClouds, path);
    SaveVec(sec, "CloudLowColour", tc.cloudLowColour, 4, path);
    SaveVec(sec, "CloudHighColour", tc.cloudHighColour, 4, path);
    SaveVec(sec, "CloudSunColour", tc.cloudSunColour, 4, path);
    WriteFloat(sec, "CloudLowOpacity", tc.cloudLowOpacity, path);
    WriteFloat(sec, "CloudHighOpacity", tc.cloudHighOpacity, path);

    WriteBool(sec, "OverridePostFX", tc.overridePostFX, path);
    WriteFloat(sec, "BloomStrength", tc.bloomStrength, path);
    WriteFloat(sec, "BackbufferStrength", tc.backbufferStrength, path);
    WriteFloat(sec, "BloomCutoff", tc.bloomCutoff, path);
    WriteFloat(sec, "BloomPower", tc.bloomPower, path);
    WriteFloat(sec, "BloomBrightness", tc.bloomBrightness, path);
    WriteFloat(sec, "BloomContrast", tc.bloomContrast, path);
    WriteFloat(sec, "BloomSaturation", tc.bloomSaturation, path);
    WriteFloat(sec, "BloomHue", tc.bloomHue, path);
    WriteFloat(sec, "BloomMidpoint", tc.bloomMidpoint, path);
    SaveVec(sec, "BloomTint", tc.bloomTint, 4, path);
    WriteFloat(sec, "TonemapExposure", tc.tonemapExposure, path);
    WriteFloat(sec, "TonemapAvgLum", tc.tonemapAvgLum, path);
    WriteFloat(sec, "TonemapAdaptRate", tc.tonemapAdaptRate, path);
    WriteFloat(sec, "TonemapMin", tc.tonemapMin, path);
    WriteFloat(sec, "TonemapMax", tc.tonemapMax, path);
    WriteFloat(sec, "CmBrightness", tc.cmBrightness, path);
    WriteFloat(sec, "CmContrast", tc.cmContrast, path);
    WriteFloat(sec, "CmMidpoint", tc.cmMidpoint, path);
    WriteFloat(sec, "CmSaturation", tc.cmSaturation, path);
    WriteFloat(sec, "CmHue", tc.cmHue, path);
    SaveVec(sec, "CmTint", tc.cmTint, 4, path);
    WriteFloat(sec, "GrainIntensity", tc.grainIntensity, path);
}

void LoadTimeCycleSection(TimeCycleState& tc, const char* path) {
    const char* sec = "TimeCycle";
    tc.enabled             = ReadBool(sec, "Enabled", tc.enabled, path);
    tc.overrideSky         = ReadBool(sec, "OverrideSky", tc.overrideSky, path);
    LoadVec(sec, "SkyColour", tc.skyColour, 4, path);
    LoadVec(sec, "FogColour", tc.fogColour, 4, path);
    LoadVec(sec, "DecayColour", tc.decayColour, 4, path);
    LoadVec(sec, "HorizonColour", tc.horizonColour, 4, path);
    LoadVec(sec, "SunColour", tc.sunColour, 4, path);
    tc.starStrength        = ReadFloat(sec, "StarStrength", tc.starStrength, path);
    tc.horizonSize         = ReadFloat(sec, "HorizonSize", tc.horizonSize, path);
    tc.sunSize             = ReadFloat(sec, "SunSize", tc.sunSize, path);
    tc.sunStrength         = ReadFloat(sec, "SunStrength", tc.sunStrength, path);
    tc.glowSize            = ReadFloat(sec, "GlowSize", tc.glowSize, path);
    tc.glowStrength        = ReadFloat(sec, "GlowStrength", tc.glowStrength, path);
    tc.fogDensity          = ReadFloat(sec, "FogDensity", tc.fogDensity, path);
    tc.fogMaxDensity       = ReadFloat(sec, "FogMaxDensity", tc.fogMaxDensity, path);
    tc.skyHalfHeight       = ReadFloat(sec, "SkyHalfHeight", tc.skyHalfHeight, path);
    tc.decayDensity        = ReadFloat(sec, "DecayDensity", tc.decayDensity, path);
    tc.decayHalfHeight     = ReadFloat(sec, "DecayHalfHeight", tc.decayHalfHeight, path);
    tc.fogHalfHeight       = ReadFloat(sec, "FogHalfHeight", tc.fogHalfHeight, path);
    tc.scatterDensity      = ReadFloat(sec, "ScatterDensity", tc.scatterDensity, path);
    tc.scatterDistance     = ReadFloat(sec, "ScatterDistance", tc.scatterDistance, path);

    tc.overrideGlobalLight = ReadBool(sec, "OverrideGlobalLight", tc.overrideGlobalLight, path);
    LoadVec(sec, "HemiLightUpper", tc.hemiLightUpper, 4, path);
    LoadVec(sec, "HemiLightLower", tc.hemiLightLower, 4, path);
    LoadVec(sec, "ClearColour", tc.clearColour, 4, path);
    LoadVec(sec, "MidgroundColour", tc.midgroundColour, 4, path);
    tc.desatStartDist      = ReadFloat(sec, "DesatStartDist", tc.desatStartDist, path);
    tc.desatRange          = ReadFloat(sec, "DesatRange", tc.desatRange, path);
    tc.desatMin            = ReadFloat(sec, "DesatMin", tc.desatMin, path);

    tc.overrideLightData   = ReadBool(sec, "OverrideLightData", tc.overrideLightData, path);
    LoadVec(sec, "LightColour", tc.lightColour, 4, path);
    tc.sunEuler[0]         = ReadFloat(sec, "SunEulerX", tc.sunEuler[0], path);
    tc.sunEuler[1]         = ReadFloat(sec, "SunEulerY", tc.sunEuler[1], path);
    tc.sunEuler[2]         = ReadFloat(sec, "SunEulerZ", tc.sunEuler[2], path);
    tc.propIntensity       = ReadFloat(sec, "PropIntensity", tc.propIntensity, path);
    tc.specIntensity       = ReadFloat(sec, "SpecIntensity", tc.specIntensity, path);
    tc.shadowIntensity     = ReadFloat(sec, "ShadowIntensity", tc.shadowIntensity, path);

    tc.overrideClouds      = ReadBool(sec, "OverrideClouds", tc.overrideClouds, path);
    LoadVec(sec, "CloudLowColour", tc.cloudLowColour, 4, path);
    LoadVec(sec, "CloudHighColour", tc.cloudHighColour, 4, path);
    LoadVec(sec, "CloudSunColour", tc.cloudSunColour, 4, path);
    tc.cloudLowOpacity     = ReadFloat(sec, "CloudLowOpacity", tc.cloudLowOpacity, path);
    tc.cloudHighOpacity    = ReadFloat(sec, "CloudHighOpacity", tc.cloudHighOpacity, path);

    tc.overridePostFX      = ReadBool(sec, "OverridePostFX", tc.overridePostFX, path);
    tc.bloomStrength       = ReadFloat(sec, "BloomStrength", tc.bloomStrength, path);
    tc.backbufferStrength  = ReadFloat(sec, "BackbufferStrength", tc.backbufferStrength, path);
    tc.bloomCutoff         = ReadFloat(sec, "BloomCutoff", tc.bloomCutoff, path);
    tc.bloomPower          = ReadFloat(sec, "BloomPower", tc.bloomPower, path);
    tc.bloomBrightness     = ReadFloat(sec, "BloomBrightness", tc.bloomBrightness, path);
    tc.bloomContrast       = ReadFloat(sec, "BloomContrast", tc.bloomContrast, path);
    tc.bloomSaturation     = ReadFloat(sec, "BloomSaturation", tc.bloomSaturation, path);
    tc.bloomHue            = ReadFloat(sec, "BloomHue", tc.bloomHue, path);
    tc.bloomMidpoint       = ReadFloat(sec, "BloomMidpoint", tc.bloomMidpoint, path);
    LoadVec(sec, "BloomTint", tc.bloomTint, 4, path);
    tc.tonemapExposure     = ReadFloat(sec, "TonemapExposure", tc.tonemapExposure, path);
    tc.tonemapAvgLum       = ReadFloat(sec, "TonemapAvgLum", tc.tonemapAvgLum, path);
    tc.tonemapAdaptRate    = ReadFloat(sec, "TonemapAdaptRate", tc.tonemapAdaptRate, path);
    tc.tonemapMin          = ReadFloat(sec, "TonemapMin", tc.tonemapMin, path);
    tc.tonemapMax          = ReadFloat(sec, "TonemapMax", tc.tonemapMax, path);
    tc.cmBrightness        = ReadFloat(sec, "CmBrightness", tc.cmBrightness, path);
    tc.cmContrast          = ReadFloat(sec, "CmContrast", tc.cmContrast, path);
    tc.cmMidpoint          = ReadFloat(sec, "CmMidpoint", tc.cmMidpoint, path);
    tc.cmSaturation        = ReadFloat(sec, "CmSaturation", tc.cmSaturation, path);
    tc.cmHue               = ReadFloat(sec, "CmHue", tc.cmHue, path);
    LoadVec(sec, "CmTint", tc.cmTint, 4, path);
    tc.grainIntensity      = ReadFloat(sec, "GrainIntensity", tc.grainIntensity, path);
}
} // namespace

void SetModuleHandle(HMODULE hMod) {
    g_hModule = hMod;
}

HMODULE GetModuleHandleSelf() {
    return g_hModule;
}

std::string GetModDirectory() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(g_hModule, path, MAX_PATH);
    std::string s(path);
    size_t pos = s.find_last_of("\\/");
    return (pos != std::string::npos) ? s.substr(0, pos) : ".";
}

void LoadConfig() {
    std::string ini = GetIniPath();
    const char* p = ini.c_str();
    if (GetFileAttributesA(p) == INVALID_FILE_ATTRIBUTES) {
        ModLog::Write("Config: %s not found - using defaults (it is created on first save / exit)", p);
        return;
    }
    ModLog::Write("Config: loading %s", p);

    g_config.godMode               = ReadBool("Player", "GodMode", g_config.godMode, p);
    g_config.unlimitedCriticalMass = ReadBool("Player", "UnlimitedCriticalMass", g_config.unlimitedCriticalMass, p);
    g_config.instantPowerCharge    = ReadBool("Player", "InstantPowerCharge", g_config.instantPowerCharge, p);
    g_config.unlimitedAmmo         = ReadBool("Player", "UnlimitedAmmo", g_config.unlimitedAmmo, p);
    g_config.jumpHeightMult        = ReadFloat("Player", "JumpHeightMult", g_config.jumpHeightMult, p);
    g_config.punchPowerMult        = ReadFloat("Player", "PunchPowerMult", g_config.punchPowerMult, p);

    g_config.overrideTimeOfDay     = ReadBool("Time", "OverrideTimeOfDay", g_config.overrideTimeOfDay, p);
    g_config.timeOfDayHours        = ReadFloat("Time", "TimeOfDayHours", g_config.timeOfDayHours, p);
    g_config.freezeTime            = ReadBool("Time", "FreezeTime", g_config.freezeTime, p);
    g_config.timeSpeed             = ReadFloat("Time", "TimeSpeed", g_config.timeSpeed, p);

    g_config.overrideFov           = ReadBool("Camera", "OverrideFOV", g_config.overrideFov, p);
    g_config.fovDegrees            = ReadFloat("Camera", "FOVDegrees", g_config.fovDegrees, p);
    g_config.fpsCamera             = ReadBool("Camera", "FpsCamera", g_config.fpsCamera, p);
    g_config.fpsHidePlayerBody     = ReadBool("Camera", "FpsHidePlayerBody", g_config.fpsHidePlayerBody, p);
    g_config.fpsEyeHeight          = ReadFloat("Camera", "FpsEyeHeight", g_config.fpsEyeHeight, p);
    g_config.fpsForwardOffset      = ReadFloat("Camera", "FpsForwardOffset", g_config.fpsForwardOffset, p);
    g_config.photoHideGameHud      = ReadBool("Camera", "PhotoHideGameHud", g_config.photoHideGameHud, p);
    g_config.noPolice              = ReadBool("World", "NoPolice", g_config.noPolice, p);
    g_config.noVehicles            = ReadBool("World", "NoVehicles", g_config.noVehicles, p);
    g_config.noNpcs                = ReadBool("World", "NoNPCs", g_config.noNpcs, p);
    g_config.remoteVehicleCamFollow = ReadBool("Vehicle", "RemoteCamFollow", g_config.remoteVehicleCamFollow, p);
    g_config.remoteVehicleMaxSpeed  = ReadFloat("Vehicle", "RemoteMaxSpeed", g_config.remoteVehicleMaxSpeed, p);
    g_config.remoteVehicleTurnRate  = ReadFloat("Vehicle", "RemoteTurnRate", g_config.remoteVehicleTurnRate, p);
    g_config.overrideCameraAngle   = ReadBool("Camera", "OverrideCameraAngle", g_config.overrideCameraAngle, p);
    g_config.camPitchOffsetDeg     = ReadFloat("Camera", "PitchOffsetDeg", g_config.camPitchOffsetDeg, p);
    g_config.camYawOffsetDeg       = ReadFloat("Camera", "YawOffsetDeg", g_config.camYawOffsetDeg, p);
    g_config.camDistance           = ReadFloat("Camera", "Distance", g_config.camDistance, p);
    g_config.camHeightOffset       = ReadFloat("Camera", "HeightOffset", g_config.camHeightOffset, p);
    g_config.camAvatarOffset[0]    = ReadFloat("Camera", "AvatarOffsetX", g_config.camAvatarOffset[0], p);
    g_config.camAvatarOffset[1]    = ReadFloat("Camera", "AvatarOffsetY", g_config.camAvatarOffset[1], p);
    g_config.camAvatarOffset[2]    = ReadFloat("Camera", "AvatarOffsetZ", g_config.camAvatarOffset[2], p);

    g_config.fpsFixEnabled         = ReadBool("Performance", "HidFpsFixEnabled", g_config.fpsFixEnabled, p);
    g_config.fpsFixAlsoVendor      = ReadBool("Performance", "HidFpsFixAlsoVendor", g_config.fpsFixAlsoVendor, p);
    g_config.toggleHotkey          = ReadInt("UI", "ToggleHotkey", g_config.toggleHotkey, p);
    g_config.language              = ReadInt("UI", "Language", g_config.language, p);

    LoadTimeCycleSection(g_config.timeCycle, p);
}

void SaveConfig() {
    std::string ini = GetIniPath();
    const char* p = ini.c_str();

    WriteBool("Player", "GodMode", g_config.godMode, p);
    WriteBool("Player", "UnlimitedCriticalMass", g_config.unlimitedCriticalMass, p);
    WriteBool("Player", "InstantPowerCharge", g_config.instantPowerCharge, p);
    WriteBool("Player", "UnlimitedAmmo", g_config.unlimitedAmmo, p);
    WriteFloat("Player", "JumpHeightMult", g_config.jumpHeightMult, p);
    WriteFloat("Player", "PunchPowerMult", g_config.punchPowerMult, p);

    WriteBool("Time", "OverrideTimeOfDay", g_config.overrideTimeOfDay, p);
    WriteFloat("Time", "TimeOfDayHours", g_config.timeOfDayHours, p);
    WriteBool("Time", "FreezeTime", g_config.freezeTime, p);
    WriteFloat("Time", "TimeSpeed", g_config.timeSpeed, p);

    WriteBool("Camera", "OverrideFOV", g_config.overrideFov, p);
    WriteFloat("Camera", "FOVDegrees", g_config.fovDegrees, p);
    WriteBool("Camera", "FpsCamera", g_config.fpsCamera, p);
    WriteBool("Camera", "FpsHidePlayerBody", g_config.fpsHidePlayerBody, p);
    WriteFloat("Camera", "FpsEyeHeight", g_config.fpsEyeHeight, p);
    WriteFloat("Camera", "FpsForwardOffset", g_config.fpsForwardOffset, p);
    WriteBool("Camera", "PhotoHideGameHud", g_config.photoHideGameHud, p);
    WriteBool("World", "NoPolice", g_config.noPolice, p);
    WriteBool("World", "NoVehicles", g_config.noVehicles, p);
    WriteBool("World", "NoNPCs", g_config.noNpcs, p);
    WriteBool("Vehicle", "RemoteCamFollow", g_config.remoteVehicleCamFollow, p);
    WriteFloat("Vehicle", "RemoteMaxSpeed", g_config.remoteVehicleMaxSpeed, p);
    WriteFloat("Vehicle", "RemoteTurnRate", g_config.remoteVehicleTurnRate, p);
    WriteBool("Camera", "OverrideCameraAngle", g_config.overrideCameraAngle, p);
    WriteFloat("Camera", "PitchOffsetDeg", g_config.camPitchOffsetDeg, p);
    WriteFloat("Camera", "YawOffsetDeg", g_config.camYawOffsetDeg, p);
    WriteFloat("Camera", "Distance", g_config.camDistance, p);
    WriteFloat("Camera", "HeightOffset", g_config.camHeightOffset, p);
    WriteFloat("Camera", "AvatarOffsetX", g_config.camAvatarOffset[0], p);
    WriteFloat("Camera", "AvatarOffsetY", g_config.camAvatarOffset[1], p);
    WriteFloat("Camera", "AvatarOffsetZ", g_config.camAvatarOffset[2], p);

    WriteBool("Performance", "HidFpsFixEnabled", g_config.fpsFixEnabled, p);
    WriteBool("Performance", "HidFpsFixAlsoVendor", g_config.fpsFixAlsoVendor, p);
    WriteInt("UI", "ToggleHotkey", g_config.toggleHotkey, p);
    WriteInt("UI", "Language", g_config.language, p);

    SaveTimeCycleSection(g_config.timeCycle, p);
}

bool SaveTimeCyclePreset(const char* name) {
    if (!name || !name[0]) return false;
    std::error_code ec;
    std::filesystem::create_directories(GetPresetsDir(), ec);

    std::string clean;
    for (const char* c = name; *c; ++c) {
        if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') ||
            (*c >= '0' && *c <= '9') || *c == '_' || *c == '-') {
            clean.push_back(*c);
        }
    }
    if (clean.empty()) return false;

    std::string path = GetPresetsDir() + "\\" + clean + ".ini";
    SaveTimeCycleSection(g_config.timeCycle, path.c_str());
    return true;
}

bool LoadTimeCyclePreset(const char* name) {
    if (!name || !name[0]) return false;
    std::string clean;
    for (const char* c = name; *c; ++c) {
        if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') ||
            (*c >= '0' && *c <= '9') || *c == '_' || *c == '-') {
            clean.push_back(*c);
        }
    }
    if (clean.empty()) return false;

    std::string path = GetPresetsDir() + "\\" + clean + ".ini";
    if (GetFileAttributesA(path.c_str()) == INVALID_FILE_ATTRIBUTES) return false;
    LoadTimeCycleSection(g_config.timeCycle, path.c_str());
    g_config.timeCycle.enabled = true;
    return true;
}

} // namespace ModRuntime
