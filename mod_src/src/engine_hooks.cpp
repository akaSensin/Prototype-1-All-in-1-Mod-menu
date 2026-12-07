#include "mod_state.h"
#include "game_offsets.h"
#include "log.h"

#include <MinHook.h>
#include <imgui.h>
#include <cmath>
#include <cstring>
#include <cstdio>

namespace {

uintptr_t g_engineBase = 0;

// Captured live pointers
void* g_cameraMgr    = nullptr;
void* g_onFootCam    = nullptr;
void* g_playerHealth = nullptr;
void* g_hudCtrl      = nullptr;
bool  g_hooksReady   = false;
bool  g_prevInfAmmo  = false;
bool  g_prevGodMode  = false;
bool  g_prevCritMass = false;
void* g_critMassHealthFor = nullptr;
float g_prevPlayerHp = 0.0f;
bool  g_prevPhotoMode = false;
bool  g_prevFpsHidden = false;
bool  g_prevHudHidden = false;
bool  g_prevNoPolice  = false;
bool  g_prevNoVeh     = false;
bool  g_prevNoNpc     = false;
int   g_policeTick    = 0;
bool  g_scaleNextCamJump = false;

// FPS camera vertical stabilization
void* g_fpsSmoothFor = nullptr;
float g_fpsSmoothY   = 0.0f;

// Photo Mode state
float g_photoPos[3]     = { 0.0f, 0.0f, 0.0f };
float g_photoAngles[3]  = { 0.0f, 0.0f, 0.0f };
ULONGLONG g_photoLastMs = 0;
POINT g_photoLastMouse  = { 0, 0 };
bool  g_photoDragging   = false;

// Remote Vehicle Control state
uint16_t  g_remoteVehSlot           = 0xFFFF;
uint16_t  g_remoteVehGen            = 0;
float     g_remoteYaw               = 0.0f;
float     g_remoteSpeed             = 0.0f;
float     g_remoteSavedPlayerPos[3] = { 0.0f, 0.0f, 0.0f };
float     g_remoteLastVehPos[3]     = { 0.0f, 0.0f, 0.0f };
bool      g_remoteHasLastVehPos     = false;
ULONGLONG g_remoteLastMs            = 0;
bool      g_prevF7Down              = false;

// Snapshots for restoring original player health parameters
void* g_healthDefaultsFor    = nullptr;
float g_origDevastatorCost   = 0.0f;
float g_origCritMassLoss     = 0.0f;

// Snapshots for restoring original camera parameters
void* g_camDefaultsFor       = nullptr;
float g_origAvatarOffset[3]  = { 0.0f, 0.0f, 0.0f };
float g_origMaxHeight        = 0.0f;
bool  g_prevOverrideCamAngle = false;

// Last evaluated live TimeCycle buffers (pre-override snapshots for Capture)
bool    g_hasEvalSky = false;
bool    g_hasEvalGL  = false;
bool    g_hasEvalCld = false;
uint8_t g_evalSkyBuf[0x88] = {};
uint8_t g_evalGLBuf[0x60]  = {};
uint8_t g_evalCldBuf[0x6C] = {};

// Engine function pointer types
using FnGetLocalPlayerIndex  = int(__cdecl*)();
using FnGetPlayerGameObject  = void*(__thiscall*)(void* mgr, int idx, int subIdx);
using FnSendGameMessage      = void(__thiscall*)(void* go, void* msg);
using FnQueryGameMessage     = void(__thiscall*)(void* go, void* msg);
using FnTodEvaluate          = void(__thiscall*)(void* todRig, void* todVars, float time);
using FnTodApplyToRenderer   = void(__thiscall*)(void* todMgr);
using FnSkyEval              = void*(__thiscall*)(void* vars, void* outSky, float time);
using FnCloudEval            = void*(__thiscall*)(void* vars, void* outCloud, float time);
using FnGlobalLightEval      = void*(__thiscall*)(void* vars, void* outGL, float time);

using FnHealthApplyDamage    = void(__thiscall*)(void* healthBeh, void* dmgMsg);
using FnBaseHealthApplyDmg   = void(__thiscall*)(void* baseHealth, void* dmgMsg);
using FnBaseHealthSetHealth  = void(__thiscall*)(void* baseHealth, float hp);
using FnHealthHandleMessage  = void(__thiscall*)(void* healthBeh, void* msg);
using FnCharacterJumpBegin   = bool(__thiscall*)(void* jumpAction, void* arg0, void* arg1);
using FnCamSetJumpParams     = void(__thiscall*)(void* camMgr, uint32_t goh, float horz, float vy, float grav);
using FnGameflowVoid         = void(__cdecl*)();
using FnGameObjectSetVisible = void(__thiscall*)(void* go, bool visible);
using FnGameObjectTeleport   = void(__thiscall*)(void* go, const float* mat4x4);
using FnGameObjectTeleportPos = void(__thiscall*)(void* go, const float* pos3);
using FnFeSetHudVisible      = void(__thiscall*)(void* hudCtrl, bool show, uint32_t mask);
using FnSetMaxVehAndPeds     = void(__thiscall*)(void* mgr, float maxPeds, float maxVehs, float maxInf);
using FnResetMaxVehAndPeds   = void(__thiscall*)(void* mgr);
using FnAiEnableStrikeTeams  = void(__cdecl*)(bool enable);
using FnAiClearStrikeTeams   = void(__thiscall*)(void* strikeMgr);
using FnChargeBehaviourMsg   = void(__thiscall*)(void* chargeBeh, void* msg);
using FnWeaponBehaviourMsg   = void(__thiscall*)(void* weaponBeh, void* msg);
using FnWeaponBehaviourUpd   = void(__thiscall*)(void* weaponBeh, float dt, uint32_t flags);

using FnCameraRegLua         = void(__thiscall*)(void* camMgr);
using FnCamSetViewPosAngles  = void(__thiscall*)(void* cam, const float* pos3, const float* angles3);
using FnOnFootUpdateFOVProj  = void(__thiscall*)(void* cam, float dt, float aspectOrScale);
using FnOnFootUpdate         = void(__thiscall*)(void* cam, void* arg);
using FnOnFootUpdateTrans    = void(__thiscall*)(void* cam);

FnHealthApplyDamage    oHealthApplyDamage      = nullptr;
FnBaseHealthApplyDmg   oBaseHealthApplyDmg     = nullptr;
FnHealthHandleMessage  oHealthHandleMessage    = nullptr;
FnCharacterJumpBegin   oCharacterJumpBegin     = nullptr;
FnCharacterJumpBegin   oJumpActionBegin        = nullptr;
FnCharacterJumpBegin   oJumpYActionBegin       = nullptr;
FnCamSetJumpParams     oCamSetJumpParams       = nullptr;
FnFeSetHudVisible      oFeSetHudVisible        = nullptr;
FnChargeBehaviourMsg   oChargeBehaviourAdd     = nullptr;
FnChargeBehaviourMsg   oChargeBehaviourGet     = nullptr;
FnChargeBehaviourMsg   oChargeBehaviourSet     = nullptr;
FnCharacterJumpBegin   oChargeActionBegin      = nullptr;
FnWeaponBehaviourMsg   oWeaponBehaviourTakeAmmo = nullptr;
FnWeaponBehaviourMsg   oMissileSpawnerTakeAmmo = nullptr;
FnWeaponBehaviourMsg   oWeaponBehaviourHandleMsg = nullptr;
FnWeaponBehaviourUpd   oWeaponBehaviourUpdate  = nullptr;
FnCameraRegLua         oCameraRegLua         = nullptr;
FnCamSetViewPosAngles  oCamSetViewPosAngles  = nullptr;
FnOnFootUpdateFOVProj  oOnFootUpdateFOVProj  = nullptr;
FnOnFootUpdate         oOnFootUpdate         = nullptr;
FnOnFootUpdateTrans    oOnFootUpdateTrans    = nullptr;
FnTodEvaluate          oTodEvaluate          = nullptr;
FnTodApplyToRenderer   oTodApplyToRenderer   = nullptr;
FnSkyEval              oSkyEval              = nullptr;
FnCloudEval            oCloudEval            = nullptr;
FnGlobalLightEval      oGlobalLightEval      = nullptr;

template <typename T>
inline T Addr(uintptr_t rva) {
    return reinterpret_cast<T>(g_engineBase + rva);
}

void SetGameHudHidden(bool hide) {
    if (!g_hudCtrl || !oFeSetHudVisible) return;
    oFeSetHudVisible(g_hudCtrl, !hide, 0xFFFFFFFFu);
}

void SendPlayerPoliceIgnore(void* playerGO, bool ignorePolice) {
    if (!g_engineBase || !playerGO) return;
    auto fnSend = Addr<FnSendGameMessage>(GameOffsets::RVA_SendGameMessage);
    uint8_t allyVal      = ignorePolice ? 1 : 0;
    uint8_t suspicionVal = ignorePolice ? 0 : 1;

    auto sendFlag = [&](uintptr_t vtblRva, uint32_t msgSize, uint16_t msgId, uint8_t flagVal) {
        alignas(16) uint8_t msg[0x30] = {};
        *reinterpret_cast<uintptr_t*>(msg + 0x00) = g_engineBase + vtblRva;
        *reinterpret_cast<uint32_t*>(msg + 0x04)  = msgSize;
        *reinterpret_cast<uint16_t*>(msg + 0x08)  = msgId;
        *reinterpret_cast<uint16_t*>(msg + 0x0A)  = 0;
        *reinterpret_cast<uint8_t*>(msg + 0x0C)   = flagVal;
        fnSend(playerGO, msg);
    };

    sendFlag(GameOffsets::RVA_VtblMilitaryAllyMsg,    0x2A, 0x37, allyVal);
    // Keep hostile at 0 when disabling No Police so forces don't immediately attack an unwanted player
    sendFlag(GameOffsets::RVA_VtblMilitaryHostileMsg, 0x2A, 0x39, 0);
    sendFlag(GameOffsets::RVA_VtblAffectSuspicionMsg, 0x25, 0x05, suspicionVal);

    Addr<FnAiEnableStrikeTeams>(GameOffsets::RVA_AiEnableStrikeTeams)(!ignorePolice);
    if (ignorePolice) {
        void* aiMgr = *Addr<void**>(GameOffsets::RVA_AiMgrPtr);
        if (aiMgr) {
            void* strikeMgr = *reinterpret_cast<void**>(static_cast<uint8_t*>(aiMgr) + 0x20);
            if (strikeMgr) {
                Addr<FnAiClearStrikeTeams>(GameOffsets::RVA_AiClearAllStrikeTeams)(strikeMgr);
            }
        }
    }
}

void* ResolveGOH(uint16_t slot, uint16_t gen) {
    if (!g_engineBase || slot >= 6144) return nullptr;
    uint8_t* table = *Addr<uint8_t**>(GameOffsets::RVA_GOHTable);
    if (!table) return nullptr;
    uint8_t* entry = table + static_cast<size_t>(slot) * 8;
    if (*reinterpret_cast<uint16_t*>(entry + 4) != gen) return nullptr;
    uintptr_t ptr = *reinterpret_cast<uintptr_t*>(entry);
    if (ptr < 0x10000u || (ptr & 0x3u) != 0) return nullptr;
    return reinterpret_cast<void*>(ptr);
}

void* ResolvePlayerGameObject() {
    if (!g_engineBase) return nullptr;
    __try {
        uint16_t slot = *Addr<uint16_t*>(GameOffsets::RVA_PlayerGOH);
        uint16_t gen  = *Addr<uint16_t*>(GameOffsets::RVA_PlayerGOH + 2);
        return ResolveGOH(slot, gen);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

void ProbePlayerHealthBehaviour(void* playerGO) {
    if (!g_engineBase || !playerGO) return;
    alignas(16) uint8_t msg[0x24] = {};
    *reinterpret_cast<uintptr_t*>(msg + 0x00) = g_engineBase + GameOffsets::RVA_VtblGetHealthMsg;
    *reinterpret_cast<uint32_t*>(msg + 0x04)  = 0x14;
    *reinterpret_cast<uint16_t*>(msg + 0x08)  = 1;
    *reinterpret_cast<uint16_t*>(msg + 0x0A)  = 0;
    auto fnQuery = Addr<FnQueryGameMessage>(GameOffsets::RVA_QueryGameMessage);
    fnQuery(playerGO, msg);
}

void SetPlayerHealthWithHudNotify(void* playerGO, void* healthBeh, float targetHp) {
    if (!g_engineBase) return;
    if (healthBeh) {
        auto fnSetHp = Addr<FnBaseHealthSetHealth>(GameOffsets::RVA_BaseHealthSetHealth);
        fnSetHp(healthBeh, targetHp);
    }
    if (playerGO) {
        alignas(16) uint8_t msg[0x18] = {};
        *reinterpret_cast<uintptr_t*>(msg + 0x00) = g_engineBase + GameOffsets::RVA_VtblSetHealthMsg;
        *reinterpret_cast<uint32_t*>(msg + 0x04)  = 0x14;
        *reinterpret_cast<uint16_t*>(msg + 0x08)  = 0;
        *reinterpret_cast<uint16_t*>(msg + 0x0A)  = 0;
        *reinterpret_cast<float*>(msg + 0x0C)     = targetHp;
        auto fnSend = Addr<FnSendGameMessage>(GameOffsets::RVA_SendGameMessage);
        fnSend(playerGO, msg);
    }
}

void* SafeGetTodManager() {
    if (!g_engineBase) return nullptr;
    __try {
        return *Addr<void**>(GameOffsets::RVA_TimeOfDayManagerPtr);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

// --- Shared TimeCycle parameter helpers ---

void WriteSkyParams(uint8_t* dst, const TimeCycleState& tc) {
    auto* sky = reinterpret_cast<float*>(dst);
    std::memcpy(sky + 0,  tc.skyColour,     16);
    std::memcpy(sky + 4,  tc.fogColour,     16);
    std::memcpy(sky + 8,  tc.decayColour,   16);
    std::memcpy(sky + 12, tc.horizonColour, 16);
    std::memcpy(sky + 16, tc.sunColour,     16);
    sky[20] = tc.starStrength;
    sky[21] = tc.horizonSize;
    sky[22] = tc.sunSize;
    sky[23] = tc.sunStrength;
    sky[24] = tc.glowSize;
    sky[25] = tc.glowStrength;
    sky[26] = tc.fogDensity;
    sky[27] = tc.fogMaxDensity;
    sky[28] = tc.skyHalfHeight;
    sky[29] = tc.decayDensity;
    sky[30] = tc.decayHalfHeight;
    sky[31] = tc.fogHalfHeight;
    sky[32] = tc.scatterDensity;
    sky[33] = tc.scatterDistance;
}

void ReadSkyParams(const uint8_t* src, TimeCycleState& tc) {
    const auto* sky = reinterpret_cast<const float*>(src);
    std::memcpy(tc.skyColour,     sky + 0,  16);
    std::memcpy(tc.fogColour,     sky + 4,  16);
    std::memcpy(tc.decayColour,   sky + 8,  16);
    std::memcpy(tc.horizonColour, sky + 12, 16);
    std::memcpy(tc.sunColour,     sky + 16, 16);
    tc.starStrength    = sky[20];
    tc.horizonSize     = sky[21];
    tc.sunSize         = sky[22];
    tc.sunStrength     = sky[23];
    tc.glowSize        = sky[24];
    tc.glowStrength    = sky[25];
    tc.fogDensity      = sky[26];
    tc.fogMaxDensity   = sky[27];
    tc.skyHalfHeight   = sky[28];
    tc.decayDensity    = sky[29];
    tc.decayHalfHeight = sky[30];
    tc.fogHalfHeight   = sky[31];
    tc.scatterDensity  = sky[32];
    tc.scatterDistance = sky[33];
}

void WriteGlobalLightParams(uint8_t* dst, const TimeCycleState& tc) {
    auto* gl = reinterpret_cast<float*>(dst);
    std::memcpy(gl + 0,  tc.hemiLightUpper,  16);
    std::memcpy(gl + 4,  tc.hemiLightLower,  16);
    std::memcpy(gl + 8,  tc.clearColour,     16);
    std::memcpy(gl + 12, tc.midgroundColour, 16);
    gl[16] = tc.desatStartDist;
    gl[17] = tc.desatRange;
    gl[18] = tc.desatMin;
}

void ReadGlobalLightParams(const uint8_t* src, TimeCycleState& tc) {
    const auto* gl = reinterpret_cast<const float*>(src);
    std::memcpy(tc.hemiLightUpper,  gl + 0,  16);
    std::memcpy(tc.hemiLightLower,  gl + 4,  16);
    std::memcpy(tc.clearColour,     gl + 8,  16);
    std::memcpy(tc.midgroundColour, gl + 12, 16);
    tc.desatStartDist = gl[16];
    tc.desatRange     = gl[17];
    tc.desatMin       = gl[18];
}

void WriteCloudParams(uint8_t* dst, const TimeCycleState& tc) {
    *reinterpret_cast<float*>(dst + 0x20) = tc.cloudLowOpacity;
    *reinterpret_cast<float*>(dst + 0x24) = tc.cloudHighOpacity;
    std::memcpy(dst + 0x28, tc.cloudLowColour,  16);
    std::memcpy(dst + 0x38, tc.cloudHighColour, 16);
    std::memcpy(dst + 0x4C, tc.cloudSunColour,  16);
}

void ReadCloudParams(const uint8_t* src, TimeCycleState& tc) {
    tc.cloudLowOpacity  = *reinterpret_cast<const float*>(src + 0x20);
    tc.cloudHighOpacity = *reinterpret_cast<const float*>(src + 0x24);
    std::memcpy(tc.cloudLowColour,  src + 0x28, 16);
    std::memcpy(tc.cloudHighColour, src + 0x38, 16);
    std::memcpy(tc.cloudSunColour,  src + 0x4C, 16);
}

void ApplyTimeCycleToManager(void* todMgr) {
    if (!todMgr) return;
    const auto& tc = ModRuntime::g_config.timeCycle;
    if (!tc.enabled) return;

    auto* base = static_cast<uint8_t*>(todMgr);

    if (tc.overrideSky) {
        WriteSkyParams(base + GameOffsets::OFF_TOD_SkyParams, tc);
    }

    if (tc.overrideGlobalLight) {
        WriteGlobalLightParams(base + GameOffsets::OFF_TOD_GlobalLightParams, tc);
    }

    if (tc.overrideClouds) {
        WriteCloudParams(base + GameOffsets::OFF_TOD_CloudParams, tc);
    }

    if (tc.overridePostFX) {
        auto* bloom = base + GameOffsets::OFF_TOD_BloomParams;
        *reinterpret_cast<float*>(bloom + 0x00) = tc.bloomStrength;      // 0x1EC
        *reinterpret_cast<float*>(bloom + 0x04) = tc.backbufferStrength; // 0x1F0
        *reinterpret_cast<float*>(bloom + 0x10) = tc.bloomCutoff;        // 0x1FC
        *reinterpret_cast<float*>(bloom + 0x14) = tc.bloomPower;         // 0x200
        *reinterpret_cast<float*>(bloom + 0x18) = tc.bloomBrightness;    // 0x204
        *reinterpret_cast<float*>(bloom + 0x1C) = tc.bloomContrast;      // 0x208
        *reinterpret_cast<float*>(bloom + 0x20) = tc.bloomHue;           // 0x20C
        *reinterpret_cast<float*>(bloom + 0x24) = tc.bloomMidpoint;      // 0x210
        *reinterpret_cast<float*>(bloom + 0x28) = tc.bloomSaturation;    // 0x214
        std::memcpy(bloom + 0x2C, tc.bloomTint, 16);                     // 0x218

        auto* tm = base + GameOffsets::OFF_TOD_TonemapParams;
        *reinterpret_cast<float*>(tm + 0x00) = tc.tonemapAvgLum;         // 0x228
        *reinterpret_cast<float*>(tm + 0x04) = tc.tonemapAdaptRate;      // 0x22C
        *reinterpret_cast<float*>(tm + 0x08) = tc.tonemapMin;            // 0x230
        *reinterpret_cast<float*>(tm + 0x0C) = tc.tonemapMax;            // 0x234
        *reinterpret_cast<float*>(tm + 0x10) = tc.tonemapExposure;       // 0x238

        auto* cm = base + GameOffsets::OFF_TOD_ColourMatrixParams;
        *reinterpret_cast<float*>(cm + 0x00) = tc.cmBrightness;          // 0x23C
        *reinterpret_cast<float*>(cm + 0x04) = tc.cmContrast;            // 0x240
        *reinterpret_cast<float*>(cm + 0x08) = tc.cmMidpoint;            // 0x244
        *reinterpret_cast<float*>(cm + 0x0C) = tc.cmSaturation;          // 0x248
        *reinterpret_cast<float*>(cm + 0x10) = tc.cmHue;                 // 0x24C
        std::memcpy(cm + 0x14, tc.cmTint, 16);                           // 0x250
        *reinterpret_cast<float*>(cm + 0x3C) = tc.grainIntensity;        // 0x278
    }

    if (tc.overrideLightData) {
        uint8_t* lightsBeg = *reinterpret_cast<uint8_t**>(base + GameOffsets::OFF_TOD_LightsBegin);
        uint8_t* lightsEnd = *reinterpret_cast<uint8_t**>(base + GameOffsets::OFF_TOD_LightsEnd);
        if (lightsBeg && lightsEnd && lightsEnd >= lightsBeg) {
            size_t count = static_cast<size_t>(lightsEnd - lightsBeg) / GameOffsets::SIZE_TOD_LightInfo;
            ModRuntime::g_telemetry.lightCount = static_cast<int>(count);
            for (size_t i = 0; i < count && i < 16; ++i) {
                uint8_t* info = lightsBeg + i * GameOffsets::SIZE_TOD_LightInfo;
                if (i == 0) {
                    std::memcpy(info + 0x08, tc.lightColour, 16);
                    std::memcpy(info + 0x18, tc.sunEuler, 12);
                }
                *reinterpret_cast<float*>(info + 0x3C) = tc.propIntensity;
                *reinterpret_cast<float*>(info + 0x40) = tc.specIntensity;
                *reinterpret_cast<float*>(info + 0x44) = tc.shadowIntensity;
            }
        }
    }
}

void CaptureTimeCycleFromManager(void* todMgr) {
    if (!todMgr) return;
    auto* base = static_cast<uint8_t*>(todMgr);
    auto& tc = ModRuntime::g_config.timeCycle;

    ReadSkyParams(g_hasEvalSky ? g_evalSkyBuf : (base + GameOffsets::OFF_TOD_SkyParams), tc);
    ReadGlobalLightParams(g_hasEvalGL ? g_evalGLBuf : (base + GameOffsets::OFF_TOD_GlobalLightParams), tc);
    ReadCloudParams(g_hasEvalCld ? g_evalCldBuf : (base + GameOffsets::OFF_TOD_CloudParams), tc);

    auto* bloom = base + GameOffsets::OFF_TOD_BloomParams;
    tc.bloomStrength      = *reinterpret_cast<float*>(bloom + 0x00);
    tc.backbufferStrength = *reinterpret_cast<float*>(bloom + 0x04);
    tc.bloomCutoff        = *reinterpret_cast<float*>(bloom + 0x10);
    tc.bloomPower         = *reinterpret_cast<float*>(bloom + 0x14);
    tc.bloomBrightness    = *reinterpret_cast<float*>(bloom + 0x18);
    tc.bloomContrast      = *reinterpret_cast<float*>(bloom + 0x1C);
    tc.bloomHue           = *reinterpret_cast<float*>(bloom + 0x20);
    tc.bloomMidpoint      = *reinterpret_cast<float*>(bloom + 0x24);
    tc.bloomSaturation    = *reinterpret_cast<float*>(bloom + 0x28);
    std::memcpy(tc.bloomTint, bloom + 0x2C, 16);

    auto* tm = base + GameOffsets::OFF_TOD_TonemapParams;
    tc.tonemapAvgLum    = *reinterpret_cast<float*>(tm + 0x00);
    tc.tonemapAdaptRate = *reinterpret_cast<float*>(tm + 0x04);
    tc.tonemapMin       = *reinterpret_cast<float*>(tm + 0x08);
    tc.tonemapMax       = *reinterpret_cast<float*>(tm + 0x0C);
    tc.tonemapExposure  = *reinterpret_cast<float*>(tm + 0x10);

    auto* cm = base + GameOffsets::OFF_TOD_ColourMatrixParams;
    tc.cmBrightness   = *reinterpret_cast<float*>(cm + 0x00);
    tc.cmContrast     = *reinterpret_cast<float*>(cm + 0x04);
    tc.cmMidpoint     = *reinterpret_cast<float*>(cm + 0x08);
    tc.cmSaturation   = *reinterpret_cast<float*>(cm + 0x0C);
    tc.cmHue          = *reinterpret_cast<float*>(cm + 0x10);
    std::memcpy(tc.cmTint, cm + 0x14, 16);
    tc.grainIntensity = *reinterpret_cast<float*>(cm + 0x3C);

    uint8_t* lightsBeg = *reinterpret_cast<uint8_t**>(base + GameOffsets::OFF_TOD_LightsBegin);
    uint8_t* lightsEnd = *reinterpret_cast<uint8_t**>(base + GameOffsets::OFF_TOD_LightsEnd);
    if (lightsBeg && lightsEnd && lightsEnd > lightsBeg) {
        std::memcpy(tc.lightColour, lightsBeg + 0x08, 16);
        std::memcpy(tc.sunEuler,    lightsBeg + 0x18, 12);
        tc.propIntensity   = *reinterpret_cast<float*>(lightsBeg + 0x3C);
        tc.specIntensity   = *reinterpret_cast<float*>(lightsBeg + 0x40);
        tc.shadowIntensity = *reinterpret_cast<float*>(lightsBeg + 0x44);
    }
}

bool IsPlayerHealthBehaviour(const void* healthBeh) {
    if (!healthBeh || !g_engineBase) return false;
    return *reinterpret_cast<const uintptr_t*>(healthBeh) ==
           (g_engineBase + GameOffsets::RVA_VtblPrototypeHealthBehaviour);
}

void RecordHealthIfPlayer(void* healthBeh) {
    if (!IsPlayerHealthBehaviour(healthBeh)) return;
    void* owner = *reinterpret_cast<void**>(static_cast<uint8_t*>(healthBeh) + GameOffsets::OFF_Health_OwnerGO);
    void* player = ResolvePlayerGameObject();
    if (player && owner == player) {
        g_playerHealth = healthBeh;
        if (g_healthDefaultsFor != healthBeh) {
            auto* hb = static_cast<uint8_t*>(healthBeh);
            g_origDevastatorCost = *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_DevastatorCost);
            g_origCritMassLoss   = *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_CritMassLoss);
            g_healthDefaultsFor  = healthBeh;
        }
    }
}

bool ShouldBlockPlayerDamage(void* healthBeh) {
    if (!ModRuntime::g_config.godMode || !IsPlayerHealthBehaviour(healthBeh)) return false;
    void* owner = *reinterpret_cast<void**>(static_cast<uint8_t*>(healthBeh) + GameOffsets::OFF_Health_OwnerGO);
    void* player = ResolvePlayerGameObject();
    if (player && owner == player) {
        RecordHealthIfPlayer(healthBeh);
        return true;
    }
    return false;
}

void SnapshotCameraDefaults(void* cam) {
    if (!cam || g_camDefaultsFor == cam) return;
    auto* c = static_cast<uint8_t*>(cam);
    auto* avatarOff = reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_AvatarOffset);
    g_origAvatarOffset[0] = avatarOff[0];
    g_origAvatarOffset[1] = avatarOff[1];
    g_origAvatarOffset[2] = avatarOff[2];
    g_origMaxHeight       = *reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_MaxHeight);
    g_camDefaultsFor      = cam;
}

void RotateVec3YawPitch(float* v, float yawRad, float pitchRad) {
    float cy = cosf(yawRad), sy = sinf(yawRad);
    float x1 = v[0] * cy + v[2] * sy;
    float y1 = v[1];
    float z1 = -v[0] * sy + v[2] * cy;

    float cp = cosf(pitchRad), sp = sinf(pitchRad);
    v[0] = x1;
    v[1] = y1 * cp - z1 * sp;
    v[2] = y1 * sp + z1 * cp;
}

// --- Hooks ---

void __fastcall Hook_HealthHandleMessage(void* self, void* /*edx*/, void* msg) {
    RecordHealthIfPlayer(self);
    oHealthHandleMessage(self, msg);
}

void __fastcall Hook_HealthApplyDamage(void* self, void* /*edx*/, void* dmgMsg) {
    if (ShouldBlockPlayerDamage(self)) {
        if (dmgMsg) {
            *reinterpret_cast<float*>(static_cast<uint8_t*>(dmgMsg) + 0x0C) = 0.0f;
            *reinterpret_cast<float*>(static_cast<uint8_t*>(dmgMsg) + 0x10) = 0.0f;
        }
        return;
    }
    if (self && dmgMsg && ModRuntime::g_config.punchPowerMult > 1.001f) {
        void* owner  = *reinterpret_cast<void**>(static_cast<uint8_t*>(self) + GameOffsets::OFF_Health_OwnerGO);
        void* player = ResolvePlayerGameObject();
        if (player && owner != player) {
            auto* m = static_cast<uint8_t*>(dmgMsg);
            void* attacker = ResolveGOH(*reinterpret_cast<uint16_t*>(m + 0x2C),
                                        *reinterpret_cast<uint16_t*>(m + 0x2E));
            if (attacker == player) {
                *reinterpret_cast<float*>(m + 0x0C) *= ModRuntime::g_config.punchPowerMult;
            }
        }
    }
    oHealthApplyDamage(self, dmgMsg);
}

void __fastcall Hook_BaseHealthApplyDamage(void* self, void* /*edx*/, void* dmgMsg) {
    if (ShouldBlockPlayerDamage(self)) {
        if (dmgMsg) {
            *reinterpret_cast<float*>(static_cast<uint8_t*>(dmgMsg) + 0x0C) = 0.0f;
            *reinterpret_cast<float*>(static_cast<uint8_t*>(dmgMsg) + 0x10) = 0.0f;
        }
        return;
    }
    oBaseHealthApplyDmg(self, dmgMsg);
}

bool RunScaledJumpBegin(void* action, void* arg0, void* arg1, FnCharacterJumpBegin origFn) {
    bool isPlayerJump = false;
    if (action && ModRuntime::g_config.jumpHeightMult > 1.001f) {
        auto* a = static_cast<uint8_t*>(action);
        void* jumper = ResolveGOH(*reinterpret_cast<uint16_t*>(a + 0x28),
                                  *reinterpret_cast<uint16_t*>(a + 0x2A));
        void* player = ResolvePlayerGameObject();
        isPlayerJump = (player && jumper == player);
    }

    bool prevScaleCam = g_scaleNextCamJump;
    if (isPlayerJump) {
        g_scaleNextCamJump = true;
    }
    bool ok = origFn(action, arg0, arg1);
    g_scaleNextCamJump = prevScaleCam;

    if (ok && isPlayerJump) {
        auto* a = static_cast<uint8_t*>(action);
        *reinterpret_cast<float*>(a + 0x34) *= sqrtf(ModRuntime::g_config.jumpHeightMult);
    }
    return ok;
}

bool __fastcall Hook_CharacterJumpBegin(void* action, void* /*edx*/, void* arg0, void* arg1) {
    return RunScaledJumpBegin(action, arg0, arg1, oCharacterJumpBegin);
}

bool __fastcall Hook_JumpActionBegin(void* action, void* /*edx*/, void* arg0, void* arg1) {
    return RunScaledJumpBegin(action, arg0, arg1, oJumpActionBegin);
}

bool __fastcall Hook_JumpYActionBegin(void* action, void* /*edx*/, void* arg0, void* arg1) {
    return RunScaledJumpBegin(action, arg0, arg1, oJumpYActionBegin);
}

void __fastcall Hook_CamSetJumpParams(void* camMgr, void* /*edx*/, uint32_t goh, float horz, float vy, float grav) {
    if (g_scaleNextCamJump && ModRuntime::g_config.jumpHeightMult > 1.001f) {
        vy *= sqrtf(ModRuntime::g_config.jumpHeightMult);
    }
    oCamSetJumpParams(camMgr, goh, horz, vy, grav);
}

void __fastcall Hook_FeSetHudVisible(void* hudCtrl, void* /*edx*/, bool show, uint32_t mask) {
    g_hudCtrl = hudCtrl;
    if (ModRuntime::g_config.photoMode && ModRuntime::g_config.photoHideGameHud) {
        show = false;
    }
    oFeSetHudVisible(hudCtrl, show, mask);
}

void __fastcall Hook_ChargeBehaviourAdd(void* self, void* /*edx*/, void* msg) {
    if (ModRuntime::g_config.instantPowerCharge && self && msg) {
        void* owner = *reinterpret_cast<void**>(static_cast<uint8_t*>(self) + 0x04);
        void* player = ResolvePlayerGameObject();
        if (player && owner == player) {
            float& delta = *reinterpret_cast<float*>(static_cast<uint8_t*>(msg) + 0x0C);
            if (delta > 0.0f && delta < 1.0f) {
                delta = 1.0f;
            }
        }
    }
    oChargeBehaviourAdd(self, msg);
}

void __fastcall Hook_ChargeBehaviourGet(void* self, void* /*edx*/, void* msg) {
    oChargeBehaviourGet(self, msg);
    if (ModRuntime::g_config.instantPowerCharge && self && msg) {
        void* owner = *reinterpret_cast<void**>(static_cast<uint8_t*>(self) + 0x04);
        void* player = ResolvePlayerGameObject();
        if (player && owner == player) {
            float& outCharge = *reinterpret_cast<float*>(static_cast<uint8_t*>(msg) + 0x0C);
            if (outCharge > 0.0f && outCharge < 1.0f) {
                outCharge = 1.0f;
            }
        }
    }
}

void __fastcall Hook_ChargeBehaviourSet(void* self, void* /*edx*/, void* msg) {
    if (ModRuntime::g_config.instantPowerCharge && self && msg) {
        void* owner = *reinterpret_cast<void**>(static_cast<uint8_t*>(self) + 0x04);
        void* player = ResolvePlayerGameObject();
        if (player && owner == player) {
            float& inCharge = *reinterpret_cast<float*>(static_cast<uint8_t*>(msg) + 0x0C);
            if (inCharge > 0.0f && inCharge < 1.0f) {
                inCharge = 1.0f;
            }
        }
    }
    oChargeBehaviourSet(self, msg);
}

bool __fastcall Hook_ChargeActionBegin(void* self, void* /*edx*/, void* arg0, void* arg1) {
    bool ok = oChargeActionBegin(self, arg0, arg1);
    if (ok && ModRuntime::g_config.instantPowerCharge && self && g_engineBase) {
        auto* a = static_cast<uint8_t*>(self);
        void* owner = ResolveGOH(*reinterpret_cast<uint16_t*>(a + 0x1C),
                                 *reinterpret_cast<uint16_t*>(a + 0x1E));
        void* player = ResolvePlayerGameObject();
        if (player && owner == player) {
            const uint8_t* track = *reinterpret_cast<const uint8_t* const*>(a + 0x20);
            // Track +0x24 == 0 indicates charging UP (hold duration timer in Track +0x10).
            if (track && *(track + 0x24) == 0) {
                *reinterpret_cast<float*>(a + 0x2C) = 1000.0f;
                uint32_t chargeType = *reinterpret_cast<const uint32_t*>(track + 0x20);
                alignas(16) uint8_t msg[0x1C] = {};
                *reinterpret_cast<uintptr_t*>(msg + 0x00) = g_engineBase + GameOffsets::RVA_VtblChargeAddMsg;
                *reinterpret_cast<uint32_t*>(msg + 0x04)  = 0x1C;
                *reinterpret_cast<uint16_t*>(msg + 0x08)  = 0;
                *reinterpret_cast<uint16_t*>(msg + 0x0A)  = 0;
                *reinterpret_cast<float*>(msg + 0x0C)     = 1.0f;
                *reinterpret_cast<uint32_t*>(msg + 0x10)  = chargeType;
                Addr<FnSendGameMessage>(GameOffsets::RVA_SendGameMessage)(player, msg);
            }
        }
    }
    return ok;
}

void __fastcall Hook_WeaponBehaviourTakeAmmo(void* self, void* /*edx*/, void* msg) {
    if (ModRuntime::g_config.unlimitedAmmo && self) {
        int32_t& clip = *reinterpret_cast<int32_t*>(static_cast<uint8_t*>(self) + 0x1C);
        if (clip <= 0) clip = 1;
        return;
    }
    oWeaponBehaviourTakeAmmo(self, msg);
}

void __fastcall Hook_MissileSpawnerTakeAmmo(void* self, void* /*edx*/, void* msg) {
    if (ModRuntime::g_config.unlimitedAmmo && self) {
        auto* w = static_cast<uint8_t*>(self);
        int32_t savedClip = *reinterpret_cast<int32_t*>(w + 0x1C);
        if (savedClip <= 0) {
            *reinterpret_cast<int32_t*>(w + 0x1C) = 1;
        }
        oMissileSpawnerTakeAmmo(self, msg);
        *reinterpret_cast<int32_t*>(w + 0x1C) = (savedClip > 0) ? savedClip : 1;
        return;
    }
    oMissileSpawnerTakeAmmo(self, msg);
}

void __fastcall Hook_WeaponBehaviourHandleMsg(void* self, void* /*edx*/, void* msg) {
    oWeaponBehaviourHandleMsg(self, msg);
    if (ModRuntime::g_config.unlimitedAmmo && self && msg) {
        auto* m = static_cast<uint8_t*>(msg);
        uint32_t msgSize = *reinterpret_cast<const uint32_t*>(m + 0x04);
        uint16_t msgId   = *reinterpret_cast<const uint16_t*>(m + 0x08);
        if (msgSize == 0x22 && msgId == 4) { // GetCurrentClipCountMessage
            // Write full 32-bit 1: DiscardedFirearmBehaviour checks dword [msg+0x0C] <= 0.
            *reinterpret_cast<uint32_t*>(m + 0x0C) = 1u;
            int32_t cap = *reinterpret_cast<int32_t*>(m + 0x14);
            int32_t& outClip = *reinterpret_cast<int32_t*>(m + 0x10);
            if (outClip <= 0) {
                int32_t fill = (cap > 0) ? cap : 1;
                outClip = fill;
                *reinterpret_cast<int32_t*>(static_cast<uint8_t*>(self) + 0x1C) = fill;
            }
        }
    }
}

void __fastcall Hook_WeaponBehaviourUpdate(void* self, void* /*edx*/, float dt, uint32_t flags) {
    oWeaponBehaviourUpdate(self, dt, flags);
    if (ModRuntime::g_config.unlimitedAmmo && self) {
        auto* w = static_cast<uint8_t*>(self);
        *reinterpret_cast<uint8_t*>(w + 0x5A) = 0;    // overheated flag
        *reinterpret_cast<float*>(w + 0x5C)   = 0.0f; // heat level
    }
}

void __fastcall Hook_CameraRegLua(void* camMgr, void* /*edx*/) {
    g_cameraMgr = camMgr;
    oCameraRegLua(camMgr);
}

void __fastcall Hook_OnFootUpdate(void* cam, void* /*edx*/, void* arg) {
    g_onFootCam = cam;
    SnapshotCameraDefaults(cam);
    oOnFootUpdate(cam, arg);
}

void __fastcall Hook_OnFootUpdateFOVProj(void* cam, void* /*edx*/, float dt, float aspectOrScale) {
    g_onFootCam = cam;
    if (cam) {
        constexpr float kRadToDeg = 57.29577951308232f;
        constexpr float kDegToRad = 0.017453292519943295f;
        auto* c = static_cast<uint8_t*>(cam);
        float curRad = *reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_FovCurrentRad);
        ModRuntime::g_telemetry.cameraFound = true;
        ModRuntime::g_telemetry.currentGameFovDeg = curRad * kRadToDeg;

        if (ModRuntime::g_config.overrideFov) {
            float targetRad = ModRuntime::g_config.fovDegrees * kDegToRad;
            *reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_FovCurrentRad) = targetRad;
            *reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_FovTargetRad)  = targetRad;
            *reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_FovBlendRate)  = 0.0f;
            *reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_Aspect)        = -1.0f;
        }
    }
    oOnFootUpdateFOVProj(cam, dt, aspectOrScale);
}

