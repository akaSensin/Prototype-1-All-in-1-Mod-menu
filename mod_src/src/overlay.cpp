#include "mod_state.h"
#include "arabic_ui.h"

#include <imgui.h>
#include <shellapi.h>
#include <cstdio>
#include <cstring>

using ArabicUI::Tr;

namespace {

char g_presetName[64] = "custom_preset";

void DrawSectionHeader(const char* title) {
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(0.95f, 0.95f, 0.97f, 1.0f), "%s", title);
    ImGui::Separator();
}

void DrawPlayerWeaponsTab() {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;

    DrawSectionHeader(Tr("Survivability & Powers", u8"الصمود والقوى الخارقة"));
    ImGui::Checkbox(Tr("God Mode (Invulnerable + HUD Refill)", u8"وضع الخلود (لا تموت + ملء الشريط)"), &cfg.godMode);
    ImGui::Checkbox(Tr("Infinite Critical Mass (Free Devastators)", u8"طاقة قصوى لا نهائية (Devastators مجانا)"), &cfg.unlimitedCriticalMass);
    ImGui::Checkbox(Tr("Instant Charged Attacks (No Hold Delay)", u8"شحن فوري للهجمات القوية (بدون تأخير ضغط)"), &cfg.instantPowerCharge);

    DrawSectionHeader(Tr("Movement & Combat Power", u8"قوة الحركة والضرب"));
    ImGui::SliderFloat(Tr("Jump Height Multiplier", u8"مضاعف ارتفاع القفز"), &cfg.jumpHeightMult, 1.0f, 100.0f, "%.1fx");
    ImGui::SameLine();
    if (ImGui::Button(Tr("Reset##Jump", u8"تصفير##Jump"))) {
        cfg.jumpHeightMult = 1.0f;
    }
    ImGui::SliderFloat(Tr("Punch / Attack Power", u8"قوة الضرب والهجوم"), &cfg.punchPowerMult, 1.0f, 500.0f, "%.1fx");
    ImGui::SameLine();
    if (ImGui::Button(Tr("Reset##Punch", u8"تصفير##Punch"))) {
        cfg.punchPowerMult = 1.0f;
    }

    DrawSectionHeader(Tr("World & AI Controls", u8"التحكم في العالم والذكاء الاصطناعي"));
    ImGui::Checkbox(Tr("No Police / Military (Never Pursue)", u8"منع الشرطة والجيش (محدش يطاردك)"), &cfg.noPolice);
    ImGui::Checkbox(Tr("No Vehicles (Disable Traffic Spawns)", u8"إزالة المركبات (منع مرور العربيات)"), &cfg.noVehicles);
    ImGui::Checkbox(Tr("No NPCs (Disable Crowd / Pedestrians)", u8"إزالة الشخصيات (منع المشاة والناس)"), &cfg.noNpcs);

    DrawSectionHeader(Tr("Remote Vehicle Control (Cars & Tanks)", u8"التحكم عن بعد في العربيات والدبابات"));
    ImGui::TextDisabled("%s", Tr(
        "Stand near any car or tank and press F7 to drive it remotely (WASD drive, Shift boost, Space brake).",
        u8"اقف جنب أي عربية أو دبابة واضغط F7 عشان تسوقها عن بعد (WASD للقيادة، Shift سرعة، Space فرامل)."));
    if (ImGui::Button(cfg.remoteVehicleActive
            ? Tr("Release Vehicle [F7]", u8"سيب المركبة [F7]")
            : Tr("Control Nearest Car / Tank [F7]", u8"تحكم في أقرب عربية / دبابة [F7]"),
        ImVec2(280.0f, 0.0f))) {
        cfg.remoteVehicleToggleReq = true;
    }
    ImGui::Checkbox(Tr("Follow Controlled Vehicle Camera", u8"الكاميرا تتابع المركبة"), &cfg.remoteVehicleCamFollow);
    ImGui::SliderFloat(Tr("Max Drive Speed (m/s)", u8"أقصى سرعة قيادة (م/ث)"), &cfg.remoteVehicleMaxSpeed, 10.0f, 80.0f, "%.1f");
    ImGui::SliderFloat(Tr("Steering Turn Rate", u8"سرعة الدوران"), &cfg.remoteVehicleTurnRate, 0.8f, 5.0f, "%.2f");

    DrawSectionHeader(Tr("Weapons & Ammo", u8"الأسلحة والذخيرة"));
    ImGui::Checkbox(Tr("Unlimited Ammo (Picked-Up Weapons & Vehicles)", u8"ذخيرة لا نهائية (تشتغل مع الأسلحة الملتقطة)"), &cfg.unlimitedAmmo);

    DrawSectionHeader(Tr("Live Player Status", u8"حالة اللاعب"));
    if (tel.playerFound) {
        ImGui::Text("%s: %.1f / %.1f", Tr("Player Health", u8"صحة اللاعب"), tel.playerHealth, tel.playerMaxHealth);
    } else {
        ImGui::TextDisabled("%s", Tr("Player Health: Waiting for active gameplay...", u8"صحة اللاعب: في انتظار بدء اللعب..."));
    }
}

