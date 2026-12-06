# D-539. 성능 시험 빌드 BarAlicePerf (쉬핑 + F3 · F4)

- 날짜: 2026-12-06
- 상태: 확정

## 결정
- 성능 시험용 실행 파일을 출시판과 따로 만든다: 게임 타깃 `BarAlicePerf` (Source/BarAlicePerf.Target.cs), 쉬핑 구성 그대로.
- 이 타깃만 `PD_PERFTEST=1` (ProjectB.Build.cs). 그러면 쉬핑에서 빠져 있던 F4 부하 치트(D-134)가 들어간다. F3 프레임 표시(D-133)는 원래 출시판에도 있다.
- 패키지: MainPC `tools\build\build_all.bat perf` → `Build\PerfTest\Windows\BarAlicePerf.exe`. 출시용 `Build\Shipping` 은 건드리지 않는다. 스팀에 올리지 않는다.

## 이유
- 임씨 12/6: "성능테스트용으로 F4, F3 들어간 빌드". 개발 빌드는 쉬핑보다 느려 성능 숫자가 맞지 않는다.
- Test 구성은 런처판 엔진에 엔진 Test 라이브러리가 없어 쓸 수 없다. 같은 타깃에 환경 변수로 정의를 넣으면 UBT 중간 파일이 섞여 출시판에 치트가 들어갈 위험이 있다. 타깃을 따로 두면 중간 파일도 따로다 (데모 D-507 과 같은 방식).

## 대안
- 출시판에도 F4 를 넣는다: 유저가 판을 망가뜨릴 수 있어 하지 않는다.
