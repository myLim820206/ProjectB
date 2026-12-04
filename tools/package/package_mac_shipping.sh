#!/usr/bin/env bash
# 포커 디펜스 macOS Shipping 패키징 (.app)
#   사용법: tools/package/package_mac_shipping.sh [언리얼 엔진 폴더]
#   기본 엔진 폴더: /Users/Shared/Epic Games/UE_5.8
#   결과: Build/Shipping/Mac/BarAlice.app (다른 맥에 줄 때는 서명·공증이 따로 필요)
set -euo pipefail
UE="${1:-/Users/Shared/Epic Games/UE_5.8}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
UAT="$UE/Engine/Build/BatchFiles/RunUAT.sh"
[ -x "$UAT" ] || { echo "[오류] RunUAT.sh 를 찾지 못했다: $UAT"; exit 1; }
"$UAT" BuildCookRun -project="$ROOT/ProjectB.uproject" -target=BarAlice -platform=Mac -clientconfig=Shipping \
  -build -cook -stage -pak -archive -archivedirectory="$ROOT/Build/Shipping" -nodebuginfo -noP4 -utf8output
# D-529: 배포 폴더에 언리얼 패키징 매니페스트(Manifest_*_Mac.txt)를 남기지 않는다
rm -f "$ROOT"/Build/Shipping/Mac/Manifest_*.txt
# D-530: 배포 폴더에 스팀 시험용 steam_appid.txt 를 남기지 않는다 (스팀이 앱 ID 를 넘겨준다)
rm -f "$ROOT"/Build/Shipping/Mac/steam_appid.txt "$ROOT"/Build/Shipping/Mac/BarAlice.app/Contents/MacOS/steam_appid.txt "$ROOT"/Build/Shipping/Mac/BarAlice.app/Contents/UE/steam_appid.txt
echo "[완료] $ROOT/Build/Shipping/Mac/BarAlice.app"
