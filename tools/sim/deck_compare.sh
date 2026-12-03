#!/usr/bin/env bash
# 덱 칵테일 있음 / 없음 비교 (D-519, 이슈 #156): 같은 체력값(모드 기본, D-518) · 같은 씨앗으로 덱 칵테일을 켠 판과 끈 판.
#   tools/sim/deck_compare.sh <결과 폴더> [판 수, 기본 80] [동시 프로세스 수]
#   python3 tools/sim/deck_compare.py <결과 폴더> > 표.md
# 갈래: on = 덱 칵테일 켬 (봇은 나오면 먼저 마시고, 문양은 BestDeckSuit), off = 보상에 안 나옴 (예전 판과 같음)
#       late = 덱 칵테일 켬, 봇은 먼저 마시지 않고 보상 순서대로 (QA 51, DC_GROUPS="on off late" 로 고름)
# 덱 칵테일 반복 확률 (D-524, 기본 10%) 을 바꿔 재려면 DC_REPEAT=0.15 처럼 준다 (단위 시험의 10% 확인은 그 빌드에선 실패해도 시뮬엔 상관없음)
# 레벨링 표 (QA 55): python3 tools/sim/deck_level.py <결과 폴더>. 100 모드만 판 수를 늘리려면 DC_X100=2
# 모드 0 = 30, 1 = 60, 2 = 100, 3 = 무한 (무한은 판 수의 절반). 줄: STUDY · DECK · UPOSS (upper_chance.py 로도 읽힘)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
OUT="${1:?결과 폴더}"
N="${2:-80}"
PAR="${3:-$(nproc)}"
mkdir -p "$OUT"
OUT="$(cd "$OUT" && pwd)"
cd "$ROOT/Tests"
mkdir -p build
CXX=${CXX:-g++}
"$CXX" -std=c++17 -O2 -Wall -Wextra -Wshadow -Werror ${DC_REPEAT:+-DPD_DECK_REPEAT=${DC_REPEAT}f} -o build/deck_compare core_test.cpp ../Source/ProjectB/PDCore.cpp ../Source/ProjectB/PDSynth.cpp
BIN="$ROOT/Tests/build/deck_compare"
LIST="$OUT/jobs.txt"
: > "$LIST"
for G in ${DC_GROUPS:-on off}; do
	D=1; [ "$G" = off ] && D=0
	F=1; [ "$G" = late ] && F=0
	for M in ${DC_MODES:-3 2 1 0}; do # 오래 걸리는 것부터
		C=$N; [ "$M" = 3 ] && C=$((N / 2)); [ "$M" = 2 ] && C=$((N * ${DC_X100:-1}))
		for ((S = 0; S < C; ++S)); do echo "$G $M $S $D $F" >> "$LIST"; done
	done
done
echo "일감 $(wc -l < "$LIST")개, 동시 $PAR, 커밋 $(git -C "$ROOT" rev-parse --short HEAD)"
git -C "$ROOT" rev-parse --short HEAD > "$OUT/commit.txt"
# study <모드> 강화0 해금0 조커-1 <씨앗> 똑똑한1 노림0 문턱0 SF노림0 행운1 조커덤10 증가율0(기본) 상위-1 상위합침0 같은합침0 배율0 <덱 칵테일> <덱 칵테일 먼저>
xargs -P "$PAR" -L 1 bash -c 'f="'"$OUT"'/$0-m$1-s$2.txt"; [ -s "$f" ] && grep -q "^DECK" "$f" && exit 0; "'"$BIN"'" 1 study $1 0 0 -1 $2 1 0 0 0 1 10 0 -1 0 0 0 $3 $4 | grep -E "^(UPOSS|STUDY|STUCK|DECK|JTYPE|JSTAT|STAR)" > "$f.tmp" && mv "$f.tmp" "$f"' < "$LIST"
echo "끝"
