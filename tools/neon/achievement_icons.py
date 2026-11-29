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


ORANGE, ICE, SOLDIER = HX('ffa86a'), HX('cfe4ff'), HX('e8f0ff')


def rot_pts(P, cx, cy, deg):
    a = math.radians(deg)
    c, s_ = math.cos(a), math.sin(a)
    return [(cx + (x - cx) * c - (y - cy) * s_, cy + (x - cx) * s_ + (y - cy) * c) for x, y in P]


def sign(x0, y0, x1, y1, col):
    cx = (x0 + x1) / 2
    return L([rrect(x0, y0, x1, y1, 7), [(cx - 20, y0), (cx - 10, y0 - 14), (cx + 10, y0 - 14), (cx + 20, y0)], circle(cx, y0 - 16, 2.4, 14)], col, 0.9)


def guest(cx, cy, s):
    """손님 실루엣: 머리 + 어깨"""
    return [circle(cx, cy - s * 0.55, s * 0.32, 24), arc(cx, cy + s * 0.55, s * 0.62, 180, 360, 18) + [(cx - s * 0.62, cy + s * 0.55)]]


def soldier(cx, cy, s):
    """카드병정: 카드 몸통 + 머리 + 창"""
    return [rrect(cx - s * 0.32, cy - s * 0.3, cx + s * 0.32, cy + s * 0.5, s * 0.08), circle(cx, cy - s * 0.52, s * 0.2, 18),
            [(cx + s * 0.5, cy - s * 0.9), (cx + s * 0.5, cy + s * 0.6)], [(cx + s * 0.42, cy - s * 0.78), (cx + s * 0.5, cy - s * 0.95), (cx + s * 0.58, cy - s * 0.78)],
            [(cx - s * 0.15, cy + s * 0.5), (cx - s * 0.15, cy + s * 0.75)], [(cx + s * 0.15, cy + s * 0.5), (cx + s * 0.15, cy + s * 0.75)]]


def stool(cx, top, col, plate=None):
    out = L([circle(cx, top, 16, 40, 1.0)[:0] or [(cx - 17, top), (cx + 17, top)], rrect(cx - 18, top - 7, cx + 18, top, 3),
             [(cx - 12, top), (cx - 16, top + 42)], [(cx + 12, top), (cx + 16, top + 42)], [(cx, top), (cx, top + 40)],
             [(cx - 14, top + 26), (cx + 14, top + 26)]], col, 0.9)
    return out


def glass(cx, base, s):
    return [[(cx - s, base - s * 1.6), (cx + s, base - s * 1.6), (cx, base - s * 0.7), (cx - s, base - s * 1.6)], [(cx, base - s * 0.7), (cx, base)], [(cx - s * 0.55, base), (cx + s * 0.55, base)]]


def shelf(n_full, col):
    out = L([rrect(14, 18, 86, 86, 5), [(14, 52), (86, 52)]], col, 0.8)
    k = 0
    for row, base in enumerate((49, 83)):
        for i in range(5):
            if k < n_full:
                out += L(glass(23 + i * 13.5, base, 5.2), col, 0.6)
            k += 1
    return out


def g_clear60():  # 마티니 잔 두 개, 60
    out = L(rot_pts_all(martini(36, 26, 15, 40, GOLD), 36, 46, -10), GOLD) + L(rot_pts_all(martini(64, 26, 15, 40, GOLD), 64, 46, 10), GOLD)
    out.append(('txt', '60', GOLD, 17, 50, 82))
    return out, GOLD


def rot_pts_all(polys, cx, cy, deg):
    return [rot_pts(p, cx, cy, deg) for p in polys]


def g_clear100():  # 꺼져 가는 CLOSED 네온, 100
    out = sign(12, 34, 88, 62, PINK)
    out.append(('txt', 'CLOSED', PINK, 13.5, 50, 48.5))
    out += [('erase', [(37, 41), (40, 41), (39, 56), (36, 56)]), ('erase', [(66, 40), (68, 40), (69, 57), (67, 57)])]  # 꺼진 획
    out.append(('txt', '100', PINK, 17, 50, 80))
    return out, PINK


