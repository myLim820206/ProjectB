#!/usr/bin/env python3
"""상위 조커 조합 가능 확률 모으기 (이슈 #135). tools/sim/upper_chance.sh 가 만든 폴더를 읽어 마크다운 표를 찍는다.
   python3 tools/sim/upper_chance.py <결과 폴더 | 원자료 파일> [비교할 예전 원자료 파일]
판 비율 = 그 상태가 한 웨이브라도 생긴 판 / 모든 판. 처음 웨이브 = 그 상태가 생긴 판들의 중앙값 (25~75%).
"""
import math
import pathlib
import statistics as st
import sys
from collections import defaultdict

JN = ["광대", "모자 장수", "웃는 가면", "희비극", "할리퀸", "지휘봉", "잭", "체셔", "방울", "스타"]
# (재료 A, 재료 B, 이름, ★) — Source/ProjectB/PDCore.cpp GPDUpper 와 같은 순서
UP = [
    (0, 1, "장미 칠하는 정원사", 0), (0, 3, "트위들덤과 트위들디", 1), (0, 5, "도도새", 0), (0, 7, "애벌레", 0), (0, 8, "공작부인", 0),
    (0, 9, "거울 나라", 1), (1, 2, "3월 토끼", 0), (1, 4, "하트 왕", 0), (1, 6, "하트 잭", 0), (1, 7, "미친 다과회", 1),
    (1, 8, "흰 토끼", 1), (2, 3, "험프티 덤프티", 0), (2, 4, "붉은 여왕", 1), (2, 5, "가짜 거북", 1), (2, 6, "그리핀", 0),
    (2, 7, "웃음만 남은 고양이", 1), (3, 4, "하얀 여왕", 0), (3, 5, "바다코끼리와 목수", 1), (3, 6, "하얀 기사", 0), (3, 9, "말하는 꽃들", 0),
    (4, 6, "하트 여왕", 1), (4, 8, "홍학 크로케", 0), (4, 9, "트럼프 근위대", 0), (5, 7, "체스판", 0), (5, 8, "겨울잠쥐", 1),
    (5, 9, "유니콘", 0), (6, 7, "재버워키", 1), (6, 8, "사자", 0), (7, 9, "꿈꾸는 붉은 왕", 0), (8, 9, "반짝반짝 작은 박쥐", 0),
]
MODES = [(0, "30"), (1, "60"), (2, "100"), (3, "무한")]
GROUPS = ("base", "keep", "nosame", "nobonus", "nostar", "off", "on", "d49", "d49nostar", "d516", "d516nostar", "late")  # off · on = deck_compare.sh (덱 칵테일 없음 / 있음, D-519)
TITLE = {"base": "보통 봇 (상위 · 같은 조커 합치기 다 함)", "keep": "상위 조커를 합치지 않는 봇", "nosame": "같은 조커 합치기를 하지 않는 봇", "nobonus": "같은 조커 합치기 배율 ×1.0 봇", "nostar": "★ 잠근 봇",
         "off": "덱 칵테일 없음 (D-519 비교)", "on": "덱 칵테일 있음 (D-519, 봇이 먼저 마심)", "d49": "DOC/design/49 시안", "d49nostar": "49 시안 + ★ 잠금", "d516": "D-516 (★ ×1.8 · 왕관 ×2.4)", "d516nostar": "D-516 + ★ 잠금", "late": "덱 칵테일 있음, 봇은 보상 순서대로 (QA 51)"}
PAIRS = (("base", "nostar"), ("on", "nostar"), ("d49", "d49nostar"), ("d516", "d516nostar"))  # ★ 게임체인저: 앞 갈래 클리어 − 뒤 갈래 클리어
ARR = ("pres", "fpres", "preslv", "fpreslv", "adj", "fadj", "adjlv", "fadjlv", "jpres", "fjpres", "jlv", "fjlv", "jmax")


def lines(path):
    """(갈래, UPOSS 줄). 폴더 = upper_chance.sh 결과, 파일 = 한 줄에 '<갈래> UPOSS ...' (DOC/design/data 의 원자료)"""
    p = pathlib.Path(path)
    if p.is_file():
        for line in p.read_text().splitlines():
            grp, _, rest = line.partition(" ")
            if rest.startswith("UPOSS "):
                yield grp, rest
        return
    for f in sorted(p.glob("*-m*-s*.txt")):
        for line in f.read_text().splitlines():
            if line.startswith("UPOSS "):
                yield f.name.split("-")[0], line


