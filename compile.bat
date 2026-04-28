@echo off
setlocal

echo.
echo ========================================
echo   CapturaCore - Build com VS 2022
echo ========================================
echo.

REM Activates the Visual Studio Build Tools 2022 environment
echo Ativando Visual Studio Build Tools 2022...
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"

if %ERRORLEVEL% NEQ 0 (
    echo ERRO ao ativar Visual Studio
    pause
    exit /b 1
)

echo Visual Studio ativado! ✓
echo.

REM Configures Qt
set QT_PATH=C:\Qt\6.7.3\msvc2019_64
set BUILD_TYPE=Release

if "%1"=="debug" set BUILD_TYPE=Debug

echo ========================================
echo Qt: %QT_PATH%
echo Build: %BUILD_TYPE%
echo ========================================
echo.

REM Navigates to the project directory
cd /d "%~dp0"

echo [1/3] Configurando CMake...
cmake -B build -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
  -DCMAKE_PREFIX_PATH="%QT_PATH%"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERRO na configuracao
    pause
    exit /b 1
)

echo.
echo [2/3] Compilando...
cmake --build build --config %BUILD_TYPE% --parallel 8

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERRO na compilacao
    pause
    exit /b 1
)

echo.
echo [3/3] Copiando DLLs do Qt...
set OUTPUT_DIR=build\bin\%BUILD_TYPE%

if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%"

copy "%QT_PATH%\bin\Qt6Core.dll" "%OUTPUT_DIR%\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6Gui.dll" "%OUTPUT_DIR%\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6Widgets.dll" "%OUTPUT_DIR%\" >nul 2>&1

if not exist "%OUTPUT_DIR%\platforms" mkdir "%OUTPUT_DIR%\platforms"
copy "%QT_PATH%\plugins\platforms\qwindows.dll" "%OUTPUT_DIR%\platforms\" >nul 2>&1

echo.
echo ========================================
echo   ✓ SUCESSO! Compilacao completa!
echo ========================================
echo.
echo Executavel criado em:
echo %OUTPUT_DIR%\CapturaCore.exe
echo.

REM Ask whether to run it now
set /p RUN="Executar agora? (S/N): "
if /i "%RUN%"=="S" (
    echo.
    echo Iniciando CapturaCore...
    start "" "%OUTPUT_DIR%\CapturaCore.exe"
)

endlocal
