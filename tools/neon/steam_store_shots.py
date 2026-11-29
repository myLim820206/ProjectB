"""스팀 상품 이미지: 게임 화면 + 간판 로고 (임씨 11/29 선택)

    python3 tools/neon/steam_store_shots.py DOC/assets/steam-store/source/PDStore_02.jpg DOC/assets/steam-store   (D-505)

스크린샷은 개발 빌드에서 -game -pdstress -pdstore -pdnosplash -windowed -ResX=3840 -ResY=2160 -ForceRes 로 찍은 게임 화면 (Saved/Screenshots/PDStore_NN.png, 1280x720 배율 아무거나).
판영역 = 1280x720 기준 좌표의 전장(카드 타워 · 병정) 영역. 기본값은 가운데 판.
로고는 steam_store.lay_logo (시작 화면 간판, 투명)를 얹는다. 로고 뒤는 어둡게 눌러 글자가 읽히게.
"""
import os
import sys

import numpy as np
from PIL import Image, ImageFilter

sys.path.insert(0, os.path.dirname(__file__))
import steam_store as SS  # noqa: E402

BOARD = (270, 142, 1022, 560)  # 1280x720 기준: 가운데 판 (오른쪽 위 '×2 배속' 글자 줄은 뺌)
ZOOM = (300, 205, 800, 455)  # 가로 캡슐용: 판 가운데를 당겨서 양옆을 줄이고 로고는 가운데 (임씨 11/29)


def cover(img, box, W, H, fx=0.5, fy=0.5):
    """img 의 box 영역에서 W:H 비율로 잘라 W x H 로. fx, fy = 남는 쪽을 어디서 자를지 (0 왼쪽/위 ~ 1)"""
    x0, y0, x1, y1 = box
    bw, bh = x1 - x0, y1 - y0
    if bw / bh > W / H:
        nw = bh * W / H
        x0 += (bw - nw) * fx
        x1 = x0 + nw
    else:
        nh = bw * H / W
        y0 += (bh - nh) * fy
        y1 = y0 + nh
    return img.crop((int(x0), int(y0), int(x1), int(y1))).resize((W, H), Image.LANCZOS)


def shade(img, cx, cy, rx, ry, k=0.78, blur=0):
    """(cx, cy) 둘레 타원을 어둡게 (로고 자리). blur > 0 이면 그 자리만 흐리게"""
    W, H = img.size
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    d = np.sqrt(((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2)
    m = np.clip(1.25 - d * 0.75, 0, 1) ** 1.5  # 가운데 1 → 바깥 0
    a = np.asarray(img, np.float32)
    if blur:
        b = np.asarray(img.filter(ImageFilter.GaussianBlur(blur)), np.float32)
        a = a * (1 - m[..., None]) + b * m[..., None]
    a *= (1 - m * k)[..., None]
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))


def dim(img, k):
    return Image.fromarray((np.asarray(img, np.float32) * k).astype(np.uint8))


def logo(w):
    """간판 로고 RGBA, 폭 w"""
    h = int(w * 720 / 1280)
    return SS.lay_logo(w, h).render(alpha=True, bg=None)


def put_logo(img, cx, cy, w, halo=0.0):
    """halo > 0: 로고 획 둘레를 어둡게 눌러 (그림자 테두리) 뒤 카드와 떨어져 보이게"""
    L = logo(int(w))
    img = img.convert('RGBA')
    if halo:
        a = L.getchannel('A').point(lambda v: 255 if v > 40 else 0)
        a = a.filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(w / 90))
        sh = Image.new('RGBA', L.size, (4, 4, 8, 0))
        sh.putalpha(a.point(lambda v: int(v * halo)))
        img.alpha_composite(sh, (int(cx - L.width / 2), int(cy - L.height / 2)))
    img.alpha_composite(L, (int(cx - L.width / 2), int(cy - L.height / 2)))
    return img.convert('RGB')


STYLE = 'band'  # 임씨 11/29 선택: 가운데 가로 띠


