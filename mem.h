// language: C++, file: mem.h
#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <cstdint>
#include <vector>
#include <string>
#include <fstream>

namespace mem {
    DWORD FindProcess(const wchar_t* name);
    uintptr_t GetModuleBase(DWORD pid, const wchar_t* modName);
    bool Read(HANDLE h, uintptr_t addr, void* buf, size_t len);
    bool Write(HANDLE h, uintptr_t addr, const void* buf, size_t len);
    uintptr_t PatternScan(HANDLE h, uintptr_t base, size_t size, const char* pattern);
    uintptr_t ResolveRip(HANDLE h, uintptr_t hit, int instrLen, int dispOff);
}
