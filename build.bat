@echo off
setlocal enabledelayedexpansion

REM ========================================
REM   CapturaCore - Build Script
REM ========================================

echo.
echo ========================================
echo   CapturaCore Build Script
echo ========================================
echo.

REM Configuration
set BUILD_TYPE=Release
set QT_PATH=C:\Qt\6.7.3\msvc2019_64

REM Parse arguments
if "%1"=="debug" set BUILD_TYPE=Debug
if "%1"=="clean" (
    echo Cleaning build directory...
    if exist build rmdir /s /q build
    echo Clean complete.
    goto :eof
)
if "%1"=="help" (
    echo Usage:
    echo   build.bat           - Build Release
    echo   build.bat debug     - Build Debug
    echo   build.bat clean     - Clean build directory
    echo   build.bat help      - Show this help
    goto :eof
)

REM Check if Qt exists
echo [1/5] Checking dependencies...
if not exist "%QT_PATH%" (
    echo.
    echo ERROR: Qt not found at %QT_PATH%
    echo.
    echo Please install Qt 6.5+ from: https://www.qt.io/download
    echo.
    echo Or edit build.bat and set QT_PATH to your Qt installation:
    echo   set QT_PATH=C:\Qt\6.5.3\msvc2019_64
    echo.
    pause
    exit /b 1
)
echo Qt found: %QT_PATH%

REM Check if CMake exists
where cmake >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERROR: CMake not found in PATH
    echo.
    echo Please install CMake from: https://cmake.org/download/
    echo Or add Qt's CMake to PATH: %QT_PATH%\..\..\ Tools\CMake_64\bin
    echo.
    pause
    exit /b 1
)
echo CMake found: 
cmake --version | findstr /C:"version"

REM Check if Visual Studio exists
where cl.exe >nul 2>&1
if %ERRORLEVEL% NEQ 0 (
    echo.
    echo WARNING: Visual Studio compiler not found in PATH
    echo.
    echo Please run this script from "Developer Command Prompt for VS 2022"
    echo Or run:
    echo   "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\LaunchDevCmd.bat"
    echo.
    
    REM Try to auto-detect and activate VS
    if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" (
        echo Attempting to activate Visual Studio environment...
        call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvarsall.bat" x64
    ) else if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" (
        echo Attempting to activate Build Tools environment...
        call "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsall.bat" x64
    ) else (
        echo.
        echo ERROR: Could not find Visual Studio or Build Tools
        echo Please install Visual Studio 2022 or Build Tools
        echo.
        pause
        exit /b 1
    )
)
echo Visual Studio compiler found

echo.
echo ========================================
echo Build Type: %BUILD_TYPE%
echo Qt Path: %QT_PATH%
echo ========================================
echo.

REM Configure
echo [2/5] Configuring CMake...
cmake -B build -G "Visual Studio 17 2022" -A x64 ^
  -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
  -DCMAKE_PREFIX_PATH="%QT_PATH%"

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERROR: CMake configuration failed
    echo.
    echo Please check the error messages above.
    echo If Qt is not found, verify QT_PATH in this script.
    echo.
    pause
    exit /b 1
)

echo.
echo [3/5] Building project...
cmake --build build --config %BUILD_TYPE% --parallel

if %ERRORLEVEL% NEQ 0 (
    echo.
    echo ERROR: Build failed
    echo.
    echo Please check the compiler errors above.
    echo Check logs in build directory for details.
    echo.
    pause
    exit /b 1
)

echo.
echo [4/5] Copying Qt DLLs...
REM Copy Qt DLLs to output directory
set OUTPUT_DIR=build\bin\%BUILD_TYPE%
if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%"

copy "%QT_PATH%\bin\Qt6Core.dll" "%OUTPUT_DIR%\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6Gui.dll" "%OUTPUT_DIR%\" >nul 2>&1
copy "%QT_PATH%\bin\Qt6Widgets.dll" "%OUTPUT_DIR%\" >nul 2>&1

REM Copy Qt platform plugin
if not exist "%OUTPUT_DIR%\platforms" mkdir "%OUTPUT_DIR%\platforms"
copy "%QT_PATH%\plugins\platforms\qwindows.dll" "%OUTPUT_DIR%\platforms\" >nul 2>&1

echo Qt runtime files copied

echo.
echo [5/5] Build complete!
echo.
echo ========================================
echo   Build Successful!
echo ========================================
echo.
echo Executable: %OUTPUT_DIR%\CapturaCore.exe
echo.
echo To run the application:
echo   cd %OUTPUT_DIR%
echo   CapturaCore.exe
echo.
echo Or simply:
echo   %OUTPUT_DIR%\CapturaCore.exe
echo.
echo To run tests:
echo   cd build
echo   ctest -C %BUILD_TYPE%
echo.

REM Ask if user wants to run the application
set /p RUN="Run CapturaCore now? (Y/N): "
if /i "%RUN%"=="Y" (
    echo.
    echo Starting CapturaCore...
    start "" "%OUTPUT_DIR%\CapturaCore.exe"
)

endlocal
