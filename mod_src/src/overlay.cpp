#include "mod_state.h"
#include "localization.h"

#include <imgui.h>
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using Loc::T;

namespace {

char g_presetName[64] = "custom_preset";

constexpr int kFontPresetCount = 7;

ImVec4 GetActiveFontColor() {
    const auto& cfg = ModRuntime::g_config;
    switch (cfg.fontColorPreset) {
    case 0: return ImVec4(0.96f, 0.96f, 0.97f, 1.00f); // Crisp White
    case 1: return ImVec4(0.94f, 0.27f, 0.27f, 1.00f); // Prototype Crimson
    case 2: return ImVec4(0.96f, 0.65f, 0.14f, 1.00f); // Amber Gold
    case 3: return ImVec4(0.20f, 0.83f, 0.45f, 1.00f); // Tactical Green
    case 4: return ImVec4(0.25f, 0.78f, 0.98f, 1.00f); // Ice Cyan
    case 5: return ImVec4(0.80f, 0.84f, 0.88f, 1.00f); // Silver Mist
    case 6:
    default:
        return ImVec4(
            std::clamp(cfg.customFontColor[0], 0.05f, 1.0f),
            std::clamp(cfg.customFontColor[1], 0.05f, 1.0f),
            std::clamp(cfg.customFontColor[2], 0.05f, 1.0f),
            1.00f);
    }
}

const char* GetFontPresetLabel(int idx) {
    switch (idx) {
    case 0: return T("Crisp White");
    case 1: return T("Prototype Crimson");
    case 2: return T("Amber Gold");
    case 3: return T("Tactical Green");
    case 4: return T("Ice Cyan");
    case 5: return T("Silver Mist");
    case 6: return T("Custom RGB");
    default: return T("Crisp White");
    }
}

const char* GetUiStyleLabel(int idx) {
    return (idx == 0) ? T("Trainer Sidebar (Default)") : T("Classic Window");
}

// ============================================================================
//  CLASSIC WINDOW UI (Option 1)
// ============================================================================

void DrawSectionHeader(const char* title) {
    ImGui::Spacing();
    ImVec4 textCol = GetActiveFontColor();
    ImGui::TextColored(textCol, "%s", title);
    ImGui::Separator();
}

void DrawPlayerWeaponsTab() {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;

    DrawSectionHeader(T("Survivability & Powers"));
    ImGui::Checkbox(T("God Mode (Invulnerable + HUD Refill)"), &cfg.godMode);
    ImGui::Checkbox(T("Infinite Critical Mass (Free Devastators)"), &cfg.unlimitedCriticalMass);
    ImGui::Checkbox(T("Instant Charged Attacks (No Hold Delay)"), &cfg.instantPowerCharge);

    DrawSectionHeader(T("Movement & Combat Power"));
    ImGui::SliderFloat(T("Jump Height Multiplier"), &cfg.jumpHeightMult, 1.0f, 100.0f, "%.1fx");
    ImGui::SameLine();
    if (ImGui::Button(T("Reset##Jump"))) {
        cfg.jumpHeightMult = 1.0f;
    }
    ImGui::SliderFloat(T("Punch / Attack Power"), &cfg.punchPowerMult, 1.0f, 500.0f, "%.1fx");
    ImGui::SameLine();
    if (ImGui::Button(T("Reset##Punch"))) {
        cfg.punchPowerMult = 1.0f;
    }

    DrawSectionHeader(T("World & AI Controls"));
    ImGui::Checkbox(T("No Police / Military (Never Pursue)"), &cfg.noPolice);
    ImGui::Checkbox(T("No Vehicles (Disable Traffic Spawns)"), &cfg.noVehicles);
    ImGui::Checkbox(T("No NPCs (Disable Crowd / Pedestrians)"), &cfg.noNpcs);

    DrawSectionHeader(T("Remote Vehicle Control (Cars & Tanks)"));
    ImGui::TextDisabled("%s", T("Stand near any car or tank and press F7 to drive it remotely (WASD drive, Shift boost, Space brake)."));
    float sc = cfg.uiScale;
    if (ImGui::Button(cfg.remoteVehicleActive
            ? T("Release Vehicle [F7]")
            : T("Control Nearest Car / Tank [F7]"),
        ImVec2(280.0f * sc, 0.0f))) {
        cfg.remoteVehicleToggleReq = true;
    }
    ImGui::Checkbox(T("Follow Controlled Vehicle Camera"), &cfg.remoteVehicleCamFollow);
    ImGui::SliderFloat(T("Max Drive Speed (m/s)"), &cfg.remoteVehicleMaxSpeed, 10.0f, 80.0f, "%.1f");
    ImGui::SliderFloat(T("Steering Turn Rate"), &cfg.remoteVehicleTurnRate, 0.8f, 5.0f, "%.2f");

    DrawSectionHeader(T("Weapons & Ammo"));
    ImGui::Checkbox(T("Unlimited Ammo (Picked-Up Weapons & Vehicles)"), &cfg.unlimitedAmmo);

    DrawSectionHeader(T("Live Player Status"));
    if (tel.playerFound) {
        ImGui::Text("%s: %.1f / %.1f", T("Player Health"), tel.playerHealth, tel.playerMaxHealth);
    } else {
        ImGui::TextDisabled("%s", T("Player Health: Waiting for active gameplay..."));
    }
}

void DrawCameraFovTab() {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;
    float sc = cfg.uiScale;

    DrawSectionHeader(T("Field of View (FOV)"));
    ImGui::Checkbox(T("Override Chase Camera FOV"), &cfg.overrideFov);
    ImGui::BeginDisabled(!cfg.overrideFov);
    ImGui::SliderFloat(T("FOV (Degrees)"), &cfg.fovDegrees, 40.0f, 120.0f, "%.1f deg");
    ImGui::EndDisabled();
    if (tel.cameraFound) {
        ImGui::Text("%s: %.1f deg", T("Current Engine FOV"), tel.currentGameFovDeg);
    }

    char photoKeyName[32] = {};
    ModRuntime::FormatVirtualKeyName(cfg.photoModeHotkey, photoKeyName, sizeof(photoKeyName));

    DrawSectionHeader(T("Photo Mode (Freeze World + Free Camera)"));
    char photoCheckLabel[160] = {};
    snprintf(photoCheckLabel, sizeof(photoCheckLabel), "%s [%s]###EnablePhotoMode",
             T("Enable Photo Mode (Freeze World)"), photoKeyName);
    ImGui::Checkbox(photoCheckLabel, &cfg.photoMode);

    char bindBtnLabel[160] = {};
    if (cfg.bindingPhotoHotkey) {
        snprintf(bindBtnLabel, sizeof(bindBtnLabel), "%s###BindPhotoKey",
                 T("Press any key (ESC to cancel)..."));
    } else {
        snprintf(bindBtnLabel, sizeof(bindBtnLabel), "%s: %s  (%s)###BindPhotoKey",
                 T("Photo Mode Key"),
                 photoKeyName,
                 T("Click to Rebind"));
    }
    if (ImGui::Button(bindBtnLabel, ImVec2(320.0f * sc, 24.0f * sc))) {
        cfg.bindingPhotoHotkey = !cfg.bindingPhotoHotkey;
    }
    ImGui::SameLine();
    if (ImGui::Button(T("Reset F9"), ImVec2(110.0f * sc, 24.0f * sc))) {
        cfg.bindingPhotoHotkey = false;
        cfg.photoModeHotkey = VK_F9;
        ModRuntime::SaveConfig();
        snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                 "Photo Mode hotkey reset to [F9] (saved)");
    }

    ImGui::Checkbox(T("Hide Game HUD in Photo Mode"), &cfg.photoHideGameHud);
    ImGui::BeginDisabled(!cfg.photoMode);
    ImGui::SliderFloat(T("Camera Fly Speed"), &cfg.photoMoveSpeed, 1.0f, 60.0f, "%.1f m/s");
    if (ImGui::Button(T("Capture Clean PNG Screenshot (F8)"), ImVec2(-1.0f, 26.0f * sc))) {
        cfg.captureScreenshotRequest = true;
    }
    if (ImGui::Button(T("Hide Menu for Screenshot (Press INSERT to Reopen)"), ImVec2(-1.0f, 24.0f * sc))) {
        cfg.menuOpen = false;
    }
    ImGui::EndDisabled();
    ImGui::TextDisabled("%s", T("Controls: W/A/S/D move, E/Q up/down, Right-Mouse Drag or Arrows look, F8 save .png to Screenshots\\."));

    DrawSectionHeader(T("FPS Camera (First-Person Mode)"));
    ImGui::Checkbox(T("FPS Camera (First-Person Mode)"), &cfg.fpsCamera);
    ImGui::Checkbox(T("Hide Player Body in FPS Mode"), &cfg.fpsHidePlayerBody);
    ImGui::BeginDisabled(!cfg.fpsCamera || cfg.photoMode);
    ImGui::SliderFloat(T("FPS Eye Height"), &cfg.fpsEyeHeight, 0.0f, 2.5f, "%.2f m");
    ImGui::SliderFloat(T("FPS Forward Offset"), &cfg.fpsForwardOffset, 0.0f, 0.9f, "%.2f m");
    if (ImGui::Button(T("Apply Recommended First-Person Preset (85 deg FOV)"), ImVec2(-1.0f, 24.0f * sc))) {
        cfg.fpsCamera = true;
        cfg.fpsHidePlayerBody = true;
        cfg.overrideFov = true;
        cfg.fovDegrees = 85.0f;
        cfg.fpsEyeHeight = 1.66f;
        cfg.fpsForwardOffset = 0.16f;
    }
    ImGui::EndDisabled();

    DrawSectionHeader(T("Camera Angle & Framing (3rd-Person)"));
    ImGui::Checkbox(T("Override Camera Angle & Distance"), &cfg.overrideCameraAngle);
    ImGui::BeginDisabled(!cfg.overrideCameraAngle || cfg.fpsCamera || cfg.photoMode);
    ImGui::SliderFloat(T("Pitch Angle Offset"), &cfg.camPitchOffsetDeg, -60.0f, 60.0f, "%.1f deg");
    ImGui::SliderFloat(T("Yaw Angle Offset"), &cfg.camYawOffsetDeg, -180.0f, 180.0f, "%.1f deg");
    ImGui::SliderFloat(T("Camera Distance"), &cfg.camDistance, 1.0f, 20.0f, "%.2f m");
    ImGui::SliderFloat(T("Max Camera Height"), &cfg.camHeightOffset, 0.2f, 10.0f, "%.2f m");
    ImGui::SliderFloat3(T("Avatar Offset (X / Y / Z)"), cfg.camAvatarOffset, -3.0f, 3.0f, "%.2f");
    ImGui::EndDisabled();

