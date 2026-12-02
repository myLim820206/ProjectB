#!/usr/bin/env bash
# 모드 체력 증가율 스윕 (QA 33 · 38 방식, 이슈 #143): 15웨이브 뒤 체력 증가율 후보마다 같은 씨앗으로 봇을 돌려 클리어율 · 무너진 웨이브를 본다.
#   tools/sim/growth_sweep.sh <결과 폴더> <판 수> "<모드>:<증가율>,<증가율>,..." ["<모드>:..." ...]
#   예: tools/sim/growth_sweep.sh out 80 "1:1.20,1.21" "2:1.14" "3:1.21"     (모드 0 = 30, 1 = 60, 2 = 100, 3 = 무한)
#   python3 tools/sim/growth_sweep.py <결과 폴더>
# 봇: 똑똑한 봇, 강화 0, 보통 갈래 (상위 · 같은 조커 합치기 다 함). 무한은 판 수의 절반
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${1:?결과 폴더}"; N="${2:?판 수}"; shift 2
PAR="${PAR:-$(nproc)}"
mkdir -p "$OUT"; OUT="$(cd "$OUT" && pwd)"
cd "$ROOT/Tests"; mkdir -p build
CXX=${CXX:-g++}
"$CXX" -std=c++17 -O2 -Wall -Wextra -Wshadow -Werror -o build/growth_sweep core_test.cpp ../Source/ProjectB/PDCore.cpp ../Source/ProjectB/PDSynth.cpp
BIN="$ROOT/Tests/build/growth_sweep"
git -C "$ROOT" rev-parse --short HEAD > "$OUT/commit.txt"
LIST="$OUT/jobs.txt"; : > "$LIST"
for Spec in "$@"; do
	M="${Spec%%:*}"
	C=$N; [ "$M" = 3 ] && C=$((N / 2))
	IFS=',' read -ra Grs <<< "${Spec#*:}"
	for Gr in "${Grs[@]}"; do for ((S = 0; S < C; ++S)); do echo "$M $Gr $S" >> "$LIST"; done; done
done
echo "일감 $(wc -l < "$LIST")개, 동시 $PAR, 커밋 $(cat "$OUT/commit.txt")"
# study <모드> 강화0 해금0 조커-1 <씨앗> 똑똑한1 노림0 문턱0 SF노림0 행운1 조커덤10 <증가율>
sort -k1,1nr "$LIST" | xargs -P "$PAR" -L 1 bash -c 'f="'"$OUT"'/g-m$0-g$1-s$2.txt"; [ -s "$f" ] && grep -q "^STUDY" "$f" && exit 0; "'"$BIN"'" 1 study $0 0 0 -1 $2 1 0 0 0 1 10 $1 | grep -E "^(STUDY|STUCK)" > "$f.tmp" && mv "$f.tmp" "$f"'
echo "끝"
