# Prototype (2009) Mod Menu & Windows 8/10/11 Low-FPS Fix

Native x86 in-game mod menu (`xinput1_3.dll` proxy + ImGui DX9 overlay) for **Prototype (2009)** (`prototypef.exe` / `prototypeenginef.dll`), built to work seamlessly alongside **DXVK** (`d3d9.dll`) and existing widescreen/FOV patches.

## Features

- **God Mode:** Invulnerability and continuous health protection exclusively for Alex (`PrototypeHealthBehaviour`) that refills the HUD health bar without affecting enemies/monsters, immediately restoring normal vulnerability when disabled.
- **Unlimited Power:**
  - **Infinite Critical Mass (Free Devastators):** Zero Devastator health/mass cost and no passive Critical Mass drain while maintaining Critical Mass at full without overriding normal combat vulnerability when God Mode is off.
  - **Instant Charged Attacks (No Hold Delay):** Zeroes out hold-to-charge duration timers on heavy charged attacks (Claws Groundspike, Hammerfist charge slams, Whipfist long-range grabs, Musclemass) so they charge to `1.0` immediately on button press.
  - **Removed Features (`Infinite EP` & `Unlock & Activate All Powers / Upgrades`):**
    - **`Infinite EP (Evolution Points)`** was removed because the EP property-store hook was unstable/broken, and killing enemies/infected in Prototype already awards huge amounts of EP naturally.
    - **`Unlock & Activate All Powers / Upgrades`** was removed because auto-unlocking all powers and upgrades in memory causes softlocks during early story mission upgrade tutorials.
- **Movement & Combat Power:**
  - **Jump Height Multiplier (`1.0x - 100.0x`):** Scales Alex's vertical jump velocity with one-click reset.
  - **Punch / Attack Power (`1.0x - 500.0x`):** Scales Alex's attack damage against enemies and vehicles with one-click reset, without increasing incoming damage. *(Note: Its effect is inconsistent across enemy types — it works best on heavy armor/tanks; see Known Limitations below.)*
- **World & AI Controls:**
  - **No Police / Military:** Sets military/police to treat Alex as an ally, disables suspicion, and clears/disables Strike Teams.
  - **No Vehicles:** Caps ambient traffic vehicle spawns to zero (`0`) with instant restore when disabled.
  - **No NPCs:** Caps ambient pedestrian and infected crowd spawns to zero (`0`) with instant restore when disabled.
