@echo off
setlocal
set "PROXY_DIR=%~dp0"
set "REPO_ROOT=%~dp0..\.."
set "DEV_DEFINE=/DFFX_DEV_UTILITIES"
set "BUILD_FLAVOR="
set "FFX2_FLAG="
set "FFX2_DEFINE="
set "DO_DEPLOY="
:arguments
if "%~1"=="" goto configured
if /I "%~1"=="--deploy" set "DO_DEPLOY=1"
if /I "%~1"=="--no-deploy" set "DO_DEPLOY="
if /I "%~1"=="--release" set "BUILD_FLAVOR=--release"
if /I "%~1"=="--test-build" set "BUILD_FLAVOR=--test-build"
rem Both flags select only the basic reader until experimental groups land.
if /I "%~1"=="--ffx2" set "FFX2_FLAG=--ffx2"
if /I "%~1"=="--ffx2-experimental" set "FFX2_FLAG=--ffx2-experimental"
shift /1
goto arguments
:configured
if defined FFX2_FLAG if defined DO_DEPLOY (
    echo ERROR: The FFX-2 development build cannot use the standard FFX deployment.
    exit /b 1
)
if defined CODEX_BUILD_JOB_NAME goto budgeted
python "%REPO_ROOT%\tools\run-build.py" -- cmd.exe /d /c call "%~f0" %BUILD_FLAVOR% %FFX2_FLAG%
if errorlevel 1 exit /b %ERRORLEVEL%
if not defined DO_DEPLOY exit /b 0
call "%PROXY_DIR%deploy.bat"
exit /b %ERRORLEVEL%

:budgeted
if defined DO_DEPLOY (
    echo ERROR: Deployment needs to run after the build resource slot is released.
    exit /b 1
)
"%CODEX_BUILD_PYTHON%" "%REPO_ROOT%\tools\run-build.py" --verify
if errorlevel 1 exit /b 1
if defined BUILD_FLAVOR set "DEV_DEFINE="
set "NATIVE_STAGE=%REPO_ROOT%\install\native"
if defined FFX2_FLAG (
    set "FFX2_DEFINE=/DFFX2_SUPPORT=1"
    set "NATIVE_STAGE=%REPO_ROOT%\install\native-x2"
)
call "%REPO_ROOT%\tools\env.bat"
if errorlevel 1 exit /b 1

:: Production is entirely native. JavaScript remains an offline RE reference.
call "%VCVARSALL%" x86 >nul
if errorlevel 1 exit /b 1
set "HOOK_ROOT=%MINHOOK_ROOT%"
if not exist "%HOOK_ROOT%\bin\MinHook.x86.lib" (
    echo ERROR: x86 MinHook dependency missing at "%HOOK_ROOT%".
    echo Run tools\fetch_deps.ps1 or set MINHOOK_ROOT.
    exit /b 1
)
if not exist "%NATIVE_STAGE%" mkdir "%NATIVE_STAGE%"
call "%PROXY_DIR%..\native\build_sdl3.bat" "%NATIVE_STAGE%"
if errorlevel 1 exit /b 1
pushd "%PROXY_DIR%..\native"
rc /nologo /fo "%NATIVE_STAGE%\audio_assets.res" audio_assets.rc
set "BUILD_RC=%ERRORLEVEL%"
popd
if not "%BUILD_RC%"=="0" exit /b %BUILD_RC%
rc /nologo /fo "%NATIVE_STAGE%\version.res" "%PROXY_DIR%version.rc"
if errorlevel 1 exit /b 1
pushd "%NATIVE_STAGE%"
cl /nologo /W4 /O2 /std:c++17 /EHa /MT /LD %DEV_DEFINE% %FFX2_DEFINE% /I"%HOOK_ROOT%\include" /I"%SDL3_SOURCE%\include" /Fe:dinput8.dll "%PROXY_DIR%dinput8_proxy.cpp" "%PROXY_DIR%..\native\*.cpp" audio_assets.res version.res /link /Brepro /MAP:dinput8.map /DEF:"%PROXY_DIR%dinput8.def" "%HOOK_ROOT%\bin\MinHook.x86.lib" user32.lib gdi32.lib dxguid.lib advapi32.lib comctl32.lib
set "BUILD_RC=%ERRORLEVEL%"
popd
if not "%BUILD_RC%"=="0" exit /b %BUILD_RC%
copy /Y "%HOOK_ROOT%\bin\MinHook.x86.dll" "%NATIVE_STAGE%\MinHook.x86.dll" >nul
if errorlevel 1 exit /b 1
if defined FFX2_FLAG (
    echo FFX-2 x86 build staged in "%NATIVE_STAGE%".
    exit /b 0
)
copy /Y "%NATIVE_STAGE%\dinput8.dll" "%PROXY_DIR%dinput8.dll" >nul
if errorlevel 1 exit /b 1
pushd "%NATIVE_STAGE%"
:: Keep the verifier at a different image base so the game can map at 00400000.
cl /nologo /W4 /EHsc /MT /Fe:profile_preflight.exe "%PROXY_DIR%profile_preflight.cpp" /link /BASE:0x30000000 /DYNAMICBASE:NO
set "BUILD_RC=%ERRORLEVEL%"
popd
if not "%BUILD_RC%"=="0" exit /b %BUILD_RC%
echo Native x86 build OK.
call "%PROXY_DIR%..\launcher\build_launcher.bat"
exit /b %ERRORLEVEL%
