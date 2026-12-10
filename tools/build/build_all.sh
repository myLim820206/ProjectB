#!/usr/bin/env bash
# 바 앨리스 - 맥북에서 만드는 모든 플랫폼 쉬핑 빌드를 한 번에 (D-536, 문서 DOC/dev/64-build-all-platforms.md)
#   맥북   : Mac (애플 실리콘 .app) [+ iOS, ENABLE_IOS=1 이 된 뒤]
#   윈도우 : tools\build\build_all.bat (Windows = 스팀 + 스팀덱 [+ Android])
# 사용법: tools/build/build_all.sh [mac] [ios] [언리얼 엔진 폴더]
#   플랫폼을 안 적으면 켜 둔 플랫폼 전부. 엔진 기본 폴더 /Users/Shared/Epic Games/UE_5.8 (PB_UE 로도 지정)
# 결과: Build/Shipping/<플랫폼>/ (새 빌드가 성공했을 때만 바꿔 끼움) + Build/Shipping/<플랫폼>.build.txt
# 에디터와 게임은 닫고 실행한다.
set -uo pipefail

# ---- 스위치 -------------------------------------------------------------------
# iOS: 애플 개발자 가입·프로비저닝 뒤 1 로 (2027-08 예정, D-531). 켜는 법은 DOC/dev/64
ENABLE_IOS=0

UE="${PB_UE:-/Users/Shared/Epic Games/UE_5.8}"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="$ROOT/Build/Shipping"
WORK="$ROOT/Build/_work"

DO_MAC=0; DO_IOS=0; PICKED=0
for a in "$@"; do
  case "$(echo "$a" | tr '[:upper:]' '[:lower:]')" in
    mac|macos) DO_MAC=1; PICKED=1 ;;
    ios) DO_IOS=1; PICKED=1 ;;
    *) if [ -x "$a/Engine/Build/BatchFiles/RunUAT.sh" ]; then UE="$a"
       else echo "[오류] 모르는 인자: $a"; echo "사용법: tools/build/build_all.sh [mac] [ios] [엔진 폴더]"; exit 2; fi ;;
  esac
done
[ "$PICKED" = 0 ] && { DO_MAC=1; DO_IOS=$ENABLE_IOS; }

UAT="$UE/Engine/Build/BatchFiles/RunUAT.sh"
[ -x "$UAT" ] || { echo "[오류] RunUAT.sh 를 찾지 못했다: $UAT"; exit 1; }

# ---- 무엇을 빌드하나 ------------------------------------------------------------
COMMIT=unknown; DIRTY="?"; BEHIND="?"
if command -v git >/dev/null; then
  COMMIT="$(git -C "$ROOT" rev-parse --short HEAD 2>/dev/null || echo unknown)"
  git -C "$ROOT" update-index -q --refresh >/dev/null 2>&1
  if git -C "$ROOT" diff-index --quiet HEAD -- 2>/dev/null; then DIRTY=clean; else DIRTY="UNCOMMITTED CHANGES"; fi
  git -C "$ROOT" fetch -q origin main >/dev/null 2>&1 || true
  BEHIND="$(git -C "$ROOT" rev-list --count HEAD..origin/main 2>/dev/null || echo "?")"
fi
echo "============================================================"
echo " Bar Alice build-all   commit $COMMIT  ($DIRTY)"
[ "$BEHIND" != 0 ] && [ "$BEHIND" != "?" ] && echo " [경고] origin/main 보다 커밋 $BEHIND 개 뒤처짐 - 최신 main 이 필요하면 먼저 pull"
echo " engine $UE"
echo " mac=$DO_MAC  ios=$DO_IOS"
echo "============================================================"

# UE 5.8 + Xcode 27: 엔진 UBT 패치가 없으면 .app 마지막 단계가 깨진다 (D-347). 런처가 엔진을 되돌렸으면 다시 건다
TOOLCHAIN="$UE/Engine/Source/Programs/UnrealBuildTool/Platform/Apple/AppleToolChain.cs"
if [ -f "$TOOLCHAIN" ] && ! grep -q "LOCAL PATCH (ProjectB)" "$TOOLCHAIN"; then
  echo "[준비] 엔진 UBT 패치가 빠져 있어서 다시 건다 (tools/mac/patch-ubt-stdin.sh)"
  "$ROOT/tools/mac/patch-ubt-stdin.sh" "$UE/Engine" || { echo "[실패] UBT 패치"; exit 1; }
fi