void __fastcall Hook_CamSetViewFromPosAngles(void* cam, void* /*edx*/, const float* pos3, const float* angles3) {
    if (!cam || cam != g_onFootCam || !pos3 || !angles3) {
        oCamSetViewPosAngles(cam, pos3, angles3);
        return;
    }

    auto* c = static_cast<uint8_t*>(cam);
    SnapshotCameraDefaults(cam);

    if (ModRuntime::g_config.photoMode) {
        oCamSetViewPosAngles(cam, g_photoPos, g_photoAngles);
        return;
    }

    if (ModRuntime::g_config.remoteVehicleActive && ModRuntime::g_config.remoteVehicleCamFollow) {
        uint8_t* table = g_engineBase ? *Addr<uint8_t**>(GameOffsets::RVA_GOHTable) : nullptr;
        if (table && g_remoteVehSlot < 6144) {
            uint8_t* slotPtr = table + static_cast<size_t>(g_remoteVehSlot) * 8;
            void* vehGO = *reinterpret_cast<void**>(slotPtr);
            uint16_t gen = *reinterpret_cast<uint16_t*>(slotPtr + 4);
            if (vehGO && gen == g_remoteVehGen) {
                uint8_t* xform = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(vehGO) + GameOffsets::OFF_GO_WorldTransform);
                if (xform) {
                    const float* vpos = reinterpret_cast<const float*>(xform + 0x34);
                    float cp = cosf(angles3[0]);
                    float sp = sinf(angles3[0]);
                    float sy = sinf(angles3[1]);
                    float cy = cosf(angles3[1]);
                    float fwd[3] = { sy * cp, sp, cy * cp };
                    float target[3] = { vpos[0], vpos[1] + 1.6f, vpos[2] };
                    constexpr float kChaseDist = 7.5f;
                    float chasePos[3] = {
                        target[0] - fwd[0] * kChaseDist,
                        target[1] - fwd[1] * kChaseDist,
                        target[2] - fwd[2] * kChaseDist
                    };
                    if (chasePos[1] < vpos[1] + 1.0f) {
                        chasePos[1] = vpos[1] + 1.0f;
                    }
                    oCamSetViewPosAngles(cam, chasePos, angles3);
                    return;
                }
            }
        }
    }

    if (ModRuntime::g_config.fpsCamera) {
        // Use player physics transform root (less animation bob than camera anchor)
        const float* rootPos = reinterpret_cast<const float*>(c + GameOffsets::OFF_Cam_AnchorPos);
        if (void* player = ResolvePlayerGameObject()) {
            uint8_t* xform = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(player) + 0x1C);
            if (xform) {
                rootPos = reinterpret_cast<const float*>(xform + 0x34);
            }
        }

        if (g_fpsSmoothFor != cam || fabsf(rootPos[1] - g_fpsSmoothY) > 1.5f) {
            g_fpsSmoothY   = rootPos[1];
            g_fpsSmoothFor = cam;
        } else {
            g_fpsSmoothY += (rootPos[1] - g_fpsSmoothY) * 0.25f;
        }

        // Forward direction directly from camera yaw (107BBAC0 convention: fwd = (sin(yaw), 0, cos(yaw)))
        float fwdX = sinf(angles3[1]);
        float fwdZ = cosf(angles3[1]);

        float fpsPos[3] = {
            rootPos[0] + fwdX * ModRuntime::g_config.fpsForwardOffset,
            g_fpsSmoothY + ModRuntime::g_config.fpsEyeHeight,
            rootPos[2] + fwdZ * ModRuntime::g_config.fpsForwardOffset
        };
        oCamSetViewPosAngles(cam, fpsPos, angles3);
        return;
    }

    if (ModRuntime::g_config.overrideCameraAngle) {
        constexpr float kDegToRad = 0.017453292519943295f;
        const auto* target = reinterpret_cast<const float*>(c + GameOffsets::OFF_Cam_TargetPos);
        float rel[3] = {
            pos3[0] - target[0],
            pos3[1] - target[1],
            pos3[2] - target[2]
        };
        float curDist = sqrtf(rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2]);
        if (curDist > 0.05f && ModRuntime::g_config.camDistance > 0.25f) {
            float scale = ModRuntime::g_config.camDistance / curDist;
            rel[0] *= scale;
            rel[1] *= scale;
            rel[2] *= scale;
        }

        float yawRad   = ModRuntime::g_config.camYawOffsetDeg * kDegToRad;
        float pitchRad = ModRuntime::g_config.camPitchOffsetDeg * kDegToRad;
        if (fabsf(yawRad) > 0.0001f || fabsf(pitchRad) > 0.0001f) {
            RotateVec3YawPitch(rel, yawRad, pitchRad);
        }

        float modPos[3] = {
            target[0] + rel[0] + ModRuntime::g_config.camAvatarOffset[0],
            target[1] + rel[1] + ModRuntime::g_config.camAvatarOffset[1],
            target[2] + rel[2] + ModRuntime::g_config.camAvatarOffset[2]
        };
        float modAngles[3] = {
            angles3[0] + pitchRad,
            angles3[1] + yawRad,
            angles3[2]
        };
        oCamSetViewPosAngles(cam, modPos, modAngles);
        return;
    }

    oCamSetViewPosAngles(cam, pos3, angles3);
}