def g_first_upper():  # 왕관 쓴 조커 카드
    out, _ = g_first_joker()
    out = shrink(out, 0.78, 50, 62)
    out += L(crown(50, 20, 14, 11), GOLD)
    return out, PINK


def g_all_jokers():  # 부채꼴로 편 조커 카드 열 장
    out = fan([''] * 10, PINK, R=52, spread=7.5, w=19, h=28, cy=118)
    out += L(joker(50, 32, 18), PINK, 0.75)
    return out, PINK


def crescent(cx, cy, ro, dx, dy, ri, n=96):
    """초승달: 바깥 원에서 옮긴 안쪽 원을 뺀 테두리"""
    ix, iy = cx + dx, cy + dy
    outer = [(cx + math.cos(t) * ro, cy + math.sin(t) * ro) for t in (k / n * 2 * math.pi for k in range(n))]
    keep = [i for i, (x, y) in enumerate(outer) if math.hypot(x - ix, y - iy) > ri]
    st = next(i for i in keep if (i - 1) % n not in keep)
    o = [outer[(st + k) % n] for k in range(n) if (st + k) % n in keep]
    inner = [(ix + math.cos(t) * ri, iy + math.sin(t) * ri) for t in (k / n * 2 * math.pi for k in range(n))]
    inn = [pt for pt in inner if math.hypot(pt[0] - cx, pt[1] - cy) < ro]
    a0 = math.atan2(o[-1][1] - iy, o[-1][0] - ix)
    inn.sort(key=lambda pt: (a0 - math.atan2(pt[1] - iy, pt[0] - ix)) % (2 * math.pi))
    return o + inn + [o[0]]


def g_level30():  # 달과 시계 (새벽 3시), 30
    out = L([crescent(32, 30, 13, 7, -4, 11)], VIOLET, 0.8)
    out += L([circle(60, 52, 21, 48), [(60, 52), (60, 38)], [(60, 52), (71, 52)]], VIOLET, 0.9)
    for i in range(12):
        a = math.radians(i * 30)
        out.append(([(60 + math.cos(a) * 17, 52 + math.sin(a) * 17), (60 + math.cos(a) * 19, 52 + math.sin(a) * 19)], VIOLET, 0.5))
    out.append(('txt', '30', VIOLET, 15, 34, 80))
    return out, VIOLET


def g_kills1000():  # 카드병정 무리, 1,000
    out = []
    for x, y, s in ((27, 42, 24), (73, 42, 24), (50, 48, 29)):
        out.append(('erase', rrect(x - s * 0.45, y - s * 0.8, x + s * 0.45, y + s * 0.78, 3)))
        out += L(soldier(x, y, s), SOLDIER, 0.75)
    out.append(('txt', '1,000', SOLDIER, 15, 50, 82))
    return out, SOLDIER


def boss_soldier(kind, cx, foot, R, k=0.25):
    """게임 속 카드병정 보스 (soldiers.py) 를 가는 선으로"""
    import soldiers as S  # noqa
    return [(p, c, w * k) for p, c, w in (it for it in S.soldier(kind, cx, foot, R, 0.0) if not isinstance(it[0], str))]


def g_bosses9():  # 카드병정 보스 셋, 9 (빛을 약하게: 여러 색이 겹쳐 세다, 임씨 11/29)
    import soldiers as S
    out = []
    for kind, x in ((S.BOSSES[0], 21), (S.BOSSES[7], 79), (S.BOSSES[6], 50)):
        out += boss_soldier(kind, x, 72, 15.5)
    out.append(('txt', '9', GOLD, 18, 50, 89))
    return out, GOLD


