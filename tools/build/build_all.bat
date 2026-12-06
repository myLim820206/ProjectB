@echo off
rem Bar Alice - one-shot shipping build for every platform this Windows PC builds (D-536, doc DOC/dev/64-build-all-platforms.md).
rem   This PC : Windows (Win64 Shipping = Steam + Steam Deck through Proton) [+ Android once ENABLE_ANDROID=1]
rem   MacBook : tools/build/build_all.sh (Mac [+ iOS])
rem Usage : tools\build\build_all.bat [win] [android] [perf] [bake] ["<UE folder>"]
rem   perf = performance-test build only (D-539): target BarAlicePerf (Shipping + F4 stress cheat) -> Build\PerfTest\Windows\BarAlicePerf.exe, Build\Shipping untouched. Never upload it to Steam.
rem   No platform word = every enabled platform. bake = re-bake the sprite atlas first (tools\bake_atlas.bat, D-367).
rem   UE folder default: C:\Program Files\Epic Games\UE_5.8 (or set PB_UE).
rem Output: Build\Shipping\<Platform>\ (replaced only when the new build succeeded) + Build\Shipping\<Platform>.build.txt
rem Close the editor and the game first. Keep this file ASCII: cmd mis-parses UTF-8 Korean lines.
setlocal EnableExtensions EnableDelayedExpansion

rem ---- switches ----------------------------------------------------------------
rem Android: set to 1 after the SDK/NDK setup in DOC/dev/64 (planned for 2027-09, D-531)
set "ENABLE_ANDROID=0"

set "UE=C:\Program Files\Epic Games\UE_5.8"
if defined PB_UE set "UE=%PB_UE%"
for %%I in ("%~dp0..\..") do set "ROOT=%%~fI"
set "OUT=%ROOT%\Build\Shipping"
set "WORK=%ROOT%\Build\_work"

set "DO_WIN=0" & set "DO_ANDROID=0" & set "DO_BAKE=0" & set "PICKED=0" & set "DO_PERF=0"
:args
if "%~1"=="" goto argsdone
if /i "%~1"=="win" (set "DO_WIN=1" & set "PICKED=1" & shift & goto args)
if /i "%~1"=="windows" (set "DO_WIN=1" & set "PICKED=1" & shift & goto args)
if /i "%~1"=="android" (set "DO_ANDROID=1" & set "PICKED=1" & shift & goto args)
if /i "%~1"=="bake" (set "DO_BAKE=1" & shift & goto args)
if /i "%~1"=="perf" (set "DO_PERF=1" & shift & goto args)
if exist "%~1\Engine\Build\BatchFiles\RunUAT.bat" (set "UE=%~1" & shift & goto args)
echo [error] unknown argument: %~1
echo usage: tools\build\build_all.bat [win] [android] [perf] [bake] ["UE folder"]
exit /b 2
:argsdone
if "%PICKED%"=="0" (set "DO_WIN=1" & set "DO_ANDROID=%ENABLE_ANDROID%")
set "TARGET=BarAlice"
rem perf (D-539): Windows only, own target and own output folder
if "%DO_PERF%"=="1" (set "TARGET=BarAlicePerf" & set "OUT=%ROOT%\Build\PerfTest" & set "DO_WIN=1" & set "DO_ANDROID=0")

set "UAT=%UE%\Engine\Build\BatchFiles\RunUAT.bat"
if not exist "%UAT%" (
  echo [error] RunUAT.bat not found: "%UAT%"
  echo Pass the engine folder, e.g. tools\build\build_all.bat "D:\Epic\UE_5.8"
  exit /b 1
)