void __fastcall Hook_OnFootUpdateTransform(void* cam, void* /*edx*/) {
    g_onFootCam = cam;
    oOnFootUpdateTrans(cam);

    if (!cam) return;
    auto* c = static_cast<uint8_t*>(cam);
    SnapshotCameraDefaults(cam);

    if (!ModRuntime::g_config.overrideCameraAngle || ModRuntime::g_config.fpsCamera) {
        if (g_prevOverrideCamAngle) {
            auto* avatarOff = reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_AvatarOffset);
            avatarOff[0] = g_origAvatarOffset[0];
            avatarOff[1] = g_origAvatarOffset[1];
            avatarOff[2] = g_origAvatarOffset[2];
            *reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_MaxHeight) = g_origMaxHeight;
            g_prevOverrideCamAngle = false;
        }
        return;
    }

    g_prevOverrideCamAngle = true;
    auto* avatarOff = reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_AvatarOffset);
    avatarOff[0] = g_origAvatarOffset[0] + ModRuntime::g_config.camAvatarOffset[0];
    avatarOff[1] = g_origAvatarOffset[1] + ModRuntime::g_config.camAvatarOffset[1];
    avatarOff[2] = g_origAvatarOffset[2] + ModRuntime::g_config.camAvatarOffset[2];
    *reinterpret_cast<float*>(c + GameOffsets::OFF_Cam_MaxHeight) = ModRuntime::g_config.camHeightOffset;
}