g_bosses9.glow = (0.12, 0.0)


def g_runs10():  # 바 의자 하나, 단골 컵 받침
    out = stool(40, 42, CYAN)
    out += L([circle(70, 34, 11, 32), circle(70, 34, 7.5, 32)], CYAN, 0.7)
    out.append(('txt', '10', CYAN, 7, 70, 34))
    return out, CYAN


def g_endless75():  # 끝없이 이어지는 길과 밤하늘, 75
    out = L([[(18, 82), (46, 44)], [(82, 82), (54, 44)], [(12, 44), (88, 44)]], VIOLET, 0.8)
    for y0, y1 in ((76, 68), (62, 56), (52, 48)):
        out.append(([(50, y0), (50, y1)], VIOLET, 0.6))
    for x, y, r in ((24, 20, 4), (70, 16, 3), (82, 32, 2.5), (40, 30, 2.5)):
        out += L(suit('star')(x, y, r), VIOLET, 0.5)
    out.append(('txt', '75', VIOLET, 14, 62, 34))
    return out, VIOLET


def g_endless100():  # 창밖으로 동이 트는 바, 100
    out = L([rrect(16, 14, 84, 70, 5), [(50, 14), (50, 70)], [(16, 46), (84, 46)]], ORANGE, 0.8)
    out += [('erase', rrect(30, 50, 70, 69, 1))]
    out += L([arc(50, 70, 14, 180, 360, 24)], ORANGE, 0.9)
    for a in (200, 235, 270, 305, 340):
        t = math.radians(a)
        out.append(([(50 + math.cos(t) * 18, 70 + math.sin(t) * 18), (50 + math.cos(t) * 24, 70 + math.sin(t) * 24)], ORANGE, 0.6))
    out.append(('txt', '100', ORANGE, 15, 50, 85))
    return out, ORANGE


def g_five():  # 같은 숫자 카드 다섯 장 (와일드 하나)
    out = fan(['7', '7', '7', '7', '★'], GOLD)
    return out, GOLD


def g_all_hands():  # 족보 메뉴판
    out = L([rrect(22, 12, 78, 88, 6), [(30, 28), (70, 28)]], GOLD, 0.85)
    out.append(('txt', 'MENU', GOLD, 8, 50, 20.5))
    for i in range(6):
        y = 37 + i * 8.4
        out.append(([(30, y), (56, y)], GOLD, 0.55))
        out.append(([(63, y), (70, y)], GOLD, 0.55))
    return out, GOLD


def g_fuse_max():  # 레벨 4 별이 붙은 타워 카드
    out = L([rrect(28, 30, 72, 88, 7)], GREEN, 0.9)
    out.append(('txt', 'A', GREEN, 20, 50, 52))
    out += L(suit('spade')(50, 73, 7), GREEN, 0.7)
    for i in range(4):
        out += L(suit('star')(26 + i * 16, 17, 6), GREEN, 0.7)
    return out, GREEN


def g_uppers10():  # 상위 조커 카드 열 장
    out = fan([''] * 10, GOLD, R=52, spread=7.5, w=19, h=28, cy=118)
    out += L(crown(50, 26, 15, 13), GOLD, 0.85)
    return out, GOLD


def g_all_uppers():  # 상위 조커 도감 책
    lp = bez((50, 28), (34, 20), (16, 26)) + [(16, 78)] + bez((16, 78), (34, 72), (50, 80))[1:]
    rp = [(100 - x, y) for x, y in lp]
    out = L([lp + [(50, 28)], rp + [(50, 28)]], GOLD, 0.85)
    out += L(crown(33, 47, 9, 8), GOLD, 0.65)
    for y in (44, 52, 60):
        out.append(([(58, y), (75, y - 2)], GOLD, 0.5))
    return out, GOLD


