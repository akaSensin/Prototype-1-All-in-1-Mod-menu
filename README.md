# Prototype (2009) Mod Menu & Windows 8/10/11 Low-FPS Fix

Native x86 in-game mod menu (`xinput1_3.dll` proxy + ImGui DX9 overlay) for **Prototype (2009)** (`prototypef.exe` / `prototypeenginef.dll`), built to work seamlessly alongside **DXVK** (`d3d9.dll`) and existing widescreen/FOV patches.

## Features

- **God Mode:** Invulnerability and continuous health protection for Alex that immediately refills the HUD health bar and notifies the UI without breaking mission progression or enemy damage.
- **Unlimited Power:**
  - **Infinite Critical Mass:** Zero Devastator health cost and no Critical Mass drain so Devastators can be used freely.
  - **Instant Power Charge:** Eliminates charge-up delay for Whipfist, Hammerfist, Claws, and Groundspike.
  - **Unlock & Activate All Powers / Upgrades:** Unlocks, acquires, applies, and activates all 484 unlockable entries in-memory on demand.
- **Movement & Combat Power:**
  - **Jump Height Multiplier (`1.0x - 100.0x`):** Scales Alex's vertical jump velocity with one-click reset.
  - **Punch / Attack Power (`1.0x - 500.0x`):** Multiplies Alex's melee and attack damage against enemies and vehicles with one-click reset, without increasing incoming damage.
- **World & AI Controls:**
  - **No Police / Military:** Sets military/police to treat Alex as an ally, disables suspicion, and clears/disables Strike Teams.
  - **No Vehicles:** Caps ambient traffic vehicle spawns to zero (`0`) with instant restore when disabled.
  - **No NPCs:** Caps ambient pedestrian and infected crowd spawns to zero (`0`) with instant restore when disabled.
