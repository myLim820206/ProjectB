# D-530. 스팀은 엔진에 든 Steamworks SDK 를 직접 부른다

- 날짜: 2026-12-04
- 상태: 확정 (임씨 12/4 "응 그렇게 진행하자", 분석 [DOC/dev/42](../dev/42-steam-integration.md))
- 대체: 기술 계획 [02 6절](../dev/02-technical-plan.md)의 `OnlineSubsystemSteam` 방식, D-331 (PDSteam 빈 연결부)의 연결 방법

## 결정
- **방식**: `OnlineSubsystemSteam` 플러그인을 쓰지 않고, 엔진에 든 Steamworks SDK(UE 5.8 = 1.64)를 `ProjectB.Build.cs` 의 `AddEngineThirdPartyPrivateStaticDependencies(Target, "Steamworks")` 로 직접 붙인다. Win64 · Mac 게임 빌드만 (`PD_STEAM=1`), 데모 타깃은 뺀다.
- **App ID**: `PDSteam.h` 의 `PDSteam::AppId` 한 곳. 지금은 0 (아직 없음). 개발 빌드(Development · DebugGame)는 `AppId` 가 0 이면 480(Spacewar)으로 초기화한다.
- **시작 · 끝**: 게임 모듈 시작(`ProjectB.cpp`)에서 `SteamAPI_Init`, 끝에서 `SteamAPI_Shutdown`, 0.1초마다 `SteamAPI_RunCallbacks` (코어 티커). 에디터 · 커맨드렛(쿠킹)에서는 켜지 않는다.
- **도전 과제**: 통계를 받은 뒤, 게임이 이룬 비트 중 아직 확인 안 한 것만 `GetAchievement` → 안 켜졌으면 `SetAchievement`, `StoreStats` 는 묶어서 한 번. 스팀 없이 이룬 것도 다음에 스팀으로 켜면 한꺼번에 켜진다.
- **스팀으로 다시 켜기**: Shipping 에서만 `SteamAPI_RestartAppIfNecessary(AppId)`. 진짜 App ID 가 생긴 뒤에만 동작하고, `steam_appid.txt` 가 있으면 건너뛴다 (시험용). 그 전까지 쉬핑은 지금처럼 스팀 없이 켜진다.
- **DRM 래핑**: 안 한다.
- **첫 실행 언어**: 사용자가 고른 언어(`GameUserSettings.ini` 의 `Lang`)가 없으면 스팀 언어(`koreana` · `english` · `japanese` · `schinese` · `tchinese`), 스팀이 없거나 그 밖의 언어면 시스템 언어 (D-159).
- **steam_appid.txt**: 저장소 · 배포 패키지에 넣지 않는다. 패키징 스크립트가 배포 폴더에서 지운다. 개발 빌드는 파일 없이도 환경 변수로 App ID 를 넘긴다.

## 이유
- 쓰는 것이 도전 과제 · 오버레이 · 클라우드(Auto-Cloud, 코드 없음)뿐이라 SDK 직접이 가장 짧다. 우리 함수(`UnlockAchievement(이름)`)와 SDK 호출 모양이 그대로 맞는다.
- OnlineSubsystem 은 비동기 질의 · 대리자 껍데기와 ini 설정, 안 쓰는 세션 · 친구 기능이 따라온다.
- 다시 켜기는 스팀 판만 파는 게임의 표준이고, 래핑 DRM 은 언리얼 exe 와 가끔 문제가 있어 다시 켜기로 충분하다.

## 대안
- B. OnlineSubsystemSteam: 고르지 않음 (위 이유).
- 다시 켜기를 개발 빌드에도: 시험이 불편해서 고르지 않음.
- 첫 언어를 시스템 언어만: 스팀 사용자는 스팀 언어를 직접 고르므로 그쪽이 더 정확해서 고르지 않음.