def cup(kind, cx, base, s):
    """칵테일 잔 네 가지: martini 역삼각 · coupe 넓은 잔 · high 긴 잔 + 빨대 · rocks 낮은 잔 + 얼음"""
    if kind == 'martini':
        return glass(cx, base, s)
    if kind == 'coupe':
        bowl = arc(cx, base - s * 1.55, s * 1.05, 0, 180, 16)
        return [bowl + [bowl[0]], [(cx, base - s * 0.5), (cx, base)], [(cx - s * 0.6, base), (cx + s * 0.6, base)]]
    if kind == 'high':
        return [rrect(cx - s * 0.6, base - s * 2.4, cx + s * 0.6, base, s * 0.15), [(cx + s * 0.15, base - s * 1.6), (cx + s * 0.55, base - s * 3.0), (cx + s * 0.95, base - s * 3.0)]]
    return [rrect(cx - s * 0.8, base - s * 1.3, cx + s * 0.8, base, s * 0.15), rrect(cx - s * 0.35, base - s * 0.95, cx + s * 0.25, base - s * 0.35, s * 0.08)]


def g_charms30():  # 칵테일 잔이 놓인 선반 반 칸, 30
    out = L([[(12, 62), (88, 62)], [(16, 62), (16, 68)], [(84, 62), (84, 68)]], CYAN, 0.8)
    for k, x in (('martini', 30), ('high', 50), ('coupe', 70)):
        out += L(cup(k, x, 60, 9), CYAN, 0.8)
    out.append(('txt', '30', CYAN, 17, 50, 82))
    return out, CYAN


def g_all_charms():  # 칵테일 잔이 꽉 찬 선반, 60
    out = L([[(10, 42), (90, 42)], [(10, 70), (90, 70)], [(10, 14), (10, 74)], [(90, 14), (90, 74)]], CYAN, 0.8)
    for row, base in enumerate((40, 68)):
        kinds = ('martini', 'high', 'coupe', 'rocks', 'martini') if row == 0 else ('rocks', 'coupe', 'martini', 'high', 'coupe')
        for i, k in enumerate(kinds):
            out += L(cup(k, 21 + i * 14.5, base, 5.6), CYAN, 0.6)
    out.append(('txt', '60', CYAN, 15, 50, 87))
    return out, CYAN


def g_upgrade_max():  # 위쪽 끝까지 찬 강화 눈금 여덟 줄, MAX
    out = []
    for i in range(8):
        x = 17 + i * 9.4
        out.append(([(x, 40), (x, 80)], GREEN, 1.25))  # 위쪽 끝까지 찬 막대
        out.append(([(x - 3, 34), (x + 3, 34)], GREEN, 0.6))  # 끝 눈금
    out.append(([(10, 86), (90, 86)], GREEN, 0.6))
    out.append(('txt', 'MAX', GREEN, 15, 50, 20))
    return out, GREEN


def g_runs50():  # 이름 새긴 바 의자
    out = stool(50, 36, CYAN)
    out += L([rrect(34, 14, 66, 26, 3)], CYAN, 0.7)
    out.append(('txt', 'ALICE', CYAN, 7, 50, 20.3))
    return out, CYAN


def g_kills100k():  # 카드병정 큰 무리, 100,000
    out = []
    for x, y, s in ((22, 34, 13), (40, 32, 13), (60, 32, 13), (78, 34, 13), (31, 50, 15), (69, 50, 15), (50, 52, 17)):
        out.append(('erase', rrect(x - s * 0.45, y - s * 0.8, x + s * 0.45, y + s * 0.78, 3)))
        out += L(soldier(x, y, s), SOLDIER, 0.6)
    out.append(('txt', '100,000', SOLDIER, 12, 50, 82))
    return out, SOLDIER


