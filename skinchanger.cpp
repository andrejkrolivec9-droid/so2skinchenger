// language: C++, file: skinchanger.cpp
// external skin changer — reads skin table, writes active skin pointer
// offsets from auron-001/so2-dump (1.2.0); adjust if count looks like garbage
#include "skinchanger.h"
#include "mem.h"
#include <imgui.h>
#include <vector>
#include <string>
#include <fstream>
#include <cstdio>

namespace skinchanger {
bool Enabled = true;

static HANDLE g_proc = nullptr;
static uintptr_t g_base = 0;
static uintptr_t g_skinTable = 0;
static uintptr_t g_activePtr = 0;
static uint32_t g_count = 0;
static int g_selected = -1;

// example layout — replace with real SkinData from dump if count is wrong
struct SkinEntry {
    uint32_t skinId;
    uint32_t weaponId;
    char name[32];
};
static std::vector<SkinEntry> g_entries;

bool Init(HANDLE proc, uintptr_t il2cppBase) {
    g_proc = proc;
    g_base = il2cppBase;
    return true;
}

// find table by scanning module for a plausible count + entries
static uintptr_t FindSkinTable() {
    // try patterns.txt first
    std::ifstream f("patterns.txt");
    if (f) {
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty() || line[0] == '#') continue;
            char n[64]{}, pat[256]{}; int il=0, doff=0;
            if (sscanf_s(line.c_str(), "%63s %255s %d %d", n, (unsigned)sizeof(n), pat, (unsigned)sizeof(pat), &il, &doff) != 4)
                continue;
            if (strcmp(n, "skin_table") != 0) continue;
            uintptr_t hit = mem::PatternScan(g_proc, g_base, 0x4000000, pat);
            if (hit) return mem::ResolveRip(g_proc, hit, il, doff);
        }
    }
    return 0;
}

void Tick() {
    if (!Enabled) return;
    if (!g_skinTable) {
        g_skinTable = FindSkinTable();
        if (!g_skinTable) return;
        mem::Read(g_proc, g_skinTable, &g_count, sizeof(g_count));
        if (g_count == 0 || g_count > 20000) { g_count = 0; g_skinTable = 0; return; }
        g_entries.resize(g_count);
        if (!mem::Read(g_proc, g_skinTable + 4, g_entries.data(), g_entries.size() * sizeof(SkinEntry))) {
            g_count = 0; g_skinTable = 0; return;
        }
    }

    if (ImGui::Begin("Skin Changer")) {
        ImGui::Text("entries: %u", g_count);
        if (ImGui::BeginChild("skins", ImVec2(0, 300), true)) {
            for (uint32_t i = 0; i < g_count; ++i) {
                char label[64];
                snprintf(label, sizeof(label), "%u  w=%u  %s", i, g_entries[i].weaponId, g_entries[i].name);
                if (ImGui::Selectable(label, g_selected == (int)i)) {
                    g_selected = (int)i;
                    uintptr_t entryAddr = g_skinTable + 4 + (uintptr_t)i * sizeof(SkinEntry);
                    if (g_activePtr) mem::Write(g_proc, g_activePtr, &entryAddr, sizeof(entryAddr));
                }
            }
            ImGui::EndChild();
        }
    }
    ImGui::End();
}
}
