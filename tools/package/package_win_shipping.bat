@echo off
chcp 65001 >nul
rem 포커 디펜스 Windows Shipping 패키징 (exe)
rem   사용법: tools\package\package_win_shipping.bat [언리얼 엔진 폴더]
rem   기본 엔진 폴더: C:\Program Files\Epic Games\UE_5.8
rem   결과: Build\Shipping\Windows\BarAlice.exe (이 폴더째로 복사해서 실행)
rem   에디터는 닫고 실행할 것. 처음에는 셰이더 컴파일 때문에 오래 걸린다
setlocal
set "UE=C:\Program Files\Epic Games\UE_5.8"
if not "%~1"=="" set "UE=%~1"
set "ROOT=%~dp0..\.."
set "UAT=%UE%\Engine\Build\BatchFiles\RunUAT.bat"
if not exist "%UAT%" (
  echo [오류] RunUAT.bat 를 찾지 못했다: "%UAT%"
  echo 엔진 폴더를 인자로 넘겨 줘. 예: tools\package\package_win_shipping.bat "D:\Epic\UE_5.8"
  exit /b 1
)
call "%UAT%" BuildCookRun -project="%ROOT%\ProjectB.uproject" -target=BarAlice -platform=Win64 -clientconfig=Shipping ^
  -build -cook -stage -pak -archive -archivedirectory="%ROOT%\Build\Shipping" -prereqs -nodebuginfo -noP4 -utf8output
if errorlevel 1 (
  echo [실패] 위 로그의 첫 번째 Error 줄을 알려 줘
  exit /b 1
)
rem D-527: 실행기(BarAlice.exe)에 게임 exe 의 버전 정보(제품 이름 Bar Alice)를 넣는다
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0copy_version_info.ps1" -From "%ROOT%\Build\Shipping\Windows\ProjectB\Binaries\Win64\BarAlice-Win64-Shipping.exe" -To "%ROOT%\Build\Shipping\Windows\BarAlice.exe"
if errorlevel 1 (
  echo [실패] 실행기 버전 정보 넣기
  exit /b 1
)
rem D-529: 배포 폴더에 언리얼 패키징 매니페스트(Manifest_*_Win64.txt)를 남기지 않는다
del /q "%ROOT%\Build\Shipping\Windows\Manifest_*.txt" >nul 2>&1
rem D-530: 배포 폴더에 스팀 시험용 steam_appid.txt 를 남기지 않는다 (스팀이 앱 ID 를 넘겨준다). 시험할 땐 패키징 뒤 다시 둔다
del /q "%ROOT%\Build\Shipping\Windows\steam_appid.txt" "%ROOT%\Build\Shipping\Windows\ProjectB\Binaries\Win64\steam_appid.txt" >nul 2>&1
echo [완료] %ROOT%\Build\Shipping\Windows\BarAlice.exe
endlocal
