#!/usr/bin/env python3
"""쇼츠 끊김 검사 (이슈 #275): 영상에서 앞 장과 똑같은 장이 이어지는 곳(= 게임이 그 순간 새 장을 못 그림)을 찾는다.

  python check_smooth.py PDShort_50.mp4 [--from 0] [--to 40] [--max-run 1]

게임 판은 네온이 늘 깜빡이고 적이 움직여서, 정상이면 같은 장이 두 장 넘게 이어지지 않는다.
--max-run 보다 길게 이어진 곳을 시각 · 길이로 적고, 하나라도 있으면 종료 코드 1.
(12/28 실시간 녹화 시안: 시작 4초 동안 30프레임대, 장면 바뀔 때 0.25초 멈춤 → 고정 프레임 촬영 -pdshortframes 로 바꿈)
"""
import argparse
import subprocess
import sys

W, H = 96, 54


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('video')
    ap.add_argument('--from', dest='t_from', type=float, default=0.0)
    ap.add_argument('--to', dest='t_to', type=float, default=1e9)
    ap.add_argument('--max-run', type=int, default=1, help='봐주는 같은 장 이어짐 (1 = 한 장 겹침까지)')
    ap.add_argument('--eps', type=float, default=0.02, help='작은 그림 평균 밝기 차이가 이보다 작으면 같은 장')
    a = ap.parse_args()

    fps = subprocess.run(['ffprobe', '-v', 'error', '-select_streams', 'v', '-show_entries', 'stream=r_frame_rate',
                          '-of', 'csv=p=0', a.video], capture_output=True, text=True).stdout.strip()
    n, d = (fps.split('/') + ['1'])[:2]
    fps = float(n) / float(d)
    raw = subprocess.run(['ffmpeg', '-v', 'error', '-i', a.video, '-vf', f'scale={W}:{H}:flags=area,format=gray',
                          '-f', 'rawvideo', '-'], capture_output=True).stdout
    size = W * H
    frames = [raw[i:i + size] for i in range(0, len(raw) - size + 1, size)]
    runs, cur, start = [], 0, 0
    for i in range(1, len(frames)):
        t = i / fps
        same = a.t_from <= t <= a.t_to and sum(abs(x - y) for x, y in zip(frames[i], frames[i - 1])) / size < a.eps
        if same:
            if cur == 0:
                start = i
            cur += 1
        else:
            if cur > a.max_run:
                runs.append((start / fps, cur))
            cur = 0
    if cur > a.max_run:
        runs.append((start / fps, cur))
    print(f'{a.video}: {len(frames)} 장 {fps:g}fps, 같은 장이 {a.max_run + 1}장 넘게 이어진 곳 {len(runs)}')
    for t, k in runs:
        print(f'  {t:7.2f}s  {k} 장 ({k / fps:.2f}s)')
    sys.exit(1 if runs else 0)


if __name__ == '__main__':
    main()