void* __fastcall Hook_SkyEval(void* vars, void* /*edx*/, void* outSky, float time) {
    void* res = oSkyEval(vars, outSky, time);
    if (outSky) {
        std::memcpy(g_evalSkyBuf, outSky, sizeof(g_evalSkyBuf));
        g_hasEvalSky = true;
        if (ModRuntime::g_config.timeCycle.enabled && ModRuntime::g_config.timeCycle.overrideSky) {
            WriteSkyParams(static_cast<uint8_t*>(outSky), ModRuntime::g_config.timeCycle);
        }
    }
    return res;
}

void* __fastcall Hook_CloudEval(void* vars, void* /*edx*/, void* outCloud, float time) {
    void* res = oCloudEval(vars, outCloud, time);
    if (outCloud) {
        std::memcpy(g_evalCldBuf, outCloud, sizeof(g_evalCldBuf));
        g_hasEvalCld = true;
        if (ModRuntime::g_config.timeCycle.enabled && ModRuntime::g_config.timeCycle.overrideClouds) {
            WriteCloudParams(static_cast<uint8_t*>(outCloud), ModRuntime::g_config.timeCycle);
        }
    }
    return res;
}

void* __fastcall Hook_GlobalLightEval(void* vars, void* /*edx*/, void* outGL, float time) {
    void* res = oGlobalLightEval(vars, outGL, time);
    if (outGL) {
        std::memcpy(g_evalGLBuf, outGL, sizeof(g_evalGLBuf));
        g_hasEvalGL = true;
        if (ModRuntime::g_config.timeCycle.enabled && ModRuntime::g_config.timeCycle.overrideGlobalLight) {
            WriteGlobalLightParams(static_cast<uint8_t*>(outGL), ModRuntime::g_config.timeCycle);
        }
    }
    return res;
}