    ImGui::Spacing();
    if (ImGui::Button(T("Reset Camera & FOV Defaults"), ImVec2(-1.0f, 26.0f * sc))) {
        ModRuntime::ResetCameraOverrides();
    }
}

void DrawTimeWeatherTab() {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;

    DrawSectionHeader(T("Time of Day"));
    ImGui::Checkbox(T("Override Time of Day"), &cfg.overrideTimeOfDay);
    ImGui::BeginDisabled(!cfg.overrideTimeOfDay);
    ImGui::SliderFloat(T("Hour of Day"), &cfg.timeOfDayHours, 0.0f, 24.0f, "%.2f h");
    ImGui::EndDisabled();

    ImGui::Checkbox(T("Freeze Time"), &cfg.freezeTime);
    ImGui::BeginDisabled(cfg.freezeTime);
    ImGui::SliderFloat(T("Time Speed Multiplier"), &cfg.timeSpeed, 0.0f, 20.0f, "%.2fx");
    ImGui::EndDisabled();

    ImGui::Spacing();
    if (ImGui::Button(T("Dawn (06:00)")))   { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 6.0f; }
    ImGui::SameLine();
    if (ImGui::Button(T("Noon (12:00)")))   { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 12.0f; }
    ImGui::SameLine();
    if (ImGui::Button(T("Sunset (18:30)"))) { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 18.5f; }
    ImGui::SameLine();
    if (ImGui::Button(T("Night (23:00)")))  { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 23.0f; }

    DrawSectionHeader(T("Time Manager Status"));
    if (tel.timeManagerFound) {
        ImGui::Text("%s: %.2f h  |  %.2fx  |  Lights: %d",
                    T("Engine Clock"),
                    tel.currentGameTime, tel.currentGameTimeSpeed, tel.lightCount);
    } else {
        ImGui::TextDisabled("%s", T("TimeOfDayManager not active yet."));
    }
}

void ResetPostFxDefaults(TimeCycleState& tc) {
    TimeCycleState def{};
    tc.bloomStrength      = def.bloomStrength;
    tc.backbufferStrength = def.backbufferStrength;
    tc.bloomCutoff        = def.bloomCutoff;
    tc.bloomPower         = def.bloomPower;
    tc.bloomBrightness    = def.bloomBrightness;
    tc.bloomContrast      = def.bloomContrast;
    tc.bloomSaturation    = def.bloomSaturation;
    tc.bloomHue           = def.bloomHue;
    tc.bloomMidpoint      = def.bloomMidpoint;
    std::memcpy(tc.bloomTint, def.bloomTint, sizeof(tc.bloomTint));
    tc.tonemapExposure    = def.tonemapExposure;
    tc.tonemapAvgLum      = def.tonemapAvgLum;
    tc.tonemapAdaptRate   = def.tonemapAdaptRate;
    tc.tonemapMin         = def.tonemapMin;
    tc.tonemapMax         = def.tonemapMax;
    tc.cmBrightness       = def.cmBrightness;
    tc.cmContrast         = def.cmContrast;
    tc.cmMidpoint         = def.cmMidpoint;
    tc.cmSaturation       = def.cmSaturation;
    tc.cmHue              = def.cmHue;
    std::memcpy(tc.cmTint, def.cmTint, sizeof(tc.cmTint));
    tc.grainIntensity     = def.grainIntensity;
}

