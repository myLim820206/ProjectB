"""화면 가장자리 비네팅 시안: 실제 게임 화면에 강도 3단계를 씌워 비교

    python3 tools/neon/vignette_mock.py 원본.jpg 출력폴더

어둡기 = 강도 × smoothstep(안쪽 0.55, 바깥 1.35, 타원 거리). 타원 거리는 화면 가운데 0, 변 가운데 1, 모서리 약 1.41.
"""
import os
import sys

from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(__file__))
from neon import KFONT  # noqa: E402

LEVELS = [('지금 (없음)', 0.0), ('약 (모서리 30%)', 0.30), ('중 (모서리 50%)', 0.50), ('강 (모서리 70%)', 0.70)]
R0, R1 = 0.55, 1.35


def mask(w, h, k):
    m = Image.new('L', (w, h))
    px = m.load()
    for y in range(h):
        ny = (y + 0.5) / h * 2 - 1
        for x in range(w):
            nx = (x + 0.5) / w * 2 - 1
            r = (nx * nx + ny * ny) ** 0.5
            t = min(1.0, max(0.0, (r - R0) / (R1 - R0)))
            px[x, y] = int(255 * k * t * t * (3 - 2 * t))
    return m


def apply(img, k):
    if k <= 0: return img.copy()
    small = mask(320, 180, k).resize(img.size, Image.BILINEAR)
    return Image.composite(Image.new('RGB', img.size, (0, 0, 0)), img, small)


if __name__ == '__main__':
    src, out = sys.argv[1], sys.argv[2]
    os.makedirs(out, exist_ok=True)
    img = Image.open(src).convert('RGB').resize((1280, 720), Image.LANCZOS)
    sheet = Image.new('RGB', (1280 * 2 + 20, (720 + 40) * 2), (6, 6, 11))
    d = ImageDraw.Draw(sheet)
    for i, (label, k) in enumerate(LEVELS):
        v = apply(img, k)
        v.save(os.path.join(out, f'vignette_{i}.png'))
        x, y = (i % 2) * 1300, (i // 2) * 760
        d.text((x + 8, y + 8), label, fill=(207, 216, 230), font=KFONT(16))
        sheet.paste(v, (x, y + 40))
    sheet.save(os.path.join(out, 'vignette_compare.png'))