void __fastcall Hook_TodEvaluate(void* todRig, void* /*edx*/, void* todVars, float time) {
    oTodEvaluate(todRig, todVars, time);
    void* todMgr = SafeGetTodManager();
    if (todMgr && ModRuntime::g_config.timeCycle.enabled) {
        ApplyTimeCycleToManager(todMgr);
    }
}

void __fastcall Hook_TodApplyToRenderer(void* todMgr, void* /*edx*/) {
    if (todMgr && ModRuntime::g_config.timeCycle.enabled) {
        ApplyTimeCycleToManager(todMgr);
    }
    oTodApplyToRenderer(todMgr);
}

} // namespace

namespace ModRuntime {

void CaptureCurrentTimeCycleFromGame() {
    void* todMgr = SafeGetTodManager();
    if (!todMgr) {
        snprintf(g_telemetry.statusMessage, sizeof(g_telemetry.statusMessage),
                 "TimeOfDayManager not ready yet");
        return;
    }
    __try {
        CaptureTimeCycleFromManager(todMgr);
        snprintf(g_telemetry.statusMessage, sizeof(g_telemetry.statusMessage),
                 "Captured live TimeCycle values from game");
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        snprintf(g_telemetry.statusMessage, sizeof(g_telemetry.statusMessage),
                 "Failed capturing TimeCycle values");
    }
}

void ResetCameraOverrides() {
    g_config.overrideFov         = false;
    g_config.fovDegrees          = 65.0f;
    g_config.fpsCamera           = false;
    g_config.fpsEyeHeight        = 1.68f;
    g_config.fpsForwardOffset    = 0.34f;
    if (g_config.photoMode && g_engineBase) {
        Addr<FnGameflowVoid>(GameOffsets::RVA_GameflowUnpause)();
    }
    g_config.photoMode           = false;
    g_prevPhotoMode              = false;
    g_config.overrideCameraAngle = false;
    g_config.camPitchOffsetDeg   = 0.0f;
    g_config.camYawOffsetDeg     = 0.0f;
    g_config.camDistance         = 4.0f;
    g_config.camHeightOffset     = 1.5f;
    g_config.camAvatarOffset[0]  = 0.0f;
    g_config.camAvatarOffset[1]  = 0.0f;
    g_config.camAvatarOffset[2]  = 0.0f;
}

void TickEnginePerFrame() {
    if (!g_engineBase || !g_hooksReady) return;

    __try {
        // 1. Unlimited Ammo (GlobalInfiniteClip — covers picked-up weapons & vehicles)
        if (g_config.unlimitedAmmo != g_prevInfAmmo || g_config.unlimitedAmmo) {
            *Addr<uint8_t*>(GameOffsets::RVA_GlobalInfiniteClip) = g_config.unlimitedAmmo ? 1 : 0;
            g_prevInfAmmo = g_config.unlimitedAmmo;
        }

        // 2. Player Lookup, God Mode (with HUD refill notification), and Critical Mass
        void* player = ResolvePlayerGameObject();
        g_telemetry.playerFound = (player != nullptr);

        if (player) {
            if (g_playerHealth) {
                void* owner = *reinterpret_cast<void**>(
                    static_cast<uint8_t*>(g_playerHealth) + GameOffsets::OFF_Health_OwnerGO);
                if (owner != player) {
                    g_playerHealth = nullptr;
                }
            }
            if (!g_playerHealth) {
                ProbePlayerHealthBehaviour(player);
            }
        } else {
            g_playerHealth = nullptr;
        }

        if (player && g_playerHealth) {
            auto* hb = static_cast<uint8_t*>(g_playerHealth);
            float curHp       = *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_Current);
            float maxHp       = *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_Max);
            float critMassCap = *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_CritMassCapacity);

