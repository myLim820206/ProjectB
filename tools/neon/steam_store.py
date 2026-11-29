"""스팀 스토어 상품 이미지 (캡슐 · 라이브러리) — 시작 화면 네온 간판 화풍

    python3 tools/neon/steam_store.py 출력폴더 mock      → 헤더 캡슐 시안 A · B · C (920x430) + 비교판
    python3 tools/neon/steam_store.py 출력폴더 all X     → 고른 시안 X 로 모든 규격

간판(BAR + 필기체 Alice + 금빛 마티니)은 logo_alice 의 같은 점, 잔은 game_icon_mock 의 잔(얼음 · 분홍 꼬치 · 반짝이).
좌표 단위: 간판 단위 u (Alice k=1 기준, 글자 높이 약 90u). 화면 px = u * s.
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, os.path.dirname(__file__))
from logo_strokes import catmull  # noqa: E402
from logo_alice import ALICE, BAR, BAR_WORD, BAR_ADV  # noqa: E402
from neon import suit, joker  # noqa: E402

PINK, CYAN, GOLD, WHITE = (255, 70, 200), (110, 220, 255), (255, 222, 80), (255, 255, 255)
SUITC = {'spade': (127, 184, 255), 'heart': (255, 106, 138), 'diamond': (255, 217, 106), 'club': (70, 160, 255)}
JOKER = (255, 154, 213)
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'


def rot(pts, cx, cy, deg):
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return [(cx + (x - cx) * c - (y - cy) * s, cy + (x - cx) * s + (y - cy) * c) for x, y in pts]


def rrect(x0, y0, x1, y1, r, n=8):
    P = []
    for cx, cy, a0 in ((x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)):
        for k in range(n + 1):
            a = math.radians(a0 + k * 90 / n)
            P.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    P.append(P[0])
    return P


class Scene:
    """선(px 좌표)을 모았다가 네온으로 굽는다. 선 = (점들, 색, 굵기px, 밝기)"""

    def __init__(self, W, H):
        self.W, self.H = W, H
        self.lines, self.texts = [], []
        self.lights = []  # 벽에 비치는 색 빛 (x, y, 반지름, 색, 세기)

    def ln(self, pts, c, w, b=1.0):
        self.lines.append((pts, c, w, b))

    def txt(self, x, y, s, c, px, b=1.0, track=0.0, anchor='mm'):
        self.texts.append((x, y, s, c, px, b, track, anchor))

    def light(self, x, y, r, c, k=1.0):
        self.lights.append((x, y, r, c, k))

    # ------------------------------------------------ 간판
    def sign(self, cx, cy, s, sub=True, tilt=8, martini=True, b=1.0, light=True):
        """시작 화면 간판. (cx, cy) = 간판 가운데, s = px/u. 간판 크기 약 360u x 210u (부제 포함 240u)"""
        T = lambda pts: [(cx + x * s, cy + y * s) for x, y in pts]
        # 간판 원점: Alice 기준선 왼쪽 끝 (-175u, +55u)
        ox, oy = -150, 55
        # BAR (하늘 속 빈 블록 글자, 기울이지 않음)
        kb = 0.6
        for i, ch in enumerate(BAR_WORD):
            for poly in BAR[ch]:
                P = [(ox - 2 + (i * BAR_ADV + px * 0.8) * kb, oy - 95 + (py) * kb) for px, py in poly]
                self.ln(T(P), CYAN, 1.9 * s, b)
        # Alice (분홍 필기체, 오른쪽 위로 tilt 도)
        k = 1.0
        acx = ox + 105
        for letter in ALICE:
            for st in letter:
                P = rot([(ox + x * k, oy + y * k) for x, y in catmull(st)], acx, oy, -tilt)
                self.ln(T(P), PINK, 4.0 * s, b)
        und = rot(catmull([(ox + 22, oy + 26), (acx, oy + 22), (ox + 200, oy + 14)]), acx, oy, -tilt)
        self.ln(T(und), PINK, 3.0 * s, b)
        if martini:
            self.glass(cx + 108 * s, cy - 48 * s, s, tilt, b)
        if sub:
            self.txt(cx + 5 * s, cy + 108 * s, 'LATE NIGHT POKER', GOLD, 15 * s, b * 0.95, track=7 * s)
        if light:
            self.light(cx - 85 * s, cy - 70 * s, 110 * s, CYAN, 0.55)
            self.light(cx - 10 * s, cy + 10 * s, 190 * s, PINK, 0.8)
            self.light(cx + 110 * s, cy - 20 * s, 100 * s, GOLD, 0.35)

    def glass(self, gx, gy, s, tilt=8, b=1.0):
        """금빛 마티니: (gx, gy) = 잔 윗변 가운데"""
        w, h = 34, 72  # 잔 반 너비, 전체 높이 (u)
        bowl = h * 0.5
        G = lambda pts: [(gx + x * s, gy + y * s) for x, y in rot(pts, 0, h / 2, -tilt)]
        self.ln(G([(-w, 0), (w, 0), (0, bowl), (-w, 0)]), GOLD, 2.6 * s, b)
        self.ln(G([(0, bowl), (0, h * 0.9)]), GOLD, 2.6 * s, b)
        self.ln(G([(-w * 0.55, h), (w * 0.55, h), (w * 0.18, h * 0.9), (-w * 0.18, h * 0.9), (-w * 0.55, h)]), GOLD, 2.4 * s, b)
        self.ln(G([(-w * 0.62, bowl * 0.24), (w * 0.62, bowl * 0.24)]), CYAN, 2.0 * s, b)
        q = w * 0.15
        ix, iy = w * 0.02, bowl * 0.52
        self.ln(G([(ix, iy - q), (ix + q, iy), (ix, iy + q), (ix - q, iy), (ix, iy - q)]), CYAN, 1.8 * s, b)
        self.ln(G([(w * 0.04, bowl * 0.1), (w * 0.2, -h * 0.17)]), PINK, 2.0 * s, b)
        for a in (-78, -48, -18):
            t = math.radians(a)
            r0, r1 = 10, 22
            sx, sy = w * 0.7, -h * 0.22
            self.ln(G([(sx + math.cos(t) * r0, sy + math.sin(t) * r0), (sx + math.cos(t) * r1, sy + math.sin(t) * r1)]), GOLD, 2.4 * s, b)

    # ------------------------------------------------ 카드
    def card(self, cx, cy, h, rank, kind, deg=0, b=1.0, wk=1.0):
        """네온 카드: 둥근 사각 틀 + 왼쪽 위 숫자 + 가운데 무늬 (조커는 광대 머리)"""
        w = h * 0.7
        col = JOKER if kind == 'joker' else SUITC[kind]
        R = lambda pts: rot(pts, cx, cy, deg)
        lw = max(1.2, h * 0.022) * wk
        self.ln(R(rrect(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, h * 0.09)), col, lw, b)
        if kind == 'joker':
            for p in joker(cx, cy + h * 0.06, h * 0.26):
                self.ln(R(p), col, lw * 0.9, b)
        else:
            for p in suit(kind)(cx, cy + h * 0.1, h * 0.2):
                self.ln(R(p), col, lw * 0.9, b)
            x, y = R([(cx, cy - h * 0.25)])[0]
            self.texts.append((x, y, rank, col, h * 0.24, b, 0, 'mm', deg))

    # ------------------------------------------------ 굽기
    def render(self, bg='brick', brick_h=None, alpha=False, glow=1.0, vignette=0.55):
        W, H, ss = self.W, self.H, 2
        S = (W * ss, H * ss)
        core = Image.new('RGB', S, 0)
        hot = Image.new('RGB', S, 0)
        cd, hd = ImageDraw.Draw(core), ImageDraw.Draw(hot)
        wmax = 1.0
        for pts, c, w, b in self.lines:
            col = tuple(int(v * b) for v in c)
            P = [(x * ss, y * ss) for x, y in pts]
            wp = max(1, int(round(w * ss)))
            wmax = max(wmax, w)
            cd.line(P, fill=col, width=wp, joint='curve')
            for p in (P[0], P[-1]):
                cd.ellipse([p[0] - wp / 2, p[1] - wp / 2, p[0] + wp / 2, p[1] + wp / 2], fill=col)
            hc = tuple(int((v * 0.55 + 255 * 0.45) * b) for v in c)
            hd.line(P, fill=hc, width=max(1, int(wp * 0.34)), joint='curve')
        for t in self.texts:
            x, y, s_, c, px, b, track, anchor = t[:8]
            deg = t[8] if len(t) > 8 else 0
            f = ImageFont.truetype(FONT, max(6, int(px * ss)))
            col = tuple(int(v * b) for v in c)
            hc = tuple(int((v * 0.4 + 255 * 0.6) * b) for v in c)
            lay = Image.new('L', S, 0)
            ld = ImageDraw.Draw(lay)
            if track:
                widths = [f.getlength(ch) for ch in s_]
                total = sum(widths) + track * ss * (len(s_) - 1)
                xx = x * ss - total / 2
                for ch, wd in zip(s_, widths):
                    ld.text((xx, y * ss), ch, fill=255, font=f, anchor='lm')
                    xx += wd + track * ss
            else:
                ld.text((x * ss, y * ss), s_, fill=255, font=f, anchor=anchor)
            if deg:
                lay = lay.rotate(-deg, center=(x * ss, y * ss), resample=Image.BICUBIC)
            core.paste(Image.new('RGB', S, col), (0, 0), lay)
            hot.paste(Image.new('RGB', S, hc), (0, 0), lay.filter(ImageFilter.MinFilter(3)))
        core = core.resize((W, H), Image.LANCZOS)
        hot = hot.resize((W, H), Image.LANCZOS)
        a = np.asarray(core, np.float32)
        h = np.asarray(hot, np.float32)
        # 빛번짐: 선 굵기에 맞춘 세 겹
        gl = np.zeros_like(a)
        for rad, amt in ((wmax * 1.2, 1.0), (wmax * 3.5, 0.9), (wmax * 9, 0.7)):
            gl += np.asarray(core.filter(ImageFilter.GaussianBlur(max(0.6, rad))), np.float32) * amt * glow
        # 바탕
        base = np.zeros((H, W, 3), np.float32) + np.array([6, 6, 11], np.float32)
        lit = np.zeros_like(base)
        yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
        for x, y, r, c, k in self.lights:
            d2 = ((xx - x) ** 2 + (yy - y) ** 2) / (r * r)
            lit += np.exp(-d2)[..., None] * np.array(c, np.float32) * 0.13 * k
        if bg == 'brick':
            bh = brick_h or H / 7
            g = Image.new('L', (W, H), 0)
            d = ImageDraw.Draw(g)
            lw = max(1, int(bh * 0.06))
            rows = int(H / bh) + 2
            bw = bh * 1.9
            for r in range(rows):
                y0 = r * bh
                d.line([(0, y0), (W, y0)], 255, lw)
                off = (r % 2) * bw / 2
                x = off - bw
                while x < W + bw:
                    d.line([(x, y0), (x, y0 + bh)], 255, lw)
                    x += bw
            m = np.asarray(g.filter(ImageFilter.GaussianBlur(lw * 0.6)), np.float32)[..., None] / 255
            # 벽돌 면은 살짝 밝고 줄눈은 검게, 빛을 받은 곳만 벽돌이 드러남
            base = base * (1 - m * 0.6) + np.array([4, 4, 7], np.float32) * (1 - m)
            lit = lit * (1 - m * 0.75) + gl * 0.10 * (1 - m * 0.75)
        img = base + lit
        if vignette:
            d = np.sqrt(((xx / W - 0.5) * 1.2) ** 2 + ((yy / H - 0.5)) ** 2)
            img *= (1 - np.clip(d - 0.35, 0, 1) * vignette)[..., None]
        if alpha:
            img = np.zeros_like(img)
            gl = gl * 0.7
        img = img + gl + a
        hm = h.max(axis=2, keepdims=True) / 255
        img = img * (1 - hm) + h * hm + img * hm * 0.2
        img = np.clip(img, 0, 255).astype(np.uint8)
        out = Image.fromarray(img)
        if alpha:  # 검은 바탕 위 결과를 알파로 (밝기 = 불투명도, 색은 되돌려 나눔)
            f = np.asarray(out, np.float32)
            al = np.clip(f.max(axis=2) * 1.15, 0, 255)
            rgb = np.where(al[..., None] > 0, np.clip(f / np.maximum(al[..., None], 1) * 255, 0, 255), 0)
            out = Image.fromarray(np.dstack([rgb, al]).astype(np.uint8), 'RGBA')
        return out


# ---------------------------------------------------------------- 헤더 시안 (920 x 430)
def header_A(W=920, H=430):
    """A 간판 그대로: 벽돌 벽 가운데 시작 화면 간판 + 부제"""
    sc = Scene(W, H)
    s = min(W / 420, H / 250)
    sc.sign(W / 2, H * 0.46, s)
    return sc


def scatter_cards(sc, x0, x1, y0, y1, h, seed=3, b=0.42, n=14, avoid=None):
    import random
    rnd = random.Random(seed)
    kinds = ['spade', 'heart', 'diamond', 'club']
    ranks = ['A', 'K', 'Q', 'J', '10', '9', '8', '7', '5', '3']
    gap = h * 0.82
    cols = int((x1 - x0) / gap)
    rows = int((y1 - y0) / (h * 1.12))
    cells = [(c, r) for c in range(cols) for r in range(rows)]
    rnd.shuffle(cells)
    for c, r in cells[:n]:
        cx = x0 + gap * (c + 0.5)
        cy = y0 + h * 1.12 * (r + 0.5)
        if avoid and avoid(cx, cy):
            continue
        if rnd.random() < 0.15:
            sc.card(cx, cy, h, '', 'joker', b=b)
        else:
            sc.card(cx, cy, h, rnd.choice(ranks), rnd.choice(kinds), b=b * rnd.uniform(0.7, 1.1))


def header_B(W=920, H=430):
    """B 간판 + 카드 판: 왼쪽 간판, 오른쪽 판 위 카드 타워들 (게임 장면 느낌, 어둡게)"""
    sc = Scene(W, H)
    s = min(W / 640, H / 260)
    scx = W * 0.36
    sc.sign(scx, H * 0.46, s)
    # 판 테두리
    bx0, by0, bx1, by1 = W * 0.66, H * 0.08, W * 0.98, H * 0.92
    sc.ln(rrect(bx0, by0, bx1, by1, H * 0.03), (127, 214, 255), max(1.2, H * 0.004), 0.45)
    ch = H * 0.15
    cards = [  # (열, 행, 숫자, 무늬, 밝기)
        (0, 0, 'A', 'spade', .9), (1, 0, 'K', 'spade', .55), (2, 0, '9', 'diamond', .5),
        (0, 1, '', 'joker', 1.0), (1, 1, 'Q', 'heart', .8), (2, 1, '7', 'club', .5),
        (0, 2, 'J', 'diamond', .55), (1, 2, '10', 'heart', .8), (2, 2, '', 'joker', .7),
        (0, 3, '3', 'club', .5), (1, 3, 'K', 'heart', .8), (2, 3, '5', 'spade', .45),
    ]
    gx = (bx1 - bx0) / 3
    gy = (by1 - by0) / 4
    for c, r, rk, kd, b in cards:
        sc.card(bx0 + gx * (c + 0.5), by0 + gy * (r + 0.5), ch, rk, kd, b=b)
    sc.light(bx0 + gx, by0 + gy * 2, H * 0.4, JOKER, 0.4)
    return sc


def header_C(W=920, H=430):
    """C 간판 + 카드 부채: 위에 간판, 아래 가장자리에서 펼친 로열 스트레이트 플러시(♥) + 가운데 조커"""
    sc = Scene(W, H)
    s = min(W / 520, H / 330)
    ch = H * 0.3
    hand = [('10', 'heart'), ('J', 'heart'), ('', 'joker'), ('Q', 'heart'), ('K', 'heart'), ('A', 'heart')]
    for i, (rk, kd) in enumerate(hand):
        u = (i - 2.5) / 2.5  # -1 ~ 1
        cx = W / 2 + u * W * 0.3
        cy = H * 0.9 + abs(u) ** 2 * H * 0.08
        sc.card(cx, cy, ch, rk, kd, deg=u * 22, b=0.55 if kd != 'joker' else 0.8)
    sc.light(W / 2, H * 0.95, H * 0.4, SUITC['heart'], 0.5)
    sc.sign(W / 2, H * 0.34, s * 0.92, sub=False)
    sc.txt(W / 2, H * 0.34 + 100 * s * 0.92, 'LATE NIGHT POKER', GOLD, 14 * s * 0.92, 0.95, track=7 * s * 0.92)
    return sc


# ---------------------------------------------------------------- 디펜스 장면 (임씨 11/29: 포커로 하는 디펜스 느낌)
PATHC = (120, 140, 180)


def path_at(P, d):
    """꺾은선 P 위 거리 d 의 점과 방향"""
    for (x0, y0), (x1, y1) in zip(P, P[1:]):
        L = math.hypot(x1 - x0, y1 - y0)
        if d <= L:
            t = d / L
            return (x0 + (x1 - x0) * t, y0 + (y1 - y0) * t), (x1 - x0, y1 - y0)
        d -= L
    return P[-1], (P[-1][0] - P[-2][0], P[-1][1] - P[-2][1])


def path_len(P):
    return sum(math.hypot(x1 - x0, y1 - y0) for (x0, y0), (x1, y1) in zip(P, P[1:]))


def lane(sc, P, half, dash, b=0.35):
    """길: 양쪽 점선 테두리 (게임 판의 길 표시처럼)"""
    for side in (-1, 1):
        Q = []
        for i, (x, y) in enumerate(P):
            a = P[max(0, i - 1)]
            c = P[min(len(P) - 1, i + 1)]
            dx, dy = c[0] - a[0], c[1] - a[1]
            n = math.hypot(dx, dy) or 1
            Q.append((x - dy / n * half * side, y + dx / n * half * side))
        Lq = path_len(Q)
        d = 0
        while d < Lq:
            p0, _ = path_at(Q, d)
            p1, _ = path_at(Q, min(Lq, d + dash))
            sc.ln([p0, p1], PATHC, max(1.0, half * 0.05), b)
            d += dash * 2


def soldier_at(sc, kind, x, foot, R, t=0.3, b=0.85, flip=True):
    import soldiers as SD
    for it in SD.soldier(SD.KINDS[kind], 0, 0, R, t):
        if isinstance(it[0], str):
            continue
        pts, c, w = it
        P = [((-px if flip else px) + x, py + foot) for px, py in pts]
        sc.ln(P, c, max(1.2, w * R / 30 * 1.1), b)


def laser(sc, a, b_, col, w):
    sc.ln([a, b_], col, w * 1.6, 0.7)
    sc.ln([a, b_], WHITE, w * 0.5, 0.9)
    # 맞은 자리 고리 + 불꽃
    x, y = b_
    from neon import circle
    sc.ln(circle(x, y, w * 5, 20), col, w * 0.8, 0.8)
    for k in range(6):
        t = k / 6 * math.tau + 0.4
        sc.ln([(x + math.cos(t) * w * 6.5, y + math.sin(t) * w * 6.5), (x + math.cos(t) * w * 9, y + math.sin(t) * w * 9)], col, w * 0.7, 0.8)


def battle(sc, P, towers, foes, ch, R, half, shots):
    """P 길, towers [(x, y, 숫자, 무늬)], foes [(길 위 거리 0~1, 종류)], shots [(타워 번호, 적 번호)]"""
    lane(sc, P, half, half * 0.35)
    Lp = path_len(P)
    fpos = []
    for t, kind in foes:
        (x, y), (dx, dy) = path_at(P, t * Lp)
        foot = y + R * 0.75
        soldier_at(sc, kind, x, foot, R, t=(t * 7) % 1, flip=dx < 0)
        fpos.append((x, y - R * 0.1))
    tpos = []
    for x, y, rk, kd in towers:
        sc.card(x, y, ch, rk, kd, b=0.9 if kd == 'joker' else 0.8)
        tpos.append((x, y))
    for ti, fi in shots:
        kd = towers[ti][3]
        col = JOKER if kd == 'joker' else SUITC[kd]
        (tx, ty), (fx, fy) = tpos[ti], fpos[fi]
        dx, dy = fx - tx, fy - ty
        k = min(ch * 0.35 / abs(dx) if dx else 9, ch * 0.5 / abs(dy) if dy else 9) * 1.08  # 카드 테두리에서 쏜다
        laser(sc, (tx + dx * k, ty + dy * k), fpos[fi], col, max(1.2, ch * 0.025))


def header_D(W=920, H=430):
    """D 간판 + 전장: 왼쪽 간판, 오른쪽에 U자 길 따라 오는 카드병정을 카드 타워가 쏨"""
    sc = Scene(W, H)
    s = min(W / 640, H / 260)
    sc.sign(W * 0.3, H * 0.46, s)
    P = [(W + 60, H * 0.24), (W * 0.67, H * 0.24), (W * 0.67, H * 0.8), (W + 60, H * 0.8)]
    ch = H * 0.2
    towers = [(W * 0.81, H * 0.52, '', 'joker'), (W * 0.94, H * 0.52, 'A', 'spade'), (W * 0.565, H * 0.52, 'K', 'heart')]
    foes = [(0.1, 2), (0.3, 0), (0.5, 3), (0.72, 1)]
    battle(sc, P, towers, foes, ch, H * 0.085, H * 0.09, [(0, 2), (1, 0), (2, 1)])
    sc.light(W * 0.8, H * 0.5, H * 0.45, CYAN, 0.3)
    return sc


def header_E(W=920, H=430):
    """E 간판 + 아래 전장 띠: 가운데 간판, 아래 길로 걸어오는 카드병정, 양옆 타워가 쏨"""
    sc = Scene(W, H)
    s = min(W / 560, H / 350)
    sc.sign(W / 2, H * 0.32, s, sub=False)
    sc.txt(W / 2, H * 0.32 + 100 * s, 'LATE NIGHT POKER', GOLD, 14 * s, 0.95, track=7 * s)
    py = H * 0.84
    P = [(W + 60, py), (-60, py)]
    ch = H * 0.21
    xi = min(W * 0.21, W / 2 - 172 * s - ch * 0.42)  # 안쪽 타워는 부제와 안 겹치게
    xo = max(ch * 0.4, xi - ch * 0.85)
    towers = [(xo, H * 0.5, 'A', 'spade'), (xi, H * 0.57, 'K', 'heart'), (W - xi, H * 0.57, 'Q', 'diamond'), (W - xo, H * 0.5, '', 'joker')]
    foes = [(0.1, 2), (0.28, 0), (0.5, 3), (0.7, 1), (0.88, 0)]
    battle(sc, P, towers, foes, ch, H * 0.08, H * 0.085, [(3, 0), (2, 1), (1, 3), (0, 4)])
    return sc


MOCKS = {'C': ('간판 + 카드 부채 (지난 추천)', header_C), 'D': ('간판 + 굽은 길 전장', header_D), 'E': ('간판 + 아래 전장 띠', header_E)}



# ---------------------------------------------------------------- 전체 규격 (C안)
HAND = [('10', 'heart'), ('J', 'heart'), ('', 'joker'), ('Q', 'heart'), ('K', 'heart'), ('A', 'heart')]


def fan(sc, cx, cy, width, ch, tilt=22, drop=0.08, b=0.55, hand=HAND):
    n = len(hand)
    for i, (rk, kd) in enumerate(hand):
        u = (i - (n - 1) / 2) / ((n - 1) / 2)
        sc.card(cx + u * width / 2, cy + abs(u) ** 2 * ch * drop / 0.3, ch, rk, kd, deg=u * tilt, b=b if kd != 'joker' else min(1, b + 0.25))
    sc.light(cx, cy, width * 0.45, SUITC['heart'], 0.5)


def sign_fit(W, H, box_w, box_h):
    """간판(부제 포함 약 340u x 250u)을 box 에 맞추는 배율"""
    return min(box_w / 340, box_h / 250)


def lay_capsule(W, H):
    """E 배치를 어떤 비율에도. 가로형: 간판 위 + 아래 전장 띠 (양옆 타워). 세로형: 간판 위 + 아래 ㄹ자 길 전장"""
    if W / H > 1.4:
        return header_E(W, H)
    sc = Scene(W, H)
    s = sign_fit(W, H, W * 1.0, H * 0.46)
    scy = H * 0.27
    sc.sign(W / 2, scy - 20 * s, s, sub=False)
    sc.txt(W / 2, scy + 82 * s, 'LATE NIGHT POKER', GOLD, 15 * s, 0.95, track=7 * s)
    y1, y2 = H * 0.6, H * 0.89
    P = [(W + 60, y1), (W * 0.13, y1), (W * 0.13, y2), (W + 60, y2)]
    ch = H * 0.15
    ym = (y1 + y2) / 2
    towers = [(W * 0.36, ym, 'A', 'spade'), (W * 0.6, ym, '', 'joker'), (W * 0.84, ym, 'K', 'heart')]
    foes = [(0.08, 0), (0.3, 2), (0.47, 3), (0.66, 1), (0.86, 0)]
    battle(sc, P, towers, foes, ch, W * 0.07, W * 0.07, [(0, 1), (1, 4), (2, 0)])
    return sc


def lay_small(W=462, H=174):
    """스몰 캡슐: 글자가 읽히는 게 전부. 간판만 크게 (부제 · 카드 없음)"""
    sc = Scene(W, H)
    s = min(W * 0.84 / 320, H * 0.92 / 190)
    sc.sign(W / 2, H * 0.53, s, sub=False)
    return sc


def lay_hero(W=3840, H=1240):
    """라이브러리 히어로: 글자 · 로고 없이 (스팀이 로고를 위에 얹음). 왼쪽은 비우고 가운데~오른쪽에 전장 + 잔"""
    sc = Scene(W, H)
    s = H / 330
    sc.glass(W * 0.42, H * 0.18, s * 1.1, tilt=8)
    sc.light(W * 0.42, H * 0.33, H * 0.4, GOLD, 0.45)
    y1, y2 = H * 0.36, H * 0.8
    P = [(W + 80, y1), (W * 0.56, y1), (W * 0.56, y2), (W + 80, y2)]
    ch = H * 0.24
    ym = (y1 + y2) / 2
    towers = [(W * 0.66, ym, 'A', 'spade'), (W * 0.76, ym, '', 'joker'), (W * 0.86, ym, 'K', 'heart'), (W * 0.48, ym, 'Q', 'diamond')]
    foes = [(0.06, 2), (0.2, 0), (0.33, 3), (0.48, 1), (0.62, 0), (0.78, 2)]
    battle(sc, P, towers, foes, ch, H * 0.09, H * 0.09, [(0, 1), (1, 5), (2, 0), (3, 3)])
    sc.light(W * 0.25, H * 0.45, H * 0.7, PINK, 0.45)
    sc.light(W * 0.1, H * 0.2, H * 0.5, CYAN, 0.35)
    sc.light(W * 0.75, H * 0.6, H * 0.5, CYAN, 0.3)
    return sc


def lay_bg(W=1438, H=810):
    """페이지 배경: 글이 위에 올라가니 아주 어둡게. 벽돌 + 양옆에 흐린 카드"""
    sc = Scene(W, H)
    l = [('A', 'spade'), ('', 'joker'), ('7', 'club'), ('K', 'heart'), ('9', 'diamond')]
    r = [('Q', 'heart'), ('3', 'club'), ('', 'joker'), ('J', 'diamond'), ('5', 'spade')]
    ch = H * 0.15
    for i, (rk, kd) in enumerate(l):
        sc.card(W * 0.06 + (i % 2) * ch * 0.9, H * 0.14 + i * H * 0.18, ch, rk, kd, deg=-8 + i * 4, b=0.22)
    for i, (rk, kd) in enumerate(r):
        sc.card(W * 0.94 - (i % 2) * ch * 0.9, H * 0.14 + i * H * 0.18, ch, rk, kd, deg=8 - i * 4, b=0.22)
    for x, fl in ((W * 0.165, False), (W * 0.835, True)):
        for i, (yy, kind) in enumerate(((H * 0.3, 0), (H * 0.62, 2))):
            soldier_at(sc, kind, x, yy, H * 0.05, t=0.2 + i * 0.3, b=0.22, flip=fl)
    sc.light(W * 0.5, H * 0.25, H * 0.6, PINK, 0.35)
    sc.light(W * 0.15, H * 0.5, H * 0.4, CYAN, 0.25)
    sc.light(W * 0.85, H * 0.5, H * 0.4, GOLD, 0.2)
    return sc


def lay_logo(W=1280, H=720):
    """라이브러리 로고: 투명 바탕 간판 (부제 포함)"""
    sc = Scene(W, H)
    s = min(W * 0.96 / 330, H * 0.96 / 245)
    sc.sign(W / 2 - 6 * s, H * 0.44, s, sub=True, light=False)
    return sc


SIZES = [  # (파일, 크기, 만들기, render 옵션, 설명)
    ('header_capsule', (920, 430), lambda W, H: lay_capsule(W, H), {}, '헤더 캡슐 (스토어 맨 위 · 추천 · 묶음)'),
    ('small_capsule', (462, 174), lambda W, H: lay_small(W, H), {}, '스몰 캡슐 (검색 · 목록)'),
    ('main_capsule', (1232, 706), lambda W, H: lay_capsule(W, H), {}, '메인 캡슐 (첫 화면 큰 배너)'),
    ('vertical_capsule', (748, 896), lambda W, H: lay_capsule(W, H), {}, '버티컬 캡슐 (시즌 할인 페이지)'),
    ('page_background', (1438, 810), lambda W, H: lay_bg(W, H), {'vignette': 0.9}, '스토어 페이지 배경'),
    ('library_capsule', (600, 900), lambda W, H: lay_capsule(W, H), {}, '라이브러리 캡슐 (세로)'),
    ('library_header', (920, 430), lambda W, H: lay_capsule(W, H), {}, '라이브러리 헤더'),
    ('library_hero', (3840, 1240), lambda W, H: lay_hero(W, H), {'brick_h': 1240 / 6.5}, '라이브러리 히어로 (글자 없음)'),
    ('library_logo', (1280, 720), lambda W, H: lay_logo(W, H), {'alpha': True, 'bg': None}, '라이브러리 로고 (투명 PNG)'),
]


def all_sizes(outdir):
    os.makedirs(outdir, exist_ok=True)
    out = {}
    for name, (W, H), fn, opt, desc in SIZES:
        im = fn(W, H).render(**opt)
        im.save(os.path.join(outdir, name + '.png'))
        out[name] = im
        print(name, im.size)
    # 커뮤니티 아이콘 184 (게임 아이콘 D-501 그대로, jpg)
    import game_icon_mock as G
    G.ICONS = G.SET4
    ic = G.render('L3', 184)
    flat = Image.new('RGB', ic.size, (6, 6, 11))
    flat.paste(ic, (0, 0), ic)
    flat.save(os.path.join(outdir, 'community_icon_184.jpg'), quality=95)
    return out


def kfont(px):
    return ImageFont.truetype('/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc', px)


def mock(outdir):
    os.makedirs(outdir, exist_ok=True)
    imgs = {}
    for k, (name, fn) in MOCKS.items():
        im = fn().render()
        im.save(os.path.join(outdir, f'header_{k}.png'))
        imgs[k] = (name, im)
    # 비교판: 큰 헤더 + 실제 크기(460) + 작은 캡슐 크기(231 폭) 미리보기
    pad = 30
    Wd = 920 + 460 + pad * 3
    Hd = pad + (430 + 70) * 3
    sh = Image.new('RGB', (Wd, Hd), (24, 26, 32))
    d = ImageDraw.Draw(sh)
    y = pad
    for k, (name, im) in imgs.items():
        d.text((pad, y), f'{k}안 · {name}', fill=(230, 230, 240), font=kfont(26))
        sh.paste(im, (pad, y + 40))
        sm = im.resize((460, 215), Image.LANCZOS)
        sh.paste(sm, (pad * 2 + 920, y + 40))
        d.text((pad * 2 + 920, y + 40 + 222), '실제 표시 크기 460x215', fill=(150, 155, 170), font=kfont(16))
        tiny = im.resize((231, 108), Image.LANCZOS)
        sh.paste(tiny, (pad * 2 + 920, y + 40 + 250))
        d.text((pad * 2 + 920 + 240, y + 40 + 290), '목록 썸네일 231', fill=(150, 155, 170), font=kfont(16))
        y += 430 + 70
    sh.save(os.path.join(outdir, 'header_mocks.png'))


if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else '.'
    what = sys.argv[2] if len(sys.argv) > 2 else 'mock'
    if what == 'mock':
        mock(out)
    else:
        all_sizes(out)
