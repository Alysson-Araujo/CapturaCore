@echo off
setlocal enabledelayedexpansion

REM ========================================
REM   CapturaCore - Simple Build Script
REM   Tenta encontrar Visual Studio automaticamente
REM ========================================

echo.
echo ========================================
echo   CapturaCore - Build Simples
echo ========================================
echo.

REM Configuration
set BUILD_TYPE=Release
set QT_PATH=C:\Qt\6.7.3\msvc2019_64

REM Parse arguments
if "%1"=="debug" set BUILD_TYPE=Debug

REM Check Qt
echo [1/4] Verificando Qt...
if not exist "%QT_PATH%" (
    echo ERRO: Qt nao encontrado em %QT_PATH%
    echo.
    echo Edite este script e ajuste QT_PATH
    pause
    exit /b 1
)
echo Qt OK: %QT_PATH%

REM Check CMake
echo.
echo [2/4] Verificando CMake...
where cmake >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo ERRO: CMake nao encontrado
    echo Instale CMake ou adicione ao PATH
    pause
    exit /b 1
)
echo CMake OK

REM Find and activate Visual Studio
echo.
echo [3/4] Procurando Visual Studio...

REM Check if already in VS environment
where cl.exe >nul 2>&1
if %ERRORLEVEL% EQU 0 (
    echo Visual Studio JA ATIVO! ✓
    goto :build
)

echo Visual Studio nao esta no PATH, procurando instalacao...

REM Try to find VS in common locations
set VS_FOUND=0

REM Check VS 2022 Community
if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    echo Encontrado: VS 2022 Community
    call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
    set VS_FOUND=1
    goto :check_activated
)

REM Check VS 2022 Professional
if exist "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" (
    echo Encontrado: VS 2022 Professional
    call "C:\Program Files\Microsoft Visual Studio\2022\Professional\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
    set VS_FOUND=1
    goto :check_activated
)

REM Check VS 2022 Enterprise
if exist "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" (
    echo Encontrado: VS 2022 Enterprise
    call "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
    set VS_FOUND=1
    goto :check_activated
)

REM Check VS 2022 Build Tools
if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    echo Encontrado: VS 2022 Build Tools
    call "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
    set VS_FOUND=1
    goto :check_activated
)

REM Check VS 2019 (fallback)
if exist "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat" (
    echo Encontrado: VS 2019 Community
    call "C:\Program Files (x86)\Microsoft Visual Studio\2019\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
    set VS_FOUND=1
    goto :check_activated
)

REM VS not found
if %VS_FOUND% EQU 0 (
    echo.
    echo ========================================
    echo   VISUAL STUDIO NAO ENCONTRADO!
    echo ========================================
    echo.
    echo Por favor instale uma das opcoes:
    echo.
    echo 1. Visual Studio 2022 Community ^(IDE completa^)
    echo    https://visualstudio.microsoft.com/pt-br/downloads/
    echo.
    echo 2. Build Tools for Visual Studio 2022 ^(so compilador^)
    echo    https://aka.ms/vs/17/release/vs_BuildTools.exe
    echo.
    echo Durante a instalacao, selecione:
    echo    "Desenvolvimento para desktop com C++" ou
    echo    "Desktop development with C++"
    echo.
    echo Veja INSTALL_VISUAL_STUDIO.md para mais detalhes
    echo.
    echo ========================================
    echo.
    pause
    exit /b 1
)

:check_activated
REM Verify activation worked
where cl.exe >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo AVISO: Encontrei VS mas nao consegui ativar automaticamente
    echo.
    echo Por favor execute este script de dentro do:
    echo   "Developer Command Prompt for VS 2022"
    echo.
    echo Ou execute manualmente:
    for %%i in (Community Professional Enterprise BuildTools) do (
        if exist "C:\Program Files\Microsoft Visual Studio\2022\%%i\VC\Auxiliary\Build\vcvars64.bat" (
            echo   "C:\Program Files\Microsoft Visual Studio\2022\%%i\VC\Auxiliary\Build\vcvars64.bat"
        )
    )
    echo.
    pause
    exit /b 1
)

echo Visual Studio ATIVADO! ✓

:build
echo.
echo ========================================
echo   Compilando...
echo ========================================
echo.
echo Build Type: %BUILD_TYPE%
echo Qt Path: %QT_PATH%
echo.

REM Create build directory
if not exist build mkdir build

REM Configure with CMake
echo [4/4] Configurando CMake...
cmake -B build -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
  -DCMAKE_PREFIX_PATH="%QT_PATH%"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERRO na configuracao do CMake
    echo Verifique os erros acima
    pause
    exit /b 1
)

echo.
echo Compilando o projeto...
cmake --build build --config %BUILD_TYPE% --parallel 8

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERRO na compilacao
    echo Verifique os erros acima
    pause
    exit /b 1
)

REM Copy Qt DLLs
echo.
echo Copiando DLLs do Qt...
set OUTPUT_DIR=build\bin\%BUILD_TYPE%
if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%"

copy "%QT_PATH%\bin\Qt6Core.dll" "%OUTPUT_DIR%\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6Gui.dll" "%OUTPUT_DIR%\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6Widgets.dll" "%OUTPUT_DIR%\" >nul 2>&1

if not exist "%OUTPUT_DIR%\platforms" mkdir "%OUTPUT_DIR%\platforms"
copy "%QT_PATH%\plugins\platforms\qwindows.dll" "%OUTPUT_DIR%\platforms\" >nul 2>&1

echo.
echo ========================================
echo   SUCESSO! Compilacao completa!
echo ========================================
echo.
echo Executavel: %OUTPUT_DIR%\CapturaCore.exe
echo.

REM Ask to run
set /p RUN="Executar CapturaCore agora? (S/N): "
if /i "%RUN%"=="S" (
    echo.
    echo Iniciando CapturaCore...
    start "" "%OUTPUT_DIR%\CapturaCore.exe"
)

endlocal