            if (g_config.godMode) {
                float desiredHp = g_config.unlimitedCriticalMass
                    ? (maxHp + critMassCap)
                    : (curHp > maxHp ? curHp : maxHp);
                if (!g_prevGodMode || curHp < desiredHp - 0.1f) {
                    SetPlayerHealthWithHudNotify(player, g_playerHealth, desiredHp);
                    curHp = *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_Current);
                }
            }
            g_prevGodMode = g_config.godMode;

            if (g_config.unlimitedCriticalMass) {
                *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_DevastatorCost) = 0.0f;
                *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_CritMassLoss)   = 0.0f;
                float fullCritHp = maxHp + critMassCap;
                bool respawned = (g_prevPlayerHp <= 0.0f && curHp > 0.0f);
                // Top up Critical Mass on toggle ON, new health instance, or respawn; never continuously heal
                // combat damage when God Mode is OFF so disabling God Mode immediately restores vulnerability.
                if (!g_prevCritMass || g_critMassHealthFor != g_playerHealth || respawned) {
                    if (curHp < fullCritHp - 0.1f) {
                        SetPlayerHealthWithHudNotify(player, g_playerHealth, fullCritHp);
                        curHp = *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_Current);
                    }
                    g_critMassHealthFor = g_playerHealth;
                }
            } else {
                if (g_prevCritMass && g_healthDefaultsFor == g_playerHealth) {
                    *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_DevastatorCost) = g_origDevastatorCost;
                    *reinterpret_cast<float*>(hb + GameOffsets::OFF_Health_CritMassLoss)   = g_origCritMassLoss;
                }
                g_critMassHealthFor = nullptr;
            }
            g_prevCritMass = g_config.unlimitedCriticalMass;
            g_prevPlayerHp = curHp;

            g_telemetry.playerHealth    = curHp;
            g_telemetry.playerMaxHealth = maxHp;
        } else {
            g_prevGodMode       = false;
            g_prevCritMass      = false;
            g_critMassHealthFor = nullptr;
            g_prevPlayerHp      = 0.0f;
        }

        // 2b. FPS Camera Player Body Visibility & No Police / Military Enforcement
        if (player) {
            bool wantHideBody = (g_config.fpsCamera && g_config.fpsHidePlayerBody && !g_config.photoMode);
            if (wantHideBody != g_prevFpsHidden) {
                Addr<FnGameObjectSetVisible>(GameOffsets::RVA_GameObjectSetVisible)(player, !wantHideBody);
                g_prevFpsHidden = wantHideBody;
            }

            if (g_config.noPolice) {
                if (!g_prevNoPolice || (++g_policeTick % 30) == 0) {
                    SendPlayerPoliceIgnore(player, true);
                }
            } else if (g_prevNoPolice) {
                SendPlayerPoliceIgnore(player, false);
            }
            g_prevNoPolice = g_config.noPolice;
        } else {
            g_prevFpsHidden = false;
            g_prevNoPolice  = false;
        }

        // 2c. No Vehicles / No NPCs via AmbientTrafficMgr (0x012676B0)
        if (g_config.noVehicles || g_config.noNpcs || g_prevNoVeh || g_prevNoNpc) {
            void* ambientMgr = *Addr<void**>(GameOffsets::RVA_AmbientTrafficMgrPtr);
            if (ambientMgr) {
                if (g_config.noVehicles || g_config.noNpcs) {
                    float maxPeds = g_config.noNpcs     ? 0.0f : -1.0f;
                    float maxVehs = g_config.noVehicles ? 0.0f : -1.0f;
                    Addr<FnSetMaxVehAndPeds>(GameOffsets::RVA_SetMaxVehiclesAndPeds)(
                        ambientMgr, maxPeds, maxVehs, maxPeds);
                } else {
                    Addr<FnResetMaxVehAndPeds>(GameOffsets::RVA_ResetMaxVehiclesAndPeds)(ambientMgr);
                }
            }
            g_prevNoVeh = g_config.noVehicles;
            g_prevNoNpc = g_config.noNpcs;
        }

        // 2d. Remote Car & Tank Control (F7 or UI button)
        {
            bool f7Down = (GetAsyncKeyState(VK_F7) & 0x8000) != 0;
            bool f7Edge = f7Down && !g_prevF7Down && !g_config.menuOpen && !g_config.photoMode;
            g_prevF7Down = f7Down;

            auto releaseRemoteVehicle = [&](const char* reason) {
                if (player && g_remoteHasLastVehPos) {
                    float cy = cosf(g_remoteYaw);
                    float sy = sinf(g_remoteYaw);
                    float exitPos[3] = {
                        g_remoteLastVehPos[0] - cy * 2.8f,
                        g_remoteLastVehPos[1] + 0.5f,
                        g_remoteLastVehPos[2] + sy * 2.8f
                    };
                    Addr<FnGameObjectTeleportPos>(GameOffsets::RVA_GameObjectTeleportPos)(player, exitPos);
                }
                g_remoteVehSlot = 0xFFFF;
                g_remoteVehGen = 0;
                g_remoteSpeed = 0.0f;
                g_remoteHasLastVehPos = false;
                g_config.remoteVehicleActive = false;
                if (reason) {
                    std::snprintf(g_telemetry.statusMessage, sizeof(g_telemetry.statusMessage), "%s", reason);
                    g_telemetry.toastUntilMs = GetTickCount64() + 3000ULL;
                }
            };

            uint8_t* table = *Addr<uint8_t**>(GameOffsets::RVA_GOHTable);

            if (f7Edge || g_config.remoteVehicleToggleReq) {
                g_config.remoteVehicleToggleReq = false;
                if (g_config.remoteVehicleActive) {
                    releaseRemoteVehicle("Released remote vehicle");
                } else if (player && table) {
                    uint8_t* pXform = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(player) + GameOffsets::OFF_GO_WorldTransform);
                    if (pXform) {
                        const float* pPos = reinterpret_cast<const float*>(pXform + 0x34);
                        uint8_t* endPtr = *reinterpret_cast<uint8_t**>(table + GameOffsets::OFF_GOHTable_EndPtr);
                        uintptr_t span = (endPtr > table) ? static_cast<uintptr_t>(endPtr - table) : 0;
                        uint32_t slotCount = static_cast<uint32_t>(span >> 3);
                        if (slotCount == 0 || slotCount > 6144u) slotCount = 6144u;

                        float bestDistSq = 30.0f * 30.0f;
                        uint16_t bestSlot = 0xFFFF;
                        uint16_t bestGen = 0;
                        void* bestGO = nullptr;
                        int liveCount = 0;
                        int vehCount = 0;

                        constexpr uint64_t kVehicleMask = (1ULL << 0x24) | (1ULL << 0x31);
                        for (uint32_t i = 0; i < slotCount; ++i) {
                            uint8_t* slotPtr = table + static_cast<size_t>(i) * 8;
                            uint16_t flags = *reinterpret_cast<const uint16_t*>(slotPtr + 6);
                            if ((flags & 0x8000u) == 0) continue;
                            void* go = *reinterpret_cast<void**>(slotPtr);
                            if (reinterpret_cast<uintptr_t>(go) <= 0x00010000u || go == player) continue;
                            ++liveCount;
                            uint64_t mask = *reinterpret_cast<const uint64_t*>(static_cast<uint8_t*>(go) + GameOffsets::OFF_GO_MsgMask);
                            if ((mask & kVehicleMask) == 0) continue;
                            ++vehCount;
                            uint8_t* vXform = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(go) + GameOffsets::OFF_GO_WorldTransform);
                            if (reinterpret_cast<uintptr_t>(vXform) <= 0x00010000u) continue;
                            const float* vPos = reinterpret_cast<const float*>(vXform + 0x34);
                            float dx = vPos[0] - pPos[0];
                            float dy = vPos[1] - pPos[1];
                            float dz = vPos[2] - pPos[2];
                            float d2 = dx * dx + dy * dy + dz * dz;
                            if (d2 < bestDistSq) {
                                bestDistSq = d2;
                                bestSlot = static_cast<uint16_t>(i);
                                bestGen = *reinterpret_cast<uint16_t*>(slotPtr + 4);
                                bestGO = go;
                            }
                        }

                        if (bestGO) {
                            g_remoteVehSlot = bestSlot;
                            g_remoteVehGen = bestGen;
                            g_remoteSpeed = 0.0f;
                            g_remoteLastMs = GetTickCount64();
                            g_remoteSavedPlayerPos[0] = pPos[0];
                            g_remoteSavedPlayerPos[1] = pPos[1];
                            g_remoteSavedPlayerPos[2] = pPos[2];

                            uint8_t* vXform = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(bestGO) + GameOffsets::OFF_GO_WorldTransform);
                            const float* mat = reinterpret_cast<const float*>(vXform + 0x04);
                            g_remoteLastVehPos[0] = mat[12];
                            g_remoteLastVehPos[1] = mat[13];
                            g_remoteLastVehPos[2] = mat[14];
                            g_remoteHasLastVehPos = true;
                            float fwdX = -mat[8];
                            float fwdZ = -mat[10];
                            g_remoteYaw = atan2f(fwdX, fwdZ);

                            struct VehiclePowerMsg {
                                uintptr_t vtbl;
                                uint32_t msgId;
                                uint16_t subId;
                                uint16_t flags;
                                uint8_t powerOn;
                                uint8_t lightsOn;
                            } powerMsg{};
                            powerMsg.vtbl = g_engineBase + GameOffsets::RVA_VtblVehiclePowerOnOff;
                            powerMsg.msgId = 0x31;
                            powerMsg.subId = 0x0B;
                            powerMsg.flags = 0;
                            powerMsg.powerOn = 1;
                            powerMsg.lightsOn = 1;
                            Addr<FnSendGameMessage>(GameOffsets::RVA_SendGameMessage)(bestGO, &powerMsg);

                            g_config.remoteVehicleActive = true;
                            std::snprintf(g_telemetry.statusMessage, sizeof(g_telemetry.statusMessage),
                                "Remote vehicle active (WASD drive, Shift boost, Space brake, F7 exit)");
                            g_telemetry.toastUntilMs = GetTickCount64() + 4000ULL;
                        } else {
                            std::snprintf(g_telemetry.statusMessage, sizeof(g_telemetry.statusMessage),
                                "No car or tank within 30m (live:%d veh:%d)", liveCount, vehCount);
                            g_telemetry.toastUntilMs = GetTickCount64() + 3000ULL;
                        }
                    }
                } else {
                    std::snprintf(g_telemetry.statusMessage, sizeof(g_telemetry.statusMessage),
                        "Cannot attach remote vehicle (player:%d table:%d)", player ? 1 : 0, table ? 1 : 0);
                    g_telemetry.toastUntilMs = GetTickCount64() + 3000ULL;
                }
            }

            if (g_config.remoteVehicleActive) {
                void* vehGO = nullptr;
                if (table && g_remoteVehSlot < 6144) {
                    uint8_t* slotPtr = table + static_cast<size_t>(g_remoteVehSlot) * 8;
                    void* cand = *reinterpret_cast<void**>(slotPtr);
                    uint16_t gen = *reinterpret_cast<uint16_t*>(slotPtr + 4);
                    if (cand && gen == g_remoteVehGen &&
                        *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(cand) + GameOffsets::OFF_GO_WorldTransform) != nullptr) {
                        vehGO = cand;
                    }
                }

                if (!vehGO || !player) {
                    releaseRemoteVehicle("Remote vehicle lost or destroyed");
                } else if (!g_config.photoMode && !g_config.menuOpen) {
                    ULONGLONG nowMs = GetTickCount64();
                    float dt = (g_remoteLastMs == 0) ? 0.016f : static_cast<float>(nowMs - g_remoteLastMs) * 0.001f;
                    g_remoteLastMs = nowMs;
                    if (dt < 0.001f) dt = 0.001f;
                    if (dt > 0.05f)  dt = 0.05f;

                    bool keyW = (GetAsyncKeyState('W') & 0x8000) != 0;
                    bool keyS = (GetAsyncKeyState('S') & 0x8000) != 0;
                    bool keyA = (GetAsyncKeyState('A') & 0x8000) != 0;
                    bool keyD = (GetAsyncKeyState('D') & 0x8000) != 0;
                    bool keyBrake = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
                    bool keyBoost = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;

                    float maxSpd = g_config.remoteVehicleMaxSpeed * (keyBoost ? 1.6f : 1.0f);
                    float maxRev = g_config.remoteVehicleMaxSpeed * 0.45f;
                    float accel = maxSpd * 1.4f;

                    if (keyBrake) {
                        float brakeDecel = maxSpd * 3.0f * dt;
                        if (fabsf(g_remoteSpeed) <= brakeDecel) g_remoteSpeed = 0.0f;
                        else g_remoteSpeed -= (g_remoteSpeed > 0.0f ? brakeDecel : -brakeDecel);
                    } else if (keyW) {
                        g_remoteSpeed += accel * dt;
                        if (g_remoteSpeed > maxSpd) g_remoteSpeed = maxSpd;
                    } else if (keyS) {
                        g_remoteSpeed -= accel * dt;
                        if (g_remoteSpeed < -maxRev) g_remoteSpeed = -maxRev;
                    } else {
                        float drag = maxSpd * 0.9f * dt;
                        if (fabsf(g_remoteSpeed) <= drag) g_remoteSpeed = 0.0f;
                        else g_remoteSpeed -= (g_remoteSpeed > 0.0f ? drag : -drag);
                    }

                    float steerInput = (keyD ? 1.0f : 0.0f) - (keyA ? 1.0f : 0.0f);
                    float deltaYaw = 0.0f;
                    if (fabsf(steerInput) > 0.01f) {
                        float steerSign = (g_remoteSpeed < -0.5f) ? -1.0f : 1.0f;
                        deltaYaw = steerInput * steerSign * g_config.remoteVehicleTurnRate * dt;
                        g_remoteYaw += deltaYaw;
                    }

                    float cy = cosf(g_remoteYaw);
                    float sy = sinf(g_remoteYaw);
                    float cd = cosf(deltaYaw);
                    float sd = sinf(deltaYaw);
                    uint8_t* vXform = *reinterpret_cast<uint8_t**>(static_cast<uint8_t*>(vehGO) + GameOffsets::OFF_GO_WorldTransform);
                    const float* curMat = reinterpret_cast<const float*>(vXform + 0x04);

                    // Rotate existing basis around Y by deltaYaw to preserve engine handedness and slope tilt
                    auto rotY = [&](const float* src, float* dst) {
                        dst[0] = src[0] * cd + src[2] * sd;
                        dst[1] = src[1];
                        dst[2] = -src[0] * sd + src[2] * cd;
                        dst[3] = 0.0f;
                    };
                    float newMat[16] = {};
                    rotY(curMat + 0,  newMat + 0);
                    rotY(curMat + 4,  newMat + 4);
                    rotY(curMat + 8,  newMat + 8);
                    newMat[12] = curMat[12] + sy * g_remoteSpeed * dt;
                    newMat[13] = curMat[13];
                    newMat[14] = curMat[14] + cy * g_remoteSpeed * dt;
                    newMat[15] = 1.0f;
                    g_remoteLastVehPos[0] = newMat[12];
                    g_remoteLastVehPos[1] = newMat[13];
                    g_remoteLastVehPos[2] = newMat[14];
                    g_remoteHasLastVehPos = true;
                    Addr<FnGameObjectTeleport>(GameOffsets::RVA_GameObjectTeleport)(vehGO, newMat);
                    Addr<FnGameObjectTeleportPos>(GameOffsets::RVA_GameObjectTeleportPos)(player, g_remoteSavedPlayerPos);
                }
            }
        }

        // 3. Time of Day + TimeCycle Live Refresh
        void* todMgr = SafeGetTodManager();
        g_telemetry.timeManagerFound = (todMgr != nullptr);
        if (todMgr) {
            auto* tm = static_cast<uint8_t*>(todMgr);
            g_telemetry.currentGameTime      = *reinterpret_cast<float*>(tm + GameOffsets::OFF_TOD_Time);
            g_telemetry.currentGameTimeSpeed = *reinterpret_cast<float*>(tm + GameOffsets::OFF_TOD_Speed);

            if (g_config.overrideTimeOfDay) {
                *reinterpret_cast<uint8_t*>(tm + GameOffsets::OFF_TOD_LockFlag) = 0;
                *reinterpret_cast<float*>(tm + GameOffsets::OFF_TOD_Time)       = g_config.timeOfDayHours;
                *reinterpret_cast<uint8_t*>(tm + GameOffsets::OFF_TOD_DirtyA)   = 1;
                *reinterpret_cast<uint8_t*>(tm + GameOffsets::OFF_TOD_DirtyB)   = 1;
            }

            if (g_config.freezeTime) {
                *reinterpret_cast<float*>(tm + GameOffsets::OFF_TOD_Speed) = 0.0f;
            } else if (g_config.overrideTimeOfDay || fabsf(g_config.timeSpeed - 1.0f) > 0.01f) {
                *reinterpret_cast<float*>(tm + GameOffsets::OFF_TOD_Speed) = g_config.timeSpeed;
            }

            if (g_config.timeCycle.enabled) {
                ApplyTimeCycleToManager(todMgr);
                *reinterpret_cast<uint8_t*>(tm + GameOffsets::OFF_TOD_DirtyA) = 1;
                *reinterpret_cast<uint8_t*>(tm + GameOffsets::OFF_TOD_DirtyB) = 1;
            }
        }
        // 5. Photo Mode (Freeze World + Hide HUD + Free-Fly Camera)
        bool wantHideHud = (g_config.photoMode && g_config.photoHideGameHud);
        if (wantHideHud != g_prevHudHidden) {
            SetGameHudHidden(wantHideHud);
            g_prevHudHidden = wantHideHud;
        }

        if (g_config.photoMode && !g_prevPhotoMode) {
            if (g_onFootCam) {
                auto* c = static_cast<uint8_t*>(g_onFootCam);
                std::memcpy(g_photoPos,    c + GameOffsets::OFF_Cam_FinalPos, 12);
                std::memcpy(g_photoAngles, c + GameOffsets::OFF_Cam_Angles,   12);
            }
            g_photoLastMs   = GetTickCount64();
            g_photoDragging = false;
            Addr<FnGameflowVoid>(GameOffsets::RVA_GameflowPause)();
        } else if (!g_config.photoMode && g_prevPhotoMode) {
            g_photoDragging = false;
            Addr<FnGameflowVoid>(GameOffsets::RVA_GameflowUnpause)();
        }
        g_prevPhotoMode = g_config.photoMode;

        if (g_config.photoMode) {
            Addr<FnGameflowVoid>(GameOffsets::RVA_GameflowPause)();
            ULONGLONG nowMs = GetTickCount64();
            float dt = static_cast<float>(nowMs - g_photoLastMs) * 0.001f;
            g_photoLastMs = nowMs;
            if (dt < 0.001f) dt = 0.001f;
            if (dt > 0.05f)  dt = 0.05f;

            bool allowInput = (!g_config.menuOpen || !ImGui::GetIO().WantTextInput);
            if (allowInput) {
                bool rmbDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
                bool mouseFree = (!g_config.menuOpen || !ImGui::GetIO().WantCaptureMouse);
                if (rmbDown && mouseFree) {
                    POINT pt{};
                    GetCursorPos(&pt);
                    if (g_photoDragging) {
                        float dx = static_cast<float>(pt.x - g_photoLastMouse.x);
                        float dy = static_cast<float>(pt.y - g_photoLastMouse.y);
                        // 107BBAC0 convention: +dx turns right (+yaw), -dy looks up (+pitch)
                        g_photoAngles[1] += dx * g_config.photoMouseSens;
                        g_photoAngles[0] -= dy * g_config.photoMouseSens;
                    }
                    g_photoLastMouse = pt;
                    g_photoDragging  = true;
                } else {
                    g_photoDragging = false;
                }

                constexpr float kArrowRate = 1.8f;
                if (GetAsyncKeyState(VK_LEFT)  & 0x8000) g_photoAngles[1] -= kArrowRate * dt;
                if (GetAsyncKeyState(VK_RIGHT) & 0x8000) g_photoAngles[1] += kArrowRate * dt;
                if (GetAsyncKeyState(VK_UP)    & 0x8000) g_photoAngles[0] += kArrowRate * dt;
                if (GetAsyncKeyState(VK_DOWN)  & 0x8000) g_photoAngles[0] -= kArrowRate * dt;

                if (g_photoAngles[0] >  1.50f) g_photoAngles[0] =  1.50f;
                if (g_photoAngles[0] < -1.50f) g_photoAngles[0] = -1.50f;

                // 107BBAC0 exact basis: fwd = (sin(yaw)*cos(pitch), sin(pitch), cos(yaw)*cos(pitch))
                float yaw   = g_photoAngles[1];
                float pitch = g_photoAngles[0];
                float cp = cosf(pitch), sp = sinf(pitch);
                float cy = cosf(yaw),   sy = sinf(yaw);
                float fwd[3]   = { sy * cp, sp, cy * cp };
                float right[3] = { cy, 0.0f, -sy };

                float speed = g_config.photoMoveSpeed * dt;
                if (GetAsyncKeyState(VK_SHIFT)   & 0x8000) speed *= 3.0f;
                if (GetAsyncKeyState(VK_CONTROL) & 0x8000) speed *= 0.25f;

                if (GetAsyncKeyState('W') & 0x8000) {
                    g_photoPos[0] += fwd[0] * speed;
                    g_photoPos[1] += fwd[1] * speed;
                    g_photoPos[2] += fwd[2] * speed;
                }
                if (GetAsyncKeyState('S') & 0x8000) {
                    g_photoPos[0] -= fwd[0] * speed;
                    g_photoPos[1] -= fwd[1] * speed;
                    g_photoPos[2] -= fwd[2] * speed;
                }
                if (GetAsyncKeyState('D') & 0x8000) {
                    g_photoPos[0] += right[0] * speed;
                    g_photoPos[2] += right[2] * speed;
                }
                if (GetAsyncKeyState('A') & 0x8000) {
                    g_photoPos[0] -= right[0] * speed;
                    g_photoPos[2] -= right[2] * speed;
                }
                if (GetAsyncKeyState('E') & 0x8000) g_photoPos[1] += speed;
                if (GetAsyncKeyState('Q') & 0x8000) g_photoPos[1] -= speed;
            }

            if (g_onFootCam) {
                Hook_OnFootUpdateFOVProj(g_onFootCam, nullptr, 0.0f, 0.0f);
                oCamSetViewPosAngles(g_onFootCam, g_photoPos, g_photoAngles);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        // Guarded against transient state during level/save transitions
    }
}

