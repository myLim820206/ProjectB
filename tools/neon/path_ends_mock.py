"""적 길 시작점 · 끝점 표시 시안 (이슈: 길 입구 · 출구 표시)

    python3 tools/neon/path_ends_mock.py 출력폴더

판(1280×720 기준 좌표, FX 262 · FY 86 · 칸 48, 16×10)에 길 점선을 그리고
입구(왼쪽 끝) · 출구(오른쪽 끝) 표시를 세 가지로 그려 나란히 비교한다.
  A 셰브론 (채택, D-511): 판 틀을 길 폭만큼 끊고, 입구는 하늘색 ›››, 출구는 빨간 ››› (흐르듯 밝기가 지나감)
  B 문 + 하트: 입구는 하늘색 아치 문, 출구는 빨간 하트(목숨이 깎이는 곳)
  C 포털 + 경고 띠: 입구는 동심 반원 포털, 출구는 빨간 사선 경고 띠 + 하트
"""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from neon import _Mock, BG  # noqa: E402
from PIL import Image, ImageDraw  # noqa: E402

FX, FY, CS, COLS, ROWS = 262.0, 86.0, 48.0, 16, 10
PATH = [(-1, 2), (1, 2), (1, 8), (4, 8), (4, 2), (7, 2), (7, 7), (10, 7), (10, 3), (13, 3), (13, 8), (15, 8), (15, 5), (16, 5)]
CYAN, RED, ICE = '7fd6ff', 'ff6a6a', 'bfeaff'


def cell(x, y): return (FX + (x + 0.5) * CS, FY + (y + 0.5) * CS)


def on_path():
    s = set()
    for (x0, y0), (x1, y1) in zip(PATH, PATH[1:]):
        for t in range(max(abs(x1 - x0), abs(y1 - y0)) + 1):
            x = x0 + (x1 > x0) * t - (x1 < x0) * t
            y = y0 + (y1 > y0) * t - (y1 < y0) * t
            if 0 <= x < COLS and 0 <= y < ROWS: s.add((x, y))
    return s


def dashed(M, pts, c, wd, dash=6.0, gap=6.0):
    acc, on = 0.0, True
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        L = math.hypot(bx - ax, by - ay); d = 0.0
        while d < L:
            step = min((dash if on else gap) - acc, L - d)
            if on:
                M.ln([(ax + (bx - ax) * d / L, ay + (by - ay) * d / L), (ax + (bx - ax) * (d + step) / L, ay + (by - ay) * (d + step) / L)], c, wd)
            d += step; acc += step
            if acc >= (dash if on else gap) - 1e-6: acc, on = 0.0, not on


def frame(M, gaps, col):
    """판 틀(둥근 사각), gaps = [(변 'L'|'R', y0, y1)] 만큼 끊는다"""
    x0, y0, x1, y1, r = FX, FY, FX + COLS * CS, FY + ROWS * CS, 8.0
    def arc(cx, cy, a0):
        return [(cx + math.cos(math.radians(a0 + k * 15)) * r, cy + math.sin(math.radians(a0 + k * 15)) * r) for k in range(7)]
    top = arc(x0 + r, y0 + r, 180) + arc(x1 - r, y0 + r, 270)
    bot = arc(x1 - r, y1 - r, 0) + arc(x0 + r, y1 - r, 90)
    M.ln(top, col, 1.6); M.ln(bot, col, 1.6)
    for side, x in (('R', x1), ('L', x0)):
        g = sorted((a, b) for s, a, b in gaps if s == side)
        ys = [y0 + r]
        for a, b in g: ys += [a, b]
        ys.append(y1 - r)
        for k in range(0, len(ys), 2): M.ln([(x, ys[k]), (x, ys[k + 1])], col, 1.6)


def chevron(M, x, y, h, c, wd=2.0):
    M.ln([(x - h * 0.5, y - h), (x + h * 0.5, y), (x - h * 0.5, y + h)], c, wd)


