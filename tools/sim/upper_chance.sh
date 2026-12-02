#!/usr/bin/env bash
# 상위 조커 조합 가능 확률 (이슈 #135): 30종마다 "재료가 판에 같이 있음 · 맞닿음 · ★ 레벨 조건" 이 생긴 판 비율과 처음 웨이브.
# 밸런스를 바꿀 때마다 같은 씨앗으로 다시 돌린다.
#   tools/sim/upper_chance.sh <결과 폴더> [판 수, 기본 80] [동시 프로세스 수]
#   python3 tools/sim/upper_chance.py <결과 폴더> > 표.md
# 갈래: base = 보통 봇 (상위 조커를 만듦), keep = 상위 조커를 합치지 않는 봇 (재료가 다른 상위 조커로 빠지지 않음, 같은 조커 합치기는 함). D-514 · D-515 뒤로 상위 · 같은 조커 모두 판 어디서나, 맞닿음(adj) = 같이 있음(pres)
# 모드 0 = 30, 1 = 60, 2 = 100, 3 = 무한 (무한은 판 수의 절반). 4코어에서 기본값 약 40분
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
"$CXX" -std=c++17 -O2 -Wall -Wextra -Wshadow -Werror -o build/upper_chance core_test.cpp ../Source/ProjectB/PDCore.cpp ../Source/ProjectB/PDSynth.cpp
BIN="$ROOT/Tests/build/upper_chance"
LIST="$OUT/jobs.txt"
: > "$LIST"
for G in ${UC_GROUPS:-base keep nosame nobonus nostar}; do # UC_GROUPS="base nostar" 처럼 골라서
	# 인자: <상위 비트> <상위 안 합침> <같은 조커 안 합침> <같은 조커 배율> (0 = 게임 값)
	case "$G" in
		base)      K="-1 0 0 0" ;;
		keep)      K="-1 1 0 0" ;;
		nosame)    K="-1 0 1 0" ;;
		nobonus)   K="-1 0 0 1.0" ;;
		nostar)    K="988629469 0 0 0" ;;               # ★ 11종 잠금 (일반 19종만)
		*) echo "모르는 갈래 $G"; exit 1 ;;
	esac
	for M in 3 2 1 0; do # 오래 걸리는 것부터
		C=$N; [ "$M" = 3 ] && C=$((N / 2))
		for ((S = 0; S < C; ++S)); do echo "$G $M $S $K" >> "$LIST"; done
	done
done
echo "일감 $(wc -l < "$LIST")개, 동시 $PAR, 커밋 $(git -C "$ROOT" rev-parse --short HEAD)"
git -C "$ROOT" rev-parse --short HEAD > "$OUT/commit.txt"
# study <모드> 강화0 해금0 조커-1 <씨앗> 똑똑한1 노림0 문턱0 SF노림0 행운1 조커덤10 증가율0(기본) + 갈래 인자 4개 (상위 비트 · 상위 안 합침 · 같은 조커 안 합침 · 같은 조커 배율)
xargs -P "$PAR" -L 1 bash -c 'f="'"$OUT"'/$0-m$1-s$2.txt"; [ -s "$f" ] && grep -q "^UPOSS" "$f" && exit 0; "'"$BIN"'" 1 study $1 0 0 -1 $2 1 0 0 0 1 10 0 $3 $4 $5 $6 | grep -E "^(UPOSS|STUDY|STUCK|STAR)" > "$f.tmp" && mv "$f.tmp" "$f"' < "$LIST"
echo "끝"
