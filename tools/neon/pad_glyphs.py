"""패드 버튼 그림 두 벌 미리보기 (D-541, 스팀덱 D2). FCanvas::KeyGlyph 와 같은 모양을 PIL 로 그린다.

    python3 tools/neon/pad_glyphs.py 출력.png
위 줄 = 엑스박스 그림, 아래 줄 = 스팀덱 그림. 각 그림 아래 토큰 이름.
"""
import math
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 4  # 확대 배율 (게임 설계 px × S)
BG = (6, 6, 11)
FONT = '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
TOK = ['A', 'B', 'X', 'Y', 'LB', 'RB', 'LT', 'RT', 'L3', 'R3', 'MENU', 'VIEW', 'DPAD', 'LSTICK', 'RSTICK']
XC = {'A': (126, 224, 138), 'B': (255, 122, 122), 'X': (108, 182, 255), 'Y': (255, 210, 74)}
W = (238, 243, 255)


def label(t, deck):
    m = {'LB': 'L1', 'RB': 'R1', 'LT': 'L2', 'RT': 'R2', 'L3': 'L3', 'R3': 'R3'} if deck else {'LB': 'LB', 'RB': 'RB', 'LT': 'LT', 'RT': 'RT', 'L3': 'LS', 'R3': 'RS'}
    if t in 'ABXY':
        return t
    if t in m:
        return m[t]
    return {'LSTICK': 'L', 'RSTICK': 'R'}.get(t, '')


def kw(t, h, deck):
    if t in ('LB', 'RB', 'LT', 'RT'):
        return h * 1.75
    if t in ('MENU', 'VIEW'):
        return h * 1.3 if deck else h
    return h


def circ(cx, cy, r, n=28):
    return [(cx + r * math.cos(i / n * 2 * math.pi), cy + r * math.sin(i / n * 2 * math.pi)) for i in range(n + 1)]


def rr(x, y, w, h, r, n=8):
    c = [(x + w - r, y + r, -0.25), (x + w - r, y + h - r, 0), (x + r, y + h - r, 0.25), (x + r, y + r, 0.5)]
    p = []
    for cx, cy, a0 in c:
        for i in range(n + 1):
            a = (a0 + i / n * 0.25) * 2 * math.pi
            p.append((cx + r * math.cos(a), cy + r * math.sin(a)))
    return p + [p[0]]


def glyph(t, x, cy, h, deck):
    """(굵은 선, 가는 선, 글자, 글자 크기, 색) 돌려줌. 좌표는 설계 px"""
    col = XC.get(t, W) if not deck else W
    w = kw(t, h, deck)
    R = h / 2
    ox = x + w / 2
    big, thin = [], []
    fs = 0
    if t in 'ABXY' and len(t) == 1:
        big.append(circ(ox, cy, R - 0.5)); fs = h * 0.62
    elif t in ('LB', 'RB'):
        big.append(rr(x + 0.5, cy - R * 0.82, w - 1, h * 0.82, h * 0.22)); fs = h * 0.5
    elif t in ('LT', 'RT'):
        big.append(rr(x + 0.5, cy - R + 0.5, w - 1, h - 1, R - 0.5)); fs = h * 0.5
    elif t in ('L3', 'R3'):
        big.append(circ(ox, cy, R - 0.5)); thin.append(circ(ox, cy, R * 0.72)); fs = h * 0.42
    elif t in ('LSTICK', 'RSTICK'):
        big.append(circ(ox, cy, R * 0.62)); fs = h * 0.42
        A, B = R * 0.86, R * 0.16
        for dx, dy in ((0, -1), (1, 0), (0, 1), (-1, 0)):
            px, py = -dy, dx
            thin.append([(ox + dx * (A - B) + px * B, cy + dy * (A - B) + py * B), (ox + dx * A, cy + dy * A), (ox + dx * (A - B) - px * B, cy + dy * (A - B) - py * B)])
    elif t in ('MENU', 'VIEW'):
        big.append(rr(x + 0.5, cy - R * 0.8, w - 1, h * 0.8, h * 0.2) if deck else circ(ox, cy, R - 0.5))
        if t == 'MENU':
            lw = h * 0.22
            for k in (-1, 0, 1):
                thin.append([(ox - lw, cy + k * h * 0.14), (ox + lw, cy + k * h * 0.14)])
        else:
            s, d = h * 0.24, h * 0.08
            for sg in (-1, 1):
                x0, y0 = ox - s / 2 + sg * d, cy - s / 2 + sg * d
                thin.append([(x0, y0), (x0 + s, y0), (x0 + s, y0 + s), (x0, y0 + s), (x0, y0)])
    elif t == 'DPAD':
        A, B = R - 0.5, h * 0.17
        pts = [(-B, -A), (B, -A), (B, -B), (A, -B), (A, B), (B, B), (B, A), (-B, A), (-B, B), (-A, B), (-A, -B), (-B, -B), (-B, -A)]
        big.append([(ox + a, cy + b) for a, b in pts])
    return big, thin, label(t, deck), fs, col, w


def main(out):
    h = 16  # 11px 글 옆 그림 높이 (KeyH = max(12, Px*1.25)) 보다 조금 크게 보이도록 16
    gap = 14
    cols = len(TOK)
    WW = int((sum(kw(t, h, True) for t in TOK) + gap * (cols + 1)) * S) + 40
    HH = int(110 * S)
    img = Image.new('RGB', (WW, HH), BG)
    glow = Image.new('RGB', (WW, HH), (0, 0, 0))
    gd, d = ImageDraw.Draw(glow), ImageDraw.Draw(img)
    small = ImageFont.truetype(FONT, int(5 * S))
    for row, deck in enumerate((False, True)):
        x, cy = gap, 22 + row * 50
        d.text((4 * S, (cy - 18) * S), 'Steam Deck' if deck else 'Xbox', font=ImageFont.truetype(FONT, int(6 * S)), fill=(140, 150, 170))
        for t in TOK:
            big, thin, lb, fs, col, w = glyph(t, x, cy, h, deck)
            for p in big:
                q = [(a * S, b * S) for a, b in p]
                gd.line(q, fill=col, width=int(4 * S)); d.line(q, fill=col, width=int(1.1 * S))
            for p in thin:
                d.line([(a * S, b * S) for a, b in p], fill=col, width=max(1, int(1.0 * S)))
            if lb:
                f = ImageFont.truetype(FONT, max(6, int(fs * S * 0.95)))
                d.text(((x + w / 2) * S, cy * S), lb, font=f, fill=col, anchor='mm')
            d.text(((x + w / 2) * S, (cy + 16) * S), t, font=small, fill=(95, 104, 120), anchor='mm')
            x += w + gap
    glow = glow.filter(ImageFilter.GaussianBlur(3 * S))
    img = Image.blend(img, Image.eval(glow, lambda v: v // 2), 0.0)
    out_img = Image.new('RGB', (WW, HH))
    out_img = Image.composite(img, img, Image.new('L', (WW, HH), 255))
    from PIL import ImageChops
    out_img = ImageChops.add(img, Image.eval(glow, lambda v: int(v * 0.35)))
    out_img.save(out)


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else 'pad_glyphs.png')
