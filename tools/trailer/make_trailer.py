#!/usr/bin/env python3
"""스팀 트레일러 (DOC/design/46 6절): -pdshowcase 녹화 한 편 + 시작 화면 그림 + 게임 재즈 곡으로 45초 안팎 영상을 자른다.

  python make_trailer.py --lang ko --video run_ko.mp4 --title title.png --music jazz_1.wav --font malgunbd.ttf --out trailer_ko.mp4
  옵션: --size 1920x1080 (기본) 또는 3840x2160, --fps 60, --nvenc (윈도 NVIDIA)
글자는 PIL 로 투명 PNG 를 그려 얹는다 (ffmpeg drawtext 의 글꼴 · 이스케이프 문제를 피한다).
CLIPS 의 시각은 12/1 3차 촬영(capture3) 원본 기준. 다시 찍으면 shot_times(스크린샷 ↔ 영상 시각 맞추기)로 고친다.
"""
import argparse, os, subprocess, tempfile
from PIL import Image, ImageDraw, ImageFont, ImageFilter

# (시작 초, 길이, 글자 줄). 글자 없는 장면은 ''
CLIPS = {
    'ko': [
        (186.0, 3.6, '카드 한 장, 타워 하나'),
        (801.9, 2.6, '붙여 놓으면 포커 족보'),
        (14.3, 2.4, '족보를 합치고'),
        (93.5, 3.0, '조커를 만들고'),
        (657.0, 3.2, '이상한 나라의 상위 조커를 깨운다'),
        (774.0, 7.0, ''),
        (853.5, 6.0, '최종 보스까지 30 · 60 · 100웨이브'),
        (181.5, 4.2, '칵테일 60종으로 매 판 다른 빌드'),
        (866.5, 3.0, ''),
    ],
    'en': [
        (141.4, 3.2, 'One card. One tower.'),
        (756.2, 3.6, 'Side by side makes a poker hand'),
        (14.0, 2.4, 'Fuse your hands'),
        (139.0, 2.4, 'Craft Jokers'),
        (340.2, 3.0, 'Awaken Upper Jokers from Wonderland'),
        (730.0, 7.0, ''),
        (799.5, 6.0, 'Final bosses at 30 · 60 · 100 waves'),
        (187.8, 4.2, '60 cocktails, a new build every run'),
        (808.5, 3.0, ''),
    ],
}
# 일 · 중 자막은 영어판 녹화(같은 시각)에 얹는다. 글꼴은 Bagel Fat One 에 한자 · 가나가 없어
# ja · zh-Hant 는 Mochiy Pop One, zh-Hans 는 ZCOOL KuaiLe (모두 OFL) 를 쓴다.
TEXTS = {
    'ja': ['カード1枚、タワー1つ', '並べればポーカーの役', '役を合成して', 'ジョーカーを作り',
           '不思議の国の上位ジョーカーを目覚めさせる', '', '最終ボスは30・60・100ウェーブ', 'カクテル60種で毎回ちがうビルド', ''],
    'zh-Hans': ['一张牌，一座塔', '相邻摆放组成扑克牌型', '合成牌型', '制作小丑',
                '唤醒来自仙境的上位小丑', '', '最终首领在第30·60·100波', '60种鸡尾酒，每局都是新构筑', ''],
    'zh-Hant': ['一張牌，一座塔', '相鄰擺放組成撲克牌型', '合成牌型', '製作小丑',
                '喚醒來自仙境的上位小丑', '', '最終首領在第30·60·100波', '60種雞尾酒，每局都是新構築', ''],
}
for _l, _t in TEXTS.items():
    CLIPS[_l] = [(st, du, tx) for (st, du, _), tx in zip(CLIPS['en'], _t)]
END = {'ko': ('바 앨리스: 늦은 밤의 포커', '스팀 위시리스트에 추가하세요'),
       'en': ('Bar Alice: Late Night Poker', 'Wishlist now on Steam'),
       'ja': ('Bar Alice: Late Night Poker', 'Steamでウィッシュリストに追加'),
       'zh-Hans': ('Bar Alice: Late Night Poker', '在 Steam 加入愿望单'),
       'zh-Hant': ('Bar Alice: Late Night Poker', '在 Steam 加入願望清單')}
END_LEN = 5.0
FADE = 0.15
FONT_INDEX = 0
GLOW = (255, 90, 190)   # 분홍 빛 + 노란 글씨 (임씨 12/1)
CORE = (255, 235, 120, 250)


def run(cmd):
    subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)


