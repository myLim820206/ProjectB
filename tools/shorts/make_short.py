#!/usr/bin/env python3
"""홍보 쇼츠 (DOC/design/67, 이슈 #275): 조커 한 종 촬영(-pdshort=N) 4K 가로 녹화를 세로 9:16 1080×1920 쇼츠로 자른다.

  python make_short.py --joker 1 --lang ko --video PDShort_01.mp4 --wav PDShort_01.wav --marks PDShort_01.txt \\
      --music jazz_1.flac --font BagelFatOne-Regular.ttf --logo library_logo.png --out short_01_ko.mp4 [--nvenc]

- 녹화(--video): record_short.ps1 이 남긴 영상 (소리 없음, 4K 권장). 고정 프레임 촬영이면 첫 장 = 판이 선 순간(ShortT 0),
  실시간 녹화면 흰 시작 표로 찾는다 (--t0 로 직접 줄 수 있음)
- 게임 소리(--wav): 게임이 ShortT 0 부터 녹음한 wav (PDGameMode.cpp). 없으면 음악만
- 시각(--marks): 게임 로그의 'PDSHORT 이름 초' 줄 (craft · cine-end · support · spot X Y). 없으면 기본값
- 글: jokers.json (gen_jokers.py). 화면 칸은 두 가지: A 판 통째(흐린 화면 배경 위 가운데), B 조커 가까이 (세로 조각)
자막은 트레일러와 같은 분홍 빛 + 노란 글씨 (임씨 12/1). 플랫폼 버튼이 덮는 아래 약 420px · 위 200px 는 비운다.
"""
import argparse, json, os, re, subprocess, tempfile
from PIL import Image, ImageDraw, ImageFont, ImageFilter

W, H = 1080, 1920
SYNC_AT = 3.0  # 게임이 ShortT 3초에 흰 시작 표를 그린다 (PDBoardPaint.cpp)
# 게임 화면 설계 좌표 (PDBoardDraw.h: DesignW 1280 × DesignH 720, 판 FX 262 · FY 86, 칸 CS 48, 16 × 10)
DW, DH, FX, FY, CS, COLS, ROWS = 1280, 720, 262, 86, 48, 16, 10
BOARD = ((FX - 6) / DW, (FY - 6) / DH, (COLS * CS + 12) / DW, (ROWS * CS + 12) / DH)  # x, y, w, h (비율)
BOARD_C = (BOARD[0] + BOARD[2] / 2, BOARD[1] + BOARD[3] / 2)
GLOW = (255, 90, 190)
CORE = (255, 235, 120, 250)
SUB = (130, 220, 255)
LABEL = {'ko': ('조커', '상위 조커', '만드는 법', '스팀 위시리스트에 추가하세요'),
         'en': ('Joker', 'Upper Joker', 'How to make', 'Wishlist now on Steam'),
         'ja': ('ジョーカー', '上位ジョーカー', '作り方', 'Steamでウィッシュリストに追加'),
         'zh-Hans': ('小丑', '上位小丑', '合成方法', '在 Steam 加入愿望单'),
         'zh-Hant': ('小丑', '上位小丑', '合成方法', '在 Steam 加入願望清單')}
# 규칙편 (-pdshort=50) 자막: 장면마다 (위 작은 줄, 큰 줄)
RULE = {'ko': [('', '카드 한 장 = 타워 하나'), ('', '붙여 놓으면 포커 족보'), ('플러시 · 풀하우스', '족보가 셀수록 더 세게'),
               ('', '족보를 모으면 조커'), ('', '조커 40종,\n매 판 다른 빌드')],
        'en': [('', 'One card. One tower.'), ('', 'Side by side makes a poker hand'), ('Flush · Full House', 'Better hands hit harder'),
               ('', 'Collect hands, make a Joker'), ('', '40 Jokers, a new build every run')]}