rem ---- what are we building ------------------------------------------------------
set "COMMIT=unknown" & set "DIRTY=?" & set "BEHIND=?"
where git >nul 2>&1
if not errorlevel 1 (
  for /f %%C in ('git -C "%ROOT%" rev-parse --short HEAD 2^>nul') do set "COMMIT=%%C"
  set "DIRTY=clean"
  git -C "%ROOT%" update-index -q --refresh >nul 2>&1
  git -C "%ROOT%" diff-index --quiet HEAD -- >nul 2>&1
  if errorlevel 1 set "DIRTY=UNCOMMITTED CHANGES"
  git -C "%ROOT%" fetch -q origin main >nul 2>&1
  for /f %%B in ('git -C "%ROOT%" rev-list --count HEAD..origin/main 2^>nul') do set "BEHIND=%%B"
)
echo ============================================================
echo  Bar Alice build-all   commit %COMMIT%  (%DIRTY%)
if not "%BEHIND%"=="0" if not "%BEHIND%"=="?" echo  [warn] %BEHIND% commit(s) behind origin/main - pull first if you want the latest main
echo  engine %UE%
echo  windows=%DO_WIN%  android=%DO_ANDROID%  bake=%DO_BAKE%  target=%TARGET%
echo ============================================================

if "%DO_BAKE%"=="1" (
  call "%ROOT%\tools\bake_atlas.bat"
  if errorlevel 1 exit /b 1
)

set "RES_WIN=skipped" & set "RES_ANDROID=skipped"
set "FAILED=0"

rem ---- Windows (Steam + Steam Deck) ----------------------------------------------
if "%DO_WIN%"=="1" (
  call :uat Win64 Windows %TARGET%.exe "-prereqs" "-applocaldirectory=%UE%\Engine\Binaries\ThirdParty\AppLocalDependencies"
  if errorlevel 1 (set "RES_WIN=FAILED" & set "FAILED=1") else (
    call :clean_windows
    if errorlevel 1 (set "RES_WIN=FAILED" & set "FAILED=1") else set "RES_WIN=ok  -> !OUT!\Windows\%TARGET%.exe"
  )
)

rem ---- Android (placeholder until the SDK is set up) -----------------------------
if "%DO_ANDROID%"=="1" (
  if not defined ANDROID_HOME if not defined ANDROID_SDK_ROOT (
    set "RES_ANDROID=skipped - Android SDK not set up (DOC/dev/64)"
    goto android_done
  )
  if not defined NDKROOT if not defined NDK_ROOT (
    set "RES_ANDROID=skipped - Android NDK not set up (DOC/dev/64)"
    goto android_done
  )
  call :uat Android Android *.apk "-cookflavor=ASTC" "-package"
  if errorlevel 1 (set "RES_ANDROID=FAILED" & set "FAILED=1") else (
    call :clean_common Android
    set "RES_ANDROID=ok  -> Build\Shipping\Android\"
  )
)
:android_done

rem ---- leftovers this script does not own (listed, never deleted) ------------------
for /d %%F in ("%OUT%\*") do (
  set "N=%%~nxF"
  if /i not "!N!"=="Windows" if /i not "!N!"=="Android" if /i not "!N!"=="Mac" if /i not "!N!"=="IOS" echo [note] old folder not made by build_all: Build\Shipping\!N! - delete it when no longer needed
)
if exist "%ROOT%\Saved\PackagedShipping" echo [note] old package folder from the retired script: Saved\PackagedShipping

echo ============================================================
echo  Windows : !RES_WIN!
echo  Android : !RES_ANDROID!
echo  Steam Deck uses the Windows build (Proton). Mac / iOS: run tools/build/build_all.sh on the MacBook.
echo ============================================================
if "%FAILED%"=="1" (
  echo [failed] send the first "Error" line of the log above
  exit /b 1
)
echo [done]
exit /b 0

rem =================================================================================
rem :uat <UAT platform> <output folder name> <marker file> [extra args...]
rem Builds into Build\_work\<name>_pkg, then swaps it into Build\Shipping\<name> (old build kept if anything fails).
rem The package root is the folder holding the marker (BarAlice.exe, *.apk): UAT sometimes adds a platform subfolder, sometimes not.
:uat
set "U_PLAT=%~1" & set "U_NAME=%~2" & set "U_MARK=%~3"
set U_EXTRA=%4 %5
set "U_ARC=%WORK%\%U_NAME%_pkg"
if exist "%U_ARC%" rmdir /s /q "%U_ARC%"
call "%UAT%" BuildCookRun -project="%ROOT%\ProjectB.uproject" -target=%TARGET% -platform=%U_PLAT% -clientconfig=Shipping ^
  -build -cook -stage -pak -archive -archivedirectory="%U_ARC%" -nodebuginfo -noP4 -unattended -utf8output %U_EXTRA%