def g_all_bosses():  # 카드병정 보스 아홉 두 줄, 19/19
    import soldiers as S
    out = []
    for kind, x in zip([S.BOSSES[2], S.BOSSES[5], S.BOSSES[8], S.BOSSES[11], S.NEW_BOSSES[2]], (14, 32, 50, 68, 86)):
        out += boss_soldier(kind, x, 44, 8.5, 0.2)
    for kind, x in zip([S.BOSSES[0], S.BOSSES[4], S.BOSSES[7], S.NEW_BOSSES[0]], (20, 40, 60, 80)):
        out.append(('erase', rrect(x - 9, 50, x + 9, 74, 2)))
        out += boss_soldier(kind, x, 74, 11, 0.225)
    out.append(('txt', '19/19', RED, 13, 50, 89))
    return out, RED


g_all_bosses.glow = (0.12, 0.0)


def g_final_bosses():  # 바운서 · 하이롤러 · 더 하우스, 카드 석 장 (가운데가 앞)
    out = []

    def put(cx, deg, figs):
        c = card(cx, 52, 27, 44, deg, 4)
        out.append(('erase', c))
        out.append((c, GOLD, 0.75))
        out.extend(L([rot_pts(p, cx, 52, deg) for p in figs], GOLD, 0.7))

    bx = 19  # 바운서: 넓은 어깨 + 선글라스
    put(bx, -12, [circle(bx, 44, 6, 20), [(bx - 5, 43), (bx - 1, 43)], [(bx + 1, 43), (bx + 5, 43)],
                  [(bx - 11, 66), (bx - 10, 55), (bx + 10, 55), (bx + 11, 66)]])
    hx = 81  # 더 하우스: 지붕 + 문
    put(hx, 12, [[(hx - 10, 50), (hx, 38), (hx + 10, 50)], [(hx - 8, 48), (hx - 8, 66), (hx + 8, 66), (hx + 8, 48)], [(hx - 2.5, 66), (hx - 2.5, 58), (hx + 2.5, 58), (hx + 2.5, 66)]])
    mx = 50  # 하이롤러: 실크햇 (앞)
    put(mx, 0, [circle(mx, 48, 6, 20), [(mx - 9, 41), (mx + 9, 41)], [(mx - 5.5, 41), (mx - 5.5, 30), (mx + 5.5, 30), (mx + 5.5, 41)], arc(mx, 68, 9, 180, 360, 14) + [(mx - 9, 68)]])
    return out, GOLD


def g_mutant():  # 보라 네온 기운을 두른 보스 실루엣
    out = L([circle(50, 38, 9, 24), [(30, 76), (32, 58), (68, 58), (70, 76)], crown(50, 25, 8, 7)[0]], VIOLET, 0.85)
    ring = circle(50, 52, 36, 60)
    out += [(ring[i:i + 4], VIOLET, 0.5) for i in range(0, 60, 6)]
    for a in (30, 150, 270):
        t = math.radians(a)
        out += L(suit('star')(50 + math.cos(t) * 36, 52 + math.sin(t) * 36, 4), VIOLET, 0.5)
    return out, VIOLET


ALL = [g_clear30, g_clear60, g_clear100, g_first_joker, g_first_upper, g_all_jokers, g_level30, g_kills1000, g_bosses9, g_runs10,
       g_endless75, g_endless100, g_royal, g_five, g_all_hands, g_fuse_max, g_uppers10, g_all_uppers, g_charms30, g_all_charms,
       g_upgrade_max, g_secret, g_runs50, g_kills100k, g_all_bosses, g_final_bosses, g_mutant]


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
def render(style, gfn, N=256, locked=False, ss=4, glow=None, core_k=None):
    """glow: 빛번짐 세기 배율, core_k: 흰 심 세기 배율 (안 주면 그림 함수의 .glow, 없으면 1)"""
    g0, c0 = getattr(gfn, 'glow', (1.0, 1.0))
    glow = g0 if glow is None else glow
    core_k = c0 if core_k is None else core_k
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
    gk = (0.35 if locked else 1.0) * glow
    for rad, amt in ((N * 0.012, 0.9), (N * 0.035, 0.7), (N * 0.08, 0.5)):
        g = np.asarray(core_s.filter(ImageFilter.GaussianBlur(max(0.6, rad))), np.float32)
        img += g * amt * gk
    img += a
    hm = h.max(axis=2, keepdims=True) / 255 * core_k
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


