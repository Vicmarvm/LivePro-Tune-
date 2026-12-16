@echo off
echo ===============================================
echo   Compilando LiveTune Pro v4 (VST3 + Standalone)
echo ===============================================
cmake -B build -A x64 -DLIVETUNE_COPY_AFTER_BUILD=ON
if %errorlevel% neq 0 (
    echo [ERROR] Verifica que Visual Studio 2022, CMake y Git esten instalados.
    pause
    exit /b %errorlevel%
)
cmake --build build --config Release
if %errorlevel% neq 0 (
    echo [ERROR] Fallo la compilacion.
    pause
    exit /b %errorlevel%
)
echo.
echo ===============================================
echo   LISTO! El plugin VST3 se instalo en:
echo   C:\Program Files\Common Files\VST3\
echo ===============================================
pause