namespace {

// First bytes of every engine function the mod hooks or calls, taken from the verified build
// (prototypeenginef.dll, PE timestamp 0x49EF9366). Only bytes that are never touched by
// base relocations are compared, so ASLR / a different load address is fine.
struct PrologueCheck {
    const char* name;
    uintptr_t   rva;
    uint8_t     len;
    uint8_t     bytes[5];
};

const PrologueCheck kPrologues[] = {
    { "ChargeBehaviourAdd", 0x00064470, 5, { 0x0F, 0x57, 0xDB, 0x83, 0xEC } },
    { "ChargeBehaviourGet", 0x00064570, 5, { 0x8B, 0x54, 0x24, 0x04, 0x8B } },
    { "ChargeBehaviourSet", 0x000645A0, 5, { 0x83, 0xEC, 0x10, 0x56, 0x57 } },
    { "ChargeActionBegin",  0x000A13B0, 5, { 0x83, 0xEC, 0x30, 0x56, 0x8B } },
    { "JumpActionBegin", 0x000DF590, 5, { 0x83, 0xEC, 0x60, 0x56, 0x8B } },
    { "JumpYActionBegin", 0x000E3040, 5, { 0x83, 0xEC, 0x60, 0x56, 0x8B } },
    { "HealthApplyDamage", 0x002B7920, 5, { 0x83, 0xEC, 0x7C, 0xF6, 0x05 } },
    { "HealthHandleMessage", 0x002B7DF0, 5, { 0x83, 0xEC, 0x5C, 0x56, 0x8B } },
    { "CamSetJumpParams", 0x0032BAF0, 5, { 0x8B, 0x49, 0x1C, 0x85, 0xC9 } },
    { "CameraRegLua", 0x00331D30, 5, { 0x53, 0x56, 0x57, 0x8B, 0xF1 } },
    { "OnFootCamUpdateTransform", 0x003391A0, 5, { 0x83, 0xEC, 0x10, 0x56, 0x8B } },
    { "CamSetViewFromPosAngles", 0x0033A230, 5, { 0x83, 0xEC, 0x40, 0x56, 0x8B } },
    { "OnFootCamUpdateFOVProj", 0x0033A470, 5, { 0x51, 0x0F, 0x57, 0xDB, 0x53 } },
    { "OnFootCamUpdate", 0x0033F5B0, 5, { 0x8B, 0x44, 0x24, 0x04, 0xD9 } },
    { "AiEnableStrikeTeams", 0x003678D0, 5, { 0x8B, 0x44, 0x24, 0x04, 0x8B } },
    { "AiClearAllStrikeTeams", 0x0037EF50, 5, { 0x83, 0xEC, 0x20, 0x53, 0x55 } },
    { "SetMaxVehiclesAndPeds", 0x00409EF0, 5, { 0xF3, 0x0F, 0x10, 0x44, 0x24 } },
    { "ResetMaxVehiclesAndPeds", 0x00409FD0, 4, { 0xF3, 0x0F, 0x10, 0x05 } },
    { "MissileSpawnerTakeAmmo", 0x0046ED20, 5, { 0x51, 0x8B, 0x41, 0x1C, 0x85 } },
    { "WeaponBehaviourTakeAmmo", 0x00470280, 5, { 0x83, 0x41, 0x1C, 0xFF, 0xC2 } },
    { "WeaponBehaviourHandleMsg", 0x00471B60, 5, { 0x56, 0x57, 0x8B, 0x7C, 0x24 } },
    { "WeaponBehaviourUpdate", 0x004720D0, 5, { 0x66, 0x83, 0x7C, 0x24, 0x08 } },
    { "FeSetHudVisible", 0x004C0820, 5, { 0x56, 0x8B, 0xF1, 0x80, 0x7E } },
    { "GetLocalPlayerIndex", 0x004DBBA0, 4, { 0x56, 0x33, 0xF6, 0x56 } },
    { "TodApplyToRenderer", 0x005190D0, 5, { 0x81, 0xEC, 0xE8, 0x00, 0x00 } },
    { "TodEvaluate", 0x0051CA90, 5, { 0x81, 0xEC, 0x54, 0x01, 0x00 } },
    { "SkyEval", 0x00542F70, 5, { 0xD9, 0x44, 0x24, 0x08, 0x56 } },
    { "CloudEval", 0x00542FA0, 5, { 0xD9, 0x44, 0x24, 0x08, 0x56 } },
    { "GlobalLightEval", 0x00542FD0, 5, { 0xD9, 0x44, 0x24, 0x08, 0x56 } },
    { "GetPlayerGameObject", 0x007CB0B0, 5, { 0x8B, 0x44, 0x24, 0x08, 0x8B } },
    { "SendGameMessage", 0x007CD230, 5, { 0x56, 0x57, 0x8B, 0x7C, 0x24 } },
    { "QueryGameMessage", 0x007CD270, 5, { 0x56, 0x57, 0x8B, 0x7C, 0x24 } },
    { "GameObjectTeleport", 0x007CD2B0, 5, { 0x83, 0xEC, 0x0C, 0x8B, 0x44 } },
    { "GameObjectTeleportPos", 0x007CD300, 5, { 0x83, 0xEC, 0x0C, 0x56, 0x8B } },
    { "GameObjectSetVisible", 0x007CD680, 5, { 0x56, 0x8B, 0xF1, 0x6A, 0x07 } },
    { "GameflowPause", 0x00823670, 3, { 0x6A, 0x00, 0x68 } },
    { "GameflowUnpause", 0x008236A0, 3, { 0x6A, 0x00, 0x68 } },
    { "BaseHealthSetHealth", 0x008349E0, 5, { 0xF3, 0x0F, 0x10, 0x44, 0x24 } },
    { "BaseHealthApplyDamage", 0x00834AD0, 5, { 0x83, 0xEC, 0x14, 0x56, 0x8B } },
    { "CharacterJumpBegin", 0x0091DF50, 5, { 0x83, 0xEC, 0x30, 0x53, 0x56 } },
};

constexpr DWORD kExpectedEngineTimestamp   = 0x49EF9366;
constexpr DWORD kExpectedEngineSizeOfImage = 0x01424000;

// Reads engine memory under SEH so that a protected/packed/unmapped image can never crash the game.
bool SafeCompareBytes(const uint8_t* addr, const uint8_t* expected, size_t len, uint8_t* actualOut) {
    __try {
        for (size_t i = 0; i < len; ++i) actualOut[i] = addr[i];
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return std::memcmp(actualOut, expected, len) == 0;
}

bool SafeReadPeInfo(HMODULE mod, DWORD* timestamp, DWORD* sizeOfImage) {
    __try {
        auto* base = reinterpret_cast<const uint8_t*>(mod);
        if (*reinterpret_cast<const uint16_t*>(base) != 0x5A4D) return false;
        DWORD e_lfanew = *reinterpret_cast<const DWORD*>(base + 0x3C);
        const uint8_t* nt = base + e_lfanew;
        if (*reinterpret_cast<const DWORD*>(nt) != 0x00004550) return false;
        *timestamp   = *reinterpret_cast<const DWORD*>(nt + 8);
        *sizeOfImage = *reinterpret_cast<const DWORD*>(nt + 24 + 56);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Returns number of mismatching functions (0 = engine code matches the verified build).
int VerifyEnginePrologues(uintptr_t base, bool logEach) {
    int bad = 0;
    for (const auto& pc : kPrologues) {
        uint8_t actual[8] = {};
        bool ok = SafeCompareBytes(reinterpret_cast<const uint8_t*>(base + pc.rva), pc.bytes, pc.len, actual);
        if (!ok) {
            ++bad;
            if (logEach) {
                char a[32] = {}, e[32] = {};
                for (int i = 0; i < pc.len; ++i) {
                    snprintf(a + i * 3, 4, "%02X ", actual[i]);
                    snprintf(e + i * 3, 4, "%02X ", pc.bytes[i]);
                }
                ModLog::Write("  MISMATCH %-26s RVA 0x%08X: found [%s] expected [%s]", pc.name, (unsigned)pc.rva, a, e);
            }
        }
    }
    return bad;
}

// Shows a 20 s on-screen toast so the user knows why cheats are unavailable.
void ReportEngineProblem(const char* msg) {
    snprintf(g_telemetry.statusMessage, sizeof(g_telemetry.statusMessage), "%s", msg);
    g_telemetry.toastUntilMs = GetTickCount64() + 20000;
}

} // namespace
void InitializeEngineHooks() {
    if (g_hooksReady) return;

    HMODULE hEngine = GetModuleHandleA("prototypeenginef.dll");
    if (!hEngine) {
        ModLog::Write("Engine hooks: prototypeenginef.dll is not loaded - engine features unavailable");
        ReportEngineProblem("Engine DLL not found - see PrototypeModMenu.log");
        return;
    }
    g_engineBase = reinterpret_cast<uintptr_t>(hEngine);

    // 1) Is this the engine build the offsets were made for?
    DWORD stamp = 0, imageSize = 0;
    if (!SafeReadPeInfo(hEngine, &stamp, &imageSize)) {
        ModLog::Write("Engine hooks: could not read PE header of prototypeenginef.dll - engine features DISABLED");
        ReportEngineProblem("Unreadable engine DLL - engine features disabled");
        g_engineBase = 0;
        return;
    }
    ModLog::Write("Engine hooks: engine base=%p PE timestamp=0x%08lX SizeOfImage=0x%08lX (reference 0x%08lX / 0x%08lX)",
                  static_cast<void*>(hEngine), stamp, imageSize, kExpectedEngineTimestamp, kExpectedEngineSizeOfImage);
    if (stamp != kExpectedEngineTimestamp || imageSize != kExpectedEngineSizeOfImage) {
        ModLog::Write("Engine hooks: PE header differs from reference retail 1.0 build - verifying function prologues anyway...");
    }

    // 2) Is the code actually present and matching? (A protected / encrypted image can still be
    //    unpacking when the module first appears, so retry if nothing matches yet.)
    constexpr int kTotalPrologues = static_cast<int>(sizeof(kPrologues) / sizeof(kPrologues[0]));
    int bad = 0;
    for (int attempt = 0; attempt < 40; ++attempt) {
        bad = VerifyEnginePrologues(g_engineBase, false);
        if (bad == 0) break;
        if (bad < kTotalPrologues) break; // Code is readable and partially matches -> different/patched build, no need to wait
        if (attempt == 0) ModLog::Write("Engine hooks: %d function(s) do not match yet - waiting for the image to finish unpacking...", bad);
        Sleep(500);
    }
    if (bad != 0) {
        ModLog::Write("Engine hooks: prototypeenginef.dll code does NOT match (%d/%d mismatches). Details:", bad, kTotalPrologues);
        VerifyEnginePrologues(g_engineBase, true);
        ModLog::Write("Engine hooks: engine features DISABLED to avoid crashing the game (the menu, FPS fix and screenshots still work).");
        ReportEngineProblem("Modified game engine - cheats disabled (see log)");
        g_engineBase = 0;
        return;
    }
    ModLog::Write("Engine hooks: all %d engine functions match the verified build", kTotalPrologues);

    // 3) Install hooks.
    int installed = 0, failed = 0;
    auto installHook = [&](const char* name, uintptr_t rva, void* detour, void** orig) {
        void* target = reinterpret_cast<void*>(g_engineBase + rva);
        MH_STATUS st = MH_CreateHook(target, detour, orig);
        if (st == MH_OK) st = MH_EnableHook(target);
        if (st == MH_OK) {
            ++installed;
        } else {
            ++failed;
            ModLog::Write("  hook FAILED: %-24s RVA 0x%08X -> %s", name, static_cast<unsigned>(rva), MH_StatusToString(st));
        }
    };
#define INSTALL(NAME, DETOUR, ORIG) \
    installHook(#NAME, GameOffsets::RVA_##NAME, reinterpret_cast<void*>(&DETOUR), reinterpret_cast<void**>(&ORIG))

    INSTALL(HealthHandleMessage,      Hook_HealthHandleMessage,    oHealthHandleMessage);
    INSTALL(HealthApplyDamage,        Hook_HealthApplyDamage,      oHealthApplyDamage);
    INSTALL(BaseHealthApplyDamage,    Hook_BaseHealthApplyDamage,  oBaseHealthApplyDmg);
    INSTALL(CharacterJumpBegin,       Hook_CharacterJumpBegin,     oCharacterJumpBegin);
    INSTALL(JumpActionBegin,          Hook_JumpActionBegin,        oJumpActionBegin);
    INSTALL(JumpYActionBegin,         Hook_JumpYActionBegin,       oJumpYActionBegin);
    INSTALL(CamSetJumpParams,         Hook_CamSetJumpParams,       oCamSetJumpParams);
    INSTALL(FeSetHudVisible,          Hook_FeSetHudVisible,        oFeSetHudVisible);
    INSTALL(ChargeBehaviourAdd,       Hook_ChargeBehaviourAdd,     oChargeBehaviourAdd);
    INSTALL(ChargeBehaviourGet,       Hook_ChargeBehaviourGet,     oChargeBehaviourGet);
    INSTALL(ChargeBehaviourSet,       Hook_ChargeBehaviourSet,     oChargeBehaviourSet);
    INSTALL(ChargeActionBegin,        Hook_ChargeActionBegin,      oChargeActionBegin);
    INSTALL(WeaponBehaviourTakeAmmo,  Hook_WeaponBehaviourTakeAmmo,  oWeaponBehaviourTakeAmmo);
    INSTALL(MissileSpawnerTakeAmmo,   Hook_MissileSpawnerTakeAmmo,   oMissileSpawnerTakeAmmo);
    INSTALL(WeaponBehaviourHandleMsg, Hook_WeaponBehaviourHandleMsg, oWeaponBehaviourHandleMsg);
    INSTALL(WeaponBehaviourUpdate,    Hook_WeaponBehaviourUpdate,    oWeaponBehaviourUpdate);
    INSTALL(CameraRegLua,             Hook_CameraRegLua,           oCameraRegLua);
    INSTALL(OnFootCamUpdate,          Hook_OnFootUpdate,           oOnFootUpdate);
    INSTALL(CamSetViewFromPosAngles,  Hook_CamSetViewFromPosAngles,oCamSetViewPosAngles);
    INSTALL(OnFootCamUpdateFOVProj,   Hook_OnFootUpdateFOVProj,    oOnFootUpdateFOVProj);
    INSTALL(OnFootCamUpdateTransform, Hook_OnFootUpdateTransform,  oOnFootUpdateTrans);
    INSTALL(SkyEval,                  Hook_SkyEval,                oSkyEval);
    INSTALL(CloudEval,                Hook_CloudEval,              oCloudEval);
    INSTALL(GlobalLightEval,          Hook_GlobalLightEval,        oGlobalLightEval);
    INSTALL(TodEvaluate,              Hook_TodEvaluate,            oTodEvaluate);
    INSTALL(TodApplyToRenderer,       Hook_TodApplyToRenderer,     oTodApplyToRenderer);
#undef INSTALL

    ModLog::Write("Engine hooks: %d installed, %d failed", installed, failed);
    if (failed != 0) {
        // A partially hooked engine is more dangerous than none: roll everything back.
        ModLog::Write("Engine hooks: some hooks failed - rolling back all engine hooks for safety");
        for (const auto& pc : kPrologues) {
            void* t = reinterpret_cast<void*>(g_engineBase + pc.rva);
            MH_DisableHook(t);
            MH_RemoveHook(t);
        }
        ReportEngineProblem("Engine hooks failed - cheats disabled (see log)");
        g_engineBase = 0;
        return;
    }

    g_hooksReady = true;
    g_telemetry.engineAttached = true;
    ModLog::Write("Engine hooks: READY");
}

} // namespace ModRuntime
