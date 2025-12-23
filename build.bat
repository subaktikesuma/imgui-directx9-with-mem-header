@echo off
setlocal enabledelayedexpansion

set "PROJECT_DIR=%~dp0"
set "BUILD_DIR=%PROJECT_DIR%build"
set "OUTPUT_DIR=%PROJECT_DIR%outputs"

if "%1"=="" goto usage
if /i "%1"=="build" goto build
if /i "%1"=="clean" goto clean
goto usage

:build
echo [BUILD] Starting build...
if not exist "%BUILD_DIR%" (
    echo [BUILD] Configuring CMake...
    cmake -B "%BUILD_DIR%" -G "Visual Studio 17 2022" -A x64
    if errorlevel 1 (
        echo [ERROR] CMake configuration failed!
        exit /b 1
    )
)

echo [BUILD] Building project...
cmake --build "%BUILD_DIR%" --config Release
if errorlevel 1 (
    echo [ERROR] Build failed!
    exit /b 1
)

echo [BUILD] Copying output to outputs folder...
if not exist "%OUTPUT_DIR%" mkdir "%OUTPUT_DIR%"
copy /Y "%BUILD_DIR%\Release\*.exe" "%OUTPUT_DIR%\" >nul 2>&1

echo [BUILD] Build completed successfully!
echo [BUILD] Output: %OUTPUT_DIR%
dir /b "%OUTPUT_DIR%\*.exe" 2>nul
goto end

:clean
echo [CLEAN] Cleaning build files...
if exist "%BUILD_DIR%" (
    echo [CLEAN] Removing build directory...
    rmdir /s /q "%BUILD_DIR%"
)

echo [CLEAN] Clean completed!
goto end

:usage
echo.
echo Usage: build.bat [option]
echo.
echo Options:
echo   build    - Build the project (incremental)
echo   clean    - Clean build files (removes build and outputs folders)
echo.
echo Examples:
echo   build.bat build
echo   build.bat clean
echo.
goto end

:end
endlocal