void DrawCameraFovTab() {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;

    DrawSectionHeader(Tr("Field of View (FOV)", u8"مجال الرؤية (FOV)"));
    ImGui::Checkbox(Tr("Override Chase Camera FOV", u8"تعديل مجال الرؤية (FOV)"), &cfg.overrideFov);
    ImGui::BeginDisabled(!cfg.overrideFov);
    ImGui::SliderFloat(Tr("FOV (Degrees)", u8"زاوية الرؤية"), &cfg.fovDegrees, 40.0f, 120.0f, "%.1f deg");
    ImGui::EndDisabled();
    if (tel.cameraFound) {
        ImGui::Text("%s: %.1f deg", Tr("Current Engine FOV", u8"زاوية المحرك الحالية"), tel.currentGameFovDeg);
    }

    char photoKeyName[32] = {};
    ModRuntime::FormatVirtualKeyName(cfg.photoModeHotkey, photoKeyName, sizeof(photoKeyName));

    DrawSectionHeader(Tr("Photo Mode (Freeze World + Free Camera)", u8"وضع التصوير (تجميد العالم + كاميرا حرة)"));
    char photoCheckLabel[128] = {};
    snprintf(photoCheckLabel, sizeof(photoCheckLabel), "%s [%s]###EnablePhotoMode",
             Tr("Enable Photo Mode (Freeze World)", u8"تفعيل وضع التصوير (تجميد العالم)"), photoKeyName);
    ImGui::Checkbox(photoCheckLabel, &cfg.photoMode);

    char bindBtnLabel[128] = {};
    if (cfg.bindingPhotoHotkey) {
        snprintf(bindBtnLabel, sizeof(bindBtnLabel), "%s###BindPhotoKey",
                 Tr("Press any key (ESC to cancel)...", u8"اضغط أي زر (ESC للإلغاء)..."));
    } else {
        snprintf(bindBtnLabel, sizeof(bindBtnLabel), "%s: %s  (%s)###BindPhotoKey",
                 Tr("Photo Mode Key", u8"زر وضع التصوير"),
                 photoKeyName,
                 Tr("Click to Rebind", u8"اضغط للتغيير"));
    }
    if (ImGui::Button(bindBtnLabel, ImVec2(320.0f, 24.0f))) {
        cfg.bindingPhotoHotkey = !cfg.bindingPhotoHotkey;
    }
    ImGui::SameLine();
    if (ImGui::Button(Tr("Reset F9", u8"إرجاع F9"), ImVec2(110.0f, 24.0f))) {
        cfg.bindingPhotoHotkey = false;
        cfg.photoModeHotkey = VK_F9;
        ModRuntime::SaveConfig();
        snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                 "Photo Mode hotkey reset to [F9] (saved)");
    }

    ImGui::Checkbox(Tr("Hide Game HUD in Photo Mode", u8"إخفاء واجهة اللعبة في وضع التصوير"), &cfg.photoHideGameHud);
    ImGui::BeginDisabled(!cfg.photoMode);
    ImGui::SliderFloat(Tr("Camera Fly Speed", u8"سرعة حركة الكاميرا"), &cfg.photoMoveSpeed, 1.0f, 60.0f, "%.1f m/s");
    if (ImGui::Button(Tr("Capture Clean PNG Screenshot (F8)", u8"التقاط صورة PNG نقية (F8)"), ImVec2(-1.0f, 26.0f))) {
        cfg.captureScreenshotRequest = true;
    }
    if (ImGui::Button(Tr("Hide Menu for Screenshot (Press INSERT to Reopen)", u8"إخفاء القائمة للتصوير (اضغط INSERT للعودة)"), ImVec2(-1.0f, 24.0f))) {
        cfg.menuOpen = false;
    }
    ImGui::EndDisabled();
    ImGui::TextDisabled("%s", Tr("Controls: W/A/S/D move, E/Q up/down, Right-Mouse Drag or Arrows look, F8 save .png to Screenshots\\.",
                                   u8"التحكم: W/A/S/D حركة، E/Q فوق وتحت، كليك يمين أو الأسهم للنظر، F8 لحفظ صورة PNG في مجلد Screenshots."));

    DrawSectionHeader(Tr("FPS Camera (First-Person Mode)", u8"كاميرا المنظور الأول (FPS)"));
    ImGui::Checkbox(Tr("FPS Camera (First-Person Mode)", u8"تفعيل المنظور الأول (FPS)"), &cfg.fpsCamera);
    ImGui::Checkbox(Tr("Hide Player Body in FPS Mode", u8"إخفاء جسم اللاعب في المنظور الأول"), &cfg.fpsHidePlayerBody);
    ImGui::BeginDisabled(!cfg.fpsCamera || cfg.photoMode);
    ImGui::SliderFloat(Tr("FPS Eye Height", u8"ارتفاع العين"), &cfg.fpsEyeHeight, 0.0f, 2.5f, "%.2f m");
    ImGui::SliderFloat(Tr("FPS Forward Offset", u8"الإزاحة للأمام"), &cfg.fpsForwardOffset, 0.0f, 0.9f, "%.2f m");
    if (ImGui::Button(Tr("Apply Recommended First-Person Preset (85 deg FOV)", u8"تطبيق إعداد المنظور الأول الموصى به (85 FOV)"), ImVec2(-1.0f, 24.0f))) {
        cfg.fpsCamera = true;
        cfg.fpsHidePlayerBody = true;
        cfg.overrideFov = true;
        cfg.fovDegrees = 85.0f;
        cfg.fpsEyeHeight = 1.66f;
        cfg.fpsForwardOffset = 0.16f;
    }
    ImGui::EndDisabled();

    DrawSectionHeader(Tr("Camera Angle & Framing (3rd-Person)", u8"زوايا الكاميرا (المنظور الثالث)"));
    ImGui::Checkbox(Tr("Override Camera Angle & Distance", u8"تعديل زاوية وبعد الكاميرا"), &cfg.overrideCameraAngle);
    ImGui::BeginDisabled(!cfg.overrideCameraAngle || cfg.fpsCamera || cfg.photoMode);
    ImGui::SliderFloat(Tr("Pitch Angle Offset", u8"زاوية الميل الرأسي"), &cfg.camPitchOffsetDeg, -60.0f, 60.0f, "%.1f deg");
    ImGui::SliderFloat(Tr("Yaw Angle Offset", u8"زاوية الدوران الأفقي"), &cfg.camYawOffsetDeg, -180.0f, 180.0f, "%.1f deg");
    ImGui::SliderFloat(Tr("Camera Distance", u8"بعد الكاميرا"), &cfg.camDistance, 1.0f, 20.0f, "%.2f m");
    ImGui::SliderFloat(Tr("Max Camera Height", u8"أقصى ارتفاع للكاميرا"), &cfg.camHeightOffset, 0.2f, 10.0f, "%.2f m");
    ImGui::SliderFloat3(Tr("Avatar Offset (X / Y / Z)", u8"إزاحة الشخصية (X / Y / Z)"), cfg.camAvatarOffset, -3.0f, 3.0f, "%.2f");
    ImGui::EndDisabled();

    ImGui::Spacing();
    if (ImGui::Button(Tr("Reset Camera & FOV Defaults", u8"إعادة ضبط الكاميرا ومجال الرؤية"), ImVec2(-1.0f, 26.0f))) {
        ModRuntime::ResetCameraOverrides();
    }
}