if errorlevel 1 exit /b 1
set "U_SRC="
if exist "%U_ARC%\%U_MARK%" set "U_SRC=%U_ARC%"
if not defined U_SRC for /d %%D in ("%U_ARC%\*") do if not defined U_SRC if exist "%%~fD\%U_MARK%" set "U_SRC=%%~fD"
if not defined U_SRC (
  echo [error] no %U_MARK% in %U_ARC% - Build\Shipping\%U_NAME% left as it was
  exit /b 1
)
if not exist "%OUT%" mkdir "%OUT%"
if exist "%OUT%\%U_NAME%_prev" rmdir /s /q "%OUT%\%U_NAME%_prev"
if exist "%OUT%\%U_NAME%" (
  ren "%OUT%\%U_NAME%" "%U_NAME%_prev"
  if errorlevel 1 (
    echo [error] cannot replace Build\Shipping\%U_NAME% - is the game or a file in it open? New build left in %U_SRC%
    exit /b 1
  )
)
move "%U_SRC%" "%OUT%\%U_NAME%" >nul
if errorlevel 1 (
  echo [error] could not move the new build into Build\Shipping\%U_NAME%
  if exist "%OUT%\%U_NAME%_prev" ren "%OUT%\%U_NAME%_prev" "%U_NAME%"
  exit /b 1
)
if exist "%OUT%\%U_NAME%_prev" rmdir /s /q "%OUT%\%U_NAME%_prev"
if exist "%U_ARC%" rmdir /s /q "%U_ARC%" >nul 2>&1
rmdir "%WORK%" >nul 2>&1
call :build_info %U_NAME% %U_PLAT%
exit /b 0

rem :clean_common <name> - files that must never ship
:clean_common
set "C=%OUT%\%~1"
rem D-282: no debug symbols
del /s /q "%C%\*.pdb" >nul 2>&1
rem D-529: no UE packaging manifests
del /q "%C%\Manifest_*.txt" >nul 2>&1
rem D-372: a new package starts with no rule logs
if exist "%C%\Logs" rmdir /s /q "%C%\Logs"
rem D-530: Steam passes the App ID; steam_appid.txt is for local tests only
del /s /q "%C%\steam_appid.txt" >nul 2>&1
exit /b 0

:clean_windows
call :clean_common Windows
rem D-527: give the launcher BarAlice.exe the game's version resource (product name Bar Alice)
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0copy_version_info.ps1" -From "%OUT%\Windows\ProjectB\Binaries\Win64\%TARGET%-Win64-Shipping.exe" -To "%OUT%\Windows\%TARGET%.exe"
if errorlevel 1 (
  echo [error] launcher version info
  exit /b 1
)
exit /b 0

rem :build_info <name> <UAT platform> - Build\Shipping\<name>.build.txt next to (not inside) the shipped folder
:build_info
set "I=%OUT%\%~1.build.txt"
for /f "delims=" %%T in ('powershell -NoProfile -Command "Get-Date -Format 'yyyy-MM-dd HH:mm:ss'"') do set "NOW=%%T"
> "%I%" echo Bar Alice %~1 (%~2 Shipping, target %TARGET%)
>> "%I%" echo built   : %NOW% on %COMPUTERNAME%
>> "%I%" echo engine  : %UE%
>> "%I%" echo tree    : %DIRTY%
>> "%I%" echo behind  : %BEHIND% commit(s) behind origin/main
where git >nul 2>&1 && git -C "%ROOT%" log -1 "--format=commit  : %%H%%nsubject : %%s%%ndate    : %%ci" >> "%I%" 2>nul
exit /b 0
