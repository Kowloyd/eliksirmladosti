@echo off
rem Treba: Visual Studio 2022 (Desktop development with C++) i Git
cd /d "%~dp0"
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 || goto err
cmake --build build --config Release --parallel || goto err
echo.
echo GOTOVO. Kopiraj folder:
echo   %~dp0build\LXRX_artefacts\Release\VST3\LXR-X.vst3
echo u  C:\Program Files\Common Files\VST3
pause
exit /b 0
:err
echo Build nije uspio - pogledaj poruku iznad.
pause
exit /b 1