void DrawTimeWeatherTab() {
    auto& cfg = ModRuntime::g_config;
    const auto& tel = ModRuntime::g_telemetry;

    DrawSectionHeader(Tr("Time of Day", u8"الوقت في اليوم"));
    ImGui::Checkbox(Tr("Override Time of Day", u8"تغيير وقت اليوم"), &cfg.overrideTimeOfDay);
    ImGui::BeginDisabled(!cfg.overrideTimeOfDay);
    ImGui::SliderFloat(Tr("Hour of Day", u8"الساعة"), &cfg.timeOfDayHours, 0.0f, 24.0f, "%.2f h");
    ImGui::EndDisabled();

    ImGui::Checkbox(Tr("Freeze Time", u8"تجميد الوقت"), &cfg.freezeTime);
    ImGui::BeginDisabled(cfg.freezeTime);
    ImGui::SliderFloat(Tr("Time Speed Multiplier", u8"سرعة مرور الوقت"), &cfg.timeSpeed, 0.0f, 20.0f, "%.2fx");
    ImGui::EndDisabled();

    ImGui::Spacing();
    if (ImGui::Button(Tr("Dawn (06:00)", u8"الفجر (06:00)")))   { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 6.0f; }
    ImGui::SameLine();
    if (ImGui::Button(Tr("Noon (12:00)", u8"الضهر (12:00)")))   { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 12.0f; }
    ImGui::SameLine();
    if (ImGui::Button(Tr("Sunset (18:30)", u8"الغروب (18:30)"))) { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 18.5f; }
    ImGui::SameLine();
    if (ImGui::Button(Tr("Night (23:00)", u8"الليل (23:00)")))  { cfg.overrideTimeOfDay = true; cfg.timeOfDayHours = 23.0f; }

    DrawSectionHeader(Tr("Time Manager Status", u8"حالة إدارة الوقت"));
    if (tel.timeManagerFound) {
        ImGui::Text("%s: %.2f h  |  %.2fx  |  Lights: %d",
                    Tr("Engine Clock", u8"ساعة المحرك"),
                    tel.currentGameTime, tel.currentGameTimeSpeed, tel.lightCount);
    } else {
        ImGui::TextDisabled("%s", Tr("TimeOfDayManager not active yet.", u8"مدير الوقت مش شغال لسه."));
    }
}