def all_icons(outdir, style='B'):
    """27종: ach_XX.png (달성) · ach_XX_off.png (미달성), 256 × 256, 비교판 ach_sheet.png"""
    os.makedirs(outdir, exist_ok=True)
    T, pad = 128, 12
    sheet = Image.new('RGB', (pad + 9 * (T + pad), pad + 6 * (T + pad)), (14, 14, 20))
    for i, fn in enumerate(ALL):
        on, off = render(style, fn), render(style, fn, locked=True)
        on.save(os.path.join(outdir, f'ach_{i + 1:02d}.png'))
        off.save(os.path.join(outdir, f'ach_{i + 1:02d}_off.png'))
        r, c = (i // 9) * 2, i % 9
        sheet.paste(on.resize((T, T), Image.LANCZOS), (pad + c * (T + pad), pad + r * (T + pad)))
        sheet.paste(off.resize((T, T), Image.LANCZOS), (pad + c * (T + pad), pad + (r + 1) * (T + pad)))
    sheet.save(os.path.join(outdir, 'ach_sheet.png'))


if __name__ == '__main__':
    cmd, out = sys.argv[1], sys.argv[2]
    if cmd == 'mock':
        mock(out)
    else:
        all_icons(out, sys.argv[3] if len(sys.argv) > 3 else 'B')


def labeled(outdir, doc):
    """번호 · 이름 · 조건 · 달성/미달성 그림이 같이 보이는 한 장짜리 판 (기획서 23 표에서 글을 읽는다)"""
    import re
    rows = {}
    for ln in open(doc, encoding='utf-8'):
        m = re.match(r'\| (\d+) \| ACH_\w+ \| ([^|]+) \| ([^|]+) \|', ln)
        if m and int(m.group(1)) not in rows:
            cond = re.sub(r'\s*\((D-|예전|와일드)[^)]*\)', '', m.group(3)).split('. ')[0].strip()
            rows[int(m.group(1))] = (m.group(2).strip(), cond)
    cols, T, cw, ch, pad = 3, 112, 560, 136, 16
    W, H = pad + cols * cw, 90 + 9 * ch + pad
    img = Image.new('RGB', (W, H), (14, 14, 20))
    d = ImageDraw.Draw(img)
    d.text((pad + 4, 30), '스팀 업적 아이콘 27종 — 왼쪽 달성 · 오른쪽 미달성', fill=(207, 216, 230), font=kfont(30))
    for i in range(27):
        n = i + 1
        x, y = pad + (i % cols) * cw, 90 + (i // cols) * ch
        on = Image.open(os.path.join(outdir, f'ach_{n:02d}.png')).resize((T, T), Image.LANCZOS)
        off = Image.open(os.path.join(outdir, f'ach_{n:02d}_off.png')).resize((T // 2, T // 2), Image.LANCZOS)
        img.paste(on, (x, y))
        img.paste(off, (x + T + 8, y + T // 2))
        name, cond = rows[n]
        tx = x + T + T // 2 + 22
        d.text((tx, y + 8), f'{n}', fill=(255, 217, 106), font=kfont(22))
        d.text((tx + 38, y + 8), name, fill=(240, 244, 250), font=kfont(22))
        words, line, yy = cond.split(' '), '', y + 46
        for w in words:
            if d.textlength(line + w, font=kfont(17)) > cw - (tx - x) - 14:
                d.text((tx, yy), line, fill=(138, 148, 166), font=kfont(17)); yy += 24; line = ''
            line += w + ' '
        d.text((tx, yy), line, fill=(138, 148, 166), font=kfont(17))
    return img
