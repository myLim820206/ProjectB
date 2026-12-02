#!/usr/bin/env python3
"""덱 칵테일 있음 / 없음 레벨링 비교 (이슈 #180). deck_compare.sh 결과 폴더 (JTYPE · STAR · STUDY · UPOSS · DECK 줄을 남긴 것) 를 읽는다.
   python3 tools/sim/deck_level.py <결과 폴더>
"""
import os, statistics as st, sys
from collections import defaultdict

MODES = {0: "30", 1: "60", 2: "100", 3: "무한"}
JOKERS = ["광대", "모자 장수", "웃는 가면", "희비극", "할리퀸", "지휘봉", "잭", "체셔", "방울", "스타"]
HANDS = ["로열", "파이브", "SF", "포카드", "풀하우스", "플러시", "스트레이트", "트리플", "투 페어", "원 페어"]
STAR_W = [20, 30, 45, 60, 80, 100]

def kv(line):
    return {k: v for k, v in (t.split("=", 1) for t in line.split()[1:] if "=" in t)}

def ints(s):
    return [int(x) for x in s.split(",")]

def med(v):
    return f"{st.median(v):.0f}" if v else "-"

def mean(v, f="{:.1f}"):
    return f.format(sum(v) / len(v)) if v else "-"

def main():
    root = sys.argv[1]
    R = defaultdict(dict)  # (group, mode) -> seed -> {tag: dict}
    for name in sorted(os.listdir(root)):
        if not name.endswith(".txt") or name in ("jobs.txt", "commit.txt"):
            continue
        g, m, s = name[:-4].split("-")
        rec = {}
        for line in open(os.path.join(root, name), encoding="utf-8"):
            tag = line.split(" ", 1)[0]
            if tag in ("JTYPE", "STAR", "STUDY", "UPOSS", "DECK", "STUCK"):
                rec[tag] = kv(line)
        R[(g, int(m[1:]))][int(s[1:])] = rec
    stuck = sum(1 for d in R.values() for r in d.values() if "STUCK" in r or r.get("STUDY", {}).get("stuck") == "1")
    print(f"멈춤 (STUCK · stuck=1): {stuck}판\n")

    print("## 클리어 · 같은 씨앗\n")
    print("| 모드 | 판 | 끔 | 켬 | 켬만 깬 판 · 끔만 깬 판 | 평균 웨이브 끔 → 켬 |")
    print("|---|---|---|---|---|---|")
    for m in (0, 1, 2, 3):
        A, B = R.get(("off", m), {}), R.get(("on", m), {})
        seeds = sorted(set(A) & set(B))
        if not seeds:
            continue
        ca = [int(A[s]["STUDY"]["clear"]) for s in seeds]
        cb = [int(B[s]["STUDY"]["clear"]) for s in seeds]
        only_on = sum(1 for a, b in zip(ca, cb) if b and not a)
        only_off = sum(1 for a, b in zip(ca, cb) if a and not b)
        wa = [int(A[s]["STUDY"]["wave"]) for s in seeds]
        wb = [int(B[s]["STUDY"]["wave"]) for s in seeds]
        print(f"| {MODES[m]} | {len(seeds)} | {sum(ca) / len(seeds):.0%} | {sum(cb) / len(seeds):.0%} | {only_on} · {only_off} | {mean(wa)} → {mean(wb)} |")

    print("\n## 조커 레벨링\n")
    print("| 모드 | 갈래 | 조커 평균 레벨 10 · 20 · 30웨이브 | 판 끝 최고 레벨 중앙 | 판당 먹이기 | 판당 만든 상위 | 판당 같은 조커 합치기 | 판 끝 조커 수 |")
    print("|---|---|---|---|---|---|---|---|")
    for m in (0, 1, 2, 3):
        for g in ("off", "on"):
            D = R.get((g, m), {})
            if not D:
                continue
            J = [r["JTYPE"] for r in D.values()]
            S = [r["STUDY"] for r in D.values()]
            lv = [mean([float(j[k]) for j in J if float(j[k]) > 0]) for k in ("lv10", "lv20", "lv30")]
            print(f"| {MODES[m]} | {g} | {' · '.join(lv)} | {med([int(s['jmaxlv']) for s in S])} | {mean([int(s['feeds']) for s in S])} | {mean([int(s['uppers']) for s in S])} | {mean([int(s['samemerges']) for s in S])} | {mean([int(s['jnow']) for s in S])} |")

    print("\n## ★ 상위 조커 레벨링\n")
    print("| 모드 | 갈래 | ★ 만든 판 | 판당 ★ | 첫 ★ 웨이브 중앙 | Lv10 스킬 웨이브 중앙 | Lv40 스킬 닿은 판 · 웨이브 중앙 | ★ 최고 레벨 (★ 있던 판 중앙) " + " ".join(f"{w}" for w in STAR_W) + " |")
    print("|---|---|---|---|---|---|---|---|")
    for m in (0, 1, 2, 3):
        for g in ("off", "on"):
            D = R.get((g, m), {})
            if not D:
                continue
            St = [r["STAR"] for r in D.values()]
            n = len(St)
            made = [s for s in St if int(s["made"]) > 0]
            first = [int(s["starlog"].split(",")[0].split(":")[0]) for s in made if s["starlog"] != "-"]
            sk1 = [int(s["sk1"]) for s in made if int(s["sk1"]) > 0]
            sk2 = [int(s["sk2"]) for s in made if int(s["sk2"]) > 0]
            at = []
            for q in range(6):
                v = [ints(r["UPOSS"]["starlvat"])[q] for r in D.values()]
                v = [x for x in v if x > 0]
                at.append(med(v))
            print(f"| {MODES[m]} | {g} | {len(made) / n:.0%} | {sum(int(s['made']) for s in St) / n:.1f} | {med(first)} | {med(sk1)} | {len(sk2) / n:.0%} · {med(sk2)} | {' · '.join(at)} |")

    print("\n## 족보 (판 위에 한 번이라도 있던 판 비율, 괄호 = 판당 있던 웨이브 수)\n")
    print("| 모드 | 갈래 | " + " | ".join(HANDS[:6]) + " |")
    print("|---|---|" + "---|" * 6)
    for m in (0, 1, 2, 3):
        for g in ("off", "on"):
            D = R.get((g, m), {})
            if not D:
                continue
            H = [ints(r["STUDY"]["hands"]) for r in D.values()]
            n = len(H)
            cells = [f"{sum(1 for h in H if h[i] > 0) / n:.0%} ({sum(h[i] for h in H) / n:.1f})" for i in range(6)]
            print(f"| {MODES[m]} | {g} | " + " | ".join(cells) + " |")

    print("\n## 기본 조커 만든 판 비율 (판에 한 번이라도 만든 판)\n")
    print("| 모드 | 갈래 | " + " | ".join(JOKERS) + " |")
    print("|---|---|" + "---|" * 10)
    for m in (0, 1, 2, 3):
        for g in ("off", "on"):
            D = R.get((g, m), {})
            if not D:
                continue
            Bt = [ints(r["STUDY"]["built"]) for r in D.values()]
            Pr = [ints(r["UPOSS"]["jpres"]) for r in D.values()]
            n = len(Bt)
            cells = [f"{sum(1 for b, p in zip(Bt, Pr) if b[i] > 0 or p[i] > 0) / n:.0%}" for i in range(10)]
            print(f"| {MODES[m]} | {g} | " + " | ".join(cells) + " |")

if __name__ == "__main__":
    main()