def caption_png(path, text, W, H, font, sub=None, center=False):
    img = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    s = H / 1080
    f1 = ImageFont.truetype(font, int(78 * s), index=FONT_INDEX)
    f2 = ImageFont.truetype(font, int(46 * s), index=FONT_INDEX)
    d = ImageDraw.Draw(img)
    lines = [(text, f1, GLOW)] + ([(sub, f2, (130, 220, 255))] if sub else [])
    y = H * (0.40 if center else 0.79) - (f1.size * 0.75 if sub else 0)
    glow = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow)
    for t, f, col in lines:
        w = d.textlength(t, font=f)
        x = (W - w) / 2
        # 뒤판: 반투명 검은 띠 (게임 화면 위에서도 읽히게)
        if not center:
            d.rounded_rectangle([x - 28 * s, y - 14 * s, x + w + 28 * s, y + f.size + 22 * s], radius=16 * s, fill=(10, 6, 20, 170))
        gd.text((x, y), t, font=f, fill=col + (255,))
        y += f.size * 1.5
    blur = glow.filter(ImageFilter.GaussianBlur(10 * s))
    img = Image.alpha_composite(img, blur)
    img = Image.alpha_composite(img, blur)
    img = Image.alpha_composite(img, glow)
    # 글자 속은 흰빛 (네온관)
    core = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    cd = ImageDraw.Draw(core)
    y = H * (0.40 if center else 0.79) - (f1.size * 0.75 if sub else 0)
    for t, f, col in lines:
        w = cd.textlength(t, font=f)
        x = (W - w) / 2
        cd.text((x, y), t, font=f, fill=CORE)
        y += f.size * 1.5
    core = core.filter(ImageFilter.GaussianBlur(0.6 * s))
    img = Image.alpha_composite(img, core)
    img.save(path)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--lang', default='ko')
    ap.add_argument('--video', required=True)
    ap.add_argument('--title', required=True)
    ap.add_argument('--music', required=True)
    ap.add_argument('--font', required=True)
    ap.add_argument('--font-index', type=int, default=0)
    ap.add_argument('--out', required=True)
    ap.add_argument('--size', default='1920x1080')
    ap.add_argument('--fps', type=int, default=60)
    ap.add_argument('--nvenc', action='store_true')
    ap.add_argument('--glow', default='255,90,190', help='자막 빛 색 R,G,B')
    ap.add_argument('--core', default='255,235,120,250', help='자막 글씨 속 색 R,G,B,A')
    ap.add_argument('--offset', type=float, default=0.0, help='영상 시각 보정 (초)')
    a = ap.parse_args()
    global FONT_INDEX, GLOW, CORE
    FONT_INDEX = a.font_index
    GLOW = tuple(int(v) for v in a.glow.split(','))
    CORE = tuple(int(v) for v in a.core.split(','))
    W, H = map(int, a.size.split('x'))
    enc = ['-c:v', 'h264_nvenc', '-preset', 'p6', '-cq', '18', '-b:v', '0'] if a.nvenc else ['-c:v', 'libx264', '-preset', 'medium', '-crf', '18']
    tmp = tempfile.mkdtemp(prefix='trailer_')
    parts = []
    for i, (st, du, txt) in enumerate(CLIPS[a.lang]):
        out = os.path.join(tmp, f'c{i:02d}.mp4')
        vf = f'scale={W}:{H}:flags=lanczos,fps={a.fps},format=yuv420p'
        fade = f',fade=t=in:st=0:d={FADE},fade=t=out:st={du - FADE:.3f}:d={FADE}'
        if txt:
            png = os.path.join(tmp, f't{i:02d}.png')
            caption_png(png, txt, W, H, a.font)
            cmd = ['ffmpeg', '-y', '-ss', f'{st + a.offset:.3f}', '-t', f'{du:.3f}', '-i', a.video, '-loop', '1', '-t', f'{du:.3f}', '-i', png,
                   '-filter_complex', f'[0:v]{vf}[v];[1:v]format=rgba,fade=t=in:st=0.15:d=0.3:alpha=1,fade=t=out:st={du - 0.4:.3f}:d=0.3:alpha=1[t];[v][t]overlay=0:0{fade}[o]',
                   '-map', '[o]', '-an', *enc, out]
        else:
            cmd = ['ffmpeg', '-y', '-ss', f'{st + a.offset:.3f}', '-t', f'{du:.3f}', '-i', a.video, '-vf', vf + fade, '-an', *enc, out]
        run(cmd)
        parts.append(out)
    # 끝 화면: 시작 화면 그림을 천천히 당기고 이름 · 위시리스트 글자
    png = os.path.join(tmp, 'end.png')
    caption_png(png, END[a.lang][0], W, H, a.font, sub=END[a.lang][1], center=False)
    out = os.path.join(tmp, 'end.mp4')
    n = int(END_LEN * a.fps)
    run(['ffmpeg', '-y', '-loop', '1', '-i', a.title, '-loop', '1', '-i', png, '-filter_complex',
         f'[0:v]scale={W * 2}:{H * 2},zoompan=z=\'1+0.04*on/{n}\':x=\'iw/2-iw/zoom/2\':y=\'ih/2-ih/zoom/2\':d={n}:s={W}x{H}:fps={a.fps},format=yuv420p[v];'
         f'[1:v]format=rgba,fade=t=in:st=0.6:d=0.6:alpha=1[t];[v][t]overlay=0:0,fade=t=in:st=0:d=0.4,fade=t=out:st={END_LEN - 0.8}:d=0.8[o]',
         '-map', '[o]', '-t', f'{END_LEN}', '-an', *enc, out])
    parts.append(out)
    lst = os.path.join(tmp, 'list.txt')
    with open(lst, 'w') as f:
        for p in parts:
            f.write(f"file '{p}'\n")
    total = sum(c[1] for c in CLIPS[a.lang]) + END_LEN
    silent = os.path.join(tmp, 'silent.mp4')
    run(['ffmpeg', '-y', '-f', 'concat', '-safe', '0', '-i', lst, '-c', 'copy', silent])
    run(['ffmpeg', '-y', '-i', silent, '-stream_loop', '-1', '-i', a.music, '-filter_complex',
         f'[1:a]atrim=0:{total:.3f},afade=t=in:st=0:d=0.3,afade=t=out:st={total - 2.0:.3f}:d=2.0,volume=0.9[a]',
         '-map', '0:v', '-map', '[a]', '-c:v', 'copy', '-c:a', 'aac', '-b:a', '256k', '-movflags', '+faststart', '-t', f'{total:.3f}', a.out])
    print(a.out, f'{total:.1f}s')


if __name__ == '__main__':
    main()
