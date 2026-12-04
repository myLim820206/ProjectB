"""조커 레시피 창 + 목표 조커 고정 시안 (DOC/design/62)

    python tools/neon/joker_recipe_mock.py 바탕스크린샷.jpg 도감스크린샷.png 출력폴더

바탕 = 인게임 스크린샷 (1280×720 으로 줄임), 도감 스크린샷 = 조커 쪽 (작은 조커 그림 10개를 잘라 씀).
A recipe_base.png   레시피 창 · 조커 탭 (웨이브 중 열면 멈춤)
B recipe_upper.png  레시피 창 · 상위 조커 탭
C target_board.png  창을 닫은 뒤 플레이: 왼쪽 메뉴판 재료 줄 표시 + 아래 목표 띠
D target_states.png 목표 띠 세 상태 (없음 · 모으는 중 · 다 모임), 두 배 크기
"""
import os
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter, ImageFont

W, H, S = 1280, 720, 2
FONTS = ['C:/Windows/Fonts/malgunbd.ttf', '/usr/share/fonts/truetype/wqy/wqy-zenhei.ttc']
FONT = next(f for f in FONTS if os.path.exists(f))


def hx(h, a=255): return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4)) + (a,)


PINK, CYAN, GOLD, MINT, RED = hx('ff9ad5'), hx('7fd6ff'), hx('ffd96a'), hx('9cffb0'), hx('ff6a6a')
FG, SUB, DIM, LAV, BG = hx('cfd8e6'), hx('8a94a6'), hx('5f6878'), hx('a896e1'), hx('06060b')
HAND = {'로열': hx('fff4d6'), '파이브 카드': hx('ffd96a'), '스트레이트 플러시': hx('ff9ad5'), '포카드': hx('ff6a6a'), '풀하우스': hx('ffa86a'),
        '플러시': hx('b48cff'), '스트레이트': hx('6a8cff'), '트리플': hx('9cffb0'), '투 페어': hx('7fd6ff'), '원 페어': hx('cfd8e6')}
# EPDJoker 순서 (PDCore.cpp GPDRecipe)
JOKERS = [('광대', ['트리플', '트리플']), ('모자 장수', ['풀하우스', '풀하우스']), ('웃는 가면', ['투 페어', '원 페어', '플러시', '스트레이트']),
          ('희비극', ['원 페어', '원 페어', '플러시', '플러시']), ('할리퀸', ['플러시', '플러시', '플러시', '투 페어']),
          ('지휘봉', ['스트레이트', '원 페어', '원 페어', '플러시']), ('잭', ['트리플', '원 페어', '플러시']), ('체셔', ['포카드', '플러시']),
          ('방울', ['풀하우스', '플러시', '스트레이트']), ('스타', ['포카드', '풀하우스'])]
UPPER = [(0, 1, '장미 칠하는 정원사'), (0, 3, '트위들덤과 트위들디★'), (0, 5, '도도새'), (0, 7, '애벌레'), (0, 8, '공작부인'), (0, 9, '거울 나라★'),
         (1, 2, '3월 토끼'), (1, 4, '하트 왕'), (1, 6, '하트 잭'), (1, 7, '미친 다과회★'), (1, 8, '흰 토끼★'), (2, 3, '험프티 덤프티'),
         (2, 4, '붉은 여왕★'), (2, 5, '가짜 거북★'), (2, 6, '그리핀'), (2, 7, '웃음만 남은 고양이★'), (3, 4, '하얀 여왕'), (3, 5, '바다코끼리와 목수★'),
         (3, 6, '하얀 기사'), (3, 9, '말하는 꽃들'), (4, 6, '하트 여왕★'), (4, 8, '홍학 크로케'), (4, 9, '트럼프 근위대'), (5, 7, '체스판'),
         (5, 8, '겨울잠쥐★'), (5, 9, '유니콘'), (6, 7, '재버워키★'), (6, 8, '사자'), (7, 9, '꿈꾸는 붉은 왕'), (8, 9, '반짝반짝 작은 박쥐')]