- **Remote Car & Tank Control (`F7`):** Stand near any car or tank (civilian street cars or military tanks/APCs) and press **`F7`** (or click the UI button) to drive it remotely from outside (`W/A/S/D` drive/steer, `Shift` boost, `Space` brake, `F7` release and exit beside the vehicle) with optional follow camera, configurable max speed, and steering turn rate.
- **Unlimited Ammo (Picked-Up Weapons Compatible):** Activates the engine's global infinite clip system so picked-up rifles, grenade launchers, rocket launchers, and vehicle weapons fire without running out of ammo.
- **Time Changer:** Set Time of Day (`0.00h` - `24.00h`), freeze/unfreeze the clock, adjust time progression speed, and jump to Dawn/Noon/Sunset/Night presets.
- **FOV Changer:** Live chase-camera FOV slider (`40 deg` - `120 deg`) applied directly to the active `OnFootCamera` projection without overwriting DXVK.
- **FPS Camera (First-Person Mode):** Stabilized first-person camera at Alex's eye level with optional player-body hiding, configurable Eye Height and Forward Offset sliders, full FOV compatibility, and instant third-person restore when turned off.
- **Photo Mode (`F9`, rebindable) & Clean PNG Screenshots (`F8`):** Press **`F9`** (or any custom key bound via the Camera / FOV tab or `PhotoModeHotkey` in `PrototypeModMenu.ini`) to toggle Photo Mode, freezing the game world simulation mid-action (`GameflowPause`) with free-fly camera controls (`W/A/S/D`, `E/Q`, Right-Mouse Drag / Arrow keys, `Shift`/`Ctrl` speed), optional Game HUD hiding, and full-resolution `.png` screenshot capture saved to `Screenshots\` when pressing **`F8`** (excluding the mod menu UI).
- **Dual UI Styles (Trainer Sidebar Default + Classic Window):**
  - **Trainer Sidebar UI (Default):** Compact, left-anchored Prototype red-and-black sidebar trainer with bold crimson header banner, breadcrumb bar, item counter, inline color pickers, and full **Keyboard** (`Arrow Keys` / `Numpad 8/2/4/6`, `Enter` / `Numpad 5`, `Backspace` / `Numpad 0`, hold `Shift` for 5x faster slider steps) + **Mouse** (hover, click, right-click to go back, draggable header) navigation.
  - **Classic Window UI:** Original multi-tab ImGui window layout — switch between Trainer Sidebar and Classic anytime under **UI & Settings** (or the quick toggle button in Classic mode).
- **Font Color & UI Scaling (Both UIs):**
  - **Font Color:** 6 built-in presets (*Crisp White*, *Prototype Crimson*, *Amber Gold*, *Tactical Green*, *Ice Cyan*, *Silver Mist*) plus a full **Custom RGB** color picker — applies to both the Trainer Sidebar UI and the Classic Window UI.
  - **UI Scale (`0.75x - 1.75x`):** Live scaling slider with one-click reset (`1.00x`) for 720p, 1080p, 1440p, and 4K displays, persisted in `PrototypeModMenu.ini`.
- **7-Language Menu UI:** Instant in-game switching between **English**, **Arabic (Egypt)** (with contextual glyph shaping and RTL reordering), **Russian**, **German**, **Spanish**, **Hindi (India)**, and **Portuguese**, persisted in `PrototypeModMenu.ini`.
- **High-FPS Mouse Fix & Optional Smooth Frame Cap:**
  - Prototype (2009) can develop mouse lag, delay, or camera stutter when running above ~66.6 FPS.
  - The built-in **High-FPS Mouse Fix** uses 1-frame-in-flight `D3DQUERYTYPE_EVENT` GPU sync (without overriding your VSync setting) so mouse aiming stays responsive with zero input delay, plus an **Optional Smooth FPS Cap** (`0 = Off`, or `30 - 300 FPS` with quick `60` / `66` / `120` / `144` presets) using `timeBeginPeriod(1)` + hybrid QPC spin-wait pacing.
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

1. Copy `xinput1_3.dll` (built from `build/Release/xinput1_3.dll` or `build_win32/Release/xinput1_3.dll`) into your **Prototype** game root folder next to `prototypef.exe` and `prototypeenginef.dll`.
2. Leave your existing DXVK `d3d9.dll` untouched; the mod hooks Direct3D 9 through `xinput1_3.dll` and forwards all XInput calls to Windows `System32\xinput1_3.dll`.
3. Launch `prototypef.exe`.
4. Press **`Insert`** in-game to open or close the Mod Menu overlay (opens in the **Trainer Sidebar UI** by default; switch to Classic UI, change Language, Font Color, or UI Scale inside **UI & Settings**).
5. See `INSTRUCTIONS - التعليمات - Инструкция - Anleitung - Instrucciones - निर्देश - Instruções.txt` for a multilingual quick-start guide, hotkeys, and controls.

### What you need (and don't need)

- **Required:** only `xinput1_3.dll` (the mod). It creates `PrototypeModMenu.ini` (settings), `PrototypeModMenu.log` (log) and the `Screenshots\` / `TimeCyclePresets\` folders by itself.
- **Not required (and recommended to remove if already installed):** the external `_Fix` folder (HID fix is built in), and any other third-party FPS fix DLLs/scripts you previously installed. **Back up** any existing FPS fix files and remove them from the game folder so this mod's built-in FPS fix can take full effect without conflicts. If you are not sure which files belong to an older FPS fix, search on Google or ask AI before deleting anything. The resolution / FOV `prototypeenginef.dll` patches are optional extras; the mod works with both the original `prototypeenginef.dll` and those patched ones.
- **Compatibility:** works on any version of Prototype (2009). Note that a **DRM-free** build *might* (again, *might*) give better or more consistent results than DRM-wrapped builds. If a modified or unrecognized `prototypeenginef.dll` build is detected, the mod safely disables the engine cheats instead of crashing, shows a message on screen, and records the details in the log while keeping the menu, FPS fix, and screenshots working.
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
- **Engine build verification:** before any engine hook is installed, the PE header and the first bytes of all 40 engine functions the mod uses are compared with the verified build. A mismatch disables the engine features (no blind patching of the wrong code).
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

- Because `xinput1_3.dll` is an unsigned 32-bit DLL proxy that uses `MinHook` for in-process Direct3D 9 / DirectInput8 / engine hooking, `GetAsyncKeyState` for hotkeys (`Insert`, `F7`, `F8`, `F9`), and WIC for `F8` Photo Mode `.png` screenshots, some heuristic antivirus engines (such as Bkav `BScope.TrojanPSW.Salat`) may flag it as a **false positive**.
- The DLL has **zero** networking imports or internet code. You can inspect every source file in `mod_src/` and compile `xinput1_3.dll` yourself from source using the CMake steps above.

## Open Source & License (MIT)

- This mod is **100% open source** under the **MIT License**.
- You are free to **fork**, **edit**, **customize**, and redistribute your own builds or improvements on GitHub: https://github.com/akaSensin/Prototype-1-All-in-1-Mod-menu

## Known Limitations & Future Updates

- **Remote Car & Tank Control (`F7`):** Cars and tanks can look goofy/janky when driven remotely, and sometimes you have to press `F7` a few times to grab a vehicle (occasionally it can even freeze Alex's movement while no valid vehicle is nearby — just press `F7` again to release). **Prototype (2009)** was never designed to support remote external vehicle control, so this behavior is expected.
- **Instant Charged Attacks + High Jump:** Using **Instant Charged Attacks (No Hold Delay)** together with high Jump Height Multipliers (or jumping in general) can look weird or trigger instant jump-charge behavior. If you don't want that, simply disable **Instant Charged Attacks**.
- **Time Changer:** Changing or freezing the time of day normally does **not** softlock the game, though in rare mission triggers it *might* cause a softlock. If a mission objective stalls, turn off/reset the Time override.
- **Unkillable Enemies / Hunters During Missions:** In certain story situations, specific enemies (such as Hunters) will stop taking lethal damage because the game requires you to complete a scripted mission objective first. Keep playing and complete the current objective so they can be killed normally.
- **Punch / Attack Power (`1.0x - 500.0x`):** This slider is inconsistent in how strongly it affects different targets — it is most noticeable against tanks/armor, while on some enemies it may not feel as massive as the `500x` number suggests. Try it out: if you notice a helpful difference keep it high, otherwise leave it low/off (it does not hurt gameplay). Because Prototype (2009) is an old game with no complete public offset documentation for every system, this may be revisited in a future update (or feel free to donate if you'd like to help fund more AI tokens for future fixes).
- **FPS Camera:** The first-person camera is not perfect because **Prototype (2009)** was never designed with this type of camera in mind. I might try to enhance it and look for better ways to improve it in future updates.
- **Camera Angle & Framing:** The custom camera angle/framing controls are almost near broken (most people probably won't use them), though I might try to improve them in the future too.
- **TimeCycle Editor:** The TimeCycle Editor is not that great because it is hard to control (and most people won't use it), though I might look into it in the future as well — or you can check out the open-source code or use AI to help you build your own custom fork of the mod.
- **AI-Assisted Development & Stability:** This mod was built with AI assistance, so it isn't perfect in every edge case, but in 15-20+ minute gameplay tests it has been stable with no crashes. Since the mod is 100% open source on GitHub, you can inspect the code and even ask AI how to customize or improve it for yourself.
- **Check Back for Updates:** Always feel free to check back on my page every **3 days or a week** (or use the **Update** tab inside the mod menu) — I might post updates or bug fixes.

## Credits

Made by sensin
Itssensin on Nexus Mods
- Nexus Mods: https://www.nexusmods.com/profile/Itssensin/mods
- My Links: https://bio.site/Sensin.mod
- GitHub: https://github.com/akaSensin/Prototype-1-All-in-1-Mod-menu
