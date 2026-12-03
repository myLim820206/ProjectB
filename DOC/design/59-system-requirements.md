# 59. 스팀 상점 최소 · 권장 사양 (윈도우 · 맥)

작성: 2026-12-03, 기획
상태: 안. 실측(QA 이슈 #202) 뒤 12/12까지 숫자 확정 → 12/15 스토어 심사 제출 때 입력
관련: DOC/design/46 (상점 페이지, 옛 윈도우 사양 표를 여기로 옮김), DOC/design/58 (맥 출시, D-526), DOC/dev/02 8절 (성능 목표: 최소 30fps · 권장 60fps)

## 1. 결론

- 이 게임은 **가벼운 2D 게임**이다. 판 · 카드 · 선은 모두 미리 구운 스프라이트(D-146)고, 3D 조명 · 그림자 · 루멘을 안 쓴다. 개발 PC 패키지 10배속 부하 시험(판 가득 + 적 3배)에서 **134~160fps, GPU 1.5ms · 게임 스레드 9ms** (D-140 · D-147). 그래서 사양은 낮게 적어도 된다.
- 다만 **실측이 아직 없는 칸**이 있다: 쉬핑 패키지 크기, 메모리 최고값, 낮은 사양 PC 프레임, 맥 프레임. 그 칸은 아래 표에 **(임시)** 로 표시했고, QA #202 로 잰 뒤 바꾼다.
- 원칙: **확인 안 된 낮은 사양은 적지 않는다.** 사양을 너무 낮게 적었다가 안 돌면 환불 · 나쁜 리뷰가 된다. 모자라면 조금 높게 적는다.
- 맥은 **애플 실리콘 전용** (임씨 12/3 결정 카드, D-526).

## 2. 윈도우

| | 최소 | 권장 |
|---|---|---|
| 운영체제 | Windows 10 64비트 | Windows 10 / 11 64비트 |
| 프로세서 | 쿼드 코어 (Intel Core i5-4460 / AMD Ryzen 3 1200) | Intel Core i5-8400 / AMD Ryzen 5 2600 |
| 메모리 | 8 GB RAM | 8 GB RAM |
| 그래픽 | DirectX 12 지원 그래픽, VRAM 2 GB (GeForce GTX 950 / Radeon RX 460) | GeForce GTX 1050 Ti / Radeon RX 570 |
| DirectX | 버전 12 | 버전 12 |
| 저장 공간 | 1 GB (임시) | 1 GB (임시) |
| 기타 | 마우스 필요. 화면 1280×720 이상 | — |

옛 표(46)에서 바꾼 것과 이유:
- **메모리 4 → 8 GB**: 언리얼 5 쉬핑 게임은 2D 라도 엔진만으로 1.5 ~ 2 GB 를 쓰고, 윈도우 11 자체가 4 GB 를 넘긴다. 4 GB PC 는 스팀 사용자 중 거의 없어 놓치는 손님이 적다. 실측이 3 GB 아래로 나와도 8 GB 를 유지한다 (안전).
- **그래픽 한 단계 낮춤** (GTX 960 → 950, 권장 1060 → 1050 Ti): GPU 1.5ms 라 그래픽은 거의 안 쓴다. DX12 (SM6) 가 되는 가장 흔한 옛 카드를 적는다. 바닥은 "DX12 가 되는가" 다.
- **저장 공간 2 → 1 GB (임시)**: 콘텐츠가 6 MB 정도라 패키지 대부분은 엔진 · 셰이더다. 쉬핑 패키지 실제 크기 + 여유(세이브 · 로그 · 셰이더 캐시)로 확정한다. 1 GB 를 넘으면 2 GB.
- **내장 그래픽 (Intel UHD 620 등)** 은 아직 적지 않는다. 노트북 내장 그래픽에서 30fps 가 확인되면 최소 칸에 "또는 Intel UHD Graphics 620" 을 더한다 (손님이 늘어난다). 시험할 기계가 없으면 넣지 않는다.

## 3. macOS

| | 최소 | 권장 |
|---|---|---|
| 운영체제 | macOS 14 Sonoma (임시, 패키지의 실제 최소값으로) | macOS 15 이상 |
| 프로세서 | Apple M1 | Apple M1 이상 |
| 메모리 | 8 GB 통합 메모리 | 8 GB 이상 |
| 그래픽 | Apple M1 (Metal) | — |
| 저장 공간 | 1 GB (임시) | 1 GB (임시) |
| 기타 | Apple 실리콘 맥 전용 (인텔 맥 지원 안 함). 마우스 또는 트랙패드 | — |

- 최소 macOS 는 엔진이 .app 의 `LSMinimumSystemVersion` 에 적는 값보다 낮게 적으면 안 된다. 첫 맥 쉬핑 패키지(이슈 #199)에서 확인해 바꾼다. 스팀 클라이언트는 macOS 12 이상.
- 시험할 수 있는 맥이 M5 맥북 하나라, M1 (가장 느린 애플 실리콘) 프레임은 M5 측정 값에서 추정한다. M5 에서 GPU · 게임 스레드에 4배 이상 여유가 있으면 M1 최소로 적는다. 여유가 그보다 적으면 "M1 이상, 8 GB" 를 "M1 Pro / M2 이상" 으로 올린다.

## 4. 영어 칸 (상점에 그대로)

**Windows** — Minimum: OS Windows 10 64-bit · Processor Quad-core (Intel Core i5-4460 / AMD Ryzen 3 1200) · Memory 8 GB RAM · Graphics DirectX 12 capable, 2 GB VRAM (GeForce GTX 950 / Radeon RX 460) · DirectX Version 12 · Storage 1 GB available space · Additional Notes: Mouse required. 1280×720 or higher.
Recommended: OS Windows 10/11 64-bit · Processor Intel Core i5-8400 / AMD Ryzen 5 2600 · Memory 8 GB RAM · Graphics GeForce GTX 1050 Ti / Radeon RX 570 · DirectX Version 12 · Storage 1 GB available space.

**macOS** — Minimum: OS macOS 14 Sonoma · Processor Apple M1 · Memory 8 GB unified memory · Graphics Apple M1 (Metal) · Storage 1 GB available space · Additional Notes: Requires a Mac with Apple silicon. Intel Macs are not supported.
Recommended: OS macOS 15 or later · Processor Apple M1 or later · Memory 8 GB · Storage 1 GB available space.

일본어 · 중국어 칸은 스팀이 OS / 프로세서 같은 칸 이름을 언어별로 바꿔 보여 주므로 숫자 · 모델명만 같은 걸 넣는다.

## 5. 측정 방법 (QA #202, 12/12까지)

| 잴 것 | 방법 | 확정에 쓰는 곳 |
|---|---|---|
| 패키지 크기 | 윈도우 쉬핑 폴더 전체 크기 (`package_win_shipping.bat`), 맥 `ProjectB.app` 크기 (`du -sh`). 스팀은 압축해 받지만 설치 뒤 크기를 적는다 | 저장 공간 (크기 + 300 MB 를 올려 GB 단위) |
| 메모리 최고값 | 100 모드 후반(웨이브 80 이후) · 무한 30웨이브 이후를 10분 돌리며 작업 관리자(커밋 크기) / 활동 모니터(메모리) 최고값 | 메모리 칸 (최고값의 2배 이상이 되게) |
| 1배속 후반 프레임 | 쉬핑 빌드로 100 모드 후반, 판 가득, F3 표시의 FPS · 1초 최저 기록 (F3 이 쉬핑에서 꺼져 있으면 Development 패키지로) | 최소 사양: 1초 최저 30fps 이상 |
| 최고 배속 부하 | Development 패키지 `-pdstress` (45초, 로그 `PDPERF` 에 게임 · 렌더 · GPU ms) | 권장 사양: 60fps 이상 |
| 측정 PC 사양 | 측정한 PC 마다 CPU · GPU · 메모리 · OS · 해상도 를 결과 표에 같이 적는다 (지금 D-140 · D-147 숫자는 어떤 PC 였는지 안 적혀 있다) | 사양 칸의 모델명 근거 |

측정 기계: MainPC, MY-SUB, 맥북 M5. 셋 다 최소 사양보다 훨씬 좋으므로, 낮은 사양은 **여유 배수** 로 판단한다 — 예: 측정 PC 의 GPU 가 GTX 950 보다 약 5배 빠르고 GPU 시간이 2ms 면 GTX 950 에서 약 10ms (100fps) 로 본다. 게임 스레드도 같은 식으로 CPU 싱글 코어 점수 비율로. 여유가 2배보다 작으면 사양을 한 단계 올린다.
낮은 사양 PC(내장 그래픽 노트북 등)를 구할 수 있으면 직접 재는 게 가장 좋다.

## 6. 일정

| 날짜 | 할 일 | 누가 |
|---|---|---|
| ~12/12 | QA #202 측정 (윈도우는 MainPC 가 켜져 있을 때, 맥은 맥북) → 이 문서 표의 (임시) 칸 확정 | QA · 개발 |
| 12/15 | ★ 스토어 심사 제출 때 윈도우 · 맥 사양 입력 (맥은 공증이 됐을 때만, DOC/design/58 6절) | 임씨 |
| 1/28 전 | 정식판 쉬핑 빌드로 크기 · 프레임 한 번 더 확인, 바뀌었으면 상점 고침 | QA |