def back(im, lx, ly, lw, style):
    """로고 뒤 처리 (임씨 11/29: 뒤 카드 때문에 이름이 잘 안 보임)
    soft: 예전 (타원 어둡게) / deep: 더 넓고 진하게 + 흐림 + 획 그림자 / plate: 어두운 간판 판 + 금색 테 / band: 가운데 가로 띠를 어둡게"""
    W, H = im.size
    if style == 'soft':
        im = shade(im, lx, ly, lw * 0.62, lw * 0.36, k=0.9, blur=W / 200)
        return put_logo(im, lx, ly, lw)
    if style == 'deep':
        im = dim(im, 0.8)
        im = shade(im, lx, ly, lw * 0.78, lw * 0.46, k=0.97, blur=W / 90)
        return put_logo(im, lx, ly, lw, halo=0.9)
    if style == 'plate':
        im = dim(im, 0.75)
        pw, ph = lw * 0.94, lw * 0.6
        x0, y0 = lx - lw * 0.035 - pw / 2, ly - ph / 2
        bl = im.filter(ImageFilter.GaussianBlur(W / 80))
        m = Image.new('L', im.size, 0)
        from PIL import ImageDraw
        ImageDraw.Draw(m).rounded_rectangle([x0, y0, x0 + pw, y0 + ph], radius=ph * 0.12, fill=255)
        im = Image.composite(dim(bl, 0.18), im, m)
        sc = SS.Scene(W, H)
        sc.ln(SS.rrect(x0, y0, x0 + pw, y0 + ph, ph * 0.12), SS.GOLD, max(1.5, W / 450), 0.75)
        fr = sc.render(alpha=True, bg=None)
        im = im.convert('RGBA')
        im.alpha_composite(fr)
        return put_logo(im.convert('RGB'), lx, ly, lw, halo=0.5)
    if style == 'band':
        yy = np.arange(H, dtype=np.float32)[:, None]
        d = np.abs(yy - ly) / lw  # 로고 폭 기준 거리
        t = np.clip((0.31 - d) / 0.11, 0, 1)  # 0.2 안쪽은 꽉, 0.31 밖은 그대로 (위아래로 카드가 보이게, 임씨 11/29 다듬기)
        m = t * t * (3 - 2 * t)
        a = np.asarray(im, np.float32)
        b = np.asarray(im.filter(ImageFilter.GaussianBlur(W / 100)), np.float32)
        a = a * (1 - m[..., None]) + b * m[..., None]
        a *= (1 - m * 0.84)[..., None]
        if WALL:  # 띠 안을 시작 화면처럼 벽돌 벽으로 (임씨 11/29)
            wall = np.asarray(brick_wall(W, H, lx, ly, lw), np.float32)
            a = a * (1 - m[..., None]) + wall * m[..., None]
        im = vignette(Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)))
        return put_logo(im, lx, ly, lw, halo=0.0 if WALL else 0.75)


WALL = True


def brick_wall(W, H, lx, ly, lw):
    """시작 화면 벽: 간판 빛을 받은 어두운 벽돌 (steam_store.Scene 바탕 + 간판 자리의 색 빛)"""
    s = lw / 1280 * min(1280 * 0.96 / 330, 720 * 0.96 / 245)  # lay_logo 의 간판 배율
    sc = SS.Scene(W, H)
    sc.sign(lx - 6 * s, ly - lw * 0.5625 * 0.06, s)
    sc.lines, sc.texts = [], []  # 빛만 남김 (간판은 put_logo 가 얹음)
    sc.lights = [(x, y, r * 1.15, c, k * 2.4) for x, y, r, c, k in sc.lights]  # 선이 없으니 간판 빛을 세게
    return sc.render(brick_h=46 * s, vignette=0)


def vignette(im, k=0.45):
    """가장자리를 살짝 어둡게 (시선이 가운데 이름으로)"""
    W, H = im.size
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    d = np.sqrt(((xx / W - 0.5) * 2) ** 2 + ((yy / H - 0.5) * 2) ** 2) / 1.414
    a = np.asarray(im, np.float32) * (1 - np.clip(d - 0.45, 0, 1) * k * 1.8)[..., None]
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))


def compose(shot, box=BOARD):
    src = Image.open(shot).convert('RGB')
    k = src.width / 1280
    B = tuple(v * k for v in box)
    full = (0, 0, src.width, src.height)
    out = {}

    Z = tuple(v * k for v in ZOOM)

    def wide(W, H, logo_frac=0.5, side='center', style=STYLE):
        im = cover(src, Z, W, H, fx=0.5)
        lx = W * {'left': 0.27, 'right': 0.73}.get(side, 0.5)
        ly = H * 0.48
        lw = W * logo_frac
        return back(im, lx, ly, lw, style)

    out['header_capsule'] = wide(920, 430, 0.54)
    out['library_header'] = out['header_capsule']
    out['main_capsule'] = wide(1232, 706, 0.6)
    im = cover(src, B, 462, 174)
    out['small_capsule'] = back(im, 231, 87, 462 * 0.86, STYLE)

    def tall(W, H):
        im = cover(src, B, W, H, fx=0.5)
        return back(im, W / 2, H * 0.24, W * 0.95, STYLE)

    out['vertical_capsule'] = tall(748, 896)
    out['library_capsule'] = tall(600, 900)
    # 히어로: 글자 없이 판만 넓게 (스팀이 로고를 얹음)
    out['library_hero'] = cover(src, B, 3840, 1240, fy=0.55)
    # 페이지 배경: 아주 어둡고 흐리게
    out['page_background'] = dim(cover(src, full, 1438, 810).filter(ImageFilter.GaussianBlur(6)), 0.28)
    out['library_logo'] = logo(1280)
    return out


if __name__ == '__main__':
    shot, outdir = sys.argv[1], sys.argv[2]
    box = tuple(float(v) for v in sys.argv[3].split(',')) if len(sys.argv) > 3 else BOARD
    os.makedirs(outdir, exist_ok=True)
    for name, im in compose(shot, box).items():
        im.save(os.path.join(outdir, name + '.png'))
        print(name, im.size)