void DrawTimeCycleTab() {
    auto& tc = ModRuntime::g_config.timeCycle;

    ImGui::Checkbox(Tr("Enable Live TimeCycle Editor", u8"تفعيل محرر الإضاءة والطقس (TimeCycle)"), &tc.enabled);
    ImGui::SameLine();
    if (ImGui::Button(Tr("Capture Current Game Values", u8"سحب القيم الحالية من اللعبة"))) {
        ModRuntime::CaptureCurrentTimeCycleFromGame();
    }

    ImGui::Separator();
    ImGui::BeginDisabled(!tc.enabled);

    if (ImGui::CollapsingHeader(Tr("Sun, Sky & Reflections", u8"الشمس والسماء والانعكاسات"), ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox(Tr("Override Sky & Sun", u8"تعديل السماء والشمس"), &tc.overrideSky);
        ImGui::ColorEdit4(Tr("Sun Disc Colour", u8"لون قرص الشمس"), tc.sunColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(Tr("Sky Colour", u8"لون السماء"), tc.skyColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(Tr("Horizon Colour", u8"لون الأفق"), tc.horizonColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(Tr("Decay Colour", u8"لون التلاشي"), tc.decayColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(Tr("Sun Size", u8"حجم الشمس"), &tc.sunSize, 0.0f, 1.0f, "%.3f");
        ImGui::SliderFloat(Tr("Sun Strength", u8"شدة الشمس"), &tc.sunStrength, 0.0f, 8.0f, "%.2f");
        ImGui::SliderFloat(Tr("Sun Glow Size", u8"حجم وهج الشمس"), &tc.glowSize, 0.0f, 2.0f, "%.3f");
        ImGui::SliderFloat(Tr("Sun Glow Strength", u8"شدة وهج الشمس"), &tc.glowStrength, 0.0f, 8.0f, "%.2f");
        ImGui::SliderFloat(Tr("Horizon Size", u8"حجم الأفق"), &tc.horizonSize, 0.0f, 2.0f, "%.3f");
        ImGui::SliderFloat(Tr("Star Strength", u8"شدة النجوم"), &tc.starStrength, 0.0f, 5.0f, "%.2f");

        ImGui::Separator();
        ImGui::Checkbox(Tr("Override Directional Light & Reflections", u8"تعديل الإضاءة الرئيسية والانعكاسات"), &tc.overrideLightData);
        ImGui::ColorEdit4(Tr("Key Sun Light Colour", u8"لون ضوء الشمس الرئيسي"), tc.lightColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat3(Tr("Sun Direction (Euler)", u8"اتجاه الشمس"), tc.sunEuler, -3.14159f, 3.14159f, "%.2f");
        ImGui::SliderFloat(Tr("Reflection / Specular Intensity", u8"شدة الانعكاسات واللمعان"), &tc.specIntensity, 0.0f, 5.0f, "%.2f");
        ImGui::SliderFloat(Tr("Prop Light Intensity", u8"شدة إضاءة الأجسام"), &tc.propIntensity, 0.0f, 5.0f, "%.2f");
        ImGui::SliderFloat(Tr("Shadow Intensity", u8"شدة الظلال"), &tc.shadowIntensity, 0.0f, 3.0f, "%.2f");
    }

    if (ImGui::CollapsingHeader(Tr("Atmosphere, Fog & Ambient Hemisphere", u8"الضباب والإضاءة المحيطة"))) {
        ImGui::ColorEdit4(Tr("Fog Colour", u8"لون الضباب"), tc.fogColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(Tr("Fog Density", u8"كثافة الضباب"), &tc.fogDensity, 0.0f, 0.05f, "%.5f");
        ImGui::SliderFloat(Tr("Fog Max Density", u8"أقصى كثافة للضباب"), &tc.fogMaxDensity, 0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(Tr("Fog Half Height", u8"ارتفاع الضباب"), &tc.fogHalfHeight, 1.0f, 2000.0f, "%.1f");
        ImGui::SliderFloat(Tr("Scatter Density", u8"كثافة التشتت"), &tc.scatterDensity, 0.0f, 4.0f, "%.2f");
        ImGui::SliderFloat(Tr("Scatter Distance", u8"مسافة التشتت"), &tc.scatterDistance, 10.0f, 5000.0f, "%.1f");

        ImGui::Separator();
        ImGui::Checkbox(Tr("Override Global Ambient Rig", u8"تعديل الإضاءة المحيطة العامة"), &tc.overrideGlobalLight);
        ImGui::ColorEdit4(Tr("Hemisphere Upper (Sky Ambient)", u8"إضاءة السماء العلوية"), tc.hemiLightUpper, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(Tr("Hemisphere Lower (Ground Bounce)", u8"انعكاس الأرض السفلي"), tc.hemiLightLower, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(Tr("Clear Colour", u8"لون الخلفية"), tc.clearColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(Tr("Midground Colour", u8"لون المنتصف"), tc.midgroundColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(Tr("Desaturation Start Dist", u8"مسافة بدء بهتان الألوان"), &tc.desatStartDist, 0.0f, 2000.0f, "%.1f");
        ImGui::SliderFloat(Tr("Desaturation Range", u8"مدى بهتان الألوان"), &tc.desatRange, 1.0f, 3000.0f, "%.1f");
        ImGui::SliderFloat(Tr("Desaturation Min", u8"أقل بهتان"), &tc.desatMin, 0.0f, 1.0f, "%.2f");
    }

    if (ImGui::CollapsingHeader(Tr("Clouds", u8"السحب"))) {
        ImGui::Checkbox(Tr("Override Cloud Colours", u8"تعديل ألوان السحب"), &tc.overrideClouds);
        ImGui::ColorEdit4(Tr("Cloud Low Colour", u8"لون السحب السفلي"), tc.cloudLowColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(Tr("Cloud High Colour", u8"لون السحب العلوي"), tc.cloudHighColour, ImGuiColorEditFlags_Float);
        ImGui::ColorEdit4(Tr("Cloud Sun Tint", u8"لون شمس السحب"), tc.cloudSunColour, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(Tr("Cloud Low Opacity", u8"شفافية السحب السفلي"), &tc.cloudLowOpacity, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(Tr("Cloud High Opacity", u8"شفافية السحب العلوي"), &tc.cloudHighOpacity, 0.0f, 2.0f, "%.2f");
    }

    if (ImGui::CollapsingHeader(Tr("Post-Processing (Bloom, Tonemap, Color Grade & Grain)", u8"المؤثرات البصرية والألوان"))) {
        ImGui::Checkbox(Tr("Override Post-FX Rig", u8"تعديل المؤثرات البصرية"), &tc.overridePostFX);
        ImGui::SliderFloat(Tr("Bloom Strength", u8"شدة التوهج (Bloom)"), &tc.bloomStrength, 0.0f, 4.0f, "%.2f");
        ImGui::SliderFloat(Tr("Backbuffer Strength", u8"شدة الخلفية"), &tc.backbufferStrength, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(Tr("Bloom Cutoff", u8"حد التوهج"), &tc.bloomCutoff, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(Tr("Bloom Power", u8"قوة التوهج"), &tc.bloomPower, 0.0f, 4.0f, "%.2f");
        ImGui::SliderFloat(Tr("Bloom Brightness", u8"سطوع التوهج"), &tc.bloomBrightness, -1.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(Tr("Bloom Contrast", u8"تباين التوهج"), &tc.bloomContrast, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(Tr("Bloom Saturation", u8"تشبع التوهج"), &tc.bloomSaturation, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(Tr("Bloom Hue", u8"درجة لون التوهج"), &tc.bloomHue, -1.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(Tr("Bloom Midpoint", u8"نقطة منتصف التوهج"), &tc.bloomMidpoint, 0.0f, 1.0f, "%.2f");
        ImGui::ColorEdit4(Tr("Bloom Tint", u8"صبغة التوهج"), tc.bloomTint, ImGuiColorEditFlags_Float);
        ImGui::Separator();
        ImGui::SliderFloat(Tr("Tonemap Exposure", u8"التعرض (Exposure)"), &tc.tonemapExposure, 0.05f, 5.0f, "%.2f");
        ImGui::SliderFloat(Tr("Tonemap Avg Luminance", u8"متوسط الإضاءة"), &tc.tonemapAvgLum, 0.01f, 2.0f, "%.2f");
        ImGui::SliderFloat(Tr("Tonemap Adapt Rate", u8"سرعة تكيف العين"), &tc.tonemapAdaptRate, 0.05f, 10.0f, "%.2f");
        ImGui::SliderFloat(Tr("Tonemap Min", u8"أقل سطوع"), &tc.tonemapMin, 0.0f, 2.0f, "%.2f");
        ImGui::SliderFloat(Tr("Tonemap Max", u8"أقصى سطوع"), &tc.tonemapMax, 0.5f, 10.0f, "%.2f");
        ImGui::Separator();
        ImGui::SliderFloat(Tr("Screen Brightness", u8"سطوع الشاشة"), &tc.cmBrightness, -1.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(Tr("Screen Contrast", u8"تباين الشاشة"), &tc.cmContrast, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(Tr("Screen Midpoint", u8"منتصف الألوان"), &tc.cmMidpoint, 0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(Tr("Screen Saturation", u8"تشبع الألوان"), &tc.cmSaturation, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat(Tr("Screen Hue Shift", u8"تدوير الألوان"), &tc.cmHue, -1.0f, 1.0f, "%.2f");
        ImGui::ColorEdit4(Tr("Screen Colour Tint", u8"صبغة الشاشة"), tc.cmTint, ImGuiColorEditFlags_Float);
        ImGui::SliderFloat(Tr("Film Grain Intensity", u8"شدة تحبب الفيلم"), &tc.grainIntensity, 0.0f, 0.5f, "%.3f");
    }

    ImGui::EndDisabled();

    DrawSectionHeader(Tr("TimeCycle Presets", u8"حفظ واسترجاع الإعدادات"));
    ImGui::InputText(Tr("Preset Name", u8"اسم الإعداد"), g_presetName, sizeof(g_presetName));
    if (ImGui::Button(Tr("Save Preset", u8"حفظ الإعداد"), ImVec2(140.0f, 0.0f))) {
        if (ModRuntime::SaveTimeCyclePreset(g_presetName)) {
            snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                     "Saved TimeCycle preset '%s'", g_presetName);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button(Tr("Load Preset", u8"تحميل الإعداد"), ImVec2(140.0f, 0.0f))) {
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

    DrawSectionHeader(Tr("Language (English / Arabic)", u8"اللغة / Language"));
    const char* langs[2] = { "English", Tr("Arabic (Egypt)", u8"العربية (مصر)") };
    ImGui::Combo(Tr("Menu Language", u8"لغة القائمة"), &cfg.language, langs, 2);

    DrawSectionHeader(Tr("Windows 8 / 10 / 11 Low-FPS HID Fix", u8"إصلاح هبوط الفريمات على ويندوز"));
    ImGui::Checkbox(Tr("Enable In-Process HID / DirectInput Filter", u8"تفعيل فلتر HID / DirectInput التلقائي"), &cfg.fpsFixEnabled);
    ImGui::Checkbox(Tr("Also Filter HID Vendor-Defined Devices", u8"فلترة أجهزة HID الإضافية كمان"), &cfg.fpsFixAlsoVendor);
    ImGui::Text("%s: %.1f", Tr("Current FPS", u8"الفريمات الحالية"), tel.currentFps);
    ImGui::Text("DI Filtered: %ld  |  HID Filtered: %ld", tel.diFilteredCount, tel.hidFilteredCount);

    DrawSectionHeader(Tr("Configuration", u8"حفظ الإعدادات"));
    if (ImGui::Button(Tr("Save Settings (PrototypeModMenu.ini)", u8"حفظ الإعدادات في الملف"), ImVec2(260.0f, 26.0f))) {
        ModRuntime::SaveConfig();
        snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                 "Saved configuration to PrototypeModMenu.ini");
    }
    ImGui::SameLine();
    if (ImGui::Button(Tr("Reload Settings", u8"إعادة التحميل"), ImVec2(150.0f, 26.0f))) {
        ModRuntime::LoadConfig();
        snprintf(ModRuntime::g_telemetry.statusMessage, sizeof(ModRuntime::g_telemetry.statusMessage),
                 "Reloaded PrototypeModMenu.ini");
    }

    DrawSectionHeader(Tr("Credits", u8"الحقوق"));
    ImGui::Text("Made by sensin or akasensin on GitHub");
    ImGui::TextDisabled("https://bio.site/Sensin.mod");
    if (ImGui::Button("Update Mod via Nexus mods", ImVec2(210.0f, 26.0f))) {
        ShellExecuteA(nullptr, "open", "https://www.nexusmods.com/profile/Itssensin/mods", nullptr, nullptr, SW_SHOWNORMAL);
    }
    ImGui::SameLine();
    if (ImGui::Button("Update via github", ImVec2(180.0f, 26.0f))) {
        ShellExecuteA(nullptr, "open", "https://github.com/akaSensin", nullptr, nullptr, SW_SHOWNORMAL);
    }
}

void DrawUpdateTab() {
    DrawSectionHeader(Tr("Updates & Official Links", u8"التحديثات والروابط الرسمية"));
    ImGui::TextWrapped("%s", Tr(
        "Check for the latest mod updates, report issues, or grab the open-source code using the links below.",
        u8"تابع أحدث تحديثات المود، أو بلغ عن مشكلة، أو شوف الكود مفتوح المصدر من الروابط دي."));
    ImGui::Spacing();

    if (ImGui::Button(Tr("Nexus Mods Profile (Mods Page)", u8"صفحتي على Nexus Mods"), ImVec2(280.0f, 30.0f))) {
        ShellExecuteA(nullptr, "open", "https://www.nexusmods.com/profile/Itssensin/mods", nullptr, nullptr, SW_SHOWNORMAL);
    }
    ImGui::Spacing();
    if (ImGui::Button(Tr("My Links (bio.site/Sensin.mod)", u8"كل روابطي (bio.site/Sensin.mod)"), ImVec2(280.0f, 30.0f))) {
        ShellExecuteA(nullptr, "open", "https://bio.site/Sensin.mod", nullptr, nullptr, SW_SHOWNORMAL);
    }
    ImGui::Spacing();
    if (ImGui::Button(Tr("GitHub Repository (Open Source)", u8"مستودع GitHub (مفتوح المصدر)"), ImVec2(280.0f, 30.0f))) {
        ShellExecuteA(nullptr, "open", "https://github.com/akaSensin/Prototype-1-All-in-1-Mod-menu", nullptr, nullptr, SW_SHOWNORMAL);
    }
}

} // namespace

namespace ModRuntime {

void RenderImGuiOverlay() {
    ImGui::SetNextWindowSize(ImVec2(700.0f, 560.0f), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos(ImVec2(40.0f, 40.0f), ImGuiCond_FirstUseEver);

    char photoKeyName[32] = {};
    ModRuntime::FormatVirtualKeyName(g_config.photoModeHotkey, photoKeyName, sizeof(photoKeyName));
    char titleBuf[160] = {};
    snprintf(titleBuf, sizeof(titleBuf),
             "PROTOTYPE MOD MENU  [INSERT]  |  [F8] Screenshot  |  [%s] Photo###ProtoModMenuWin",
             photoKeyName);
    if (!ImGui::Begin(titleBuf, &g_config.menuOpen, ImGuiWindowFlags_NoCollapse)) {
        ImGui::End();
        return;
    }

    ImGui::Text("FPS: %.1f  |  Engine: %s  |  Status: %s",
                g_telemetry.currentFps,
                g_telemetry.engineAttached ? "Hooked" : "Pending",
                g_telemetry.statusMessage);
    ImGui::TextColored(ImVec4(0.863f, 0.149f, 0.149f, 1.0f),
                       "Made by sensin or akasensin on GitHub  |  https://bio.site/Sensin.mod");
    ImGui::SameLine();
    ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 140.0f);
    if (ImGui::SmallButton(g_config.language == 1 ? "English" : Tr("Arabic (EG)", u8"عربي (مصر)"))) {
        g_config.language = (g_config.language == 0) ? 1 : 0;
    }
    ImGui::Separator();

    if (ImGui::BeginTabBar("ProtoTabs")) {
        if (ImGui::BeginTabItem(Tr("Player & World", u8"اللاعب والعالم"))) {
            ImGui::BeginChild("PlayerScroll", ImVec2(0, 0), false);
            DrawPlayerWeaponsTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(Tr("Camera & Photo", u8"الكاميرا والتصوير"))) {
            ImGui::BeginChild("CamScroll", ImVec2(0, 0), false);
            DrawCameraFovTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(Tr("Time & Weather", u8"الوقت والطقس"))) {
            ImGui::BeginChild("TimeScroll", ImVec2(0, 0), false);
            DrawTimeWeatherTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(Tr("TimeCycle Editor", u8"محرر الإضاءة"))) {
            ImGui::BeginChild("TcScroll", ImVec2(0, 0), false);
            DrawTimeCycleTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(Tr("Config & Language", u8"الإعدادات واللغة"))) {
            ImGui::BeginChild("PerfScroll", ImVec2(0, 0), false);
            DrawPerfConfigTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(Tr("Update", u8"التحديثات"))) {
            ImGui::BeginChild("UpdateScroll", ImVec2(0, 0), false);
            DrawUpdateTab();
            ImGui::EndChild();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
}

} // namespace ModRuntime
