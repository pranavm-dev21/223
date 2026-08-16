@echo off
setlocal enabledelayedexpansion

set BUILD_TYPE=Release

rem Configure these paths in your shell or environment before running the build.
if not defined VCPKG_ROOT set "VCPKG_ROOT=%USERPROFILE%\vcpkg"
if not defined QT_ROOT set "QT_ROOT=%ProgramFiles%\Qt\6"
if not defined INNO_ROOT set "INNO_ROOT=%ProgramFiles(x86)%\Inno Setup 6"

set CERT_FILE=%~dp0cert\code_sign.pfx

if not exist "%VCPKG_ROOT%" (
    echo [ERROR] vcpkg not found at %VCPKG_ROOT%. Set VCPKG_ROOT to your local install.
    exit /b 1
)

if not exist "%QT_ROOT%" (
    echo [ERROR] Qt 6 not found at %QT_ROOT%. Set QT_ROOT to your local Qt installation.
    exit /b 1
)

if exist build rmdir /s /q build
mkdir build
cd build

echo [1/6] Configuring CMake...
cmake .. -G "Visual Studio 17 2022" -A x64 ^
    -DCMAKE_BUILD_TYPE=%BUILD_TYPE% ^
    -DCMAKE_TOOLCHAIN_FILE=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake ^
    -DQt6_DIR=%QT_ROOT%\lib\cmake\Qt6 ^
    -DWHISPER_BUILD_EXAMPLES=OFF ^
    -DLLAMA_BUILD_EXAMPLES=OFF ^
    -DLLAMA_CUDA=OFF

if errorlevel 1 goto error

echo [2/6] Building...
cmake --build . --config %BUILD_TYPE% --parallel
if errorlevel 1 goto error

echo [3/6] Deploying Qt runtime...
"%QT_ROOT%\bin\windeployqt.exe" --release --qmldir ..\ui_qml .\%BUILD_TYPE%\FlowDictate.exe
if errorlevel 1 goto error

echo [4/6] Copying models...
mkdir .\%BUILD_TYPE%\models\whisper 2>nul
mkdir .\%BUILD_TYPE%\models\llm 2>nul
if exist ..\models\whisper\ggml-small.bin copy ..\models\whisper\ggml-small.bin .\%BUILD_TYPE%\models\whisper\
if exist ..\models\llm\qwen2.5-1.5b-q4_k_m.gguf copy ..\models\llm\qwen2.5-1.5b-q4_k_m.gguf .\%BUILD_TYPE%\models\llm\

echo [5/6] Code signing...
if exist "%CERT_FILE%" (
    signtool sign /f "%CERT_FILE%" /p "%CERT_PASSWORD%" /tr http://timestamp.digicert.com /td sha256 /fd sha256 /a .\%BUILD_TYPE%\FlowDictate.exe
    if errorlevel 1 goto error
)

echo [6/6] Creating installer...
if exist "%INNO_ROOT%\ISCC.exe" (
    "%INNO_ROOT%\ISCC.exe" ..\installer\setup.iss
    if errorlevel 1 goto error
)

echo Build complete.
cd ..
exit /b 0

:error
echo ERROR: Build pipeline failed.
cd ..
exit /b 1