# 트레일러편 (-pdshort=60, 12/29 임씨: 연작 1번) 자막: 두세 줄만 (카드 · 조커 · 보스 장면)
TRAILER = {'ko': ['카드를 붙이면 포커 족보', '족보를 모아 조커로', '몰아치는 적', '버텨!', '딱 한 장!', '조커가 깨어난다', '싹 쓸어버려!', '보스까지 끝장'],
           'en': ['Line up cards, make poker hands', 'Collect hands, craft Jokers', 'Here they come', 'Hold on!', 'Just one card!', 'The Joker awakens', 'Wipe them out!', 'Finish the boss']}
TITLE = {'ko': '바 앨리스: 늦은 밤의 포커', 'en': 'Bar Alice: Late Night Poker'}


def run(cmd):
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if r.returncode:
        raise SystemExit(r.stderr.decode('utf-8', 'replace')[-3000:])
    return r.stdout


def probe(path):
    out = run(['ffprobe', '-v', 'error', '-select_streams', 'v:0', '-show_entries', 'stream=width,height', '-of', 'csv=p=0', path]).decode()
    w, h = out.strip().split(',')[:2]
    return int(w), int(h)


def find_t0(video, w, h):
    """판이 선 순간(ShortT 0): 게임이 ShortT SYNC_AT 초에 흰 화면을 몇 장 그린다 (PDBoardPaint.cpp). 앞 60초에서 처음으로 거의 흰 프레임 − SYNC_AT"""
    fps, sw, sh = 60, 32, 18
    raw = run(['ffmpeg', '-v', 'error', '-t', '60', '-i', video, '-vf', f'fps={fps},scale={sw}:{sh},format=gray', '-f', 'rawvideo', '-'])
    n = len(raw) // (sw * sh)
    for i in range(n):
        fr = raw[i * sw * sh:(i + 1) * sw * sh]
        if sum(fr) / len(fr) > 200:
            return i / fps - SYNC_AT
    raise SystemExit('녹화에서 흰 시작 표를 못 찾음: --t0 로 직접 주기')


def read_marks(path):
    m = {}
    if path and os.path.exists(path):
        for line in open(path, encoding='utf-8', errors='replace'):
            g = re.search(r'PDSHORT (\S+) (-?[\d.]+)(?: (-?[\d.]+))?', line)
            if not g:
                continue
            if g.group(1).startswith('spot'):
                m[g.group(1)] = (float(g.group(2)), float(g.group(3)))
            elif g.group(1) not in m:
                m[g.group(1)] = float(g.group(2))
    return m


def wrap(text, font, maxw, draw):
    words, lines, cur = text.split(' '), [], ''
    for w_ in words:
        t = (cur + ' ' + w_).strip()
        if draw.textlength(t, font=font) <= maxw or not cur:
            cur = t
        else:
            lines.append(cur)
            cur = w_
    if cur:
        lines.append(cur)
    # 한 낱말이 너무 길면 (일 · 중) 글자 단위로
    out = []
    for ln in lines:
        while draw.textlength(ln, font=font) > maxw and len(ln) > 1:
            k = len(ln)
            while k > 1 and draw.textlength(ln[:k], font=font) > maxw:
                k -= 1
            out.append(ln[:k])
            ln = ln[k:]
        out.append(ln)
    return out


SUITS = {'ko': {'♥': '하트', '♣': '클럽', '♠': '스페이드', '♦': '다이아'}, 'en': {'♥': 'Heart', '♣': 'Club', '♠': 'Spade', '♦': 'Diamond'}}


def unsuit(t, lang):
    # 자막 글꼴(Bagel Fat One)에 카드 무늬 글자가 없어 네모로 깨진다 (12/30 거울 나라) → 이름으로
    for k, v in SUITS.get(lang, SUITS['en']).items():
        t = t.replace(k, v)
    return t


