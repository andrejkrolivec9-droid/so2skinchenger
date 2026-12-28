// language: C++, file: mem.cpp
#include "mem.h"
#include <cstring>
#include <cstdlib>

namespace mem {
DWORD FindProcess(const wchar_t* name) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{ sizeof(pe) };
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do { if (_wcsicmp(pe.szExeFile, name) == 0) { pid = pe.th32ProcessID; break; } }
        while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

uintptr_t GetModuleBase(DWORD pid, const wchar_t* modName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    MODULEENTRY32W me{ sizeof(me) };
    uintptr_t base = 0;
    if (Module32FirstW(snap, &me)) {
        do { if (_wcsicmp(me.szModule, modName) == 0) { base = (uintptr_t)me.modBaseAddr; break; } }
        while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return base;
}

bool Read(HANDLE h, uintptr_t addr, void* buf, size_t len) {
    SIZE_T n = 0;
    return ReadProcessMemory(h, (LPCVOID)addr, buf, len, &n) && n == len;
}
bool Write(HANDLE h, uintptr_t addr, const void* buf, size_t len) {
    SIZE_T n = 0;
    return WriteProcessMemory(h, (LPVOID)addr, buf, len, &n) && n == len;
}

uintptr_t PatternScan(HANDLE h, uintptr_t base, size_t size, const char* pattern) {
    std::vector<int> pat;
    for (const char* p = pattern; *p; ) {
        if (*p == ' ') { ++p; continue; }
        if (*p == '?') { pat.push_back(-1); ++p; if (*p == '?') ++p; }
        else {
            char hex[3] = { p[0], p[1], 0 };
            pat.push_back((int)strtol(hex, nullptr, 16));
            p += 2;
        }
    }
    if (pat.empty()) return 0;
    std::vector<uint8_t> buf(size);
    SIZE_T read = 0;
    if (!ReadProcessMemory(h, (LPCVOID)base, buf.data(), size, &read)) return 0;
    for (size_t i = 0; i + pat.size() <= read; ++i) {
        bool ok = true;
        for (size_t j = 0; j < pat.size(); ++j) {
            if (pat[j] != -1 && buf[i + j] != (uint8_t)pat[j]) { ok = false; break; }
        }
        if (ok) return base + i;
    }
    return 0;
}

uintptr_t ResolveRip(HANDLE h, uintptr_t hit, int instrLen, int dispOff) {
    int32_t disp = 0;
    if (!Read(h, hit + dispOff, &disp, sizeof(disp))) return 0;
    return hit + instrLen + disp;
}
}