def heart(M, cx, cy, R, c, wd=2.0):
    P = []
    for k in range(41):
        t = math.pi * 2 * k / 40
        P.append((cx + R * 16 * math.sin(t) ** 3 / 17, cy - R * (13 * math.cos(t) - 5 * math.cos(2 * t) - 2 * math.cos(3 * t) - math.cos(4 * t)) / 17))
    M.ln(P, c, wd)


def board(M, ends):
    path = on_path()
    for y in range(ROWS):
        for x in range(COLS):
            px, py = FX + x * CS, FY + y * CS
            if (x, y) in path: M.box(px, py, CS, CS, M.hx(CYAN), 0.05)
            else:
                M.ln([(px + .5, py + .5), (px + CS - .5, py + .5), (px + CS - .5, py + CS - .5), (px + .5, py + CS - .5), (px + .5, py + .5)], tuple(int(v * 0.07) for v in M.hx('788cb4')), 1.0)
    pts = [cell(x, y) for x, y in PATH]
    dashed(M, pts, tuple(int(v * 0.35) for v in M.hx(CYAN)), 2.0)
    # 길 위 에너지 점 몇 개
    for k in range(6):
        x, y = cell(*PATH[2 * k + 1]) if 2 * k + 1 < len(PATH) else cell(*PATH[-1])
        M.box(x - 1.5, y - 1.5, 3, 3, M.hx(ICE), 0.8)
    ends(M)


def fr_col(M): return tuple(int(v * 0.85) for v in M.hx('46c8e6'))


def ends_none(M):
    frame(M, [], fr_col(M))


def ends_a(M):
    iy, oy = cell(*PATH[0])[1], cell(*PATH[-1])[1]
    frame(M, [('L', iy - 22, iy + 22), ('R', oy - 22, oy + 22)], fr_col(M))
    cy, cr = M.hx(CYAN), M.hx(RED)
    for k, a in enumerate((0.35, 0.65, 1.0)):  # 입구: 판 안쪽으로 밝아지는 셰브론 셋
        chevron(M, FX + 9 + k * 15, iy, 12, tuple(int(v * a) for v in cy), 2.4)
    for k, a in enumerate((1.0, 0.65, 0.35)):  # 출구: 판 밖으로 빠져나가는 빨간 셰브론
        chevron(M, FX + COLS * CS - 39 + k * 15, oy, 12, tuple(int(v * a) for v in cr), 2.4)
    for x, c in ((FX, cy), (FX + COLS * CS, cr)):  # 끊긴 틀 끝에 짧은 문설주
        y = iy if c == cy else oy
        M.ln([(x - 6, y - 22), (x + 6, y - 22)], c, 1.8); M.ln([(x - 6, y + 22), (x + 6, y + 22)], c, 1.8)


def ends_b(M):
    iy, oy = cell(*PATH[0])[1], cell(*PATH[-1])[1]
    frame(M, [('L', iy - 22, iy + 22), ('R', oy - 22, oy + 22)], fr_col(M))
    cy, cr = M.hx(CYAN), M.hx(RED)
    # 입구: 판 왼쪽 끝에 걸친 아치 문 (반원 지붕 + 기둥), 안에 작은 셰브론
    x = FX
    arc = [(x + math.cos(math.radians(a)) * 0 + 0, 0) for a in range(1)]
    L, R_, T, B = x - 13, x + 13, iy - 24, iy + 22
    P = [(L, B), (L, T + 13)] + [(x + math.cos(math.radians(180 + k * 15)) * 13, T + 13 + math.sin(math.radians(180 + k * 15)) * 13) for k in range(13)] + [(R_, B)]
    M.ln(P, cy, 2.4)
    chevron(M, x + 2, iy + 3, 7, cy, 2.2)
    # 출구: 판 오른쪽 끝 빨간 하트 + 깨짐 금
    hx = FX + COLS * CS
    heart(M, hx, oy, 20, cr, 2.4)
    M.ln([(hx - 1, oy - 12), (hx + 4, oy - 3), (hx - 3, oy + 4), (hx + 1, oy + 12)], cr, 1.8)