def caption_png(path, blocks, font_path, backing=False):
    """blocks: [(글, 크기, 가운데 y, 색 'main'|'sub')] → 투명 PNG 1080×1920"""
    img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    glow = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    core = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    d, gd, cd = ImageDraw.Draw(img), ImageDraw.Draw(glow), ImageDraw.Draw(core)
    for text, size, cy, kind in blocks:
        if not text:
            continue
        f = ImageFont.truetype(font_path, size)
        if '\n' in text:  # 직접 끊은 줄은 그대로
            lines = [ln for part in text.split('\n') for ln in wrap(part, f, W - 120, d)]
        else:
            lines = wrap(text, f, W - 120, d)
        if len(lines) == 2 and '\n' not in text and kind == 'main':  # 조금만 넘치면 글자를 줄여 한 줄로 (12/30 영어 "Side by side makes a poker hand": 아랫줄이 판 테두리에 걸침)
            for s2 in range(size - 2, int(size * 0.7) - 1, -2):
                f2 = ImageFont.truetype(font_path, s2)
                if d.textlength(text, font=f2) <= W - 120:
                    f, size, lines = f2, s2, [text]
                    break
        if len(lines) > 1 and '\n' not in text:  # 줄 길이를 고르게: 같은 줄 수가 되는 가장 좁은 폭으로 다시 (한 낱말만 떨어지지 않게)
            lo, hi = 200, W - 120
            while hi - lo > 4:
                mid = (lo + hi) // 2
                if len(wrap(text, f, mid, d)) <= len(lines):
                    hi = mid
                else:
                    lo = mid
            lines = wrap(text, f, hi, d)
        lh = size * 1.22
        y = cy - lh * len(lines) / 2
        if backing:
            bw = max(d.textlength(ln, font=f) for ln in lines)
            d.rounded_rectangle([(W - bw) / 2 - 30, y - 16, (W + bw) / 2 + 30, y + lh * len(lines) + 12], radius=22, fill=(10, 6, 20, 175))
        for ln in lines:
            x = (W - d.textlength(ln, font=f)) / 2
            if kind == 'main':
                gd.text((x, y), ln, font=f, fill=GLOW + (255,))
                cd.text((x, y), ln, font=f, fill=CORE)
            else:
                gd.text((x, y), ln, font=f, fill=(20, 60, 120, 255))
                cd.text((x, y), ln, font=f, fill=SUB + (255,))
            y += lh
    blur = glow.filter(ImageFilter.GaussianBlur(12))
    img = Image.alpha_composite(img, blur)
    img = Image.alpha_composite(img, blur)
    img = Image.alpha_composite(img, glow)
    img = Image.alpha_composite(img, core.filter(ImageFilter.GaussianBlur(0.7)))
    img.save(path)


