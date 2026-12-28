// language: C++, file: main.cpp
// SkinChanger only — MuMu 12, auto-detect process
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <imgui.h>
#include "mem.h"
#include "overlay.h"
#include "skinchanger.h"

#pragma comment(lib, "psapi.lib")

static DWORD FindGameProcess() {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{ sizeof(pe) };
    DWORD bestPid = 0;
    SIZE_T bestMem = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (wcsstr(pe.szExeFile, L"MuMu") == nullptr) continue;
            HANDLE h = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pe.th32ProcessID);
            if (!h) continue;
            PROCESS_MEMORY_COUNTERS pmc{};
            if (GetProcessMemoryInfo(h, &pmc, sizeof(pmc)) && pmc.WorkingSetSize > bestMem) {
                bestMem = pmc.WorkingSetSize;
                bestPid = pe.th32ProcessID;
            }
            CloseHandle(h);
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return bestPid;
}

int APIENTRY WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    DWORD pid = FindGameProcess();
    if (!pid) {
        MessageBoxW(nullptr, L"MuMu game process not found. Start MuMu 12 + So2 first.", L"SkinChanger", MB_ICONERROR);
        return 1;
    }
    HANDLE proc = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION, FALSE, pid);
    if (!proc) {
        MessageBoxW(nullptr, L"OpenProcess failed. Run as administrator.", L"SkinChanger", MB_ICONERROR);
        return 1;
    }
    uintptr_t base = mem::GetModuleBase(pid, L"libil2cpp.so");
    if (!base) base = mem::GetModuleBase(pid, L"libunity.so");
    if (!base) base = mem::GetModuleBase(pid, L"libmain.so");
    if (!base) {
        MessageBoxW(nullptr, L"libil2cpp.so not found.", L"SkinChanger", MB_ICONERROR);
        return 1;
    }

    HWND target = FindWindowW(nullptr, L"MuMu Player");
    if (!target) target = FindWindowW(nullptr, nullptr);
    if (!target) {
        MessageBoxW(nullptr, L"MuMu window not found.", L"SkinChanger", MB_ICONERROR);
        return 1;
    }
    if (!overlay::Init(target)) {
        MessageBoxW(nullptr, L"Overlay init failed.", L"SkinChanger", MB_ICONERROR);
        return 1;
    }

    skinchanger::Init(proc, base);

    bool running = true;
    while (running) {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        overlay::BeginFrame();
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("SkinChanger")) {
                ImGui::MenuItem("Enabled", nullptr, &skinchanger::Enabled);
                if (ImGui::MenuItem("Exit")) running = false;
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }
        skinchanger::Tick();
        overlay::EndFrame();
        Sleep(1);
    }

    overlay::Shutdown();
    CloseHandle(proc);
    return 0;
}
