@echo off
setlocal
cd /d "%~dp0"

where cl >nul 2>&1
if errorlevel 1 (
    set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
    if not exist "%VSWHERE%" (
        echo Could not find Visual Studio / vswhere.exe. Run from an x64 Native Tools Command Prompt.
        exit /b 1
    )
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSINSTALL=%%i"
    if not defined VSINSTALL (
        echo Could not find MSVC x64 build tools.
        exit /b 1
    )
    call "%VSINSTALL%\VC\Auxiliary\Build\vcvars64.bat"
)

ml64 /nologo /c dxgi_trampolines.asm
if errorlevel 1 exit /b 1

cl /nologo /O2 /MT /EHsc /LD dxgi_proxy.cpp dxgi_trampolines.obj /link /DEF:dxgi.def /OUT:dxgi.dll
if errorlevel 1 exit /b 1

echo BUILD_OK