def layout_filter(lay, sw, sh, where, wide=0.60):
    """[0:v] → [v] 1080×1920"""
    if lay == 'A':
        # 판의 60% 폭만 (카드 놓는 쪽을 가운데로): 판 통째는 카드가 너무 작았다 (12/28 시안)
        bx, by, bw, bh = (int(BOARD[0] * sw), int(BOARD[1] * sh), int(BOARD[2] * sw), int(BOARD[3] * sh))
        cw = int(bw * wide) // 2 * 2
        cx = int(min(max(where[0] * sw - cw / 2, bx), bx + bw - cw))
        fh = int(W * bh / cw) // 2 * 2
        return (f'[0:v]split[a][b];[a]scale=-2:{H},crop={W}:{H},scale={W // 4}:{H // 4},boxblur=6:2,scale={W}:{H},eq=brightness=-0.22:saturation=0.8[bg];'
                f'[b]crop={cw}:{bh}:{cx}:{by},scale={W}:{fh}:flags=lanczos[fg];[bg][fg]overlay=0:{min(470, H - fh - 300) if wide >= 0.6 else min(420, H - fh)}[v]')  # 판 위끝 470 (위는 자막, 12/28: 아래가 비어 보임)
    if lay == 'F':
        # 판 통째 (트레일러 보스 · 바쁜 판, 12/29: 60% 자르기는 왼쪽 입구의 적 · 보스를 놓침)
        bx, by, bw, bh = (int(BOARD[0] * sw), int(BOARD[1] * sh), int(BOARD[2] * sw), int(BOARD[3] * sh))
        fh = int(W * bh / bw) // 2 * 2
        return (f'[0:v]split[a][b];[a]scale=-2:{H},crop={W}:{H},scale={W // 4}:{H // 4},boxblur=6:2,scale={W}:{H},eq=brightness=-0.22:saturation=0.8[bg];'
                f'[b]crop={bw}:{bh}:{bx}:{by},scale={W}:{fh}:flags=lanczos[fg];[bg][fg]overlay=0:{(H - fh) // 2 + 40}[v]')
    if lay.startswith('M'):
        # 조커 등장 중간 너비 (12/30: W 는 간판이 작고 HUD 가 보임, B 는 긴 이름 간판이 잘림) = W 폭의 약 58%
        frac = float(lay[1:]) if len(lay) > 1 else 0.33  # 'M0.47' = 화면 폭의 47%
        cw, ch = int(sw * frac) // 2 * 2, int(sh * 0.62) // 2 * 2
        x = int(min(max(where[0] * sw - cw / 2, 0), sw - cw))
        y = int(min(max(where[1] * sh - ch / 2, 0), sh - ch))
        fh = min(int(W * ch / cw) // 2 * 2, H - 200)
        return (f'[0:v]split[a][b];[a]scale=-2:{H},crop={W}:{H},scale={W // 4}:{H // 4},boxblur=6:2,scale={W}:{H},eq=brightness=-0.3:saturation=0.8[bg];'
                f'[b]crop={cw}:{ch}:{x}:{y},scale={W}:{fh}:flags=lanczos[fg];[bg][fg]overlay=0:{(H - fh) // 2 - 80}[v]')
    if lay == 'W':
        # 조커 연출 넓게 (영어판: 조커 이름 · 설명이 길어 B 세로 조각에선 양끝이 잘렸다, 12/30 최종본)
        cw, ch = int(sw * 0.56) // 2 * 2, int(sh * 0.80) // 2 * 2
        x = int(min(max(where[0] * sw - cw / 2, 0), sw - cw))
        y = int(min(max(where[1] * sh - ch / 2, 0), sh - ch))
        fh = int(W * ch / cw) // 2 * 2
        return (f'[0:v]split[a][b];[a]scale=-2:{H},crop={W}:{H},scale={W // 4}:{H // 4},boxblur=6:2,scale={W}:{H},eq=brightness=-0.3:saturation=0.8[bg];'
                f'[b]crop={cw}:{ch}:{x}:{y},scale={W}:{fh}:flags=lanczos[fg];[bg][fg]overlay=0:{(H - fh) // 2 - 80}[v]')
    if lay == 'C':
        # 클리어 화면 (CHEERS 간판 + 영수증, 화면 가운데 위): 판 틀로 자르면 간판 위가 잘리고 작고 어두웠다 (12/30 5차)
        cw, ch = int(sw * 560 / 1280) // 2 * 2, int(sh * 600 / 720) // 2 * 2
        fh = int(W * ch / cw) // 2 * 2
        return (f'[0:v]split[a][b];[a]scale=-2:{H},crop={W}:{H},scale={W // 4}:{H // 4},boxblur=6:2,scale={W}:{H},eq=brightness=-0.3:saturation=0.8[bg];'
                f'[b]crop={cw}:{ch}:{(sw - cw) // 2}:0,scale={W}:{fh}:flags=lanczos,eq=brightness=0.05:contrast=1.2:saturation=1.25[fg];[bg][fg]overlay=0:{(H - fh) // 2 - 60}[v]')
    # B: 조커 가까이. 세로 조각 높이 = 화면 높이의 2/3
    ch = int(sh * 2 / 3) // 2 * 2
    cw = int(ch * 9 / 16) // 2 * 2
    cx, cy = where
    x = int(min(max(cx * sw - cw / 2, 0), sw - cw))
    y = int(min(max(cy * sh - ch * 0.38, 0), sh - ch))  # 조커 칸을 화면 가운데보다 조금 위에 (아래는 자막 자리)
    return f'[0:v]crop={cw}:{ch}:{x}:{y},scale={W}:{H}:flags=lanczos[v]'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--joker', type=int, help='조커 번호 0~39 (-pdshort=N). 규칙편은 50')
    ap.add_argument('--lang', default='ko')
    ap.add_argument('--video', required=True)
    ap.add_argument('--wav')
    ap.add_argument('--marks')
    ap.add_argument('--music', required=True)
    ap.add_argument('--font', required=True)
    ap.add_argument('--logo', required=True, help='투명 배경 로고 PNG (steam-store/final/library_logo.png)')
    ap.add_argument('--out', required=True)
    ap.add_argument('--t0', type=float, help='녹화에서 판이 선 시각 = ShortT 0 (초). 없으면 흰 표로 찾는다')
    ap.add_argument('--fps', type=int, default=60)
    ap.add_argument('--nvenc', action='store_true')
    ap.add_argument('--game-vol', type=float, default=1.0)
    ap.add_argument('--music-vol', type=float, default=0.45)
    ap.add_argument('--bpm', type=float, default=104.0, help='트레일러편 컷 길이 박자 (인게임 음악 music_ingame.wav = 104)')
    a = ap.parse_args()

    rule = a.joker == 50
    trailer = a.joker == 60
    J = None if rule or trailer else json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'jokers.json'), encoding='utf-8'))[a.joker]
    L = a.lang
    if J:
        J = {k: ({kk: unsuit(vv, kk) if isinstance(vv, str) else vv for kk, vv in v.items()} if isinstance(v, dict) else v) for k, v in J.items()}
    lab = LABEL[L]
    sw, sh = probe(a.video)
    m = read_marks(a.marks)
    # 고정 프레임 촬영(-pdshortframes, 로그에 'PDSHORT frames'): 영상 첫 장이 판이 선 순간이라 흰 표가 없다
    t0 = a.t0 if a.t0 is not None else 0.0 if 'frames' in m else find_t0(a.video, sw, sh)
    craft = m.get('craft', 2.5)
    if rule:
        craft = m.get('craft', 15.8)
    cend = m.get('cine-end', craft + (1.4 if rule or trailer or not J['upper'] else 3.0))
    sx, sy = m.get('spot', (COLS / 2, ROWS / 2))
    spot = ((FX + (sx + 0.5) * CS) / DW, (FY + (sy + 0.5) * CS) / DH)
    s2 = m.get('spot2', (sx, sy))
    spot2 = ((FX + (s2[0] + 0.5) * CS) / DW, (FY + (s2[1] + 0.5) * CS) / DH)
    enc = ['-c:v', 'h264_nvenc', '-preset', 'p6', '-cq', '19', '-b:v', '0'] if a.nvenc else ['-c:v', 'libx264', '-preset', 'medium', '-crf', '19']
    print(f't0 {t0:.2f}s craft {craft} cine-end {cend} spot {sx},{sy}')

    # (게임 시각 시작, 길이, 칸, 자막 블록, 뒤판[, 가까이 볼 자리])
    def cell(name, dflt=None):
        x, y = m.get(name, dflt or (COLS / 2, ROWS / 2))
        return ((FX + (x + 0.5) * CS) / DW, (FY + (y + 0.5) * CS) / DH)
    end_len = 2.6
    if trailer:
        # 12/30 임씨와 정한 흐름: 적이 출구 코앞까지 몰아치고 목숨 1 → 스트레이트 플러시 딱 한 장 → 카드가 들어가며 적이 우르르 쓸림 → 최종 보스 → 간판.
        # "적들은 몰아치고 나는 때려잡는" 느낌이 내내 보이게. 컷 길이는 인게임 재즈 펑크 104 BPM 박자
        T = TRAILER.get(L, TRAILER['en'])
        beat = 60.0 / a.bpm
        p1, bfl = m.get('b-place1', 0.8), m.get('b-flush', 3.7)
        bcr = m.get('b-craft', 6.0)
        cst, turn = m.get('c-start', 9.0), m.get('c-turn', 14.5)
        ccr = m.get('c-craft', turn + 0.5)
        cce = m.get('c-cine-end', ccr + 1.6)
        foc = m.get('c-focus', cce + 4.0)
        bk = m.get('c-bosskill', foc + 1.5)
        clr = m.get('c-clear', bk + 0.5)
        top = lambda i: [('', 50, 255, 'sub'), (T[i], 76, 370, 'main')]
        bot = lambda i: [('', 48, 1290, 'sub'), (T[i], 80, 1390, 'main')]
        ex, sf = cell('spotexit', (COLS * 0.8, ROWS * 0.2)), cell('spotsf', (COLS * 0.7, ROWS / 2))
        bs = cell('spotboss', (COLS * 0.4, ROWS / 2))
        # 12/30 임씨 "기승전결": 기 = 카드·족보·조커 → 승 = 몰아치는 적, 목숨 1 까지 → 전 = 딱 한 장, 싹쓸이 → 결 = 보스 격파, CHEERS
        cine, cine_y = ('M', 0.5) if L == 'en' else ('B', BOARD_C[1])  # 12/30: W 는 조커가 작고 아래 "0 / 7" HUD 가 보임 → 조커편 긴 이름과 같은 M 컷  # 영어판은 조커 이름이 길어 넓게
        kl = cell('spotkill', m.get('spotboss', (COLS * 0.4, ROWS / 2)))
        segs = [
            (cst + 3.0, 2 * beat, 'B', [], True, ex),                     # 훅 (12/30 6차): 첫 1초는 출구까지 몰려온 적부터
            (p1 - 0.1, 3 * beat, 'A', top(0), False, cell('spotb')),      # 기: 카드를 붙이면 포커 족보
            (bfl - 0.3, 2 * beat, 'A', [], False, cell('spotfl', (11, ROWS / 2 - 0.5))),        # 플러시 (12/30 6차: 판 통째는 작고 어두웠다)
            (bcr - 0.05, 3 * beat, cine, bot(1), True, (0.5, cine_y)),  # 조커 합성 연출은 화면 가운데
            (cst + 0.6, 3 * beat, 'A', top(2), False, ex),                # 승: 몰아치는 적 (보스도 같이)
            (turn - 2 * beat - 0.1, 2 * beat, 'B', [], True, ex),  # 버텨! (위 자막: 아래는 카드를 가렸다)
            (turn - 0.3, ccr - (turn - 0.3), 'B', bot(4), True, sf),      # 전: 딱 한 장! (0.5초 느린 화면)
            (ccr - 0.02, min(cce - ccr + 0.04, 2.4), cine, bot(5), True, (0.5, cine_y)),  # 상위 조커가 깨어난다 (합치기 연출, 화면 가운데)
            (cce - 0.02, 4 * beat, 'A', top(6), False, cell('spot', (COLS * 0.7, ROWS / 2))),  # 조커가 몰아치는 적을 쓸어버린다 (12/30 임씨 "특수 타워 느낌")
            (max(foc - 0.1, bk - 2.6), max(2 * beat, min(bk + 0.9, clr - 0.05) - max(foc - 0.1, bk - 2.6)), 'A', top(7), False, kl),  # 12/30: 보스는 실제 공격으로 쓰러지니 오래 걸림 → 마지막 2.6초만 (편집 컷)  # 결: 보스 격파 (A 48%: B 는 아래 손패 숫자가 크게 걸렸다)
            (clr + 0.2, 4 * beat, 'C', [], False, BOARD_C),               # CHEERS
        ]
        segs_end = clr + 0.2 + 4 * beat
        end_len = 5 * beat
    elif rule:
        R = RULE.get(L, RULE['en'])
        p1, s5, fh = m.get('place1', 1.0), m.get('straight5', 5.0), m.get('fullhouse', 11.1)
        def cap(i, back=False):
            # 가까이 장면(B)은 조커 칸이 화면 위쪽에 오게 잘라 자막을 아래에 (12/28 시안: 가운데 자막이 카드 줄을 덮음. 맨 아래 420px 는 플랫폼 버튼 자리)
            return [(R[i][0], 48, 1290, 'sub'), (R[i][1], 80, 1390, 'main')] if back else [(R[i][0], 50, 255, 'sub'), (R[i][1], 76, 370, 'main')]
        segs = [
              (p1 - 0.25, 2.3, 'B', cap(0, True), True, spot),
              (p1 + 2.05, s5 - p1 - 1.4, 'A', cap(1), False, spot),
              (s5 + 1.3, fh - s5 - 0.6, 'A', cap(2), False, ((cell('spotfl', (11, 5))[0] + cell('spotfh', (11, 5))[0]) / 2, BOARD_C[1])),  # 플러시 · 풀하우스 사이 (12/30 시안: 스트레이트 쪽만 잡음)
              (craft - 0.15, max(1.6, cend - craft + 0.5), 'B', cap(3, True), True, BOARD_C),  # 조커 연출은 판 가운데에 뜬다 (12/28 3차: 조커 칸 기준이면 치우침)
              (cend + 0.4, 4.6, 'A', [(R[4][0], 50, 255, 'sub'), (R[4][1].replace('\n', ' '), 58, 360, 'main')], False, spot2),  # 한 줄로 작게 (12/30 시안: 두 줄이 판 테두리에 닿음)
          ]
        segs_end = cend + 5.0
    else:
      kind = lab[1] if J['upper'] else lab[0]
      hook_len = max(1.6, cend - craft + 0.5)
      segs_end = m.get('clear', cend + 9.0) + 1.6
      if 'empty' in m:  # 판이 일찍 비면 빈 판 꼬리를 자른다 (사냥 컷 최소 2.5초)
          segs_end = max(cend + 4.4 + 2.5, min(segs_end, m['empty'] + 1.0))
      # 12/30 임씨 "이것저것 설명" · "너무 빠르다": 시간 순서대로 한 장면에 하나 (몰려오는 적 + 만드는 법 → 조커 등장(이름만) → 능력 한 줄 → 사냥), 컷 4개
      TAG = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'joker_tag.json'), encoding='utf-8'))[L][a.joker]
      segs = [
        (craft - 4.6, 4.45, 'A', [(lab[2], 46, 255, 'sub'), (J['recipe'][L], 58 if len(J['recipe'][L]) <= 16 else 46, 360, 'main')], False),
        (craft - 0.15, cend - craft + 0.45, (f"M{max(0.33, max(260, 70 + sum(15 if ord(ch) < 128 else 26 for ch in J['name'][L])) * 1.08 / 1280):.3f}" if L == 'en' else 'M') if len(J['name'][L]) > (6 if L == 'ko' else 8) else 'B', [(J['name'][L], 100 if len(J['name'][L]) <= 8 else 76, 1380, 'main')], True, (0.5, 0.5) if len(J['name'][L]) > (6 if L == 'ko' else 8) else BOARD_C),  # 이름이 길면 넓게 (12/30: 이름 간판이 세로 조각보다 넓어 테두리 · 글자가 잘림)
        (cend + 0.3, 4.1, 'A', [(TAG, 62, 345, 'main')], False),
        (cend + 4.4, max(2.5, segs_end - (cend + 4.4)), 'A', [(J['name'][L], 64, 330, 'main')], False, spot),
    ]
    tmp = tempfile.mkdtemp(prefix='short_')
    parts = []
    for i, sg in enumerate(segs):
        st, du, lay, blocks, back = sg[:5]
        where = sg[5] if len(sg) > 5 else spot
        png = os.path.join(tmp, f'c{i}.png')
        caption_png(png, blocks, a.font, backing=back)
        out = os.path.join(tmp, f's{i}.mp4')
        fd = 0.05  # 12/30: 모든 편 판 자르기 48% · 컷 틈 0.05초 (트레일러 틀). 트레일러는 컷이 짧아 0.12초 검은 틈이 깜빡임으로 보였다 (12/30 6차)
        fade = f'fade=t=in:st=0:d={fd},fade=t=out:st={du - fd:.3f}:d={fd}'
        vf = layout_filter(lay, sw, sh, where, 0.48) + f';[v][1:v]overlay=0:0,fps={a.fps},format=yuv420p,{fade}[o]'
        cmd = ['ffmpeg', '-y', '-v', 'error', '-ss', f'{t0 + st:.3f}', '-t', f'{du:.3f}', '-i', a.video, '-loop', '1', '-t', f'{du:.3f}', '-i', png]
        if a.wav and os.path.exists(a.wav):
            cmd += ['-ss', f'{max(0.0, st):.3f}', '-t', f'{du:.3f}', '-i', a.wav]
            vf += f';[2:a]aresample=48000,apad,atrim=0:{du:.3f},afade=t=in:d=0.05,afade=t=out:st={du - 0.08:.3f}:d=0.08[ga]'
        else:
            cmd += ['-f', 'lavfi', '-t', f'{du:.3f}', '-i', 'anullsrc=r=48000:cl=stereo']
            vf += f';[2:a]atrim=0:{du:.3f}[ga]'
        cmd += ['-filter_complex', vf, '-map', '[o]', '-map', '[ga]', *enc, '-c:a', 'pcm_s16le', '-ar', '48000', '-ac', '2', out.replace('.mp4', '.mov')]
        run(cmd)
        parts.append(out.replace('.mp4', '.mov'))
    # 끝 화면: 판 화면을 흐리게 깔고 로고 + 이름 + 위시리스트
    st = segs_end
    endpng = os.path.join(tmp, 'end.png')
    caption_png(endpng, [(TITLE.get(L, TITLE['en']), 58, 1170, 'main'), (lab[3], 50, 1290, 'sub')], a.font)
    logo = Image.open(a.logo).convert('RGBA')
    lw = 900
    logo = logo.resize((lw, int(logo.height * lw / logo.width)), Image.LANCZOS)
    card = Image.open(endpng)
    card.alpha_composite(logo, ((W - lw) // 2, 520))
    card.save(endpng)
    out = os.path.join(tmp, 'end.mov')
    cmd = ['ffmpeg', '-y', '-v', 'error', '-ss', f'{t0 + st:.3f}', '-t', f'{end_len}', '-i', a.video, '-loop', '1', '-t', f'{end_len}', '-i', endpng,
           '-f', 'lavfi', '-t', f'{end_len}', '-i', 'anullsrc=r=48000:cl=stereo',
           '-filter_complex', f'[0:v]scale=-2:{H},crop={W}:{H},scale={W // 4}:{H // 4},boxblur=8:2,scale={W}:{H},eq=brightness=-0.35:saturation=0.7[bg];'
           f'[1:v]format=rgba,fade=t=in:st=0:d=0.35:alpha=1[t];[bg][t]overlay=0:0,fps={a.fps},format=yuv420p,fade=t=in:st=0:d=0.12[o]',
           '-map', '[o]', '-map', '2:a', *enc, '-c:a', 'pcm_s16le', '-ar', '48000', '-ac', '2', out]
    run(cmd)
    parts.append(out)
    lst = os.path.join(tmp, 'list.txt')
    with open(lst, 'w') as f:
        for p in parts:
            f.write(f"file '{p}'\n")
    joined = os.path.join(tmp, 'joined.mov')
    run(['ffmpeg', '-y', '-v', 'error', '-f', 'concat', '-safe', '0', '-i', lst, '-c', 'copy', joined])
    total = sum(s[1] for s in segs) + end_len
    run(['ffmpeg', '-y', '-v', 'error', '-i', joined, '-stream_loop', '-1', '-i', a.music, '-filter_complex',
         f'[0:a]volume={a.game_vol}[g];[1:a]aresample=48000,atrim=0:{total:.3f},afade=t=in:st=0:d=0.2,afade=t=out:st={total - 1.5:.3f}:d=1.5,volume={a.music_vol}[mu];'
         f'[g][mu]amix=inputs=2:duration=first:normalize=0,alimiter=limit=0.95[au]',
         '-map', '0:v', '-map', '[au]', '-c:v', 'copy', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', '-t', f'{total:.3f}', a.out])
    print(a.out, f'{total:.1f}s')


if __name__ == '__main__':
    main()