def parse(path):
    runs = []
    for grp, line in lines(path):
        d = {"group": grp}
        for tok in line.split()[1:]:
            k, v = tok.split("=", 1)
            d[k] = v
        for k in ("seed", "mode", "clear", "wave", "phases"):
            d[k] = int(d[k])
        for k in ("samemerges", "samedeep", "samemaxdepth", "starmaxlv", "starf10", "starf30"):
            d[k] = int(d.get(k, 0))
        d["starlvat"] = [int(x) for x in d["starlvat"].split(",")] if "starlvat" in d else None
        sl = d.get("starlog", "-")
        d["stars"] = [] if sl == "-" else [(int(a), int(b), int(c), float(e)) for a, b, c, e in (x.split(":") for x in sl.split(","))]
        for k in ARR:
            d[k] = [int(x) for x in d[k].split(",")]
        d["built"] = set() if d["upperlog"] == "-" else {int(x.split(":")[1]) for x in d["upperlog"].split(",")}
        d["nbuilt"] = 0 if d["upperlog"] == "-" else len(d["upperlog"].split(","))
        runs.append(d)
    return runs


def pct(k, n):
    return "—" if n == 0 else f"{100 * k / n:.0f}%"


def q(v, p):
    s = sorted(v)
    i = (len(s) - 1) * p
    lo, hi = math.floor(i), math.ceil(i)
    return s[lo] + (s[hi] - s[lo]) * (i - lo)


def wave(v):
    v = [x for x in v if x > 0]
    if not v:
        return "—"
    return f"{st.median(v):.0f} ({q(v, .25):.0f}~{q(v, .75):.0f})"


def rate(rs, key, i):
    return sum(1 for r in rs if r[key][i] > 0)


def wilson(k, n, z=1.96):
    if n == 0:
        return (0, 0)
    p = k / n
    den = 1 + z * z / n
    c = (p + z * z / (2 * n)) / den
    h = z * math.sqrt(p * (1 - p) / n + z * z / (4 * n * n)) / den
    return (max(0, c - h), min(1, c + h))


