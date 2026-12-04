#pragma once
#include <windows.h>

// Lightweight, crash-safe, unbuffered file logger.
// Writes PrototypeModMenu.log next to xinput1_3.dll (falls back to %TEMP%).
// Every line is written straight to disk so the log survives a hard crash.
namespace ModLog {

constexpr const char* kModVersion = "1.1.0";

void Init(HMODULE self);        // Safe to call from DllMain (no loader-lock hazards)
void Shutdown();
void Write(const char* fmt, ...);

// Heavier diagnostics - call from the init thread, NOT from DllMain.
void LogEnvironment();          // OS / Wine / exe / d3d9 wrapper / engine dll info
void LogLoadedModules();        // all modules currently in the process

// Crash diagnostics (VEH + unhandled-exception filter).
void InstallCrashHandlers();

// Describes an address as "module.dll+0xOFFSET" into out.
void DescribeAddress(const void* addr, char* out, size_t outSize);

const char* GetLogPath();

} // namespace ModLog