- **Remote Car & Tank Control (`F7`):** Stand near any car or tank (civilian street cars or military tanks/APCs) and press **`F7`** (or click the UI button) to drive it remotely from outside (`W/A/S/D` drive/steer, `Shift` boost, `Space` brake, `F7` release and exit beside the vehicle) with optional follow camera, configurable max speed, and steering turn rate.
- **Unlimited Ammo (Picked-Up Weapons Compatible):** Activates the engine's global infinite clip system so picked-up rifles, grenade launchers, rocket launchers, and vehicle weapons fire without running out of ammo.
- **Time Changer:** Set Time of Day (`0.00h` - `24.00h`), freeze/unfreeze the clock, adjust time progression speed, and jump to Dawn/Noon/Sunset/Night presets.
- **FOV Changer:** Live chase-camera FOV slider (`40 deg` - `120 deg`) applied directly to the active `OnFootCamera` projection without overwriting DXVK.
- **FPS Camera (First-Person Mode):** Stabilized first-person camera at Alex's eye level with optional player-body hiding, configurable Eye Height and Forward Offset sliders, full FOV compatibility, and instant third-person restore when turned off.
- **Photo Mode & Clean PNG Screenshots (`F8`):** Freezes the game world simulation mid-action (`GameflowPause`) with free-fly camera controls (`W/A/S/D`, `E/Q`, Right-Mouse Drag / Arrow keys, `Shift`/`Ctrl` speed), optional Game HUD hiding, and full-resolution `.png` screenshot capture saved to `Screenshots\` when pressing **`F8`** (excluding the mod menu UI).
- **Bilingual Menu UI:** Instant switch between **English** and **Egyptian Arabic** (`PrototypeModMenu.ini` persisted) with contextual Arabic glyph shaping and RTL rendering.
- **Camera Angle & Framing Controls:** Live pitch and yaw angle offsets, camera distance, max height, and avatar offset (`X / Y / Z`) overrides, plus a reset button.
- **Live TimeCycle Editor (`TimeOfDayManager`):**
  - **Sun & Sky:** Live `SkyEval` override for Sun Disc colour/size/strength, Sun Glow size/strength, Sky colour, Horizon colour/size, Decay colour, and Star strength.
  - **Directional Key Light & Reflections:** Key light colour, Sun Euler angle, **Reflection / Specular Intensity (`specIntensity`)**, Prop light intensity, and Shadow intensity.
  - **Atmosphere & Ambient:** Live `GlobalLightEval` override for Fog colour/density/max density/half-height, scatter density/distance, Hemisphere Upper/Lower ambient colours, Clear/Midground colours, and Desaturation distance.
  - **Clouds & Post-FX:** Live `CloudEval` override for Cloud low/high/sun colours & opacity, Bloom strength/cutoff/power/brightness/contrast/saturation/hue/tint, Tonemap exposure/average luminance, Screen Color Grading (`ColourMatrix` brightness/contrast/saturation/hue/tint), and film grain.
  - **Presets:** Capture current in-game TimeCycle values and save/load presets under `TimeCyclePresets\`.
- **Built-in Windows 8 / 10 / 11 Low-FPS HID Fix:**
  - Prototype's Titanium engine enumerates and polls every DirectInput / HID collection (including `HID-compliant consumer control device` and vendor-defined collections), which stalls modern Windows systems around 20-25 FPS.
  - The mod filters out offending consumer-control and vendor-defined HID collections in-process via `IDirectInput8A::EnumDevices` and `SetupAPI` hooks with no Administrator rights required.
  - You do **not** need the external `_Fix` script folder when using this mod - the fix is built in.

## Installation

1. Copy `xinput1_3.dll` (built from `mod_src/build/Release/xinput1_3.dll`) into your **Prototype** game root folder next to `prototypef.exe` and `prototypeenginef.dll`.
2. Leave your existing DXVK `d3d9.dll` untouched; the mod hooks Direct3D 9 through `xinput1_3.dll` and forwards all XInput calls to Windows `System32\xinput1_3.dll`.
3. Launch `prototypef.exe`.
4. Press **`Insert`** in-game to open or close the Mod Menu overlay.

### What you need (and don't need)

- **Required:** only `xinput1_3.dll` (the mod). It creates `PrototypeModMenu.ini` (settings), `PrototypeModMenu.log` (log) and the `Screenshots\` / `TimeCyclePresets\` folders by itself.
- **Not required:** the `_Fix` folder (HID fix is built in), and the resolution / FOV `prototypeenginef.dll` patches. Those patches are optional extras that change resolution/FOV support; the mod works with the original `prototypeenginef.dll` and with those patched ones (they share the same code, only data differs).
- **Compatibility:** works on any version of Prototype (2009). If a modified or unrecognized `prototypeenginef.dll` build is detected, the mod safely disables the engine cheats instead of crashing, shows a message on screen, and records the details in the log while keeping the menu, FPS fix, and screenshots working.
- The game needs 32-bit Direct3D 9 and the DirectX 9 runtime (`d3dx9_*.dll`). The mod forwards controller input to the system `xinput1_3.dll`, falling back to `xinput1_4.dll` / `xinput9_1_0.dll` when the DirectX June 2010 runtime is not installed.

## Log file & troubleshooting

The mod writes **`PrototypeModMenu.log`** next to `xinput1_3.dll` every time the game starts. The previous session is kept as `PrototypeModMenu.previous.log`, so a crash log is not overwritten by the next launch. (If the game folder is read-only, the log is written to `%TEMP%\PrototypeModMenu.log`.)

It records:

- mod version, Windows version (and WINE/Proton if detected), RAM, the game `.exe` / `prototypeenginef.dll` build info and the `d3d9.dll` in use (DXVK / system),
- every hook that was installed (or failed) and the HID devices that the FPS fix filtered,
- Direct3D 9 device creation / `Reset` (resolution, windowed, MSAA), menu/ImGui initialisation, a list of every module loaded in the process (to spot conflicting overlays),
- a `heartbeat` line every 30 s with FPS and the active cheats,
- **crashes:** access violations and other fatal exceptions are logged with the faulting module + offset, registers and a stack scan, even when the crash is in the game or a driver and not in the mod.

**If the game crashes, please send `PrototypeModMenu.log` (and `PrototypeModMenu.previous.log` if you relaunched).** To check whether the mod is the cause, delete `xinput1_3.dll` - if the crash is still there, it is not the mod.

> `prototypef_d3d9.log` is **not** from this mod - it is written by the DXVK `d3d9.dll`.

## Stability / crash protection

- **No second Direct3D device:** the overlay hooks the device the *game itself* creates (`IDirect3D9::CreateDevice`). A temporary dummy device is only used as a fallback if the game's device was created before the mod loaded.
- **Engine build verification:** before any engine hook is installed, the PE header and the first bytes of all 35 engine functions the mod uses are compared with the verified build. A mismatch disables the engine features (no blind patching of the wrong code).
- **All-or-nothing hooks:** if any engine hook fails, all engine hooks are rolled back.
- **Per-frame firewall:** the mod's per-frame code runs behind an exception guard; after repeated faults it switches itself off and the game keeps running.
- **Clean exit:** when the process ends, the mod only saves settings and flushes the log (no unsafe teardown while the loader lock is held).
- **Initialisation is isolated and waits up to 60 s** for slow launchers instead of giving up after 5 s.

## Building from Source

Requires CMake 3.20+ and Visual Studio (MSVC x86 toolset).

```powershell
cmake -S mod_src -B mod_src/build -A Win32
cmake --build mod_src/build --config Release
```

## Legal Disclaimer & Official Purchase Links

- This project is an independent, fan-made runtime mod (`xinput1_3.dll` proxy) created for educational and single-player customization purposes.
- It does **not** contain, distribute, or modify any copyrighted game assets or binaries, does **not** include any reverse-engineered source code from Activision or Radical Entertainment, and does **not** bypass DRM or copy protection.
- You **must own a legitimate, legally purchased copy of Prototype (2009)** to use this mod. Support the official release:
  - **Steam:** https://store.steampowered.com/app/10150/Prototype/
  - **Source Repository:** https://github.com/akaSensin/Prototype-1-All-in-1-Mod-menu

## Antivirus / VirusTotal False Positive Note

- Because `xinput1_3.dll` is an unsigned 32-bit DLL proxy that uses `MinHook` for in-process Direct3D 9 / DirectInput8 / engine hooking, `GetAsyncKeyState` for hotkeys (`Insert`, `F7`, `F8`), and WIC for `F8` Photo Mode `.png` screenshots, some heuristic antivirus engines (such as Bkav `BScope.TrojanPSW.Salat`) may flag it as a **false positive**.
- The DLL has **zero** networking imports or internet code. You can inspect every source file in `mod_src/` and compile `xinput1_3.dll` yourself from source using the CMake steps above.

## Open Source & License (MIT)

- This mod is **100% open source** under the **MIT License**.
- You are free to **fork**, **edit**, **customize**, and redistribute your own builds or improvements on GitHub: https://github.com/akaSensin/Prototype-1-All-in-1-Mod-menu

## Known Limitations & Future Updates

- **FPS Camera:** The first-person camera is not perfect because **Prototype (2009)** was never designed with this type of camera in mind. I might try to enhance it and look for better ways to improve it in future updates.
- **Camera Angle & Framing:** The custom camera angle/framing controls are almost near broken (most people probably won't use them), though I might try to improve them in the future too.
- **TimeCycle Editor:** The TimeCycle Editor is not that great because it is hard to control (and most people won't use it), though I might look into it in the future as well â€” or you can check out the open-source code or use AI to help you build your own custom fork of the mod.
- **Check Back for Updates:** Always feel free to check back on my page every **3 days or a week** if you want â€” I might update the mods or fix bugs.

## Credits

Made by sensin or akasensin on GitHub
Link: https://bio.site/Sensin.mod
