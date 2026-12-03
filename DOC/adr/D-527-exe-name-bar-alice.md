# D-527. 출시 실행 파일 이름은 BarAlice (BarAlice.exe · BarAlice.app)

- 날짜: 2026-12-03
- 상태: 확정 (임씨 12/3 "왜 아직도 쉬핑버전 실행파일 이름이 프로젝트B야?")

## 결정
- 쉬핑 패키지는 새 게임 타깃 `Source/BarAlice.Target.cs` 로 만든다. 결과: Windows `BarAlice.exe` (안쪽 `ProjectB/Binaries/Win64/BarAlice-Win64-Shipping.exe`), 맥 `BarAlice.app`. 게임 모듈과 설정은 `ProjectB` 타깃과 같다.
- 패키징 스크립트 세 개(`tools/package/package_win_shipping.bat`, `tools/package_shipping.bat`, `tools/package/package_mac_shipping.sh`)는 `-target=BarAlice` 를 넘긴다. 게임 타깃은 `BarAlice` 하나로 정리했다 (예전 `ProjectB.Target.cs` 삭제, 개발 빌드도 `Build.bat BarAlice Win64 Development`). 에디터 타깃 `ProjectBEditor` 는 그대로다.
- `DefaultGame.ini` 의 `ProjectName` 을 `Bar Alice` 로 바꿔 실행 파일 속성의 제품 이름도 게임 이름이 되게 한다.
- 프로젝트 파일 이름(`ProjectB.uproject`)은 바꾸지 않는다. 저장 위치(`%LOCALAPPDATA%\ProjectB\Saved`, 맥 `~/Library/Application Support/Epic/ProjectB`)와 스팀 Auto-Cloud 경로는 프로젝트 이름을 따르므로 그대로다. 이미 저장된 이어하기 · 진행도 그대로 이어진다.
- 스팀 실행 옵션의 실행 파일은 `BarAlice.exe` / `BarAlice.app` 으로 넣는다.

## 아이콘
실행 파일 아이콘은 D-501 아이콘이 이미 들어가 있었다 (11/28 부터, `Build/Windows/Application.ico`). 언리얼 아이콘으로 보인 것은 같은 경로의 `ProjectB.exe` 를 탐색기가 예전 아이콘으로 기억한 것으로 보인다 (윈도우 아이콘 캐시). 이름이 바뀌어 새로 읽는다.

## 이유
실행 파일 이름은 스팀 설치 폴더 · 작업 관리자 · 방화벽 창에 그대로 보인다. 언리얼은 코드 프로젝트의 실행 파일 이름을 타깃 이름에서 정하므로, 타깃 이름을 게임 이름으로 하는 것이 가장 작은 변경이다.

## 대안
- 프로젝트 전체 이름 바꾸기 (`ProjectB.uproject` → `BarAlice.uproject`, 모듈 이름 포함): 저장 위치가 바뀌어 이어하기가 끊기고, 바꿀 곳이 너무 많다. 고르지 않음.
- 패키징 뒤 exe 이름만 바꾸기: 안쪽 실행 파일 이름 · 크래시 리포트가 엇갈린다. 고르지 않음.
