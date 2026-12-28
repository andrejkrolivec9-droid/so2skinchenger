// language: C++, file: skinchanger.h
#pragma once
#include <windows.h>
#include <cstdint>

namespace skinchanger {
    bool Init(HANDLE proc, uintptr_t il2cppBase);
    void Tick();
    extern bool Enabled;
}
