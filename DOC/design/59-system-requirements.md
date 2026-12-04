# 59. 스팀 상점 최소 · 권장 사양 (윈도우 · 맥)

작성: 2026-12-03, 기획 · 고침: 2026-12-03 (임씨 "언리얼인데 너무 낮지 않나" → 엔진 고정 비용 검토, 그래픽 · 저장 공간 한 단계 올림, 2.1절)
상태: 임씨 OK (12/3, 올린 사양 GTX 1050 Ti 4 GB · GTX 1060 6 GB · 2 GB). 실측(QA 이슈 #202) 뒤 12/12까지 숫자 확정 → 12/15 스토어 심사 제출 때 입력
관련: DOC/design/46 (상점 페이지, 옛 윈도우 사양 표를 여기로 옮김), DOC/design/58 (맥 출시, D-526), DOC/dev/02 8절 (성능 목표: 최소 30fps · 권장 60fps)

## 1. 결론

- 이 게임은 **가벼운 2D 게임**이지만 **언리얼 5 엔진의 고정 비용**(DX12 디퍼드 렌더러, 셰이더, 엔진 기본 리소스 VRAM 약 2 GB 언저리)은 그대로 진다 (2.1절). 게임 자체는 판 · 카드 · 선이 모두 미리 구운 스프라이트(D-146)고, 루멘 · 나나이트 · 가상 섀도 맵을 다 껐다. 개발 PC 패키지 10배속 부하 시험(판 가득 + 적 3배)에서 **134~160fps, GPU 1.5ms · 게임 스레드 9ms** (D-140 · D-147). 그래서 일반 UE5 3D 게임보다는 낮게, 엔진 고정 비용 때문에 아주 낮게는 적지 않는다 (VRAM 4 GB 최소).
- 다만 **실측이 아직 없는 칸**이 있다: 쉬핑 패키지 크기, 메모리 최고값, 낮은 사양 PC 프레임, 맥 프레임. 그 칸은 아래 표에 **(임시)** 로 표시했고, QA #202 로 잰 뒤 바꾼다.
- 원칙: **확인 안 된 낮은 사양은 적지 않는다.** 사양을 너무 낮게 적었다가 안 돌면 환불 · 나쁜 리뷰가 된다. 모자라면 조금 높게 적는다.
- 맥은 **애플 실리콘 전용** (임씨 12/3 결정 카드, D-526). 맥 출시는 4월 중순으로 미뤘으니 (D-531) 12/15 상점에는 윈도우 사양만 넣고, 맥 칸은 맥 작업(3월) 때 실측해 넣는다.

## 2. 윈도우

| | 최소 | 권장 |
|---|---|---|
| 운영체제 | Windows 10 64비트 | Windows 10 / 11 64비트 |
| 프로세서 | 쿼드 코어 (Intel Core i5-6500 / AMD Ryzen 3 1200) | Intel Core i5-8400 / AMD Ryzen 5 2600 |
| 메모리 | 8 GB RAM | 8 GB RAM 이상 |
| 그래픽 | DirectX 12 지원, VRAM 4 GB (GeForce GTX 1050 Ti / Radeon RX 570) | GeForce GTX 1060 6 GB / Radeon RX 580 |
| DirectX | 버전 12 | 버전 12 |
| 저장 공간 | 2 GB (임시) | 2 GB (임시) |
| 기타 | 마우스 필요. 화면 1280×720 이상 | — |

옛 표(46)에서 바꾼 것과 이유:
- **메모리 4 → 8 GB**: 언리얼 5 쉬핑 게임은 2D 라도 엔진만으로 1.5 ~ 2 GB 를 쓰고, 윈도우 11 자체가 4 GB 를 넘긴다. 4 GB PC 는 스팀 사용자 중 거의 없어 놓치는 손님이 적다. 실측이 3 GB 아래로 나와도 8 GB 를 유지한다 (안전).
- **그래픽은 VRAM 4 GB 급으로** (옛 표 GTX 960 2 GB → GTX 1050 Ti 4 GB, 권장 GTX 1060 6 GB): 게임이 GPU 를 1.5ms 만 쓰더라도 엔진 기본 리소스가 VRAM 2 GB 언저리를 차지해 2 GB 카드는 경계선이다 (2.1절). 처음 한 번 낮췄다가(GTX 950) 임씨 지적으로 다시 봤고, 확인 전에는 여유 있게 적는다.
- **저장 공간 2 GB (임시)**: 콘텐츠는 6 MB 정도지만 패키지 대부분은 엔진 · 셰이더다. 실측이 1 GB 아래로 확실히 나오면 그때 1 GB 로 내린다.
- **내장 그래픽 (Intel UHD 620 등)** 은 아직 적지 않는다. 노트북 내장 그래픽에서 30fps 가 확인되면 최소 칸에 "또는 Intel UHD Graphics 620" 을 더한다 (손님이 늘어난다). 시험할 기계가 없으면 넣지 않는다.

### 2.1 언리얼 엔진 자체 무게 (12/3 검토)

| 무거운 것 | 우리 프로젝트 | 근거 |
|---|---|---|
| 루멘 (실시간 GI · 반사) | **끔** | `DefaultEngine.ini`: `r.DynamicGlobalIlluminationMethod=0`, `r.ReflectionMethod=0`. 루멘은 RTX 2000 급 이상 권장이라 켜져 있으면 사양이 크게 오른다 |
| 나나이트 | **안 씀** (3D 메시 없음) | 판 · 카드 · UI 는 Slate 위 스프라이트 (D-146) |
| 가상 섀도 맵 | **끔** | `r.Shadow.Virtual.Enable=0` |
| 거리장 · AO · 모션 블러 · 자동 노출 | **끔** | `r.GenerateMeshDistanceFields=False`, AO · 모션 블러 · 자동 노출 False |
| 안티에일리어싱 | FXAA (가장 가벼움) | `r.AntiAliasingMethod=1` (TSR 아님) |
| 나이아가라 이펙트 | 씀, 상한 있음 | 초당 90개 예산 · 입자 700 상한 (D-138) |
| **남는 고정 비용** | DX12 SM6 디퍼드 렌더러, 셰이더 · 엔진 기본 텍스처, 블룸 | 엔진 기본 리소스만으로 VRAM 약 2 GB 언저리 (UE5 템플릿 측정 사례, 루멘 켠 상태 2.2 GB) → VRAM 4 GB 를 최소로 |
| 첫 실행 셰이더 컴파일 | 첫 판에서 잠깐 끊길 수 있음 | 낮은 CPU 일수록 길다. 실측 때 첫 실행 끊김도 본다 |

정리: UE5 게임 사양이 높은 이유는 대부분 **루멘 · 나나이트 · 가상 섀도 · TSR** 인데 우리는 넷 다 안 쓴다. 그래서 일반 UE5 3D 게임(최소 GTX 1060 ~ RTX 2060)보다 낮게 적는 게 맞다. 다만 엔진 고정 비용 때문에 "2D 인디" 처럼 아주 낮게(내장 그래픽 · 2 GB 카드)는 확인 전에 적지 않는다.

## 3. macOS

| | 최소 | 권장 |
|---|---|---|
| 운영체제 | macOS 14 Sonoma (임시, 패키지의 실제 최소값으로) | macOS 15 이상 |
| 프로세서 | Apple M1 | Apple M1 이상 |
| 메모리 | 8 GB 통합 메모리 | 8 GB 이상 |
| 그래픽 | Apple M1 (Metal) | — |
| 저장 공간 | 2 GB (임시) | 2 GB (임시) |
| 기타 | Apple 실리콘 맥 전용 (인텔 맥 지원 안 함). 마우스 또는 트랙패드 | — |

- 최소 macOS 는 엔진이 .app 의 `LSMinimumSystemVersion` 에 적는 값보다 낮게 적으면 안 된다. 첫 맥 쉬핑 패키지(이슈 #199)에서 확인해 바꾼다. 스팀 클라이언트는 macOS 12 이상.
- 시험할 수 있는 맥이 M5 맥북 하나라, M1 (가장 느린 애플 실리콘) 프레임은 M5 측정 값에서 추정한다. M5 에서 GPU · 게임 스레드에 4배 이상 여유가 있으면 M1 최소로 적는다. 여유가 그보다 적으면 "M1 이상, 8 GB" 를 "M1 Pro / M2 이상" 으로 올린다.

## 4. 영어 칸 (상점에 그대로)

**Windows** — Minimum: OS Windows 10 64-bit · Processor Quad-core (Intel Core i5-6500 / AMD Ryzen 3 1200) · Memory 8 GB RAM · Graphics DirectX 12 capable, 4 GB VRAM (GeForce GTX 1050 Ti / Radeon RX 570) · DirectX Version 12 · Storage 2 GB available space · Additional Notes: Mouse required. 1280×720 or higher.
Recommended: OS Windows 10/11 64-bit · Processor Intel Core i5-8400 / AMD Ryzen 5 2600 · Memory 8 GB RAM · Graphics GeForce GTX 1060 6 GB / Radeon RX 580 · DirectX Version 12 · Storage 2 GB available space.

**macOS** — Minimum: OS macOS 14 Sonoma · Processor Apple M1 · Memory 8 GB unified memory · Graphics Apple M1 (Metal) · Storage 2 GB available space · Additional Notes: Requires a Mac with Apple silicon. Intel Macs are not supported.
Recommended: OS macOS 15 or later · Processor Apple M1 or later · Memory 8 GB · Storage 2 GB available space.

일본어 · 중국어 칸은 스팀이 OS / 프로세서 같은 칸 이름을 언어별로 바꿔 보여 주므로 숫자 · 모델명만 같은 걸 넣는다.

## 5. 측정 방법 (QA #202, 12/12까지)

| 잴 것 | 방법 | 확정에 쓰는 곳 |
|---|---|---|
| 패키지 크기 | 윈도우 쉬핑 폴더 전체 크기 (`tools\build\build_all.bat`), 맥 `ProjectB.app` 크기 (`du -sh`). 스팀은 압축해 받지만 설치 뒤 크기를 적는다 | 저장 공간 (크기 + 300 MB 를 올려 GB 단위) |
| VRAM 사용량 | 같은 장면에서 작업 관리자 → 성능 → GPU 의 "전용 GPU 메모리" 최고값 (맥은 해당 없음, 통합 메모리) | 그래픽 VRAM 칸 (최고값 + 1 GB 이상) |
| 첫 실행 끊김 | 셰이더 캐시를 지운 첫 실행에서 첫 판 시작 · 첫 보스까지 1초 최저 프레임 | 기타 칸 문구 ("첫 실행 때 잠깐 끊길 수 있음") 여부 |
| 메모리 최고값 | 100 모드 후반(웨이브 80 이후) · 무한 30웨이브 이후를 10분 돌리며 작업 관리자(커밋 크기) / 활동 모니터(메모리) 최고값 | 메모리 칸 (최고값의 2배 이상이 되게) |
| 1배속 후반 프레임 | 쉬핑 빌드로 100 모드 후반, 판 가득, F3 표시의 FPS · 1초 최저 기록 (F3 이 쉬핑에서 꺼져 있으면 Development 패키지로) | 최소 사양: 1초 최저 30fps 이상 |
| 최고 배속 부하 | Development 패키지 `-pdstress` (45초, 로그 `PDPERF` 에 게임 · 렌더 · GPU ms) | 권장 사양: 60fps 이상 |
| 측정 PC 사양 | 측정한 PC 마다 CPU · GPU · 메모리 · OS · 해상도 를 결과 표에 같이 적는다 (지금 D-140 · D-147 숫자는 어떤 PC 였는지 안 적혀 있다) | 사양 칸의 모델명 근거 |

측정 기계: MainPC, MY-SUB, 맥북 M5. 셋 다 최소 사양보다 훨씬 좋으므로, 낮은 사양은 **여유 배수** 로 판단한다 — 예: 측정 PC 의 GPU 가 GTX 1050 Ti 보다 약 5배 빠르고 GPU 시간이 2ms 면 GTX 1050 Ti 에서 약 10ms (100fps) 로 본다. 게임 스레드도 같은 식으로 CPU 싱글 코어 점수 비율로. 여유가 2배보다 작으면 사양을 한 단계 올린다.
낮은 사양 PC(내장 그래픽 노트북 등)를 구할 수 있으면 직접 재는 게 가장 좋다.

## 6. 일정

| 날짜 | 할 일 | 누가 |
|---|---|---|
| ~12/12 | QA #202 측정 (윈도우는 MainPC 가 켜져 있을 때, 맥은 맥북) → 이 문서 표의 (임시) 칸 확정 | QA · 개발 |
| 12/15 | ★ 스토어 심사 제출 때 윈도우 · 맥 사양 입력 (맥은 공증이 됐을 때만, DOC/design/58 6절) | 임씨 |
| 1/28 전 | 정식판 쉬핑 빌드로 크기 · 프레임 한 번 더 확인, 바뀌었으면 상점 고침 | QA |

## 7. 출처 (2026-12-03)

- UE 하드웨어 · 소프트웨어 사양 (루멘 · 나나이트 · VSM 요구, DX12 권장): https://dev.epicgames.com/documentation/unreal-engine/hardware-and-software-specifications-for-unreal-engine
- UE5 최소 GPU 고르기 (템플릿 VRAM 2.1 ~ 2.2 GB, GTX 960 2 GB 는 기본 리소스 바닥, 개발자 시험 메모): https://forums.unrealengine.com/t/what-are-the-implications-of-picking-gtx-960-or-gtx-1060-as-min-spec-for-gpu-on-pc/1954428
- UE 맥 개발 요구 사항 (M1 이상): https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine
