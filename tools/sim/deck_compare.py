#!/usr/bin/env python3
"""덱 칵테일 있음 / 없음 비교 표 (D-519, 이슈 #156). deck_compare.sh 결과 폴더를 읽어 마크다운 표를 찍는다.
   python3 tools/sim/deck_compare.py <결과 폴더>
"""
import math, os, sys
from collections import defaultdict

MODES = {0: "30", 1: "60", 2: "100", 3: "무한"}
SUIT = "♠♥♦♣"

def wilson(k, n, z=1.96):
    if n == 0:
        return (0.0, 0.0)
    p = k / n
    d = 1 + z * z / n
    c = (p + z * z / (2 * n)) / d
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / d
    return (max(0.0, c - h), min(1.0, c + h))

def kv(line):
    out = {}
    for tok in line.split()[1:]:
        if "=" in tok:
            k, v = tok.split("=", 1)
            out[k] = v
    return out

def main():
    root = sys.argv[1]
    rows = defaultdict(list)  # (group, mode) -> DECK dicts
    for name in sorted(os.listdir(root)):
        if not name.endswith(".txt") or name in ("jobs.txt", "commit.txt"):
            continue
        group = name.split("-")[0]
        with open(os.path.join(root, name), encoding="utf-8") as f:
            for line in f:
                if line.startswith("DECK "):
                    d = kv(line)
                    rows[(group, int(d["mode"]))].append(d)
    commit = open(os.path.join(root, "commit.txt")).read().strip() if os.path.exists(os.path.join(root, "commit.txt")) else "?"
    print(f"# 덱 칵테일 있음 / 없음 (커밋 {commit})\n")
    print("| 모드 | 갈래 | 판 | 클리어 | 95% 범위 | 평균 웨이브 | 덱 칵테일 마신 판 | 더블 샷 | 블렌드 | 판 위 파이브 | 스트레이트 플러시 | 로열 | 포카드 |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for m in (0, 1, 2, 3):
        for g in ("off", "on", "late"):
            R = rows.get((g, m), [])
            if not R:
                continue
            n = len(R)
            cl = sum(int(d["clear"]) for d in R)
            lo, hi = wilson(cl, n)
            wv = sum(int(d["wave"]) for d in R) / n
            took = sum(1 for d in R if int(d["ds"]) or int(d["bl"]))
            ds = sum(1 for d in R if int(d["ds"]))
            bl = sum(1 for d in R if int(d["bl"]))
            # 족보: 판 위에 있던 웨이브 수의 판 평균, 그리고 한 번이라도 있던 판 비율
            def hand(k):
                have = sum(1 for d in R if int(d[k]) > 0)
                return f"{have / n:.0%} ({sum(int(d[k]) for d in R) / n:.1f})"
            print(f"| {MODES[m]} | {g} | {n} | {cl / n:.0%} | {lo:.0%} ~ {hi:.0%} | {wv:.1f} | {took / n:.0%} | {ds / n:.0%} | {bl / n:.0%} | {hand('five')} | {hand('sf')} | {hand('royal')} | {hand('four')} |")
    print("\n족보 칸: 그 족보가 판 위에 한 번이라도 있던 판 비율 (판당 있던 웨이브 수 평균).\n")
    # 문양 고른 분포 (켬 갈래)
    print("| 모드 | 더블 샷 문양 ♠ ♥ ♦ ♣ | 블렌드 문양 ♠ ♥ ♦ ♣ | 같은 문양에 둘 다 | 마신 웨이브 평균 (더블 샷 · 블렌드) |")
    print("|---|---|---|---|---|")
    for m in (0, 1, 2, 3):
        R = rows.get(("on", m), [])
        if not R:
            continue
        cnt = [[0] * 4, [0] * 4]
        same = 0
        wsum = [[0, 0], [0, 0]]
        for d in R:
            a, b = int(d["ds_suit"]), int(d["bl_suit"])
            if int(d["ds"]) and 0 <= a < 4:
                cnt[0][a] += 1; wsum[0][0] += int(d["ds"]); wsum[0][1] += 1
            if int(d["bl"]) and 0 <= b < 4:
                cnt[1][b] += 1; wsum[1][0] += int(d["bl"]); wsum[1][1] += 1
            if int(d["ds"]) and int(d["bl"]) and a == b:
                same += 1
        avg = lambda w: f"{w[0] / w[1]:.1f}" if w[1] else "-"
        print(f"| {MODES[m]} | {' '.join(map(str, cnt[0]))} | {' '.join(map(str, cnt[1]))} | {same} | {avg(wsum[0])} · {avg(wsum[1])} |")
    # 마신 횟수 분포 (D-524: 여러 번 마실 수 있음, DECK 줄 dsn · bln)
    if any("dsn" in d for R in rows.values() for d in R):
        print("\n| 모드 | 갈래 | 덱 칵테일 창 평균 | 마신 잔 0 · 1 · 2 · 3 · 4+ | 평균 더블 샷 · 블렌드 | 한 바퀴 평균 | 가장 많은 문양 비율 평균 |")
        print("|---|---|---|---|---|---|---|")
        for m in (0, 1, 2, 3):
            for g in ("on", "late"):
                R = rows.get((g, m), [])
                if not R:
                    continue
                n = len(R)
                tot = [int(d.get("dsn", 0)) + int(d.get("bln", 0)) for d in R]
                dist = [sum(1 for t in tot if t == k) for k in range(4)] + [sum(1 for t in tot if t >= 4)]
                share = [max(int(d[k]) for k in "shdc") / int(d["cycle"]) for d in R]
                print(f"| {MODES[m]} | {g} | {sum(int(d['offers']) for d in R) / n:.1f} | {' · '.join(f'{x / n:.0%}' for x in dist)} | "
                      f"{sum(int(d.get('dsn', 0)) for d in R) / n:.2f} · {sum(int(d.get('bln', 0)) for d in R) / n:.2f} | {sum(int(d['cycle']) for d in R) / n:.1f} | {sum(share) / n:.0%} |")
    print("\n상위 조커 조합 가능 확률은 같은 폴더를 `python3 tools/sim/upper_chance.py` 로 읽는다 (UPOSS 줄, 갈래 on · off).")

if __name__ == "__main__":
    main()
