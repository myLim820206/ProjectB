"""스팀 업적 아이콘 (256×256, 달성 / 미달성 흑백) — 네온 간판 화풍

    python3 tools/neon/achievement_icons.py mock 출력폴더      # 대표 시안 4종 × 스타일 3안 비교판
    python3 tools/neon/achievement_icons.py all 출력폴더 [A|B|C]  # 27종 전체

좌표는 100 × 100 칸, 가운데 (50, 50). 그림은 (점들, 색, 굵기) 목록, 글자는 ('txt', 글, 색, 크기, x, y).
스타일: A 간판 (벽돌 벽 + 그림만), B 틀 (거의 검은 바탕 + 둥근 사각 틀, 판 위 물체 규칙), C 칩 (포커 칩 고리 안)
미달성은 흑백으로 바꾸고 어둡게, 빛번짐을 줄인다 (스팀 관례).
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

sys.path.insert(0, os.path.dirname(__file__))
from neon import suit, joker, circle, bez, arc  # noqa: E402

HX = lambda h: tuple(int(h[i:i + 2], 16) for i in (0, 2, 4))
GOLD, PINK, CYAN, WHITE = HX('ffd96a'), HX('ff9ad5'), HX('7fd6ff'), HX('ffffff')
ROYAL, RED, GREEN, VIOLET = HX('fff4d6'), HX('ff6a6a'), HX('9cffb0'), HX('c49aff')
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'


def rrect(x0, y0, x1, y1, r, n=8):
    P = []
    for cx, cy, a0 in ((x1 - r, y0 + r, -90), (x1 - r, y1 - r, 0), (x0 + r, y1 - r, 90), (x0 + r, y0 + r, 180)):
        for k in range(n + 1):
            a = math.radians(a0 + k * 90 / n)
            P.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    P.append(P[0])
    return P


def L(polys, col, w=1.0):
    return [(p, col, w) for p in polys]


# ------------------------------------------------------------- 그림 조각
def martini(cx, top, w, h, col):
    bowl = h * 0.45
    out = [[(cx - w, top), (cx + w, top), (cx, top + bowl), (cx - w, top)], [(cx, top + bowl), (cx, top + h * 0.92)],
           [(cx - w * 0.55, top + h), (cx + w * 0.55, top + h)]]
    out.append([(cx + w * 0.05, top + bowl * 0.45), (cx + w * 0.4, top - h * 0.16)])  # 꼬치
    return out


def crown(cx, cy, w, h):
    y0, y1 = cy - h / 2, cy + h / 2
    pts = [(cx - w, y1), (cx - w, y0 + h * 0.15), (cx - w * 0.5, y0 + h * 0.55), (cx, y0), (cx + w * 0.5, y0 + h * 0.55),
           (cx + w, y0 + h * 0.15), (cx + w, y1), (cx - w, y1)]
    return [pts, [(cx - w, y1 - h * 0.25), (cx + w, y1 - h * 0.25)]] + [circle(x, y - 3.2, 2.6, 16) for x, y in ((cx - w, y0 + h * 0.15), (cx, y0), (cx + w, y0 + h * 0.15))]


def card(cx, cy, w, h, deg=0, r=3.5):
    P = rrect(cx - w / 2, cy - h / 2, cx + w / 2, cy + h / 2, r)
    a = math.radians(deg)
    c, s = math.cos(a), math.sin(a)
    return [(cx + (x - cx) * c - (y - cy) * s, cy + (x - cx) * s + (y - cy) * c) for x, y in P]


def tv(cx, cy, w, h):
    body = rrect(cx - w, cy - h, cx + w, cy + h, 6)
    scr = rrect(cx - w + 5, cy - h + 5, cx + w * 0.35, cy + h - 5, 4)
    ant = [[(cx - 4, cy - h), (cx - 13, cy - h - 13)], [(cx + 4, cy - h), (cx + 13, cy - h - 13)]]
    dial = circle(cx + w * 0.68, cy - h * 0.3, 4.2, 24)
    knob = circle(cx + w * 0.68, cy + h * 0.38, 2.4, 16)
    legs = [[(cx - w * 0.6, cy + h), (cx - w * 0.75, cy + h + 6)], [(cx + w * 0.6, cy + h), (cx + w * 0.75, cy + h + 6)]]
    return [body, scr, dial, knob] + ant + legs, scr


# ------------------------------------------------------------- 업적별 그림 (대표 4종 먼저)
def g_clear30():  # 문 앞 네온 OPEN 간판, 30
    out = L([rrect(16, 34, 84, 62, 7), [(30, 34), (40, 20), (60, 20), (70, 34)], circle(50, 18, 2.4, 14)], GOLD, 0.9)
    out.append(('txt', 'OPEN', PINK, 17, 50, 48.5))
    out.append(('txt', '30', GOLD, 17, 50, 80))
    return out, GOLD


def g_first_joker():  # 조커 카드 한 장
    out = L([card(50, 50, 52, 72, -6, 6)], PINK, 0.9)
    jk = joker(50, 53, 19)
    a = math.radians(-6)
    c, s_ = math.cos(a), math.sin(a)
    out += L([[(50 + (x - 50) * c - (y - 50) * s_, 50 + (x - 50) * s_ + (y - 50) * c) for x, y in p] for p in jk], PINK, 0.85)
    return out, PINK


def fan(labels, col, R=58, spread=13, w=24, h=34, cy=110, pip=None):
    """부채꼴 카드: 뒤에서부터 그리고, 앞장 자리는 뒷장 선을 지운다"""
    out = []
    n = len(labels)
    for i, lab in enumerate(labels):
        deg = (i - (n - 1) / 2) * spread
        a = math.radians(deg)
        ccx, ccy = 50 + math.sin(a) * R, cy - math.cos(a) * R
        poly = card(ccx, ccy, w, h, deg, 3)
        out.append(('erase', poly))
        out.append((poly, col, 0.8))
        tx, ty = ccx + (-w * 0.22) * math.cos(a) - (-h * 0.27) * math.sin(a), ccy + (-w * 0.22) * math.sin(a) + (-h * 0.27) * math.cos(a)
        out.append(('txt', lab, col, 9 if len(lab) == 1 else 7.5, tx, ty))
        if pip:
            px, py = ccx + (w * 0.12) * math.cos(a) - (h * 0.18) * math.sin(a), ccy + (w * 0.12) * math.sin(a) + (h * 0.18) * math.cos(a)
            out += L(suit(pip)(px, py, 4.2), col, 0.6)
    return out


def g_royal():  # 같은 무늬 10 J Q K A
    return fan(['10', 'J', 'Q', 'K', 'A'], ROYAL, pip='spade'), ROYAL


def g_secret():  # 지직거리는 채널 TV
    body, scr = tv(50, 54, 28, 20)
    out = L(body, CYAN)
    for k, yy in enumerate((44, 50, 56, 62)):
        pts = [(28 + i * 2.6, yy + (1.6 if (i + k) % 2 else -1.6)) for i in range(12)]
        out.append((pts, CYAN, 0.5))
    return out, CYAN


SAMPLES = [('ACH_CLEAR_30', '첫 손님 배웅', g_clear30), ('ACH_FIRST_JOKER', '첫 조커', g_first_joker),
           ('ACH_ROYAL_FLUSH', '로열 플러시', g_royal), ('ACH_SECRET_CHANNEL', '숨은 채널', g_secret)]


# ------------------------------------------------------------- 스타일 (바탕 + 틀)
def bg_brick(N, tint=(34, 12, 44)):
    yy, xx = np.mgrid[0:N, 0:N] / N
    d = np.sqrt((xx - 0.5) ** 2 + (yy - 0.45) ** 2)
    t = np.clip(1 - d / 0.75, 0, 1) ** 1.6
    img = np.zeros((N, N, 3), np.float32)
    for i, b0 in enumerate((6, 6, 11)):
        img[..., i] = b0 + (tint[i] - b0) * t
    g = Image.new('L', (N, N), 0)
    d2 = ImageDraw.Draw(g)
    rows, lw = 6, max(1, N // 200)
    hh = N / rows
    for r in range(rows + 1):
        d2.line([(0, r * hh), (N, r * hh)], 255, lw)
        off = (r % 2) * N / 4
        for c in range(3):
            x = off + c * N / 2
            d2.line([(x, r * hh), (x, (r + 1) * hh)], 255, lw)
    a = np.asarray(g, np.float32)[..., None] / 255
    return img * (1 - a * 0.4)


def bg_plain(N, col):
    yy, xx = np.mgrid[0:N, 0:N] / N
    d = np.sqrt((xx - 0.5) ** 2 + (yy - 0.5) ** 2)
    t = np.clip(1 - d / 0.7, 0, 1) ** 2
    img = np.zeros((N, N, 3), np.float32)
    for i, b0 in enumerate((6, 6, 11)):
        img[..., i] = b0 + col[i] * 0.07 * t
    return img


def chip_ring(col):
    out = [(circle(50, 50, 44, 72), col, 0.9), (circle(50, 50, 36, 72), col, 0.55)]
    for i in range(8):
        a = math.radians(i * 45 + 22.5)
        w = 0.13
        pts = [(50 + math.cos(a + da) * rr, 50 + math.sin(a + da) * rr) for rr, da in ((37.5, -w), (42.5, -w * 0.85), (42.5, w * 0.85), (37.5, w), (37.5, -w))]
        out.append((pts, col, 0.55))
    return out


def shrink(items, k, cx=50, cy=50):
    out = []
    for it in items:
        if it[0] == 'erase':
            out.append(('erase', [(cx + (x - cx) * k, cy + (y - cy) * k) for x, y in it[1]]))
        elif it[0] == 'txt':
            _, t, c, px, x, y = it
            out.append(('txt', t, c, px * k, cx + (x - cx) * k, cy + (y - cy) * k))
        else:
            p, c, w = it
            out.append(([(cx + (x - cx) * k, cy + (y - cy) * k) for x, y in p], c, w))
    return out


def compose(style, gfn):
    items, col = gfn()
    if style == 'A':
        return items, 'brick', col
    if style == 'B':
        return [(rrect(9, 9, 91, 91, 18), col, 0.8)] + shrink(items, 0.8), 'brick', col
    return chip_ring(col) + shrink(items, 0.66), 'brick', col


# ------------------------------------------------------------- 그리기
def render(style, gfn, N=256, locked=False, ss=4):
    items, bgk, col = compose(style, gfn)
    S = N * ss
    sc = S / 100
    base = 2.6
    core = Image.new('RGB', (S, S), 0)
    hot = Image.new('RGB', (S, S), 0)
    cd, hd = ImageDraw.Draw(core), ImageDraw.Draw(hot)
    for it in items:
        if it[0] == 'erase':
            P = [(x * sc, y * sc) for x, y in it[1]]
            cd.polygon(P, fill=0)
            hd.polygon(P, fill=0)
            continue
        if it[0] == 'txt':
            _, txt, c, px, x, y = it
            f = ImageFont.truetype(FONT, int(px * sc))
            cd.text((x * sc, y * sc), txt, fill=c, font=f, anchor='mm')
            f2 = ImageFont.truetype(FONT, int(px * sc * 0.97))
            hd.text((x * sc, y * sc), txt, fill=tuple(int(v * 0.35 + 255 * 0.65) for v in c), font=f2, anchor='mm')
            continue
        pts, c, w = it
        P = [(x * sc, y * sc) for x, y in pts]
        wp = max(1, int(base * w * sc))
        cd.line(P, fill=c, width=wp, joint='curve')
        for p in (P[0], P[-1]):
            cd.ellipse([p[0] - wp / 2, p[1] - wp / 2, p[0] + wp / 2, p[1] + wp / 2], fill=c)
        hw = max(1, int(wp * 0.36))
        hd.line(P, fill=tuple(int(v * 0.35 + 255 * 0.65) for v in c), width=hw, joint='curve')
    core_s = core.resize((N, N), Image.LANCZOS)
    hot_s = hot.resize((N, N), Image.LANCZOS)
    a = np.asarray(core_s, np.float32)
    h = np.asarray(hot_s, np.float32)
    img = bg_brick(N) if bgk == 'brick' else bg_plain(N, col)
    gk = 0.35 if locked else 1.0
    for rad, amt in ((N * 0.012, 0.9), (N * 0.035, 0.7), (N * 0.08, 0.5)):
        g = np.asarray(core_s.filter(ImageFilter.GaussianBlur(max(0.6, rad))), np.float32)
        img += g * amt * gk
    img += a
    hm = h.max(axis=2, keepdims=True) / 255
    img = img * (1 - hm) + h * hm + img * hm * 0.25
    img = np.clip(img, 0, 255)
    if locked:
        gray = img @ np.array([0.299, 0.587, 0.114], np.float32)
        img = np.repeat((gray * 0.55)[..., None], 3, axis=2)
    return Image.fromarray(img.astype(np.uint8))


# ------------------------------------------------------------- 비교판
def kfont(px):
    for p in ('/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc', '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc'):
        if os.path.exists(p):
            return ImageFont.truetype(p, px)
    return ImageFont.load_default()


def mock(outdir):
    os.makedirs(outdir, exist_ok=True)
    styles = [('A', 'A 간판: 벽돌 벽 위 그림만'), ('B', 'B 틀: 벽돌 + 둥근 사각 틀'), ('C', 'C 칩: 벽돌 + 포커 칩 고리')]
    T, pad, small = 256, 24, 64
    colw = T + pad
    W = pad + 300 + len(SAMPLES) * colw + pad
    rowh = T + small + 3 * pad + 30
    H = 90 + len(styles) * rowh
    sheet = Image.new('RGB', (W, H), (14, 14, 20))
    d = ImageDraw.Draw(sheet)
    d.text((pad, 24), '스팀 업적 아이콘 시안 — 위: 달성(256), 아래: 미달성 흑백(64) · 스팀 목록 크기(64)', fill=(207, 216, 230), font=kfont(26))
    for c, (_, nm, _) in enumerate(SAMPLES):
        d.text((pad + 300 + c * colw + T // 2, 70), nm, fill=(207, 216, 230), font=kfont(20), anchor='mm')
    for r, (st, label) in enumerate(styles):
        y = 90 + r * rowh
        d.text((pad, y + T // 2), label.split(': ')[0], fill=(255, 217, 106), font=kfont(44), anchor='lm')
        d.text((pad, y + T // 2 + 44), label.split(': ')[1], fill=(138, 148, 166), font=kfont(18), anchor='lm')
        for c, (key, nm, fn) in enumerate(SAMPLES):
            x = pad + 300 + c * colw
            on = render(st, fn)
            off = render(st, fn, locked=True)
            on.save(os.path.join(outdir, f'{st}_{key}.png'))
            off.save(os.path.join(outdir, f'{st}_{key}_locked.png'))
            sheet.paste(on, (x, y))
            sheet.paste(on.resize((small, small), Image.LANCZOS), (x + 30, y + T + pad))
            sheet.paste(off.resize((small, small), Image.LANCZOS), (x + 30 + small + 20, y + T + pad))
            d.text((x + 30 + small // 2, y + T + pad + small + 14), '달성', fill=(138, 148, 166), font=kfont(14), anchor='mm')
            d.text((x + 50 + small * 1.5, y + T + pad + small + 14), '미달성', fill=(138, 148, 166), font=kfont(14), anchor='mm')
    sheet.save(os.path.join(outdir, 'ach_style_sheet.png'))


if __name__ == '__main__':
    cmd, out = sys.argv[1], sys.argv[2]
    if cmd == 'mock':
        mock(out)
