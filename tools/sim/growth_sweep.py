#!/usr/bin/env python3
"""모드 체력 증가율 스윕 모으기 (이슈 #143). python3 tools/sim/growth_sweep.py <결과 폴더 ...>"""
import math
import pathlib
import statistics as st
import sys
from collections import defaultdict

MODES = {0: "30", 1: "60", 2: "100", 3: "무한"}


def wilson(k, n, z=1.96):
    p = k / n
    den = 1 + z * z / n
    c = (p + z * z / (2 * n)) / den
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / den
    return max(0, c - h), min(1, c + h)


def main(paths):
    cell = defaultdict(list)
    for path in paths:
        for f in pathlib.Path(path).glob("g-m*-g*-s*.txt"):
            for line in f.read_text().splitlines():
                if line.startswith("STUDY "):
                    d = dict(t.split("=", 1) for t in line.split()[1:] if "=" in t)
                    cell[(int(d["mode"]), d["growth"])].append((int(d["seed"]), int(d["clear"]), int(d["wave"]), int(d["stuck"])))
    print("| 모드 | 증가율 | 판 | 클리어 (95% 범위) | 무너진 웨이브 중앙 (25~75%) | 멈춘 판 |")
    print("|---|---|---|---|---|---|")
    for (m, g) in sorted(cell, key=lambda k: (k[0], float(k[1]))):
        rs = cell[(m, g)]
        n = len(rs)
        k = sum(r[1] for r in rs)
        lo, hi = wilson(k, n)
        w = sorted(r[2] for r in rs)
        q = lambda p: w[int(round((n - 1) * p))]
        print(f"| {MODES[m]} | {g} | {n} | {100 * k / n:.0f}% ({100 * lo:.0f}~{100 * hi:.0f}%) | {st.median(w):.1f} ({q(.25)}~{q(.75)}) | {sum(r[3] for r in rs)} |")


if __name__ == "__main__":
    main(sys.argv[1:])
