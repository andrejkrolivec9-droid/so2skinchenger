@echo off
set IMGUI=imgui
set IMGUI_BACKENDS=imgui\backends
set IMGUI_SRC=imgui\imgui.cpp imgui\imgui_draw.cpp imgui\imgui_tables.cpp imgui\imgui_widgets.cpp

cl /EHsc /O2 /std:c++20 /W3 ^
   /Iimgui /Iimgui\backends ^
   main.cpp mem.cpp overlay.cpp skinchanger.cpp ^
   %IMGUI_SRC% ^
   %IMGUI_BACKENDS%\imgui_impl_win32.cpp ^
   %IMGUI_BACKENDS%\imgui_impl_dx11.cpp ^
   /Fe:so2skinchanger.exe /link d3d11.lib dxgi.lib psapi.lib user32.lib gdi32.lib
if errorlevel 1 ( echo BUILD FAILED & exit /b 1 )
echo BUILD OK: so2skinchanger.exe