# uat <UAT 플랫폼> <결과 폴더 이름> <표시 파일> [추가 인자...]
# 패키지 뿌리 = 표시 파일(BarAlice.app, *.ipa)이 있는 폴더. UAT 는 플랫폼 하위 폴더를 만들 때도 있고 안 만들 때도 있다
# Build/_work/<이름> 에 만들고, 성공하면 Build/Shipping/<이름> 과 바꿔 끼운다 (실패하면 옛 빌드가 그대로 남는다)
uat() {
  local plat="$1" name="$2" mark="$3"; shift 3
  local arc="$WORK/${name}_pkg"
  rm -rf "$arc"
  "$UAT" BuildCookRun -project="$ROOT/ProjectB.uproject" -target=BarAlice -platform="$plat" -clientconfig=Shipping \
    -build -cook -stage -pak -package -archive -archivedirectory="$arc" -nodebuginfo -noP4 -unattended -utf8output "$@" || return 1
  local src="" d
  for d in "$arc" "$arc"/*/; do
    d="${d%/}"
    if compgen -G "$d/$mark" >/dev/null; then src="$d"; break; fi
  done
  [ -n "$src" ] || { echo "[오류] $arc 에 $mark 가 없다 - Build/Shipping/$name 은 그대로 둠"; return 1; }
  mkdir -p "$OUT"
  rm -rf "$OUT/${name}_prev"
  [ -e "$OUT/$name" ] && mv "$OUT/$name" "$OUT/${name}_prev"
  mv "$src" "$OUT/$name" || { echo "[오류] 새 빌드를 Build/Shipping/$name 으로 못 옮김"; [ -e "$OUT/${name}_prev" ] && mv "$OUT/${name}_prev" "$OUT/$name"; return 1; }
  rm -rf "$OUT/${name}_prev" "$arc"; rmdir "$WORK" 2>/dev/null || true
  clean_common "$name"
  build_info "$name" "$plat"
}

# 배포하면 안 되는 파일
clean_common() {
  local c="$OUT/$1"
  find "$c" -name "*.dSYM" -prune -exec rm -rf {} + 2>/dev/null   # D-282: 디버그 기호 빼기
  rm -f "$c"/Manifest_*.txt                                        # D-529: 언리얼 패키징 매니페스트
  find "$c" -name steam_appid.txt -delete 2>/dev/null              # D-530: 앱 ID 는 스팀이 넘겨준다
  return 0
}

# Build/Shipping/<이름>.build.txt (배포 폴더 안이 아니라 옆에)
build_info() {
  local f="$OUT/$1.build.txt"
  {
    echo "Bar Alice $1 ($2 Shipping)"
    echo "built   : $(date '+%Y-%m-%d %H:%M:%S') on $(scutil --get ComputerName 2>/dev/null || hostname)"
    echo "engine  : $UE"
    echo "tree    : $DIRTY"
    echo "behind  : $BEHIND commit(s) behind origin/main"
    command -v git >/dev/null && git -C "$ROOT" log -1 --format='commit  : %H%nsubject : %s%ndate    : %ci' 2>/dev/null
  } > "$f"
}

# Build/Shipping/Mac/BarAlice-Mac-Shipping.app -> BarAlice.app (번들 폴더 이름만 바꾼다. 안의 실행 파일 · Info.plist 는 그대로)
mac_rename_app() {
  local m="$OUT/Mac" a
  [ -d "$m/BarAlice.app" ] && return 0
  for a in "$m"/BarAlice*.app; do
    [ -d "$a" ] || continue
    mv "$a" "$m/BarAlice.app" && return 0
  done
  echo "[오류] $m 에 BarAlice*.app 가 없다"; return 1
}

RES_MAC=skipped; RES_IOS=skipped; FAILED=0

if [ "$DO_MAC" = 1 ]; then
  # UE 5.8 맥 쉬핑은 BarAlice-Mac-Shipping.app 로 나온다 (#271). 찾은 뒤 BarAlice.app 으로 이름을 바꾼다
  if uat Mac Mac "BarAlice*.app" && mac_rename_app; then RES_MAC="ok  -> Build/Shipping/Mac/BarAlice.app"; else RES_MAC=FAILED; FAILED=1; fi
fi

if [ "$DO_IOS" = 1 ]; then
  if uat IOS IOS "*.ipa"; then RES_IOS="ok  -> Build/Shipping/IOS/"; else RES_IOS=FAILED; FAILED=1; fi
fi

# 이 스크립트가 만든 게 아닌 폴더는 알려만 준다 (지우지 않는다)
if [ -d "$OUT" ]; then
  for d in "$OUT"/*/; do
    [ -d "$d" ] || continue
    n="$(basename "$d")"
    case "$n" in Windows|Android|Mac|IOS) ;; *) echo "[참고] build_all 이 만든 게 아닌 옛 폴더: Build/Shipping/$n - 필요 없으면 지워도 된다" ;; esac
  done
fi

echo "============================================================"
echo " Mac : $RES_MAC"
echo " iOS : $RES_IOS"
echo " Windows · 스팀덱 · Android 는 윈도우 PC 에서 tools\\build\\build_all.bat"
echo "============================================================"
if [ "$FAILED" = 1 ]; then echo "[실패] 위 로그의 첫 번째 Error 줄을 알려 줘"; exit 1; fi
echo "[완료]"
