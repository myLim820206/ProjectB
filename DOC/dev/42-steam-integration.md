# 42. 스팀 API 연결

최종 수정: 2026-12-04 · 관련: **D-530 (SDK 직접 연결, #217)**, D-527 (실행 파일 BarAlice), D-331 (PDSteam 빈 연결부), D-502 (스팀 등록표), D-504 (게임 안 도전 과제 판), 기획서 [03](../design/03-steam-release.md) · [23](../design/23-achievements.md)

코드는 붙였다 (12/4, D-530). App ID 가 아직 없어서 쉬핑은 스팀 없이 켜지고, 개발 빌드는 밸브 시험 앱 480 으로 붙는다. 진짜 App ID 가 나오면 숫자 한 줄만 바꾼다.

## 1. 지금 상태 (12/4)

| 항목 | 상태 |
|---|---|
| `Source/ProjectB/PDSteam.h/.cpp` | 채움 (D-530): 초기화 · 종료 · 콜백 · 도전 과제 · 스팀 언어 · 스토어 오버레이 |
| 부르는 곳 | 게임 모듈(`ProjectB.cpp`) 시작 · 끝, `SPDBoardWidget::CheckAchievements` (저장할 때마다 `UnlockAchievement` · `SyncAchievements`), `LoadUserData` (첫 언어) |
| 도전 과제 판정 · 저장 | 끝났다. `PD::AchMet` 27종, `Progress.txt` 의 `Ach=` 비트, 스팀 이름 `PD::AchApiName` (시험이 겹침을 본다) |
| 게임 안 보기 | 도감 '도전 과제' 판 + 알림 아이콘 (D-504) — 스팀 없이도 다 보인다 |
| `ProjectB.Build.cs` | Win64 · Mac 에 엔진 Steamworks (SDK 1.64), `PD_STEAM=1` |
| `ProjectB.uproject` · `DefaultEngine.ini` | 바꾸지 않음 (OnlineSubsystemSteam 안 씀) |
| App ID | `PDSteam::AppId = 0` (아직 없음). 개발 빌드는 480 |
| `steam_appid.txt` | 저장소 · 배포 패키지에 없음. 패키징 스크립트가 배포 폴더에서 지운다 |
| 실행 파일 | `BarAlice.exe` (실행기) → `ProjectB/Binaries/Win64/BarAlice-Win64-Shipping.exe`, 맥 `BarAlice.app` (D-527) |
| 저장 위치 | `ProjectSavedDir()/SaveGames/` 에 `Progress.txt` · `Run.txt`(중단 저장) · `Ranking.txt` (폴더 이름은 프로젝트 이름 `ProjectB` 그대로). 설정은 `GameUserSettings.ini` (Saved/Config) |
| 확인 | 가짜 헤더 문법 검사만 (`Tests/syntax.sh` 가 PD_STEAM=1 Win · Mac 도 본다). **언리얼 빌드 · 480 실행 확인은 아직** |

## 2. 방식: 엔진에 든 Steamworks SDK 직접 (D-530)

`OnlineSubsystemSteam` 대신 엔진 Steamworks 모듈을 직접 붙였다. 쓰는 것이 도전 과제 · 오버레이 · 클라우드(Auto-Cloud, 코드 없음)뿐이라 이쪽이 단순하다. 다시 켜기는 넣고(Shipping 만), DRM 래핑은 안 하고, 첫 언어는 스팀 언어로 (임씨 12/4).

## 3. 구현 (#217)

| 곳 | 내용 |
|---|---|
| `ProjectB.Build.cs` | Win64 · Mac 이고 데모가 아니면 `AddEngineThirdPartyPrivateStaticDependencies(Target, "Steamworks")` + `PD_STEAM=1`. 엔진 Steamworks 모듈이 `steam_api64.dll` · `libsteam_api.dylib` 를 RuntimeDependencies 로 패키지에 싣는다 (`Engine/Binaries/ThirdParty/Steamworks/Steamv164/`) |
| `PDSteam.h` | `AppId = 0` (진짜 ID 받으면 여기만), `DevAppId` = AppId 또는 480 |
| `ProjectB.cpp` | 게임 모듈 시작 `PDSteam::Init()`, 끝 `PDSteam::Shutdown()` |
| `PDSteam::Init` | 에디터 · 커맨드렛이면 안 켬 → 스팀 라이브러리를 직접 올림(지연 로드라, exe 옆 → 엔진 ThirdParty 폴더) → App ID 정하기(아래) → `SteamAPI_Init`. 실패하면 스팀 없이 진행 |
| 콜백 | 코어 티커 0.1초마다 `SteamAPI_RunCallbacks`, `UserStatsReceived_t` 를 받으면 통계 준비 |
| 도전 과제 | `UnlockAchievement` · `SyncAchievements` 는 비트만 모은다. 통계를 받은 뒤 아직 확인 안 한 비트만 `GetAchievement` → 안 켜졌으면 `SetAchievement`, `StoreStats` 는 다음 틱에 한 번. 처음 받을 때 전부 다시 확인 → 스팀 없이 이룬 것도 켜진다 |
| 첫 언어 | `LoadUserData`: 고른 언어가 없으면 `PDSteam::GameLang()` (스팀 언어 `koreana` · `english` · `japanese` · `schinese` · `tchinese`), 없으면 시스템 언어 |
| 스토어 열기 | 스팀 오버레이가 있으면 `ActivateGameOverlayToStore`, 없으면 브라우저 |
| 패키징 스크립트 | 배포 폴더에서 `steam_appid.txt` 를 지운다 (Win · Mac) |

### App ID 정하는 순서
1. 스팀이 켰으면 (환경 변수 `SteamAppId` 있음) 그대로.
2. `steam_appid.txt` 가 실제 exe 폴더 또는 패키지 맨 위(`BarAlice.exe` 옆)에 있으면 그 번호. 다시 켜기를 건너뛴다.
3. **Shipping**: `AppId` 가 0 이 아니면 `SteamAPI_RestartAppIfNecessary(AppId)` (스팀 밖에서 켰으면 스팀으로 다시 켜고 이 프로세스는 끝). 0 이면 아무것도 안 함 → `SteamAPI_Init` 이 실패하고 스팀 없이 켜진다 (**지금 쉬핑이 이 상태**).
4. **개발 빌드**: `DevAppId` (지금 480).

### 시험하는 법
- **개발 빌드** (`BarAlice Win64 Development` 등): 스팀 클라이언트를 켜 두고 실행하면 480 으로 붙는다. 로그 `LogPDSteam: 스팀 연결: App 480, 언어 koreana`, 오버레이 Shift+Tab. 스팀을 끄고 켜면 `스팀 초기화 실패 ... 스팀 없이 진행`.
- **쉬핑 패키지**: 그냥 켜면 지금처럼 스팀 없이. 스팀까지 보려면 패키징 뒤 `Build\Shipping\Windows\` (`BarAlice.exe` 옆)에 `steam_appid.txt` (내용 `480`)를 둔다. 맥은 `.app` 안에 넣으면 서명이 깨지니, 터미널에서 `SteamAppId=480 open Build/Shipping/Mac/BarAlice.app` 처럼 환경 변수로. 다시 패키징하면 스크립트가 파일을 지운다.
- 480 으로는 **초기화 · 오버레이 · 스팀 없을 때 안전 동작**까지만 본다. 480 에는 Spacewar 업적만 있어서 우리 `ACH_CLEAR_30` 같은 이름은 `GetAchievement` 가 false (로그 Verbose 한 줄, 아무 일 없음). **우리 업적이 켜지는지는 우리 App ID 에 27개를 등록 · 게시한 뒤에만.**
- 맥 공증: `libsteam_api.dylib` 도 앱 안에서 같이 서명돼야 한다 (맥 출시 작업 D-526 쪽 확인 항목).

### 스팀이 안 켜져 있을 때
- `SteamAPI_Init` 실패 → 모든 함수가 아무것도 안 함. 게임은 `Progress.txt` 로 그대로 진행 · 표시 (도감 판, 알림).
- 다음에 스팀으로 켜면 그동안 이룬 것을 한꺼번에 보낸다 (오프라인 달성 복구).
- 같은 PC 다른 스팀 계정: 클라우드(Auto-Cloud)가 계정별로 파일을 바꿔 주니 그대로 둔다.

## 4. 임씨가 준비할 것 (스팀웍스)

1. **Steamworks 파트너 가입 · 앱 등록비($100) → App ID 받기.** 받으면 `Source/ProjectB/PDSteam.h` 의 `PDSteam::AppId = 0` 을 그 번호로 바꾸는 한 줄이면 된다 (그때부터 쉬핑에 다시 켜기가 켜진다).
2. **도전 과제 27개 등록** (앱 관리 → 통계 및 도전 과제): 기획서 23 의 등록표 그대로
   - API 이름: `ACH_CLEAR_30` … `ACH_MUTANT_BOSS` (코드와 한 글자도 다르면 안 켜진다)
   - 이름 · 설명: 기본 영어 + koreana · japanese · schinese · tchinese (등록표의 이름 표 · 설명 표)
   - 숨김: 22 `ACH_SECRET_CHANNEL` 하나
   - 아이콘: `DOC/assets/achievements/ach_XX.png`(달성) · `ach_XX_off.png`(미달성), 256 × 256 PNG
   - 진행률 통계(stat)는 안 만든다 (게임이 셈)
   - 다 넣은 뒤 **변경 사항 게시(Publish)** 해야 실제로 켜진다
3. **Steam 클라우드 → Auto-Cloud**: 바이트 한도 1 MB · 파일 10개 정도로 충분. 실행 파일 이름은 BarAlice 로 바뀌었지만(D-527) **저장 폴더는 프로젝트 이름(ProjectB.uproject)을 따라서 그대로 `ProjectB`** 다 (`Source/BarAlice.Target.cs` 주석). 경로(실제 패키지에서 한 번 확인한 뒤 확정):
   - Windows: 루트 `WinAppDataLocal`, 하위 `ProjectB/Saved/SaveGames`, 패턴 `*.txt` (`%LOCALAPPDATA%\ProjectB\Saved\SaveGames\` 의 `Progress.txt` · `Run.txt` · `Ranking.txt`)
   - macOS: 루트 재정의 `MacAppSupport` → `Epic/ProjectB/Saved/SaveGames`, 패턴 `*.txt` (`~/Library/Application Support/Epic/ProjectB/Saved/SaveGames/`)
   - 설정 파일(`GameUserSettings.ini`, 언어 · 소리)은 PC 마다 다를 수 있어 클라우드에 안 올린다
4. **디포 · 빌드 올리기**: Windows · macOS 디포 둘. 실행 옵션: Windows `BarAlice.exe` (패키지 맨 위 실행기), macOS `BarAlice.app` (D-527, 애플 실리콘 전용 D-526). SteamPipe(ContentBuilder)로 `Build/Shipping/Windows/` · `Build/Shipping/Mac/` 을 올리고, 테스트용 베타 브랜치. 디포 제외 목록에 `steam_appid.txt` · `Manifest_*.txt` 를 넣으면 이중 안전 (패키징 스크립트가 이미 지운다).
5. **개발 PC 시험 계정**: 앱을 가진(개발자 키) 스팀 계정으로 로그인한 스팀 클라이언트.
6. 계정 정보 · 키는 저장소에 넣지 않는다 (03 2절).

## 5. 붙인 뒤 확인 목록 (진짜 App ID 뒤)
- 스팀으로 켜서 오버레이(Shift+Tab) 뜸
- 업적 하나 켜기 (예: 첫 조커) → 스팀 알림 + 게임 알림 둘 다
- 스팀 끄고 업적 이룸 → 스팀으로 다시 켜면 켜짐 (Sync)
- 스팀 없이 exe 직접 실행 → 다시 켜기 넣었으면 스팀이 켜짐, 안 넣었으면 그냥 진행
- 클라우드: PC A 에서 진행 → PC B 에서 이어짐
- Windows · macOS 둘 다
