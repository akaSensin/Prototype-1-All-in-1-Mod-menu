#pragma once
#include <stdint.h>

// Verified RVAs relative to prototypeenginef.dll base (ImageBase 0x10000000)
namespace GameOffsets {

// Global singletons / flags
constexpr uintptr_t RVA_GlobalInfiniteClip       = 0x01269E20; // uint8_t (go_SetGlobalInfiniteClip)
constexpr uintptr_t RVA_TimeOfDayManagerPtr      = 0x0126F8B8; // TimeOfDayManager*
constexpr uintptr_t RVA_PlayerGameObjectMgrPtr   = 0x01282D90; // Player/GO manager ptr (107CA590)
constexpr uintptr_t RVA_PlayerGOH                = 0x0126E35C; // uint32_t GameObjectHandle (slot/gen)
constexpr uintptr_t RVA_GOHTable                 = 0x01282FC4; // GOH entry table* (8 bytes per slot)

// Direct functions
constexpr uintptr_t RVA_GetLocalPlayerIndex      = 0x004DBBA0; // int __cdecl GetLocalPlayerIndex()
constexpr uintptr_t RVA_GetPlayerGameObject      = 0x007CB0B0; // GameObject* __thiscall (mgr, int idx, int subIdx)
constexpr uintptr_t RVA_SendGameMessage          = 0x007CD230; // void __thiscall (GameObject*, void* msg)
constexpr uintptr_t RVA_QueryGameMessage         = 0x007CD270; // void __thiscall (GameObject*, void* msg)
constexpr uintptr_t RVA_GameObjectSetVisible     = 0x007CD680; // void __thiscall (GameObject*, bool visible)
constexpr uintptr_t RVA_GameObjectTeleport       = 0x007CD2B0; // void __thiscall (GameObject*, const float* mat4x4)
constexpr uintptr_t RVA_GameObjectTeleportPos    = 0x007CD300; // void __thiscall (GameObject*, const float* pos3)
constexpr uintptr_t RVA_VtblVehiclePowerOnOff    = 0x00DA8D84; // AUVehiclePowerOnOffMessage vtable (msgId=0x31, subId=0x0B)
constexpr uintptr_t RVA_VtblChargeAddMsg         = 0x00D9BC70; // ChargeAddMessage vtable (msgId=0x1C, subId=0)
constexpr uintptr_t RVA_VtblPrototypeHealthBehaviour = 0x00DE8080; // PrototypeHealthBehaviour vtable (player only)
constexpr uintptr_t RVA_VtblSetHealthMsg         = 0x00DE6F0C; // AUSetHealthMessage vtable
constexpr uintptr_t RVA_VtblGetHealthMsg         = 0x00D9C810; // AUGetHealthMessage vtable
constexpr uintptr_t RVA_VtblMilitaryHostileMsg   = 0x00DF5F98; // ai_SetHostileWithMilitary msg vtable
constexpr uintptr_t RVA_VtblMilitaryAllyMsg      = 0x00DF5F8C; // ai_SetAllyWithMilitary msg vtable
constexpr uintptr_t RVA_VtblAffectSuspicionMsg   = 0x00DF5D58; // ai_SetAffectSuspicion msg vtable
constexpr uintptr_t RVA_FeSetHudVisible          = 0x004C0820; // void __thiscall (hudCtrl, bool show, uint32_t mask)
constexpr uintptr_t RVA_AmbientTrafficMgrPtr     = 0x012676B0; // Traffic / Ambient spawner mgr*
constexpr uintptr_t RVA_SetMaxVehiclesAndPeds    = 0x00409EF0; // void __thiscall (mgr, float peds, float vehs, float inf)
constexpr uintptr_t RVA_ResetMaxVehiclesAndPeds  = 0x00409FD0; // void __thiscall (mgr)
constexpr uintptr_t RVA_AiEnableStrikeTeams      = 0x003678D0; // void __cdecl (bool enable)
constexpr uintptr_t RVA_AiClearAllStrikeTeams    = 0x0037EF50; // void __thiscall (strikeMgr)
constexpr uintptr_t RVA_AiMgrPtr                 = 0x01263A00; // AIManager* (+0x20 -> StrikeTeamMgr)
constexpr uintptr_t RVA_TodSetTimeOfDay          = 0x00516130; // void __thiscall (todMgr, float)
constexpr uintptr_t RVA_TodSetSpeed              = 0x005143E0; // void __thiscall (todMgr, float)
constexpr uintptr_t RVA_TodMarkDirty             = 0x005143D0; // void __thiscall (todMgr, bool)
constexpr uintptr_t RVA_TodApplyToRenderer       = 0x005190D0; // void __thiscall (todMgr)
constexpr uintptr_t RVA_TodEvaluate              = 0x0051CA90; // void __thiscall (todRig?, todVars*, float time)
constexpr uintptr_t RVA_SkyEval                  = 0x00542F70; // void* __thiscall (vars*, outSky*, float time)
constexpr uintptr_t RVA_CloudEval                = 0x00542FA0; // void* __thiscall (vars*, outCloud*, float time)
constexpr uintptr_t RVA_GlobalLightEval          = 0x00542FD0; // void* __thiscall (vars*, outGL*, float time)

constexpr uintptr_t RVA_HealthApplyDamage        = 0x002B7920; // void __thiscall (AdvancedHealthBehaviour*, void* dmgMsg)
constexpr uintptr_t RVA_BaseHealthApplyDamage    = 0x00834AD0; // void __thiscall (BaseHealthBehaviour*, void* dmgMsg)
constexpr uintptr_t RVA_BaseHealthSetHealth      = 0x008349E0; // void __thiscall (BaseHealthBehaviour*, float hp)
constexpr uintptr_t RVA_HealthHandleMessage      = 0x002B7DF0; // void __thiscall (AdvancedHealthBehaviour*, void* msg)
constexpr uintptr_t RVA_CharacterJumpBegin       = 0x0091DF50; // bool __thiscall (CharacterJumpAction*, void*, void*)
constexpr uintptr_t RVA_JumpActionBegin          = 0x000DF590; // bool __thiscall (JumpAction*, void*, void*)
constexpr uintptr_t RVA_JumpYActionBegin         = 0x000E3040; // bool __thiscall (JumpYAction*, void*, void*)
constexpr uintptr_t RVA_CamSetJumpParams         = 0x0032BAF0; // void __thiscall (CameraMgr*, uint32_t goh, float horz, float vy, float grav)
constexpr uintptr_t RVA_GameflowPause            = 0x00823670; // void __cdecl ()
constexpr uintptr_t RVA_GameflowUnpause          = 0x008236A0; // void __cdecl ()
constexpr uintptr_t RVA_ChargeBehaviourAdd       = 0x00064470; // void __thiscall (ChargeBehaviour*, void* msg)
constexpr uintptr_t RVA_ChargeBehaviourGet       = 0x00064570; // void __thiscall (ChargeBehaviour*, void* msg)
constexpr uintptr_t RVA_ChargeBehaviourSet       = 0x000645A0; // void __thiscall (ChargeBehaviour*, void* msg)
constexpr uintptr_t RVA_ChargeActionBegin        = 0x000A13B0; // bool __thiscall (ChargeAction*, void*, void*)
constexpr uintptr_t RVA_WeaponBehaviourTakeAmmo  = 0x00470280; // void __thiscall (WeaponBehaviour*, void* msg)
constexpr uintptr_t RVA_WeaponBehaviourHandleMsg = 0x00471B60; // void __thiscall (WeaponBehaviour*, void* msg)
constexpr uintptr_t RVA_WeaponBehaviourUpdate    = 0x004720D0; // void __thiscall (WeaponBehaviour*, void* msg)
constexpr uintptr_t RVA_MissileSpawnerTakeAmmo   = 0x0046ED20; // void __thiscall (MissileSpawnerBehaviour*, void* msg)

constexpr uintptr_t RVA_CameraRegLua             = 0x00331D30; // void __thiscall (CameraManager*)
constexpr uintptr_t RVA_CamSetChaseFOV           = 0x0032BD10; // void __thiscall (CameraManager*, float deg, float time)
constexpr uintptr_t RVA_CamSetAvatarOffset       = 0x0032C980; // void __thiscall (CameraManager*, int slot, float* vec3)
constexpr uintptr_t RVA_CamSetBaseDist           = 0x0032CA30; // void __thiscall (CameraManager*, int slot, float dist)
constexpr uintptr_t RVA_CamSetMaxHeight          = 0x0032C9E0; // float __thiscall (CameraManager*, int slot)
constexpr uintptr_t RVA_CamSetViewFromPosAngles  = 0x0033A230; // void __thiscall (Camera*, float* pos3, float* angles3)
constexpr uintptr_t RVA_OnFootCamUpdate          = 0x0033F5B0; // void __thiscall (OnFootCamera*, void* arg)
constexpr uintptr_t RVA_OnFootCamSetFOV          = 0x0033A2B0; // void __thiscall (OnFootCamera*, float deg, float time)
constexpr uintptr_t RVA_OnFootCamUpdateFOVProj   = 0x0033A470; // void __thiscall (OnFootCamera*, float dt)
constexpr uintptr_t RVA_OnFootCamUpdateTransform = 0x003391A0; // void __thiscall (OnFootCamera*)

// TimeOfDayManager internal offsets
constexpr uintptr_t OFF_TOD_Time                 = 0x0024;     // float (0..24)
constexpr uintptr_t OFF_TOD_DirtyA               = 0x0038;     // uint8_t
constexpr uintptr_t OFF_TOD_DirtyB               = 0x0039;     // uint8_t
constexpr uintptr_t OFF_TOD_Speed                = 0x003C;     // float
constexpr uintptr_t OFF_TOD_LockFlag             = 0x0040;     // uint8_t (LockTimeOfDay)
constexpr uintptr_t OFF_TOD_SkyParams            = 0x0098;     // SkyParameters (0x88 bytes)
constexpr uintptr_t OFF_TOD_GlobalLightParams    = 0x0120;     // GlobalLightParameters (0x60 bytes)
constexpr uintptr_t OFF_TOD_CloudParams          = 0x0180;     // CloudParameters (0x6C bytes)
constexpr uintptr_t OFF_TOD_BloomParams          = 0x01EC;     // BloomParameters
constexpr uintptr_t OFF_TOD_TonemapParams        = 0x0228;     // TonemapParameters
constexpr uintptr_t OFF_TOD_ColourMatrixParams   = 0x023C;     // ColourMatrixParameters
constexpr uintptr_t OFF_TOD_DOFParams            = 0x0284;     // DOFParameters
constexpr uintptr_t OFF_TOD_LightsBegin          = 0x02D4;     // TimeOfDayLightInfo*
constexpr uintptr_t OFF_TOD_LightsEnd            = 0x02D8;     // TimeOfDayLightInfo*
constexpr uintptr_t SIZE_TOD_LightInfo           = 0x0098;

// AdvancedHealthBehaviour offsets
constexpr uintptr_t OFF_Health_OwnerGO           = 0x0004;     // GameObject*
constexpr uintptr_t OFF_Health_Current           = 0x000C;     // float
constexpr uintptr_t OFF_Health_Max               = 0x0014;     // float
constexpr uintptr_t OFF_Health_InvulnCount       = 0x0020;     // int32_t (BaseHealthBehaviour)
constexpr uintptr_t OFF_Health_Min               = 0x005C;     // float
constexpr uintptr_t OFF_Health_DamageMult        = 0x0190;     // float
constexpr uintptr_t OFF_Health_Invulnerable      = 0x0199;     // uint8_t
constexpr uintptr_t OFF_Health_DevastatorCost    = 0x01B8;     // float
constexpr uintptr_t OFF_Health_CritMassCapacity  = 0x01BC;     // float (extra health above max for Critical Mass)
constexpr uintptr_t OFF_Health_AdrenalineThresh  = 0x01F4;     // float
constexpr uintptr_t OFF_Health_CritMassGain      = 0x021C;     // float
constexpr uintptr_t OFF_Health_CritMassLoss      = 0x0220;     // float

// OnFootCamera offsets
constexpr uintptr_t OFF_Cam_AvatarOffset         = 0x0050;     // float[3]
constexpr uintptr_t OFF_Cam_MaxHeight            = 0x005C;     // float
constexpr uintptr_t OFF_Cam_AnchorPos            = 0x0190;     // float[3] player world anchor
constexpr uintptr_t OFF_Cam_Position             = 0x01E0;     // float[3]
constexpr uintptr_t OFF_Cam_TargetPos            = 0x01EC;     // float[3] look-at target
constexpr uintptr_t OFF_Cam_FinalPos             = 0x0204;     // float[3] third-person camera world pos
constexpr uintptr_t OFF_Cam_Angles               = 0x021C;     // float[3] (pitch/yaw/roll)
constexpr uintptr_t OFF_Cam_Matrix               = 0x02B4;     // 3x3 basis
constexpr uintptr_t OFF_Cam_Aspect               = 0x0BB0;     // float
constexpr uintptr_t OFF_Cam_FovCurrentRad        = 0x0C74;     // float (radians)
constexpr uintptr_t OFF_Cam_FovTargetRad         = 0x0C78;     // float (radians)
constexpr uintptr_t OFF_Cam_FovBlendRate         = 0x0C7C;     // float

// GameObject & GOHTable offsets
constexpr uintptr_t OFF_GO_WorldTransform        = 0x001C;     // Transform* (+0x04..+0x3C = 4x4 matrix)
constexpr uintptr_t OFF_GO_MsgMask               = 0x0040;     // uint64_t 64-bit subscribed message mask
constexpr uintptr_t OFF_GOHTable_EndPtr          = 0xC000;     // uint8_t* end of active slot table (max 6144 slots)

} // namespace GameOffsets
