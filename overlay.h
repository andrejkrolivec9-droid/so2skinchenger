// language: C++, file: overlay.h
#pragma once
#include <windows.h>

namespace overlay {
    bool Init(HWND targetWnd);
    void Shutdown();
    void BeginFrame();
    void EndFrame();
    HWND GetWindow();
}