def main(path, base_path=None):
    runs = parse(path)
    cell = defaultdict(list)
    for r in runs:
        cell[(r["group"], r["mode"])].append(r)
    commit = pathlib.Path(path) / "commit.txt"
    print(f"판 {len(runs)}개 읽음" + (f", 커밋 {commit.read_text().strip()}" if commit.is_file() else "") + "\n")
    groups = [g for g in GROUPS if any(k[0] == g for k in cell)]
    print("| 갈래 | 모드 | 판 | 클리어 (95% 범위) | 무너진 웨이브 중앙 | 판당 상위 조커 | 판당 같은 조커 합치기 | 그중 겹침 (이미 합친 조커를 또) | 가장 깊은 겹침 중앙 |")
    print("|---|---|---|---|---|---|---|---|---|")
    for g in groups:
        for m, mn in MODES:
            rs = cell[(g, m)]
            if not rs:
                continue
            n = len(rs)
            k = sum(r["clear"] for r in rs)
            lo, hi = wilson(k, n)
            print(f"| {g} | {mn} | {n} | {pct(k, n)} ({100 * lo:.0f}~{100 * hi:.0f}%) | {st.median(r['wave'] for r in rs):.0f} | "
                  f"{st.mean(r['nbuilt'] for r in rs):.1f} | {st.mean(r['samemerges'] for r in rs):.1f} | {st.mean(r['samedeep'] for r in rs):.1f} | {st.median(r['samemaxdepth'] for r in rs):.0f} |")
    if base_path:
        old = defaultdict(list)
        for r in parse(base_path):
            old[(r["group"], r["mode"])].append(r)
        print("\n## 예전과 비교 (base, 조건 충족 판 비율 예전 → 지금, ★ 는 레벨 넣음)\n")
        print("| # | 상위 조커 | " + " | ".join(MODE for _, MODE in MODES) + " |")
        print("|---|---|" + "---|" * len(MODES))
        for u, (a, b, nm, star) in enumerate(UP):
            cols = []
            for m, _ in MODES:
                o, c = old[("base", m)], cell[("base", m)]
                cols.append(f"{pct(rate(o, 'adjlv', u), len(o))} → {pct(rate(c, 'adjlv', u), len(c))}")
            print(f"| {u + 1} | {'★ ' if star else ''}{nm} | " + " | ".join(cols) + " |")
        print("\n| 모드 | 예전 클리어 | 지금 클리어 | 같은 씨앗: 지금만 깬 판 · 예전만 깬 판 |")
        print("|---|---|---|---|")
        for m, mn in MODES:
            o, c = old[("base", m)], cell[("base", m)]
            os_ = {r["seed"]: r["clear"] for r in o}
            cs = {r["seed"]: r["clear"] for r in c}
            both = set(os_) & set(cs)
            print(f"| {mn} | {pct(sum(os_.values()), len(o))} | {pct(sum(cs.values()), len(c))} | "
                  f"{sum(1 for x in both if cs[x] and not os_[x])} · {sum(1 for x in both if os_[x] and not cs[x])} |")

    if any(r.get("stars") for r in runs) or any(k[0] in ("d49", "d516", "nostar") for k in cell):
        print("\n## ★ 상위 조커 (만든 판 · 만든 때 · 레벨)\n")
        print("판 위력 배 = 만들기 직전 대비 직후 봇 판 위력 어림 (고유 능력은 일부만 반영). Lv10 · Lv30 = ★ 를 만든 판 중 판 위 ★ 가 그 레벨에 닿은 판\n")
        print("| 갈래 | 모드 | ★ 만든 판 | 판당 ★ | 첫 ★ 웨이브 중앙 | 만들 때 레벨 중앙 | 판 위력 배 중앙 | Lv10 | Lv30 | 판 끝 ★ 최고 레벨 중앙 |")
        print("|---|---|---|---|---|---|---|---|---|---|")
        for g in groups:
            for m, mn in MODES:
                rs = cell[(g, m)]
                if not rs:
                    continue
                n = len(rs)
                sr = [r for r in rs if r["stars"]]
                if not sr:
                    print(f"| {g} | {mn} | 0% | 0 | — | — | — | — | — | — |")
                    continue
                allst = [x for r in sr for x in r["stars"]]
                print(f"| {g} | {mn} | {pct(len(sr), n)} | {st.mean(len(r['stars']) for r in rs):.1f} | {st.median(r['stars'][0][0] for r in sr):.0f} | "
                      f"{st.median(x[2] for x in allst):.0f} | {st.median(x[3] for x in allst):.2f} | {pct(sum(1 for r in sr if r['starf10']), len(sr))} | "
                      f"{pct(sum(1 for r in sr if r['starf30']), len(sr))} | {st.median(r['starmaxlv'] for r in sr):.0f} |")
        if any(r.get("starlvat") for r in runs):
            print("\n### ★ 레벨 분포 (★ 를 만든 판만, 판 위 ★ 중 가장 높은 레벨)\n")
            print("판 끝 = 판이 끝날 때까지 가장 높았던 레벨. 웨이브 열은 그 웨이브에 ★ 가 판에 있던 판의 중앙 (25~75%) · 판 수\n")
            print("| 갈래 | 모드 | ★ 판 | 판 끝 중앙 (25~75%) | Lv10+ | Lv20+ | Lv30+ | Lv40+ | Lv50+ | 웨이브 30 | 45 | 60 | 80 |")
            print("|---|---|---|---|---|---|---|---|---|---|---|---|---|")
            for g in groups:
                for m, mn in MODES:
                    sr = [r for r in cell[(g, m)] if r["stars"] and r.get("starlvat")]
                    if not sr:
                        continue
                    mx = [r["starmaxlv"] for r in sr]
                    reach = " | ".join(pct(sum(1 for x in mx if x >= L), len(sr)) for L in (10, 20, 30, 40, 50))
                    at = []
                    for qi in (1, 2, 3, 4):
                        v = [r["starlvat"][qi] for r in sr if r["starlvat"][qi] > 0]
                        at.append(f"{st.median(v):.0f} ({q(v, .25):.0f}~{q(v, .75):.0f}) · {len(v)}" if v else "—")
                    print(f"| {g} | {mn} | {len(sr)} | {st.median(mx):.0f} ({q(mx, .25):.0f}~{q(mx, .75):.0f}) | {reach} | " + " | ".join(at) + " |")
        print("\n### ★ 게임체인저: 같은 씨앗 클리어 차이 (★ 열림 − ★ 잠금)\n")
        print("| 비교 | 모드 | ★ 열림 클리어 | ★ 잠금 클리어 | 차이 | 무너진 웨이브 중앙 (열림 · 잠금) |")
        print("|---|---|---|---|---|---|")
        for a, b in PAIRS:
            for m, mn in MODES:
                ra, rb = cell[(a, m)], cell[(b, m)]
                if not ra or not rb:
                    continue
                ca, cb = sum(r["clear"] for r in ra) / len(ra), sum(r["clear"] for r in rb) / len(rb)
                print(f"| {a} vs {b} | {mn} | {100 * ca:.0f}% | {100 * cb:.0f}% | {100 * (ca - cb):+.0f}%p | {st.median(r['wave'] for r in ra):.0f} · {st.median(r['wave'] for r in rb):.0f} |")

    for g in groups:
        title = TITLE[g]
        print(f"\n## 조합 조건 충족 판 비율 — {title}\n")
        print("★ 칸은 `레벨 조건 뺌 / 넣음`. 넣음 = 둘 다 조커 레벨 10 이상 (실제 게임 조건). 맞닿기는 D-514 전 원자료에서만 조건 (뒤로는 같이 있으면 충족).\n")
        print("| # | 상위 조커 | 재료 | " + " | ".join(f"{m}" for _, m in MODES) + (" | 100 실제로 만든 판 |" if g == "base" else " |"))
        print("|---|---|---|" + "---|" * len(MODES) + ("---|" if g == "base" else ""))
        for u, (a, b, nm, star) in enumerate(UP):
            cols = []
            for m, _ in MODES:
                rs = cell[(g, m)]
                n = len(rs)
                c = pct(rate(rs, "adj", u), n)
                if star:
                    c = f"{c} / **{pct(rate(rs, 'adjlv', u), n)}**"
                cols.append(c)
            extra = ""
            if g == "base":
                rs = cell[(g, 2)]
                extra = f" {pct(sum(1 for r in rs if u in r['built']), len(rs))} |"
            print(f"| {u + 1} | {'★ ' if star else ''}{nm} | {JN[a]} + {JN[b]} | " + " | ".join(cols) + " |" + extra)

    for g in groups:
        print(f"\n## 단계별 깔때기 ({g}): 재료 둘이 같이 있음 → 맞닿음 → (★) 레벨까지, 판 비율\n")
        print("| # | 상위 조커 | " + " | ".join(f"{m}: 같이 · 맞닿음{'' } · ★레벨" for _, m in MODES) + " |")
        print("|---|---|" + "---|" * len(MODES))
        for u, (a, b, nm, star) in enumerate(UP):
            cols = []
            for m, _ in MODES:
                rs = cell[(g, m)]
                n = len(rs)
                s = f"{pct(rate(rs, 'pres', u), n)} · {pct(rate(rs, 'adj', u), n)}"
                if star:
                    s += f" · {pct(rate(rs, 'adjlv', u), n)}"
                cols.append(s)
            print(f"| {u + 1} | {'★ ' if star else ''}{nm} | " + " | ".join(cols) + " |")

    for g in groups:
        print(f"\n## 처음 맞닿은 웨이브 ({g}, 중앙 (25~75%), 생긴 판만). ★ 는 레벨까지 된 웨이브도\n")
        print("| # | 상위 조커 | " + " | ".join(MODE for _, MODE in MODES) + " |")
        print("|---|---|" + "---|" * len(MODES))
        for u, (a, b, nm, star) in enumerate(UP):
            cols = []
            for m, _ in MODES:
                rs = cell[(g, m)]
                s = wave([r["fadj"][u] for r in rs])
                if star:
                    s += f" / ★ {wave([r['fadjlv'][u] for r in rs])}"
                cols.append(s)
            print(f"| {u + 1} | {'★ ' if star else ''}{nm} | " + " | ".join(cols) + " |")

    for g in groups:
        print(f"\n## 기본 조커 ({g}): 판에 있던 판 · 처음 웨이브 · 레벨 10 넘은 판 · 판 최고 레벨 중앙\n")
        print("| 조커 | " + " | ".join(f"{m}: 있던 판 · 처음 · 레벨10 판 · 최고 레벨" for _, m in MODES) + " |")
        print("|---|" + "---|" * len(MODES))
        for j, nm in enumerate(JN):
            cols = []
            for m, _ in MODES:
                rs = cell[(g, m)]
                n = len(rs)
                mx = [r["jmax"][j] for r in rs if r["jpres"][j] > 0]
                cols.append(f"{pct(rate(rs, 'jpres', j), n)} · {wave([r['fjpres'][j] for r in rs])} · {pct(rate(rs, 'jlv', j), n)} · {st.median(mx) if mx else '—'}")
            print(f"| {nm} | " + " | ".join(cols) + " |")

    print("\n## 요약 수치\n")
    for g in groups:
        for m, mn in MODES:
            rs = cell[(g, m)]
            if not rs:
                continue
            n = len(rs)
            kinds_adj = [sum(1 for u in range(30) if r["adjlv"][u] > 0) for r in rs]
            ever = sum(1 for u in range(30) if any(r["adjlv"][u] > 0 for r in rs))
            over10 = sum(1 for u in range(30) if rate(rs, "adjlv", u) >= 0.1 * n)
            star_any = sum(1 for r in rs if any(r["adjlv"][u] > 0 for u in range(30) if UP[u][3]))
            star_any_nolv = sum(1 for r in rs if any(r["adj"][u] > 0 for u in range(30) if UP[u][3]))
            print(f"- {g} {mn}: 판당 조건 충족 종류 {st.mean(kinds_adj):.1f}, 한 번이라도 충족 {ever}/30종, 판 10% 이상 {over10}/30종, "
                  f"★ 하나라도 (레벨 넣음) {pct(star_any, n)} · (뺌) {pct(star_any_nolv, n)}, 판당 만든 상위 조커 {st.mean(r['nbuilt'] for r in rs):.1f}")


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else None)