def ends_c(M):
    iy, oy = cell(*PATH[0])[1], cell(*PATH[-1])[1]
    frame(M, [('L', iy - 22, iy + 22), ('R', oy - 22, oy + 22)], fr_col(M))
    cy, cr = M.hx(CYAN), M.hx(RED)
    # 입구: 틀 밖에서 판 안으로 열리는 동심 반원 셋 (포털)
    for k, (r, a) in enumerate(((10, 1.0), (17, 0.7), (24, 0.4))):
        P = [(FX + math.cos(math.radians(a0)) * r * 0.6, iy + math.sin(math.radians(a0)) * r) for a0 in range(-90, 91, 10)]
        M.ln(P, tuple(int(v * a) for v in cy), 2.4)
    M.box(FX - 2, iy - 2, 4, 4, M.hx('ffffff'), 0.9)
    # 출구: 빨간 사선 경고 띠 (마지막 칸 끝) + 작은 하트
    x1 = FX + COLS * CS
    M.ln([(x1 - 18, oy - 24), (x1 - 18, oy + 24)], cr, 2.0)
    for k in range(5):
        y = oy - 24 + k * 12
        M.ln([(x1 - 18, y + 10), (x1 - 2, y - 2)], tuple(int(v * 0.7) for v in cr), 1.8)
    heart(M, x1 + 14, oy, 9, cr, 2.0)


def render(ends, S=3):
    M = _Mock(S)
    board(M, ends)
    img = M.draw()
    return img


if __name__ == '__main__':
    out = sys.argv[1] if len(sys.argv) > 1 else '.'
    os.makedirs(out, exist_ok=True)
    S = 3
    box = (226, 66, 1066, 590)  # 판 + 양옆 여백
    names = [('now', ends_none, '지금 (표시 없음)'), ('A', ends_a, 'A 셰브론 (틀 끊고 ›››)'), ('B', ends_b, 'B 아치 문 + 하트'), ('C', ends_c, 'C 포털 + 경고 띠')]
    tiles = []
    for key, fn, label in names:
        img = render(fn, S).crop(tuple(v * S for v in box))
        img.save(os.path.join(out, f'path_ends_{key}.png'))
        # 확대: 입구 · 출구 근처
        iy, oy = cell(*PATH[0])[1], cell(*PATH[-1])[1]
        full = render(fn, S)
        zi = full.crop((int((FX - 70) * S), int((iy - 60) * S), int((FX + 90) * S), int((iy + 60) * S)))
        zo = full.crop((int((FX + COLS * CS - 90) * S), int((oy - 60) * S), int((FX + COLS * CS + 70) * S), int((oy + 60) * S)))
        tiles.append((label, img, zi, zo))
    # 비교 한 장: 줄마다 [판 전체 | 입구 확대 | 출구 확대]
    tw = (box[2] - box[0]); th = (box[3] - box[1])
    zw, zh = 160 * 2, 120 * 2
    sheet = Image.new('RGB', (tw + zw * 2 + 40, (th + 40) * len(tiles)), BG)
    d = ImageDraw.Draw(sheet)
    from neon import KFONT
    for k, (label, img, zi, zo) in enumerate(tiles):
        y = k * (th + 40)
        d.text((10, y + 8), label, fill=(207, 216, 230), font=KFONT(14))
        sheet.paste(img.resize((tw, th), Image.LANCZOS), (0, y + 36))
        sheet.paste(zi.resize((zw, zh), Image.LANCZOS), (tw + 20, y + 36 + 20))
        sheet.paste(zo.resize((zw, zh), Image.LANCZOS), (tw + 20 + zw, y + 36 + 20))
        d.text((tw + 20 + 6, y + 36 + 2), '입구 확대', fill=(138, 148, 166), font=KFONT(10))
        d.text((tw + 20 + zw + 6, y + 36 + 2), '출구 확대', fill=(138, 148, 166), font=KFONT(10))
    sheet.save(os.path.join(out, 'path_ends_compare.png'))
