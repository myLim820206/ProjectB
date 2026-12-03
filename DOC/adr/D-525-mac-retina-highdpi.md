# D-525. 맥은 레티나 해상도 그대로 그린다 (HighDPI), 첫 실행 언어는 OS 언어

- 날짜: 2026-12-03
- 상태: 확정 (임씨: 맥 테스트에서 나온 문제 수정 요청, 2026-12-03)
- 이슈: #193 · #194 · #195 · #196 · #197

## 결정
- 맥에서 HighDPI 를 켠다: `Config/Mac/MacEngine.ini` 의 `bAllowHighDPIInGameMode=True` + `Build/Mac/Resources/Info.Template.plist` 의 `NSHighResolutionCapable=true` (이 plist 는 이제 저장소에 둔다). 윈도우 설정은 그대로.
- 창 모드 크기 1280x720 은 화면 점 기준: 창 배율(DPI)을 곱해 해상도로 넘긴다.
- 노치 맥북 전체 화면: 엔진은 창을 화면 높이로 알지만 실제 창은 노치 아래라 아래가 잘린다. 화면 밖으로 나간 높이(`HiddenBottom`)를 빼고 판을 가운데 둔다. 3D 월드 기준 크기(ViewSize)는 그대로.
- 첫 실행 언어는 `GetDefaultLanguage()` (OS 언어). `GetCurrentLanguage()` 는 언리얼 현지화 데이터가 없으면 en 이 된다.
- 맥 트랙패드 스크롤(제스처)은 직접 받는다: 쪽 넘기기는 30점 모아 한 쪽 + 0.35초 쉼, 트리 확대는 10점 = 휠 한 칸.
- 한꺼번에 샌 목숨 글자는 하나로 합치고 배속 표시 아래(FY+95)에서 띄운다.

## 이유
- 맥은 거의 다 레티나라 1배로 그리면 모두 흐릿하다. M5 에서 2560x1440 · 부하 시험 120fps 그대로.
- 한국어 맥에서 첫 화면이 영어였다 (윈도우 패키지도 같은 코드).

## 대안
- HighDPI 끄고 해상도 비율(r.ScreenPercentage)만 올리기: UI 는 여전히 흐림.
- 윈도우도 함께 HighDPI: 150% 모니터 창 크기 · 동작을 따로 확인해야 해서 이번엔 맥만.