LOCKED = {0, 1, 4, 7, 8, 9}          # 시안: 잠금 해제 안 한 조커 (처음엔 희비극 · 웃는 가면 · 잭 · 지휘봉만, D-239)
BOARD = {'원 페어': 2, '플러시': 0, '투 페어': 1, '스트레이트': 1, '트리플': 0}   # 시안: 지금 판에 있는 재료 족보 수
ON_BOARD_JOKERS = {3, 2}             # 시안: 판에 있는 조커 (상위 탭)
TARGET = 3                           # 목표: 희비극


class Layer:
    """2배 크기로 선 · 채움 · 글자를 모았다가 빛번짐을 더해 바탕 위에 얹는다"""
    def __init__(self, base):
        self.base = base.convert('RGBA').resize((W * S, H * S), Image.LANCZOS)
        self.fill = Image.new('RGBA', self.base.size, (0, 0, 0, 0))
        self.glow = Image.new('RGB', self.base.size, (0, 0, 0))
        self.core = Image.new('RGBA', self.base.size, (0, 0, 0, 0))
        self.f, self.g, self.c = ImageDraw.Draw(self.fill), ImageDraw.Draw(self.glow), ImageDraw.Draw(self.core)
        self.pastes = []

    def dim(self, a):
        self.f.rectangle([0, 0, W * S, H * S], fill=(6, 6, 11, a))

    def box(self, x, y, w, h, c, a, r=8):
        t = Image.new('RGBA', self.fill.size, (0, 0, 0, 0))
        ImageDraw.Draw(t).rounded_rectangle([x * S, y * S, (x + w) * S, (y + h) * S], r * S, fill=c[:3] + (a,))
        self.fill.alpha_composite(t)

    def rr(self, x, y, w, h, r, c, wd=1.5, b=1.0, glow=True):
        col = tuple(int(v * b) for v in c[:3])
        if glow: self.g.rounded_rectangle([x * S, y * S, (x + w) * S, (y + h) * S], r * S, outline=col, width=max(1, int(wd * S * 3.2)))
        self.c.rounded_rectangle([x * S, y * S, (x + w) * S, (y + h) * S], r * S, outline=col + (255,), width=max(1, int(wd * S * 0.9)))

    def ln(self, pts, c, wd=1.5, b=1.0, glow=True):
        col = tuple(int(v * b) for v in c[:3])
        P = [(px * S, py * S) for px, py in pts]
        if glow: self.g.line(P, fill=col, width=max(1, int(wd * S * 3.2)), joint='curve')
        self.c.line(P, fill=col + (255,), width=max(1, int(wd * S)), joint='curve')

    def dot(self, x, y, r, c, filled=True, b=1.0):
        col = tuple(int(v * b) for v in c[:3])
        self.g.ellipse([(x - r * 2) * S, (y - r * 2) * S, (x + r * 2) * S, (y + r * 2) * S], fill=tuple(v // 3 for v in col))
        if filled: self.c.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], fill=col + (255,))
        else: self.c.ellipse([(x - r) * S, (y - r) * S, (x + r) * S, (y + r) * S], outline=col + (255,), width=int(1.2 * S))

    def text(self, x, y, s, c, px, anchor='ls', b=1.0, glow=False):
        f = ImageFont.truetype(FONT, int(px * S))
        col = tuple(int(v * b) for v in c[:3])
        if glow: self.g.text((x * S, y * S), s, font=f, fill=tuple(v // 2 for v in col), anchor=anchor, stroke_width=int(px * S * 0.12), stroke_fill=tuple(v // 2 for v in col))
        self.c.text((x * S, y * S), s, font=f, fill=col + (255,), anchor=anchor)
        return f.getlength(s) / S

    def tw(self, s, px): return ImageFont.truetype(FONT, int(px * S)).getlength(s) / S

    def check(self, x, y, c, k=1.0):
        self.ln([(x - 4 * k, y), (x - 1 * k, y + 3 * k), (x + 5 * k, y - 4 * k)], c, 1.6)

    def lock(self, x, y, c):
        self.rr(x - 5, y - 1, 10, 8, 2, c, 1.1, glow=False)
        self.c.arc([(x - 3.5) * S, (y - 7) * S, (x + 3.5) * S, (y + 1) * S], 180, 360, fill=c[:3] + (255,), width=int(1.1 * S))

    def icon(self, img, x, y, size, b=1.0):
        self.pastes.append((img, x, y, size, b))

    def out(self):
        img = self.base
        img = Image.alpha_composite(img, self.fill)
        rgb = img.convert('RGB')
        rgb = ImageChops.add(rgb, self.glow.filter(ImageFilter.GaussianBlur(9 * S)).point(lambda v: int(v * 0.45)))
        rgb = ImageChops.add(rgb, self.glow.filter(ImageFilter.GaussianBlur(2.5 * S)).point(lambda v: int(v * 0.5)))
        img = Image.alpha_composite(rgb.convert('RGBA'), self.core)
        for (ic, x, y, size, b) in self.pastes:
            t = ic.resize((int(size * S), int(size * S)), Image.LANCZOS)
            if b < 1: t = t.point(lambda v: int(v * b))
            img.paste(t, (int(x * S), int(y * S)), t.convert('L').point(lambda v: min(255, v * 3)))
        return img.convert('RGB').resize((W, H), Image.LANCZOS)


def icons_from_codex(path):
    """도감 조커 쪽 (1280×720) 목록 줄의 작은 그림 10개"""
    im = Image.open(path).convert('RGB').resize((W, H))
    return [im.crop((650, 164 + 36 * k, 678, 192 + 36 * k)) for k in range(10)]


def chip(L, x, y, name, have, px=11):
    c = HAND[name]
    w = L.tw(name, px) + (26 if have else 16)
    if have: L.box(x, y, w, 20, c, 40, 10)
    L.rr(x, y, w, 20, 10, c, 1.1, 1.0 if have else 0.55, glow=have)
    L.text(x + 8, y + 14.5, name, c if have else SUB, px)
    if have: L.check(x + w - 10, y + 10, MINT, 0.9)
    return w


def recipe_have(recipe):
    """판에 있는 재료로 칩 표시 (같은 족보를 여러 번 쓰는 레시피는 있는 수만큼만)"""
    left, out = dict(BOARD), []
    for h in recipe:
        ok = left.get(h, 0) > 0
        if ok: left[h] -= 1
        out.append(ok)
    return out


# ---------------------------------------------------------------- 창 공통
WX, WY, WW, WH = 276, 96, 740, 466   # 판 위에 (판 262 ~ 1030, 86 ~ 566)


def window(L, tab):
    L.dim(205)
    L.box(WX, WY, WW, WH, BG, 253, 14)
    L.rr(WX, WY, WW, WH, 14, PINK, 1.8)
    L.rr(WX + 5, WY + 5, WW - 10, WH - 10, 11, PINK, 0.7, 0.4, glow=False)
    L.text(WX + 26, WY + 40, '조커 레시피', PINK, 22, glow=True)
    L.text(WX + 160, WY + 39, '노릴 조커를 누르면 목표로 고정된다', SUB, 11)
    # 탭
    for i, (nm, n) in enumerate((('조커', '10'), ('상위 조커', '30'))):
        x = WX + WW - 236 + i * 112
        on = i == tab
        if on: L.box(x, WY + 20, 104, 28, PINK, 30, 9)
        L.rr(x, WY + 20, 104, 28, 9, PINK if on else LAV, 1.4 if on else 1.0, 1.0 if on else 0.5, glow=on)
        L.text(x + 52, WY + 39, f'{nm}  {n}', hx('ffffff') if on else SUB, 12, anchor='ms')
    L.text(WX + WW - 236 - 10, WY + 39, 'LB', DIM, 10, anchor='rs')
    L.text(WX + WW - 12, WY + 39, 'RB', DIM, 10, anchor='ls')
    L.ln([(WX + 20, WY + 60), (WX + WW - 20, WY + 60)], LAV, 0.8, 0.35, glow=False)
    # 아래 안내 + 멈춤 표시
    L.text(WX + 24, WY + WH - 16, '클릭 · A: 목표로 고정 / 풀기     Tab · R3 · Esc · B: 닫기', SUB, 11)
    L.box(WX + WW - 168, WY + WH - 34, 146, 24, GOLD, 26, 12)
    L.rr(WX + WW - 168, WY + WH - 34, 146, 24, 12, GOLD, 1.0, 0.8)
    L.ln([(WX + WW - 154, WY + WH - 27), (WX + WW - 154, WY + WH - 17)], GOLD, 1.6, glow=False)
    L.ln([(WX + WW - 149, WY + WH - 27), (WX + WW - 149, WY + WH - 17)], GOLD, 1.6, glow=False)
    L.text(WX + WW - 140, WY + WH - 17.5, '웨이브 멈춤 중', GOLD, 11)


def screen_base(base, icons, out):
    L = Layer(base)
    window(L, 0)
    y0, rh = WY + 70, 36.5
    order = [3, 2, 6, 5, 4, 8, 7, 0, 1, 9]  # 잠금 풀린 것 먼저, 그 안에서 재료 많은(쉬운) 순
    for r, k in enumerate(order):
        nm, rec = JOKERS[k]
        y = y0 + r * rh
        locked = k in LOCKED
        have = recipe_have(rec)
        nh = sum(have)
        if k == TARGET:
            L.box(WX + 14, y - 2, WW - 28, rh - 2, PINK, 22, 8)
            L.rr(WX + 14, y - 2, WW - 28, rh - 2, 8, PINK, 1.4)
        L.icon(icons[k], WX + 26, y + 2, 28, 0.35 if locked else 1.0)
        L.text(WX + 64, y + 22, nm, DIM if locked else FG, 14)
        L.text(WX + 152, y + 22, f'재료 {len(rec)}', DIM, 10)
        x = WX + 204
        for h, ok in zip(rec, have):
            if locked:
                w = L.tw(h, 11) + 16
                L.rr(x, y + 6, w, 20, 10, DIM, 1.0, 0.6, glow=False)
                L.text(x + 8, y + 20.5, h, DIM, 11)
            else:
                w = chip(L, x, y + 6, h, ok)
            x += w + 6
        sx = WX + WW - 28
        if locked:
            L.lock(sx - 70, y + 16, DIM)
            L.text(sx, y + 21, '잠김', DIM, 11, anchor='rs')
        elif k == TARGET:
            L.text(sx, y + 21, f'목표 · {nh} / {len(rec)}', PINK, 12, anchor='rs')
        elif nh == len(rec):
            L.text(sx, y + 21, '만들 수 있음', MINT, 12, anchor='rs')
        elif nh == len(rec) - 1:
            L.text(sx, y + 21, '1개 모자람', GOLD, 12, anchor='rs')
        else:
            L.text(sx, y + 21, f'{nh} / {len(rec)}', SUB, 12, anchor='rs')
    L.out().save(out)


def screen_upper(base, icons, out):
    L = Layer(base)
    window(L, 1)
    y0, rh, cw = WY + 72, 37, (WW - 40) / 3
    for i, (a, b, nm) in enumerate(UPPER):
        col, row = i // 10, i % 10
        x, y = WX + 20 + col * cw, y0 + row * rh
        locked = a in LOCKED or b in LOCKED
        star = nm.endswith('★')
        nm = nm.rstrip('★')
        both = a in ON_BOARD_JOKERS and b in ON_BOARD_JOKERS
        if both:
            L.box(x, y, cw - 10, rh - 4, MINT, 20, 8)
            L.rr(x, y, cw - 10, rh - 4, 8, MINT, 1.1, 0.9)
        for j, k in enumerate((a, b)):
            ok = k in ON_BOARD_JOKERS
            L.icon(icons[k], x + 6 + j * 26, y + 5, 22, 0.3 if locked else (1.0 if ok else 0.5))
        L.text(x + 30, y + 21, '+', DIM, 10, anchor='ms')
        L.text(x + 60, y + 16, nm, DIM if locked else (MINT if both else FG), 12)
        L.text(x + 60, y + 29, f'{JOKERS[a][0]} + {JOKERS[b][0]}', DIM if locked else SUB, 9)
        if star: L.text(x + cw - 18, y + 22, '★', GOLD, 12, anchor='rs', b=0.4 if locked else 1.0)
        if locked: L.lock(x + cw - 40, y + 15, DIM)
    L.out().save(out)


# ---------------------------------------------------------------- 플레이 화면
MENU_ROWS = {'로열': 123, '파이브 카드': 160, '스트레이트 플러시': 197, '풀하우스': 235, '플러시': 272, '스트레이트': 310,
             '포카드': 392, '트리플': 429, '투 페어': 467, '원 페어': 504}


def target_strip(L, x, y, icons, state):
    w, h = 228, 46
    if state == 'none':
        L.rr(x, y, w, h, 10, LAV, 1.0, 0.55, glow=False)
        L.text(x + w / 2, y + 22, '+ 목표 조커 고르기', FG, 13, anchor='ms')
        L.text(x + w / 2, y + 38, 'Tab · 패드 R3', DIM, 10, anchor='ms')
        return
    ready = state == 'ready'
    nm, rec = JOKERS[TARGET]
    have = [True] * len(rec) if ready else recipe_have(rec)
    c = MINT if ready else PINK
    L.box(x, y, w, h, c, 30 if ready else 18, 10)
    L.rr(x, y, w, h, 10, c, 1.6 if ready else 1.2)
    L.icon(icons[TARGET], x + 8, y + 9, 28)
    L.text(x + 44, y + 19, '목표', SUB, 10)
    L.text(x + 72, y + 19, nm, hx('ffffff'), 13)
    if ready:
        L.text(x + w - 10, y + 19, '다 모임!', MINT, 12, anchor='rs', glow=True)
        L.text(x + 44, y + 37, '눌러서 만들기', MINT, 11)
    else:
        L.text(x + w - 10, y + 19, f'{sum(have)} / {len(rec)}', PINK, 12, anchor='rs')
        # 재료 점: 채움 = 모임, 빈 = 남음 (족보 색)
        px = x + 48
        for hn, ok in zip(rec, have):
            L.dot(px, y + 33, 4, HAND[hn], ok)
            px += 13
        L.text(px + 4, y + 37, '플러시 2개 더', SUB, 10)


def screen_board(base, icons, out):
    L = Layer(base)
    nm, rec = JOKERS[TARGET]
    have = recipe_have(rec)
    need = {}
    for hn, ok in zip(rec, have): need.setdefault(hn, [0, 0]); need[hn][0] += 1; need[hn][1] += ok
    # 연쇄 줄 자리 지우기 (설명은 족보 툴팁으로)
    L.box(18, 660, 234, 52, hx('0b0a14'), 255, 6)
    for hn, (n, k) in need.items():
        y = MENU_ROWS[hn]
        L.rr(23, y, 218, 33, 6, PINK, 1.5)
        # 족보 이름 바로 뒤에 목표 재료 점 (채움 = 판에 있음)
        bx = 38 + L.tw(hn, 14) + 16
        L.box(bx - 9, y + 8, 14 * n + 4, 17, hx('0b0a14'), 255, 8)
        for j in range(n): L.dot(bx + j * 14, y + 16.5, 4, PINK, j < k)
    # 조커 줄에도 목표 이름
    L.box(70, 591, 140, 24, hx('0b0a14'), 255, 4)
    L.text(206, 607, f'목표 {nm}', PINK, 12, anchor='rs')
    target_strip(L, 20, 662, icons, 'collect')
    # 판 위 해당 재료 족보에 옅은 분홍 점선 (원 페어 둘) 표시: 시안이라 대략 위치
    L.out().save(out)


def screen_states(icons, out):
    base = Image.new('RGB', (W, H), BG[:3])
    L = Layer(base)
    labels = ['목표 없음 (눌러서 창 열기)', '모으는 중 (재료 점)', '다 모임 (눌러서 만들기)']
    for i, st in enumerate(('none', 'collect', 'ready')):
        L.text(40 + i * 410, 70, labels[i], FG, 14)
    img = None
    for i, st in enumerate(('none', 'collect', 'ready')):
        target_strip(L, 40 + i * 410, 90, icons, st)
    img = L.out()
    # 두 배로 키워 보이기
    crop = img.crop((20, 50, 1280, 150)).resize((2520, 200), Image.LANCZOS)
    big = Image.new('RGB', (2520, 220), BG[:3]); big.paste(crop, (0, 10))
    big.save(out)


def main():
    base_p, codex_p, outdir = sys.argv[1:4]
    os.makedirs(outdir, exist_ok=True)
    base = Image.open(base_p).convert('RGB').resize((W, H), Image.LANCZOS)
    icons = icons_from_codex(codex_p)
    screen_base(base, icons, os.path.join(outdir, 'recipe_base.png'))
    screen_upper(base, icons, os.path.join(outdir, 'recipe_upper.png'))
    screen_board(base, icons, os.path.join(outdir, 'target_board.png'))
    screen_states(icons, os.path.join(outdir, 'target_states.png'))


if __name__ == '__main__':
    main()