void DrawTimeCycleTab() {
    auto& tc = ModRuntime::g_config.timeCycle;
    float sc = ModRuntime::g_config.uiScale;

    ImGui::Checkbox(T("Enable Live TimeCycle Editor"), &tc.enabled);
    ImGui::SameLine();
    if (ImGui::Button(T("Capture Current Game Values"))) {
        ModRuntime::CaptureCurrentTimeCycleFromGame();
    }

    ImGui::Separator();
    ImGui::BeginDisabled(!tc.enabled);

    if (ImGui::CollapsingHeader(T("Sun, Sky & Reflections"), ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox(T("Override Sky & Sun"), &tc.overrideSky);
        ImGui::ColorEdit4(T("Sun Disc Colour"), tc.sunColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(T("Sky Colour"), tc.skyColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(T("Horizon Colour"), tc.horizonColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(T("Decay Colour"), tc.decayColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(T("Sun Size"), &tc.sunSize, 0.0f, 1.0f, "%.3f");
        ImGui::SliderFloat(T("Sun Strength"), &tc.sunStrength, 0.0f, 8.0f, "%.2f");
        ImGui::SliderFloat(T("Sun Glow Size"), &tc.glowSize, 0.0f, 2.0f, "%.3f");
        ImGui::SliderFloat(T("Sun Glow Strength"), &tc.glowStrength, 0.0f, 8.0f, "%.2f");
        ImGui::SliderFloat(T("Horizon Size"), &tc.horizonSize, 0.0f, 2.0f, "%.3f");
        ImGui::SliderFloat(T("Star Strength"), &tc.starStrength, 0.0f, 5.0f, "%.2f");

        ImGui::Separator();
        ImGui::Checkbox(T("Override Directional Light & Reflections"), &tc.overrideLightData);
        ImGui::ColorEdit4(T("Key Sun Light Colour"), tc.lightColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat3(T("Sun Direction (Euler)"), tc.sunEuler, -3.14159f, 3.14159f, "%.2f");
        ImGui::SliderFloat(T("Reflection / Specular Intensity"), &tc.specIntensity, 0.0f, 5.0f, "%.2f");
        ImGui::SliderFloat(T("Prop Light Intensity"), &tc.propIntensity, 0.0f, 5.0f, "%.2f");
        ImGui::SliderFloat(T("Shadow Intensity"), &tc.shadowIntensity, 0.0f, 3.0f, "%.2f");
    }

    if (ImGui::CollapsingHeader(T("Atmosphere, Fog & Ambient Hemisphere"))) {
        ImGui::ColorEdit4(T("Fog Colour"), tc.fogColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(T("Fog Density"), &tc.fogDensity, 0.0f, 0.05f, "%.5f");
        ImGui::SliderFloat(T("Fog Max Density"), &tc.fogMaxDensity, 0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(T("Fog Half Height"), &tc.fogHalfHeight, 1.0f, 2000.0f, "%.1f");
        ImGui::SliderFloat(T("Scatter Density"), &tc.scatterDensity, 0.0f, 4.0f, "%.2f");
        ImGui::SliderFloat(T("Scatter Distance"), &tc.scatterDistance, 10.0f, 5000.0f, "%.1f");

        ImGui::Separator();
        ImGui::Checkbox(T("Override Global Ambient Rig"), &tc.overrideGlobalLight);
        ImGui::ColorEdit4(T("Hemisphere Upper (Sky Ambient)"), tc.hemiLightUpper, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(T("Hemisphere Lower (Ground Bounce)"), tc.hemiLightLower, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(T("Clear Colour"), tc.clearColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(T("Midground Colour"), tc.midgroundColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(T("Desaturation Start Dist"), &tc.desatStartDist, 0.0f, 2000.0f, "%.1f");
        ImGui::SliderFloat(T("Desaturation Range"), &tc.desatRange, 1.0f, 3000.0f, "%.1f");
        ImGui::SliderFloat(T("Desaturation Min"), &tc.desatMin, 0.0f, 1.0f, "%.2f");
    }

    if (ImGui::CollapsingHeader(T("Clouds"))) {
        ImGui::Checkbox(T("Override Cloud Colours"), &tc.overrideClouds);
        ImGui::ColorEdit4(T("Cloud Low Colour"), tc.cloudLowColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(T("Cloud High Colour"), tc.cloudHighColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(T("Cloud Sun Tint"), tc.cloudSunColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(T("Cloud Low Opacity"), &tc.cloudLowOpacity, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(T("Cloud High Opacity"), &tc.cloudHighOpacity, 0.0f, 2.0f, "%.2f");
    }

    if (ImGui::CollapsingHeader(T("Post-Processing (Bloom, Tonemap, Color Grade & Grain)"))) {
        ImGui::Checkbox(T("Override Post-FX Rig"), &tc.overridePostFX);
        ImGui::SliderFloat(T("Bloom Strength"), &tc.bloomStrength, 0.0f, 4.0f, "%.2f");
        ImGui::SliderFloat(T("Backbuffer Strength"), &tc.backbufferStrength, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(T("Bloom Cutoff"), &tc.bloomCutoff, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(T("Bloom Power"), &tc.bloomPower, 0.0f, 4.0f, "%.2f");
        ImGui::SliderFloat(T("Bloom Brightness"), &tc.bloomBrightness, -1.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(T("Bloom Contrast"), &tc.bloomContrast, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(T("Bloom Saturation"), &tc.bloomSaturation, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(T("Bloom Hue"), &tc.bloomHue, -1.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(T("Bloom Midpoint"), &tc.bloomMidpoint, 0.0f, 1.0f, "%.2f");
        ImGui::ColorEdit4(T("Bloom Tint"), tc.bloomTint, ImGuiColorEditFlags_Float);
        if (ImGui::SmallButton(T("Reset Bloom Tint"))) {
            tc.bloomTint[0] = 1.0f; tc.bloomTint[1] = 1.0f; tc.bloomTint[2] = 1.0f; tc.bloomTint[3] = 1.0f;
        }
        ImGui::Separator();
        ImGui::SliderFloat(T("Tonemap Exposure"), &tc.tonemapExposure, 0.05f, 5.0f, "%.2f");
        ImGui::SliderFloat(T("Tonemap Avg Luminance"), &tc.tonemapAvgLum, 0.01f, 2.0f, "%.2f");
        ImGui::SliderFloat(T("Tonemap Adapt Rate"), &tc.tonemapAdaptRate, 0.05f, 10.0f, "%.2f");
        ImGui::SliderFloat(T("Tonemap Min"), &tc.tonemapMin, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(T("Tonemap Max"), &tc.tonemapMax, 0.5f, 10.0f, "%.2f");
        ImGui::Separator();
        ImGui::SliderFloat(T("Screen Brightness"), &tc.cmBrightness, -1.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(T("Screen Contrast"), &tc.cmContrast, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(T("Screen Midpoint"), &tc.cmMidpoint, 0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(T("Screen Saturation"), &tc.cmSaturation, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(T("Screen Hue Shift"), &tc.cmHue, -1.0f, 1.0f, "%.2f");
        ImGui::ColorEdit4(T("Screen Colour Tint"), tc.cmTint, ImGuiColorEditFlags_Float);
        if (ImGui::SmallButton(T("Reset Screen Colour Tint"))) {
            tc.cmTint[0] = 1.0f; tc.cmTint[1] = 1.0f; tc.cmTint[2] = 1.0f; tc.cmTint[3] = 1.0f;
        }
        ImGui::SliderFloat(T("Film Grain Intensity"), &tc.grainIntensity, 0.0f, 0.5f, "%.3f");
        ImGui::Spacing();
        if (ImGui::Button(T("Reset All Post-FX Defaults"), ImVec2(-1.0f, 24.0f * sc))) {
            ResetPostFxDefaults(tc);
        }
    }

    ImGui::EndDisabled();

    DrawSectionHeader(T("TimeCycle Presets"));
    ImGui::InputText(T("Preset Name"), g_presetName, sizeof(g_presetName));
    if (ImGui::Button(T("Save Preset"), ImVec2(140.0f * sc, 0.0f))) {
        if (ModRuntime::SaveTimeCyclePreset(g_presetName)) {
            snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                     "Saved TimeCycle preset '%s'", g_presetName);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button(T("Load Preset"), ImVec2(140.0f * sc, 0.0f))) {
        if (ModRuntime::LoadTimeCyclePreset(g_presetName)) {
            snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                     "Loaded TimeCycle preset '%s'", g_presetName);
        } else {
            snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                     "Preset '%s' not found", g_presetName);
        }
    }
}

void DrawPerfConfigTab() {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;
    float sc = cfg.uiScale;

    DrawSectionHeader(T("UI Style & Appearance"));
    const char* uiStyles[2] = { GetUiStyleLabel(0), GetUiStyleLabel(1) };
    ImGui::Combo(T("UI Style"), &cfg.uiStyle, uiStyles, 2);

    ImGui::SliderFloat(T("UI Scale"), &cfg.uiScale, 0.75f, 1.75f, "%.2fx");
    ImGui::SameLine();
    if (ImGui::Button(T("Reset UI Scale"))) {
        cfg.uiScale = 1.0f;
    }

    const char* fontPresets[kFontPresetCount] = {
        GetFontPresetLabel(0), GetFontPresetLabel(1), GetFontPresetLabel(2),
        GetFontPresetLabel(3), GetFontPresetLabel(4), GetFontPresetLabel(5),
        GetFontPresetLabel(6)
    };
    ImGui::Combo(T("Font Color Preset"), &cfg.fontColorPreset, fontPresets, kFontPresetCount);
    if (ImGui::ColorEdit3(T("Custom Font Color"), cfg.customFontColor)) {
        cfg.fontColorPreset = 6;
    }

    DrawSectionHeader(T("Language"));
    const char* langs[Loc::LANG_COUNT] = {
        Loc::GetLanguageNativeName(Loc::LANG_EN),
        Loc::GetLanguageNativeName(Loc::LANG_AR),
        Loc::GetLanguageNativeName(Loc::LANG_RU),
        Loc::GetLanguageNativeName(Loc::LANG_DE),
        Loc::GetLanguageNativeName(Loc::LANG_ES),
        Loc::GetLanguageNativeName(Loc::LANG_HI),
        Loc::GetLanguageNativeName(Loc::LANG_PT)
    };
    ImGui::Combo(T("Menu Language"), &cfg.language, langs, Loc::LANG_COUNT);

    DrawSectionHeader(T("High-FPS Mouse Fix & Frame Pacing"));
    ImGui::Checkbox(T("High-FPS Mouse Fix (Anti-Lag / Stutter)"), &cfg.mouseInputFixEnabled);
    char fpsFmt[32] = {};
    snprintf(fpsFmt, sizeof(fpsFmt), "%s", cfg.fpsLimit == 0 ? T("Off") : "%d FPS");
    ImGui::SliderInt(T("Optional Smooth FPS Cap (0 = Off)"), &cfg.fpsLimit, 0, 300, fpsFmt);
    if (ImGui::SmallButton(T("Off"))) { cfg.fpsLimit = 0; }
    ImGui::SameLine();
    if (ImGui::SmallButton("60")) { cfg.fpsLimit = 60; }
    ImGui::SameLine();
    if (ImGui::SmallButton("66")) { cfg.fpsLimit = 66; }
    ImGui::SameLine();
    if (ImGui::SmallButton("120")) { cfg.fpsLimit = 120; }
    ImGui::SameLine();
    if (ImGui::SmallButton("144")) { cfg.fpsLimit = 144; }

    DrawSectionHeader(T("Windows 8 / 10 / 11 Low-FPS HID Fix"));
    ImGui::Checkbox(T("Enable In-Process HID / DirectInput Filter"), &cfg.fpsFixEnabled);
    ImGui::Checkbox(T("Also Filter HID Vendor-Defined Devices"), &cfg.fpsFixAlsoVendor);
    ImGui::Text("%s: %.1f", T("Current FPS"), tel.currentFps);
    ImGui::Text("DI Filtered: %ld  |  HID Filtered: %ld", tel.diFilteredCount, tel.hidFilteredCount);

    DrawSectionHeader(T("Configuration"));
    if (ImGui::Button(T("Save Settings (PrototypeModMenu.ini)"), ImVec2(260.0f * sc, 26.0f * sc))) {
        ModRuntime::SaveConfig();
        snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                 "Saved configuration to PrototypeModMenu.ini");
    }
    ImGui::SameLine();
    if (ImGui::Button(T("Reload Settings"), ImVec2(150.0f * sc, 26.0f * sc))) {
        ModRuntime::LoadConfig();
        snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                 "Reloaded PrototypeModMenu.ini");
    }

    DrawSectionHeader(T("Credits"));
    ImGui::Text("Made by sensin");
    ImGui::TextColored(ImVec4(0.863f, 0.149f, 0.149f, 1.0f), "Itssensin on Nexus Mods");
    ImGui::TextDisabled("https://bio.site/Sensin.mod");
    if (ImGui::Button("Update Mod via Nexus mods", ImVec2(210.0f * sc, 26.0f * sc))) {
        ShellExecuteA(nullptr, "open", "https://www.nexusmods.com/profile/Itssensin/mods", nullptr, nullptr, SW_SHOWNORMAL);
    }
    ImGui::SameLine();
    if (ImGui::Button("Update via github", ImVec2(180.0f * sc, 26.0f * sc))) {
        ShellExecuteA(nullptr, "open", "https://github.com/akaSensin", nullptr, nullptr, SW_SHOWNORMAL);
    }
}

void DrawUpdateTab() {
    float sc = ModRuntime::g_config.uiScale;
    DrawSectionHeader(T("Updates & Official Links"));
    ImGui::TextWrapped("%s", T("Check for the latest mod updates, report issues, or grab the open-source code using the links below."));
    ImGui::Spacing();

    if (ImGui::Button("Update Mod via Nexus mods", ImVec2(280.0f * sc, 30.0f * sc))) {
        ShellExecuteA(nullptr, "open", "https://www.nexusmods.com/profile/Itssensin/mods", nullptr, nullptr, SW_SHOWNORMAL);
    }
    ImGui::Spacing();
    if (ImGui::Button("Update via github", ImVec2(280.0f * sc, 30.0f * sc))) {
        ShellExecuteA(nullptr, "open", "https://github.com/akaSensin", nullptr, nullptr, SW_SHOWNORMAL);
    }
    ImGui::Spacing();
    if (ImGui::Button(T("My Links (bio.site/Sensin.mod)"), ImVec2(280.0f * sc, 30.0f * sc))) {
        ShellExecuteA(nullptr, "open", "https://bio.site/Sensin.mod", nullptr, nullptr, SW_SHOWNORMAL);
    }
    ImGui::Spacing();
    if (ImGui::Button(T("GitHub Repository (Open Source)"), ImVec2(280.0f * sc, 30.0f * sc))) {
        ShellExecuteA(nullptr, "open", "https://github.com/akaSensin/Prototype-1-All-in-1-Mod-menu", nullptr, nullptr, SW_SHOWNORMAL);
    }
}

void RenderClassicWindowUI() {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;
    float sc = cfg.uiScale;

    ImGui::SetNextWindowSize(ImVec2(720.0f * sc, 580.0f * sc), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f), ImGuiCond_FirstUseEver);

    char photoKeyName[32] = {};
    ModRuntime::FormatVirtualKeyName(cfg.photoModeHotkey, photoKeyName, sizeof(photoKeyName));
    char titleBuf[160] = {};
    snprintf(titleBuf, sizeof(titleBuf),
             "PROTOTYPE MOD MENU  [INSERT]  |  [F8] Screenshot  |  [%s] Photo###ProtoModMenuWin",
             photoKeyName);
    if (!ImGui::Begin(titleBuf, &cfg.menuOpen, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }

    ImGui::Text("FPS: %.1f  |  Engine: %s  |  Status: %s",
                tel.currentFps,
                tel.engineAttached ? "Hooked" : "Pending",
                tel.statusMessage);
    ImGui::TextColored(ImVec4(0.863f, 0.149f, 0.149f, 1.0f),
                       "Made by sensin  |  Itssensin on Nexus Mods");
    ImGui::SameLine();
    float btnW = 145.0f * sc;
    float availX = ImGui::GetWindowWidth() - btnW - 14.0f;
    if (availX > ImGui::GetCursorPosX()) {
        ImGui::SetCursorPosX(availX);
    }
    if (ImGui::SmallButton(T("Switch to Trainer UI"))) {
        cfg.uiStyle = 0;
    }
    ImGui::Separator();

    if (ImGui::BeginTabBar("ProtoTabs")) {
        if (ImGui::BeginTabItem(T("Player & World"))) {
            ImGui::BeginChild("PlayerScroll", ImVec2(0, 0), false);
            DrawPlayerWeaponsTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(T("Camera & Photo"))) {
            ImGui::BeginChild("CamScroll", ImVec2(0, 0), false);
            DrawCameraFovTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(T("Time & Weather"))) {
            ImGui::BeginChild("TimeScroll", ImVec2(0, 0), false);
            DrawTimeWeatherTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(T("TimeCycle Editor"))) {
            ImGui::BeginChild("TcScroll", ImVec2(0, 0), false);
            DrawTimeCycleTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(T("Config & Language"))) {
            ImGui::BeginChild("PerfScroll", ImVec2(0, 0), false);
            DrawPerfConfigTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(T("Update"))) {
            ImGui::BeginChild("UpdateScroll", ImVec2(0, 0), false);
            DrawUpdateTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

// ============================================================================
//  PROTOTYPE TRAINER SIDEBAR UI (Default, Option 0)
//  Red & Black Premium Theme
// ============================================================================

enum class TrainerPage {
    Main = 0,
    PlayerPowers,
    WorldAI,
    RemoteVehicle,
    CameraPhoto,
    TimeWeather,
    TimeCycleRoot,
    TimeCycleSky,
    TimeCycleFog,
    TimeCycleClouds,
    TimeCyclePostFX,
    TimeCyclePresets,
    UISettings,
    Performance,
    UpdatesCredits
};

struct TrainerNavFrame {
    TrainerPage page;
    int selectedIdx;
};

struct TrainerState {
    std::vector<TrainerNavFrame> stack = { { TrainerPage::Main, 0 } };
    int expandedColorRow = -1;
    ImVec2 windowPos = ImVec2(28.0f, 28.0f);
    bool draggingHeader = false;
    ImVec2 dragOffset = ImVec2(0.0f, 0.0f);

    TrainerPage CurrentPage() const { return stack.back().page; }
    int& SelectedIdx() { return stack.back().selectedIdx; }

    void Push(TrainerPage next) {
        stack.push_back({ next, 0 });
        expandedColorRow = -1;
    }
    bool Pop() {
        if (stack.size() > 1) {
            stack.pop_back();
            expandedColorRow = -1;
            return true;
        }
        return false;
    }
};

TrainerState g_trainer;

struct TrainerRenderCtx {
    int itemIndex = 0;
    int totalItems = 0;
    bool navUp = false;
    bool navDown = false;
    bool navLeft = false;
    bool navRight = false;
    bool navEnter = false;
    bool navFast = false;
    float scale = 1.0f;
    float rowWidth = 376.0f;
    float rowHeight = 30.0f;
    ImU32 colText = IM_COL32(245, 245, 247, 255);
    ImU32 colTextDim = IM_COL32(155, 155, 165, 255);
    ImU32 colRowBgA = IM_COL32(10, 10, 13, 238);
    ImU32 colRowBgB = IM_COL32(14, 14, 18, 238);
    ImU32 colRowSel = IM_COL32(48, 11, 15, 248);
    ImU32 colCrimson = IM_COL32(220, 38, 38, 255);
    ImU32 colCrimsonDark = IM_COL32(138, 20, 24, 255);
    ImU32 colPillOff = IM_COL32(28, 28, 34, 255);
};

// Draws the row background + left accent bar + returns mouse click / hover info
struct RowHit {
    bool isSelected = false;
    bool clicked = false;
    bool clickedLeft = false;
    bool clickedRight = false;
    ImVec2 minPt;
    ImVec2 maxPt;
};

RowHit BeginTrainerRow(TrainerRenderCtx& ctx, const char* label, bool interactive = true) {
    RowHit hit;
    int idx = ctx.itemIndex++;
    bool selected = interactive && (idx == g_trainer.SelectedIdx());
    hit.isSelected = selected;

    ImGui::PushID(idx);
    ImVec2 pos = ImGui::GetCursorScreenPos();
    hit.minPt = pos;
    hit.maxPt = ImVec2(pos.x + ctx.rowWidth, pos.y + ctx.rowHeight);

    ImGui::InvisibleButton("##row", ImVec2(ctx.rowWidth, ctx.rowHeight));
    bool hovered = interactive && ImGui::IsItemHovered();
    if (hovered && ImGui::IsMouseHoveringRect(hit.minPt, hit.maxPt)) {
        if (ImGui::GetIO().MouseDelta.x != 0.0f || ImGui::GetIO().MouseDelta.y != 0.0f) {
            g_trainer.SelectedIdx() = idx;
            selected = true;
            hit.isSelected = true;
        }
    }
    if (interactive && ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
        g_trainer.SelectedIdx() = idx;
        selected = true;
        hit.isSelected = true;
        hit.clicked = true;
        float relX = ImGui::GetIO().MousePos.x - hit.minPt.x;
        if (relX > ctx.rowWidth * 0.58f && relX < ctx.rowWidth * 0.79f) {
            hit.clickedLeft = true;
        } else if (relX >= ctx.rowWidth * 0.79f) {
            hit.clickedRight = true;
        }
    }

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 bg = selected ? ctx.colRowSel : ((idx & 1) ? ctx.colRowBgB : ctx.colRowBgA);
    dl->AddRectFilled(hit.minPt, hit.maxPt, bg);

    if (selected) {
        // Sharp crimson left bar + subtle top/bottom borders
        dl->AddRectFilled(hit.minPt, ImVec2(hit.minPt.x + 3.5f * ctx.scale, hit.maxPt.y), ctx.colCrimson);
        dl->AddLine(hit.minPt, ImVec2(hit.maxPt.x, hit.minPt.y), ctx.colCrimsonDark, 1.0f);
        dl->AddLine(ImVec2(hit.minPt.x, hit.maxPt.y - 1.0f), ImVec2(hit.maxPt.x, hit.maxPt.y - 1.0f), ctx.colCrimsonDark, 1.0f);
        if (ctx.navUp || ctx.navDown) {
            ImGui::SetScrollHereY(0.5f);
        }
    }

    // Left label text (clipped cleanly so it never overlaps right-side value)
    float textPadX = 12.0f * ctx.scale;
    float textH = ImGui::GetTextLineHeight();
    float textY = hit.minPt.y + (ctx.rowHeight - textH) * 0.5f;
    ImVec4 clipRect(hit.minPt.x + textPadX, hit.minPt.y, hit.maxPt.x - 110.0f * ctx.scale, hit.maxPt.y);
    dl->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                ImVec2(hit.minPt.x + textPadX, textY),
                interactive ? ctx.colText : ctx.colTextDim,
                label, nullptr, 0.0f, &clipRect);

    ImGui::PopID();
    return hit;
}

void DrawRightAlignedText(const TrainerRenderCtx& ctx, const RowHit& hit, const char* text, ImU32 color) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 sz = ImGui::CalcTextSize(text);
    float x = hit.maxPt.x - sz.x - 12.0f * ctx.scale;
    float y = hit.minPt.y + (ctx.rowHeight - sz.y) * 0.5f;
    dl->AddText(ImVec2(x, y), color, text);
}

void TrainerSubmenu(TrainerRenderCtx& ctx, const char* label, TrainerPage target) {
    RowHit hit = BeginTrainerRow(ctx, label);
    DrawRightAlignedText(ctx, hit, ">>", hit.isSelected ? ctx.colCrimson : ctx.colTextDim);
    if (hit.clicked || (hit.isSelected && (ctx.navEnter || ctx.navRight))) {
        g_trainer.Push(target);
    }
}

bool TrainerToggle(TrainerRenderCtx& ctx, const char* label, bool* val) {
    RowHit hit = BeginTrainerRow(ctx, label);
    const char* badge = *val ? T("ON") : T("OFF");
    ImVec2 txtSz = ImGui::CalcTextSize(badge);
    float pillW = std::max(44.0f * ctx.scale, txtSz.x + 14.0f * ctx.scale);
    float pillH = 20.0f * ctx.scale;
    float px = hit.maxPt.x - pillW - 10.0f * ctx.scale;
    float py = hit.minPt.y + (ctx.rowHeight - pillH) * 0.5f;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 pillBg = *val ? ctx.colCrimson : ctx.colPillOff;
    ImU32 pillTxt = *val ? IM_COL32(255, 255, 255, 255) : ctx.colTextDim;
    dl->AddRectFilled(ImVec2(px, py), ImVec2(px + pillW, py + pillH), pillBg, 2.0f * ctx.scale);
    dl->AddText(ImVec2(px + (pillW - txtSz.x) * 0.5f, py + (pillH - txtSz.y) * 0.5f), pillTxt, badge);

    bool changed = false;
    if (hit.clicked || (hit.isSelected && (ctx.navEnter || ctx.navLeft || ctx.navRight))) {
        *val = !(*val);
        changed = true;
    }
    return changed;
}

bool TrainerFloat(TrainerRenderCtx& ctx, const char* label, float* val, float minV, float maxV, float step, const char* fmt) {
    RowHit hit = BeginTrainerRow(ctx, label);
    char valBuf[64] = {};
    char innerBuf[48] = {};
    snprintf(innerBuf, sizeof(innerBuf), fmt, *val);
    snprintf(valBuf, sizeof(valBuf), "< %s >", innerBuf);

    DrawRightAlignedText(ctx, hit, valBuf, hit.isSelected ? ctx.colText : ctx.colTextDim);

    // Subtle progress bar along the bottom edge when selected
    if (hit.isSelected && maxV > minV) {
        float frac = std::clamp((*val - minV) / (maxV - minV), 0.0f, 1.0f);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float barStart = hit.minPt.x + 3.5f * ctx.scale;
        float barEnd = barStart + (ctx.rowWidth - 3.5f * ctx.scale) * frac;
        dl->AddRectFilled(ImVec2(barStart, hit.maxPt.y - 2.5f * ctx.scale),
                          ImVec2(barEnd, hit.maxPt.y - 0.5f),
                          ctx.colCrimson);
    }

    bool changed = false;
    float delta = ctx.navFast ? (step * 5.0f) : step;
    if ((hit.isSelected && ctx.navLeft) || hit.clickedLeft) {
        *val = std::clamp(*val - delta, minV, maxV);
        changed = true;
    } else if ((hit.isSelected && ctx.navRight) || hit.clickedRight) {
        *val = std::clamp(*val + delta, minV, maxV);
        changed = true;
    } else if (hit.clicked && !hit.clickedLeft && !hit.clickedRight) {
        // Clicking the left side of the row increments slightly for convenience
        *val = std::clamp(*val + step, minV, maxV);
        changed = true;
    }
    return changed;
}

bool TrainerInt(TrainerRenderCtx& ctx, const char* label, int* val, int minV, int maxV, int step, const char* zeroLabel = nullptr) {
    RowHit hit = BeginTrainerRow(ctx, label);
    char valBuf[64] = {};
    if (*val == 0 && zeroLabel) {
        snprintf(valBuf, sizeof(valBuf), "< %s >", zeroLabel);
    } else {
        snprintf(valBuf, sizeof(valBuf), "< %d >", *val);
    }
    DrawRightAlignedText(ctx, hit, valBuf, hit.isSelected ? ctx.colText : ctx.colTextDim);

    if (hit.isSelected && maxV > minV) {
        float frac = std::clamp(static_cast<float>(*val - minV) / static_cast<float>(maxV - minV), 0.0f, 1.0f);
        ImDrawList* dl = ImGui::GetWindowDrawList();
        float barStart = hit.minPt.x + 3.5f * ctx.scale;
        float barEnd = barStart + (ctx.rowWidth - 3.5f * ctx.scale) * frac;
        dl->AddRectFilled(ImVec2(barStart, hit.maxPt.y - 2.5f * ctx.scale),
                          ImVec2(barEnd, hit.maxPt.y - 0.5f),
                          ctx.colCrimson);
    }

    bool changed = false;
    int delta = ctx.navFast ? (step * 3) : step;
    if ((hit.isSelected && ctx.navLeft) || hit.clickedLeft) {
        int next = *val - delta;
        if (next < minV) next = minV;
        if (zeroLabel && next > 0 && next < 30) next = 0;
        *val = next;
        changed = true;
    } else if ((hit.isSelected && ctx.navRight) || hit.clickedRight || (hit.clicked && !hit.clickedLeft && !hit.clickedRight)) {
        int next = *val + delta;
        if (zeroLabel && *val == 0 && next < 60) next = 60;
        if (next > maxV) next = maxV;
        *val = next;
        changed = true;
    }
    return changed;
}

bool TrainerCombo(TrainerRenderCtx& ctx, const char* label, int* current, int count, const char* (*labelFn)(int)) {
    RowHit hit = BeginTrainerRow(ctx, label);
    char valBuf[96] = {};
    snprintf(valBuf, sizeof(valBuf), "< %s >", labelFn(*current));
    DrawRightAlignedText(ctx, hit, valBuf, hit.isSelected ? ctx.colText : ctx.colTextDim);

    bool changed = false;
    if ((hit.isSelected && ctx.navLeft) || hit.clickedLeft) {
        *current = (*current - 1 + count) % count;
        changed = true;
    } else if ((hit.isSelected && (ctx.navRight || ctx.navEnter)) || hit.clicked || hit.clickedRight) {
        *current = (*current + 1) % count;
        changed = true;
    }
    return changed;
}

bool TrainerAction(TrainerRenderCtx& ctx, const char* label, const char* tag = nullptr) {
    RowHit hit = BeginTrainerRow(ctx, label);
    if (tag && tag[0]) {
        DrawRightAlignedText(ctx, hit, tag, hit.isSelected ? ctx.colCrimson : ctx.colTextDim);
    }
    return hit.clicked || (hit.isSelected && ctx.navEnter);
}

bool TrainerColor(TrainerRenderCtx& ctx, const char* label, float col[4], bool hasAlpha = false) {
    int myRow = ctx.itemIndex;
    RowHit hit = BeginTrainerRow(ctx, label);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    float sw = 28.0f * ctx.scale;
    float sh = 16.0f * ctx.scale;
    float sx = hit.maxPt.x - sw - 12.0f * ctx.scale;
    float sy = hit.minPt.y + (ctx.rowHeight - sh) * 0.5f;
    ImU32 swatchCol = ImGui::ColorConvertFloat4ToU32(ImVec4(col[0], col[1], col[2], 1.0f));
    dl->AddRectFilled(ImVec2(sx, sy), ImVec2(sx + sw, sy + sh), swatchCol, 2.0f * ctx.scale);
    dl->AddRect(ImVec2(sx, sy), ImVec2(sx + sw, sy + sh), IM_COL32(220, 220, 225, 180), 2.0f * ctx.scale);

    if (hit.clicked || (hit.isSelected && ctx.navEnter)) {
        g_trainer.expandedColorRow = (g_trainer.expandedColorRow == myRow) ? -1 : myRow;
    }

    bool changed = false;
    if (g_trainer.expandedColorRow == myRow) {
        ImGui::PushID(myRow + 9000);
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.0f * ctx.scale);
        ImGui::SetNextItemWidth(ctx.rowWidth - 20.0f * ctx.scale);
        if (hasAlpha) {
            changed = ImGui::ColorEdit4("##tcCol", col, ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_Float);
        } else {
            changed = ImGui::ColorEdit3("##tcCol3", col, ImGuiColorEditFlags_NoLabel);
        }
        ImGui::PopID();
    }
    return changed;
}

void TrainerInfo(TrainerRenderCtx& ctx, const char* label, const char* rightVal = nullptr) {
    RowHit hit = BeginTrainerRow(ctx, label, false);
    if (rightVal && rightVal[0]) {
        DrawRightAlignedText(ctx, hit, rightVal, ctx.colTextDim);
    }
}

const char* GetTrainerPageTitle(TrainerPage page) {
    switch (page) {
    case TrainerPage::Main:             return T("Main Menu");
    case TrainerPage::PlayerPowers:     return T("Player & Powers");
    case TrainerPage::WorldAI:          return T("World & AI");
    case TrainerPage::RemoteVehicle:    return T("Remote Vehicle");
    case TrainerPage::CameraPhoto:      return T("Camera & Photo");
    case TrainerPage::TimeWeather:      return T("Time & Weather");
    case TrainerPage::TimeCycleRoot:    return T("TimeCycle Editor");
    case TrainerPage::TimeCycleSky:     return T("Sun, Sky & Reflections");
    case TrainerPage::TimeCycleFog:     return T("Atmosphere, Fog & Ambient Hemisphere");
    case TrainerPage::TimeCycleClouds:  return T("Clouds");
    case TrainerPage::TimeCyclePostFX:  return T("Post-Processing");
    case TrainerPage::TimeCyclePresets: return T("TimeCycle Presets");
    case TrainerPage::UISettings:       return T("UI & Settings");
    case TrainerPage::Performance:      return T("Performance & FPS Fix");
    case TrainerPage::UpdatesCredits:   return T("Updates & Credits");
    default:                            return T("Main Menu");
    }
}

void DrawTrainerPageItems(TrainerRenderCtx& ctx, TrainerPage page) {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;
    auto& tc = cfg.timeCycle;

    switch (page) {
    case TrainerPage::Main:
        TrainerSubmenu(ctx, T("Player & Powers"), TrainerPage::PlayerPowers);
        TrainerSubmenu(ctx, T("World & AI"), TrainerPage::WorldAI);
        TrainerSubmenu(ctx, T("Remote Vehicle"), TrainerPage::RemoteVehicle);
        TrainerSubmenu(ctx, T("Camera & Photo"), TrainerPage::CameraPhoto);
        TrainerSubmenu(ctx, T("Time & Weather"), TrainerPage::TimeWeather);
        TrainerSubmenu(ctx, T("TimeCycle Editor"), TrainerPage::TimeCycleRoot);
        TrainerSubmenu(ctx, T("UI & Settings"), TrainerPage::UISettings);
        TrainerSubmenu(ctx, T("Performance & FPS Fix"), TrainerPage::Performance);
        TrainerSubmenu(ctx, T("Updates & Credits"), TrainerPage::UpdatesCredits);
        break;

    case TrainerPage::PlayerPowers:
        TrainerToggle(ctx, T("God Mode"), &cfg.godMode);
        TrainerToggle(ctx, T("Infinite Critical Mass"), &cfg.unlimitedCriticalMass);
        TrainerToggle(ctx, T("Instant Charged Attacks"), &cfg.instantPowerCharge);
        TrainerToggle(ctx, T("Unlimited Ammo"), &cfg.unlimitedAmmo);
        TrainerFloat(ctx, T("Jump Height Multiplier"), &cfg.jumpHeightMult, 1.0f, 100.0f, 1.0f, "%.1fx");
        TrainerFloat(ctx, T("Punch / Attack Power"), &cfg.punchPowerMult, 1.0f, 500.0f, 5.0f, "%.1fx");
        if (TrainerAction(ctx, T("Reset Jump & Punch"), "[1.0x]")) {
            cfg.jumpHeightMult = 1.0f;
            cfg.punchPowerMult = 1.0f;
        }
        if (tel.playerFound) {
            char hpBuf[48] = {};
            snprintf(hpBuf, sizeof(hpBuf), "%.0f / %.0f", tel.playerHealth, tel.playerMaxHealth);
            TrainerInfo(ctx, T("Player Health"), hpBuf);
        } else {
            TrainerInfo(ctx, T("Player Health: Waiting for active gameplay..."));
        }
        break;

    case TrainerPage::WorldAI:
        TrainerToggle(ctx, T("No Police / Military"), &cfg.noPolice);
        TrainerToggle(ctx, T("No Vehicles"), &cfg.noVehicles);
        TrainerToggle(ctx, T("No NPCs"), &cfg.noNpcs);
        break;

    case TrainerPage::RemoteVehicle:
        if (TrainerAction(ctx,
                          cfg.remoteVehicleActive ? T("Release Vehicle [F7]") : T("Control Nearest Car / Tank [F7]"),
                          "[F7]")) {
            cfg.remoteVehicleToggleReq = true;
        }
        TrainerToggle(ctx, T("Follow Controlled Vehicle Camera"), &cfg.remoteVehicleCamFollow);
        TrainerFloat(ctx, T("Max Drive Speed (m/s)"), &cfg.remoteVehicleMaxSpeed, 10.0f, 80.0f, 2.0f, "%.1f");
        TrainerFloat(ctx, T("Steering Turn Rate"), &cfg.remoteVehicleTurnRate, 0.8f, 5.0f, 0.1f, "%.2f");
        break;

    case TrainerPage::CameraPhoto: {
        char photoKeyName[32] = {};
        ModRuntime::FormatVirtualKeyName(cfg.photoModeHotkey, photoKeyName, sizeof(photoKeyName));
        char keyTag[40] = {};
        snprintf(keyTag, sizeof(keyTag), "[%s]", photoKeyName);

        TrainerToggle(ctx, T("Override Chase Camera FOV"), &cfg.overrideFov);
        TrainerFloat(ctx, T("FOV (Degrees)"), &cfg.fovDegrees, 40.0f, 120.0f, 1.0f, "%.1f");
        TrainerToggle(ctx, T("Photo Mode"), &cfg.photoMode);
        if (TrainerAction(ctx,
                          cfg.bindingPhotoHotkey ? T("Press any key (ESC to cancel)...") : T("Photo Mode Key"),
                          keyTag)) {
            cfg.bindingPhotoHotkey = !cfg.bindingPhotoHotkey;
        }
        if (TrainerAction(ctx, T("Reset F9"), "[F9]")) {
            cfg.bindingPhotoHotkey = false;
            cfg.photoModeHotkey = VK_F9;
            ModRuntime::SaveConfig();
        }
        TrainerToggle(ctx, T("Hide Game HUD in Photo Mode"), &cfg.photoHideGameHud);
        TrainerFloat(ctx, T("Camera Fly Speed"), &cfg.photoMoveSpeed, 1.0f, 60.0f, 1.0f, "%.1f");
        if (TrainerAction(ctx, T("Capture Clean PNG Screenshot (F8)"), "[F8]")) {
            cfg.captureScreenshotRequest = true;
        }
        if (TrainerAction(ctx, T("Hide Menu for Screenshot (Press INSERT to Reopen)"), "[INS]")) {
            cfg.menuOpen = false;
        }
        TrainerToggle(ctx, T("FPS Camera (First-Person Mode)"), &cfg.fpsCamera);
        TrainerToggle(ctx, T("Hide Player Body in FPS Mode"), &cfg.fpsHidePlayerBody);
        TrainerFloat(ctx, T("FPS Eye Height"), &cfg.fpsEyeHeight, 0.0f, 2.5f, 0.05f, "%.2f m");
        TrainerFloat(ctx, T("FPS Forward Offset"), &cfg.fpsForwardOffset, 0.0f, 0.9f, 0.02f, "%.2f m");
        if (TrainerAction(ctx, T("Apply Recommended First-Person Preset (85 deg FOV)"), "[85]")) {
            cfg.fpsCamera = true;
            cfg.fpsHidePlayerBody = true;
            cfg.overrideFov = true;
            cfg.fovDegrees = 85.0f;
            cfg.fpsEyeHeight = 1.66f;
            cfg.fpsForwardOffset = 0.16f;
        }
        TrainerToggle(ctx, T("Override Camera Angle & Distance"), &cfg.overrideCameraAngle);
        TrainerFloat(ctx, T("Pitch Angle Offset"), &cfg.camPitchOffsetDeg, -60.0f, 60.0f, 2.0f, "%.1f");
        TrainerFloat(ctx, T("Yaw Angle Offset"), &cfg.camYawOffsetDeg, -180.0f, 180.0f, 5.0f, "%.1f");
        TrainerFloat(ctx, T("Camera Distance"), &cfg.camDistance, 1.0f, 20.0f, 0.5f, "%.2f m");
        TrainerFloat(ctx, T("Max Camera Height"), &cfg.camHeightOffset, 0.2f, 10.0f, 0.2f, "%.2f m");
        if (TrainerAction(ctx, T("Reset Camera & FOV Defaults"), "[RST]")) {
            ModRuntime::ResetCameraOverrides();
        }
        break;
    }

    case TrainerPage::TimeWeather:
        TrainerToggle(ctx, T("Override Time of Day"), &cfg.overrideTimeOfDay);
        TrainerFloat(ctx, T("Hour of Day"), &cfg.timeOfDayHours, 0.0f, 24.0f, 0.5f, "%.2f h");
        TrainerToggle(ctx, T("Freeze Time"), &cfg.freezeTime);
        TrainerFloat(ctx, T("Time Speed Multiplier"), &cfg.timeSpeed, 0.0f, 20.0f, 0.25f, "%.2fx");
        if (TrainerAction(ctx, T("Dawn (06:00)"), "06:00"))   { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 6.0f; }
        if (TrainerAction(ctx, T("Noon (12:00)"), "12:00"))   { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 12.0f; }
        if (TrainerAction(ctx, T("Sunset (18:30)"), "18:30")) { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 18.5f; }
        if (TrainerAction(ctx, T("Night (23:00)"), "23:00"))  { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 23.0f; }
        if (tel.timeManagerFound) {
            char clkBuf[48] = {};
            snprintf(clkBuf, sizeof(clkBuf), "%.2fh | %.1fx", tel.currentGameTime, tel.currentGameTimeSpeed);
            TrainerInfo(ctx, T("Engine Clock"), clkBuf);
        } else {
            TrainerInfo(ctx, T("TimeOfDayManager not active yet."));
        }
        break;

    case TrainerPage::TimeCycleRoot:
        TrainerToggle(ctx, T("Enable Live TimeCycle Editor"), &tc.enabled);
        if (TrainerAction(ctx, T("Capture Current Game Values"), "[CAP]")) {
            ModRuntime::CaptureCurrentTimeCycleFromGame();
        }
        TrainerSubmenu(ctx, T("Sun, Sky & Reflections"), TrainerPage::TimeCycleSky);
        TrainerSubmenu(ctx, T("Atmosphere, Fog & Ambient Hemisphere"), TrainerPage::TimeCycleFog);
        TrainerSubmenu(ctx, T("Clouds"), TrainerPage::TimeCycleClouds);
        TrainerSubmenu(ctx, T("Post-Processing"), TrainerPage::TimeCyclePostFX);
        TrainerSubmenu(ctx, T("TimeCycle Presets"), TrainerPage::TimeCyclePresets);
        break;

    case TrainerPage::TimeCycleSky:
        TrainerToggle(ctx, T("Override Sky & Sun"), &tc.overrideSky);
        TrainerColor(ctx, T("Sun Disc Colour"), tc.sunColour, true);
        TrainerColor(ctx, T("Sky Colour"), tc.skyColour, true);
        TrainerColor(ctx, T("Horizon Colour"), tc.horizonColour, true);
        TrainerColor(ctx, T("Decay Colour"), tc.decayColour, true);
        TrainerFloat(ctx, T("Sun Size"), &tc.sunSize, 0.0f, 1.0f, 0.02f, "%.3f");
        TrainerFloat(ctx, T("Sun Strength"), &tc.sunStrength, 0.0f, 8.0f, 0.1f, "%.2f");
        TrainerFloat(ctx, T("Sun Glow Size"), &tc.glowSize, 0.0f, 2.0f, 0.05f, "%.3f");
        TrainerFloat(ctx, T("Sun Glow Strength"), &tc.glowStrength, 0.0f, 8.0f, 0.1f, "%.2f");
        TrainerFloat(ctx, T("Horizon Size"), &tc.horizonSize, 0.0f, 2.0f, 0.05f, "%.3f");
        TrainerFloat(ctx, T("Star Strength"), &tc.starStrength, 0.0f, 5.0f, 0.1f, "%.2f");
        TrainerToggle(ctx, T("Override Directional Light & Reflections"), &tc.overrideLightData);
        TrainerColor(ctx, T("Key Sun Light Colour"), tc.lightColour, true);
        TrainerFloat(ctx, T("Reflection / Specular Intensity"), &tc.specIntensity, 0.0f, 5.0f, 0.1f, "%.2f");
        TrainerFloat(ctx, T("Prop Light Intensity"), &tc.propIntensity, 0.0f, 5.0f, 0.1f, "%.2f");
        TrainerFloat(ctx, T("Shadow Intensity"), &tc.shadowIntensity, 0.0f, 3.0f, 0.1f, "%.2f");
        break;

    case TrainerPage::TimeCycleFog:
        TrainerColor(ctx, T("Fog Colour"), tc.fogColour, true);
        TrainerFloat(ctx, T("Fog Density"), &tc.fogDensity, 0.0f, 0.05f, 0.0005f, "%.4f");
        TrainerFloat(ctx, T("Fog Max Density"), &tc.fogMaxDensity, 0.0f, 1.0f, 0.05f, "%.2f");
        TrainerFloat(ctx, T("Fog Half Height"), &tc.fogHalfHeight, 1.0f, 2000.0f, 25.0f, "%.0f");
        TrainerFloat(ctx, T("Scatter Density"), &tc.scatterDensity, 0.0f, 4.0f, 0.1f, "%.2f");
        TrainerFloat(ctx, T("Scatter Distance"), &tc.scatterDistance, 10.0f, 5000.0f, 50.0f, "%.0f");
        TrainerToggle(ctx, T("Override Global Ambient Rig"), &tc.overrideGlobalLight);
        TrainerColor(ctx, T("Hemisphere Upper (Sky Ambient)"), tc.hemiLightUpper, true);
        TrainerColor(ctx, T("Hemisphere Lower (Ground Bounce)"), tc.hemiLightLower, true);
        TrainerColor(ctx, T("Clear Colour"), tc.clearColour, true);
        TrainerColor(ctx, T("Midground Colour"), tc.midgroundColour, true);
        TrainerFloat(ctx, T("Desaturation Start Dist"), &tc.desatStartDist, 0.0f, 2000.0f, 25.0f, "%.0f");
        TrainerFloat(ctx, T("Desaturation Range"), &tc.desatRange, 1.0f, 3000.0f, 25.0f, "%.0f");
        TrainerFloat(ctx, T("Desaturation Min"), &tc.desatMin, 0.0f, 1.0f, 0.05f, "%.2f");
        break;

    case TrainerPage::TimeCycleClouds:
        TrainerToggle(ctx, T("Override Cloud Colours"), &tc.overrideClouds);
        TrainerColor(ctx, T("Cloud Low Colour"), tc.cloudLowColour, true);
        TrainerColor(ctx, T("Cloud High Colour"), tc.cloudHighColour, true);
        TrainerColor(ctx, T("Cloud Sun Tint"), tc.cloudSunColour, true);
        TrainerFloat(ctx, T("Cloud Low Opacity"), &tc.cloudLowOpacity, 0.0f, 2.0f, 0.05f, "%.2f");
        TrainerFloat(ctx, T("Cloud High Opacity"), &tc.cloudHighOpacity, 0.0f, 2.0f, 0.05f, "%.2f");
        break;

    case TrainerPage::TimeCyclePostFX:
        TrainerToggle(ctx, T("Override Post-FX Rig"), &tc.overridePostFX);
        TrainerFloat(ctx, T("Bloom Strength"), &tc.bloomStrength, 0.0f, 4.0f, 0.1f, "%.2f");
        TrainerFloat(ctx, T("Bloom Cutoff"), &tc.bloomCutoff, 0.0f, 2.0f, 0.05f, "%.2f");
        TrainerFloat(ctx, T("Bloom Power"), &tc.bloomPower, 0.0f, 4.0f, 0.1f, "%.2f");
        TrainerColor(ctx, T("Bloom Tint"), tc.bloomTint, true);
        if (TrainerAction(ctx, T("Reset Bloom Tint"), "[RST]")) {
            tc.bloomTint[0] = 1.0f; tc.bloomTint[1] = 1.0f; tc.bloomTint[2] = 1.0f; tc.bloomTint[3] = 1.0f;
        }
        TrainerFloat(ctx, T("Tonemap Exposure"), &tc.tonemapExposure, 0.05f, 5.0f, 0.05f, "%.2f");
        TrainerFloat(ctx, T("Screen Brightness"), &tc.cmBrightness, -1.0f, 1.0f, 0.05f, "%.2f");
        TrainerFloat(ctx, T("Screen Contrast"), &tc.cmContrast, 0.0f, 3.0f, 0.05f, "%.2f");
        TrainerFloat(ctx, T("Screen Saturation"), &tc.cmSaturation, 0.0f, 3.0f, 0.05f, "%.2f");
        TrainerFloat(ctx, T("Screen Hue Shift"), &tc.cmHue, -1.0f, 1.0f, 0.05f, "%.2f");
        TrainerColor(ctx, T("Screen Colour Tint"), tc.cmTint, true);
        if (TrainerAction(ctx, T("Reset Screen Colour Tint"), "[RST]")) {
            tc.cmTint[0] = 1.0f; tc.cmTint[1] = 1.0f; tc.cmTint[2] = 1.0f; tc.cmTint[3] = 1.0f;
        }
        TrainerFloat(ctx, T("Film Grain Intensity"), &tc.grainIntensity, 0.0f, 0.5f, 0.02f, "%.3f");
        if (TrainerAction(ctx, T("Reset All Post-FX Defaults"), "[RST]")) {
            ResetPostFxDefaults(tc);
        }
        break;

    case TrainerPage::TimeCyclePresets:
        ImGui::Spacing();
        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + 10.0f * ctx.scale);
        ImGui::SetNextItemWidth(ctx.rowWidth - 20.0f * ctx.scale);
        ImGui::InputText("##TrainerPresetName", g_presetName, sizeof(g_presetName));
        ImGui::Spacing();
        if (TrainerAction(ctx, T("Save Preset"), "[SAVE]")) {
            if (ModRuntime::SaveTimeCyclePreset(g_presetName)) {
                snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                         "Saved TimeCycle preset '%s'", g_presetName);
            }
        }
        if (TrainerAction(ctx, T("Load Preset"), "[LOAD]")) {
            if (ModRuntime::LoadTimeCyclePreset(g_presetName)) {
                snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                         "Loaded TimeCycle preset '%s'", g_presetName);
            } else {
                snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                         "Preset '%s' not found", g_presetName);
            }
        }
        break;

    case TrainerPage::UISettings:
        TrainerCombo(ctx, T("UI Style"), &cfg.uiStyle, 2, GetUiStyleLabel);
        TrainerCombo(ctx, T("Menu Language"), &cfg.language, Loc::LANG_COUNT, Loc::GetLanguageNativeName);
        TrainerFloat(ctx, T("UI Scale"), &cfg.uiScale, 0.75f, 1.75f, 0.05f, "%.2fx");
        if (TrainerAction(ctx, T("Reset UI Scale"), "[1.0x]")) {
            cfg.uiScale = 1.0f;
        }
        TrainerCombo(ctx, T("Font Color Preset"), &cfg.fontColorPreset, kFontPresetCount, GetFontPresetLabel);
        if (TrainerColor(ctx, T("Custom Font Color"), cfg.customFontColor, false)) {
            cfg.fontColorPreset = 6;
        }
        if (TrainerAction(ctx, T("Save Settings (PrototypeModMenu.ini)"), "[INI]")) {
            ModRuntime::SaveConfig();
            snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                     "Saved configuration to PrototypeModMenu.ini");
        }
        if (TrainerAction(ctx, T("Reload Settings"), "[LOAD]")) {
            ModRuntime::LoadConfig();
            snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                     "Reloaded PrototypeModMenu.ini");
        }
        break;

    case TrainerPage::Performance: {
        TrainerToggle(ctx, T("High-FPS Mouse Fix (Anti-Lag / Stutter)"), &cfg.mouseInputFixEnabled);
        TrainerInt(ctx, T("Optional Smooth FPS Cap (0 = Off)"), &cfg.fpsLimit, 0, 300, 6, T("Off"));
        TrainerToggle(ctx, T("Enable In-Process HID / DirectInput Filter"), &cfg.fpsFixEnabled);
        TrainerToggle(ctx, T("Also Filter HID Vendor-Defined Devices"), &cfg.fpsFixAlsoVendor);
        char fpsBuf[32] = {};
        snprintf(fpsBuf, sizeof(fpsBuf), "%.1f", tel.currentFps);
        TrainerInfo(ctx, T("Current FPS"), fpsBuf);
        char filtBuf[48] = {};
        snprintf(filtBuf, sizeof(filtBuf), "DI: %ld | HID: %ld", tel.diFilteredCount, tel.hidFilteredCount);
        TrainerInfo(ctx, "HID / DI Filtered", filtBuf);
        break;
    }

    case TrainerPage::UpdatesCredits:
        if (TrainerAction(ctx, "Update Mod via Nexus mods", "[WEB]")) {
            ShellExecuteA(nullptr, "open", "https://www.nexusmods.com/profile/Itssensin/mods", nullptr, nullptr, SW_SHOWNORMAL);
        }
        if (TrainerAction(ctx, "Update via github", "[WEB]")) {
            ShellExecuteA(nullptr, "open", "https://github.com/akaSensin", nullptr, nullptr, SW_SHOWNORMAL);
        }
        if (TrainerAction(ctx, T("My Links (bio.site/Sensin.mod)"), "[WEB]")) {
            ShellExecuteA(nullptr, "open", "https://bio.site/Sensin.mod", nullptr, nullptr, SW_SHOWNORMAL);
        }
        if (TrainerAction(ctx, T("GitHub Repository (Open Source)"), "[GIT]")) {
            ShellExecuteA(nullptr, "open", "https://github.com/akaSensin/Prototype-1-All-in-1-Mod-menu", nullptr, nullptr, SW_SHOWNORMAL);
        }
        TrainerInfo(ctx, "Made by sensin");
        TrainerInfo(ctx, "Itssensin on Nexus Mods");
        break;
    }
}

void RenderTrainerSidebarUI() {
    const auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;
    float sc = cfg.uiScale;

    ImGuiIO& io = ImGui::GetIO();
    float winW = 390.0f * sc;
    float headerH = 74.0f * sc;
    float subBarH = 28.0f * sc;
    float footerH = 62.0f * sc;
    float rowH = 30.0f * sc;
    float maxListH = std::min(io.DisplaySize.y - headerH - subBarH - footerH - 56.0f, rowH * 13.0f);
    if (maxListH < rowH * 5.0f) maxListH = rowH * 5.0f;

    // Clamp window position inside viewport
    if (io.DisplaySize.x > 0 && io.DisplaySize.y > 0) {
        g_trainer.windowPos.x = std::clamp(g_trainer.windowPos.x, 8.0f, std::max(8.0f, io.DisplaySize.x - winW - 8.0f));
        g_trainer.windowPos.y = std::clamp(g_trainer.windowPos.y, 8.0f, std::max(8.0f, io.DisplaySize.y - 160.0f));
    }

    ImGui::SetNextWindowPos(g_trainer.windowPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(winW, 0.0f), ImGuiCond_Always);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 2.0f * sc);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.035f, 0.035f, 0.045f, 0.94f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.55f, 0.10f, 0.12f, 0.90f));

    ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar |
                             ImGuiWindowFlags_NoResize |
                             ImGuiWindowFlags_NoCollapse |
                             ImGuiWindowFlags_NoScrollbar |
                             ImGuiWindowFlags_NoScrollWithMouse |
                             ImGuiWindowFlags_NoNavInputs |
                             ImGuiWindowFlags_NoNavFocus |
                             ImGuiWindowFlags_AlwaysAutoResize;

    if (ImGui::Begin("##ProtoTrainerSidebar", nullptr, flags)) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        ImVec2 wp = ImGui::GetWindowPos();

        // --------------------------------------------------------------------
        // 1. PREMIUM PROTOTYPE RED & BLACK HEADER BANNER (draggable)
        // --------------------------------------------------------------------
        ImVec2 hdrMin = wp;
        ImVec2 hdrMax = ImVec2(wp.x + winW, wp.y + headerH);

        // Deep crimson-to-obsidian vertical gradient
        ImU32 colTopL = IM_COL32(145, 16, 22, 255);
        ImU32 colTopR = IM_COL32(82, 8, 12, 255);
        ImU32 colBotL = IM_COL32(22, 5, 7, 255);
        ImU32 colBotR = IM_COL32(10, 10, 13, 255);
        dl->AddRectFilledMultiColor(hdrMin, hdrMax, colTopL, colTopR, colBotR, colBotL);

        // Geometric diagonal crimson accent slashes on right side
        float slashBaseX = hdrMax.x - 95.0f * sc;
        dl->AddQuadFilled(
            ImVec2(slashBaseX, hdrMin.y),
            ImVec2(slashBaseX + 18.0f * sc, hdrMin.y),
            ImVec2(slashBaseX - 8.0f * sc, hdrMax.y),
            ImVec2(slashBaseX - 26.0f * sc, hdrMax.y),
            IM_COL32(220, 38, 38, 38));
        dl->AddQuadFilled(
            ImVec2(slashBaseX + 28.0f * sc, hdrMin.y),
            ImVec2(slashBaseX + 36.0f * sc, hdrMin.y),
            ImVec2(slashBaseX + 10.0f * sc, hdrMax.y),
            ImVec2(slashBaseX + 2.0f * sc, hdrMax.y),
            IM_COL32(220, 38, 38, 55));

        // Crisp crimson top rule & bottom divider
        dl->AddRectFilled(hdrMin, ImVec2(hdrMax.x, hdrMin.y + 3.0f * sc), IM_COL32(220, 38, 38, 255));
        dl->AddRectFilled(ImVec2(hdrMin.x, hdrMax.y - 2.0f * sc), hdrMax, IM_COL32(220, 38, 38, 255));

        // Header title ("PROTOTYPE")
        ImFont* titleFont = static_cast<ImFont*>(ModRuntime::GetTitleFontPtr());
        if (titleFont) ImGui::PushFont(titleFont);
        const char* mainTitle = "PROTOTYPE";
        ImVec2 titlePos(hdrMin.x + 14.0f * sc, hdrMin.y + 14.0f * sc);
        dl->AddText(ImVec2(titlePos.x + 1.5f, titlePos.y + 1.5f), IM_COL32(0, 0, 0, 220), mainTitle);
        dl->AddText(titlePos, IM_COL32(250, 250, 252, 255), mainTitle);
        if (titleFont) ImGui::PopFont();

        // Subtitle + FPS badge
        dl->AddText(ImVec2(hdrMin.x + 15.0f * sc, hdrMin.y + 46.0f * sc),
                    IM_COL32(235, 190, 190, 230),
                    "ALL-IN-ONE MOD MENU");
        char fpsBadge[32] = {};
        snprintf(fpsBadge, sizeof(fpsBadge), "%.0f FPS", tel.currentFps);
        ImVec2 fpsSz = ImGui::CalcTextSize(fpsBadge);
        dl->AddText(ImVec2(hdrMax.x - fpsSz.x - 14.0f * sc, hdrMin.y + 46.0f * sc),
                    IM_COL32(239, 68, 68, 255),
                    fpsBadge);

        // Header drag zone
        ImGui::SetCursorScreenPos(hdrMin);
        ImGui::InvisibleButton("##TrainerDrag", ImVec2(winW, headerH));
        if (ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
            if (!g_trainer.draggingHeader) {
                g_trainer.draggingHeader = true;
                g_trainer.dragOffset = ImVec2(io.MousePos.x - g_trainer.windowPos.x,
                                              io.MousePos.y - g_trainer.windowPos.y);
            }
            g_trainer.windowPos.x = io.MousePos.x - g_trainer.dragOffset.x;
            g_trainer.windowPos.y = io.MousePos.y - g_trainer.dragOffset.y;
        } else {
            g_trainer.draggingHeader = false;
        }

        // --------------------------------------------------------------------
        // 2. SUBHEADER / BREADCRUMB BAR
        // --------------------------------------------------------------------
        ImVec2 subMin(wp.x, wp.y + headerH);
        ImVec2 subMax(wp.x + winW, wp.y + headerH + subBarH);
        dl->AddRectFilled(subMin, subMax, IM_COL32(14, 14, 18, 250));
        dl->AddLine(ImVec2(subMin.x, subMax.y - 1.0f), ImVec2(subMax.x, subMax.y - 1.0f),
                    IM_COL32(45, 45, 52, 255), 1.0f);

        TrainerPage curPage = g_trainer.CurrentPage();
        const char* pageTitle = GetTrainerPageTitle(curPage);
        float subTextY = subMin.y + (subBarH - ImGui::GetTextLineHeight()) * 0.5f;
        if (g_trainer.stack.size() > 1) {
            char crumb[160] = {};
            snprintf(crumb, sizeof(crumb), "< %s", pageTitle);
            dl->AddText(ImVec2(subMin.x + 12.0f * sc, subTextY), IM_COL32(239, 68, 68, 255), crumb);
        } else {
            dl->AddText(ImVec2(subMin.x + 12.0f * sc, subTextY), IM_COL32(239, 68, 68, 255), pageTitle);
        }

        // Clickable back area on breadcrumb when inside submenu
        ImGui::SetCursorScreenPos(subMin);
        if (ImGui::InvisibleButton("##BreadcrumbBack", ImVec2(winW, subBarH))) {
            if (g_trainer.stack.size() > 1) {
                g_trainer.Pop();
                curPage = g_trainer.CurrentPage();
            }
        }

        // --------------------------------------------------------------------
        // 3. KEYBOARD / MOUSE NAVIGATION INPUT
        // --------------------------------------------------------------------
        TrainerRenderCtx ctx;
        ctx.scale = sc;
        ctx.rowWidth = winW;
        ctx.rowHeight = rowH;
        ctx.colText = ImGui::ColorConvertFloat4ToU32(GetActiveFontColor());

        if (!io.WantTextInput && !cfg.bindingPhotoHotkey) {
            ctx.navUp    = ImGui::IsKeyPressed(ImGuiKey_UpArrow, true)    || ImGui::IsKeyPressed(ImGuiKey_Keypad8, true);
            ctx.navDown  = ImGui::IsKeyPressed(ImGuiKey_DownArrow, true)  || ImGui::IsKeyPressed(ImGuiKey_Keypad2, true);
            ctx.navLeft  = ImGui::IsKeyPressed(ImGuiKey_LeftArrow, true)  || ImGui::IsKeyPressed(ImGuiKey_Keypad4, true);
            ctx.navRight = ImGui::IsKeyPressed(ImGuiKey_RightArrow, true) || ImGui::IsKeyPressed(ImGuiKey_Keypad6, true);
            ctx.navEnter = ImGui::IsKeyPressed(ImGuiKey_Enter, false)     || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter, false) ||
                           ImGui::IsKeyPressed(ImGuiKey_Keypad5, false);
            ctx.navFast  = io.KeyShift;

            bool navBack = ImGui::IsKeyPressed(ImGuiKey_Backspace, false) ||
                           ImGui::IsKeyPressed(ImGuiKey_Keypad0, false)   ||
                           (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseClicked(ImGuiMouseButton_Right));
            if (navBack) {
                g_trainer.Pop();
                curPage = g_trainer.CurrentPage();
            }
        }

        // --------------------------------------------------------------------
        // 4. SCROLLABLE MENU ITEMS
        // --------------------------------------------------------------------
        static int s_lastPageCount = 9;
        if (ctx.navUp && s_lastPageCount > 0) {
            g_trainer.SelectedIdx() = (g_trainer.SelectedIdx() - 1 + s_lastPageCount) % s_lastPageCount;
        }
        if (ctx.navDown && s_lastPageCount > 0) {
            g_trainer.SelectedIdx() = (g_trainer.SelectedIdx() + 1) % s_lastPageCount;
        }

        float desiredListH = std::min(maxListH, std::max(rowH * 3.0f, rowH * static_cast<float>(s_lastPageCount) + (g_trainer.expandedColorRow >= 0 ? 34.0f * sc : 0.0f)));
        ImGui::SetCursorScreenPos(ImVec2(wp.x, wp.y + headerH + subBarH));
        ImGui::BeginChild("##TrainerList", ImVec2(winW, desiredListH), false,
                          ImGuiWindowFlags_NoNavInputs | ImGuiWindowFlags_NoNavFocus);
        DrawTrainerPageItems(ctx, curPage);
        ImGui::EndChild();

        s_lastPageCount = std::max(1, ctx.itemIndex);
        if (g_trainer.SelectedIdx() >= s_lastPageCount) {
            g_trainer.SelectedIdx() = s_lastPageCount - 1;
        }

        // Draw item counter on the right of the subheader bar now that we know total count
        char countBuf[24] = {};
        snprintf(countBuf, sizeof(countBuf), "%d / %d", g_trainer.SelectedIdx() + 1, s_lastPageCount);
        ImVec2 cntSz = ImGui::CalcTextSize(countBuf);
        dl->AddText(ImVec2(subMax.x - cntSz.x - 12.0f * sc, subTextY), IM_COL32(180, 180, 190, 235), countBuf);

        // --------------------------------------------------------------------
        // 5. FOOTER BAR (Controls + Permanent Attribution Credit)
        // --------------------------------------------------------------------
        ImVec2 ftrMin(wp.x, wp.y + headerH + subBarH + desiredListH);
        ImVec2 ftrMax(wp.x + winW, ftrMin.y + footerH);
        ImGui::SetCursorScreenPos(ftrMin);
        ImGui::Dummy(ImVec2(winW, footerH));

        dl->AddRectFilled(ftrMin, ftrMax, IM_COL32(11, 11, 15, 250));
        dl->AddLine(ftrMin, ImVec2(ftrMax.x, ftrMin.y), IM_COL32(180, 28, 32, 220), 1.5f);

        float ftrLine1Y = ftrMin.y + 5.0f * sc;
        float ftrLine2Y = ftrMin.y + 23.0f * sc;
        float ftrLine3Y = ftrMin.y + 41.0f * sc;
        ImVec4 ftrClip(ftrMin.x + 10.0f * sc, ftrMin.y, ftrMax.x - 10.0f * sc, ftrMax.y);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.86f,
                    ImVec2(ftrMin.x + 10.0f * sc, ftrLine1Y),
                    IM_COL32(150, 150, 160, 255),
                    T("Arrows/Num: Nav  |  Enter: Select  |  Back/RMB: Return"),
                    nullptr, 0.0f, &ftrClip);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.90f,
                    ImVec2(ftrMin.x + 10.0f * sc, ftrLine2Y),
                    IM_COL32(235, 235, 240, 255),
                    "Made by sensin",
                    nullptr, 0.0f, &ftrClip);
        dl->AddText(ImGui::GetFont(), ImGui::GetFontSize() * 0.86f,
                    ImVec2(ftrMin.x + 10.0f * sc, ftrLine3Y),
                    IM_COL32(220, 38, 38, 255),
                    "Itssensin on Nexus Mods",
                    nullptr, 0.0f, &ftrClip);
    }
    ImGui::End();

    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(4);
}

} // namespace

namespace ModRuntime {

void RenderImGuiOverlay() {
    g_config.uiScale = std::clamp(g_config.uiScale, 0.75f, 1.75f);
    ImGui::GetIO().FontGlobalScale = g_config.uiScale;

    ImGui::PushStyleColor(ImGuiCol_Text, GetActiveFontColor());
    if (g_config.uiStyle == 0) {
        RenderTrainerSidebarUI();
    } else {
        RenderClassicWindowUI();
    }
    ImGui::PopStyleColor();
}

} // namespace ModRuntime
