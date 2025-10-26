@echo off
rem cd "D:\GitHub\CubedCube"
cd /d "%~dp0"

rem https://github.com/dolphin-emu/dolphin/blob/master/Source/Core/Core/Config/GraphicsSettings.cpp
rem Ejecuta Dolphin con el archivo .dol y establece el tamaño de la ventana
rem start "" "D:\GameCube\Dolphin-x64\Dolphin.exe" "--exec=D:\GitHub\CubedCube\CubedCube.dol"^
start "" "D:\GameCube\Dolphin-x64\Dolphin.exe" "--exec=%~dp0CubedCube.dol"^
 --config=Graphics.Settings.ShowFPS=True^
 --batch 

exit
