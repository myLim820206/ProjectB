# 42. 스팀 API 연결 분석 (App ID 전)

최종 수정: 2026-11-29 · 관련: D-331 (PDSteam 빈 연결부), D-502 (스팀 등록표), D-504 (게임 안 도전 과제 판), 기획서 [03](../design/03-steam-release.md) · [23](../design/23-achievements.md)

App ID 가 없어서 이번엔 코드를 바꾸지 않고 지금 상태와 붙일 때 할 일만 정리한다.

## 1. 지금 상태

| 항목 | 상태 |
|---|---|
| `Source/ProjectB/PDSteam.h/.cpp` | 함수 셋 (`UnlockAchievement(ApiName)`, `SyncAchievements(Bits)`, `IsAvailable()`), **몸통이 비어 있다** |
| 부르는 곳 | `SPDBoardWidget::CheckAchievements` 하나 (저장할 때마다): 새로 이룬 것마다 `UnlockAchievement`, 끝에 늘 `SyncAchievements(AchBits)`. `IsAvailable` 은 아무도 안 부른다 |
| 도전 과제 판정 · 저장 | 끝났다. `PD::AchMet` 27종, `Progress.txt` 의 `Ach=` 비트, 스팀 이름 `PD::AchApiName` (시험이 겹침을 본다) |
| 게임 안 보기 | 도감 '도전 과제' 판 + 알림 아이콘 (D-504) — 스팀 없이도 다 보인다 |
| `ProjectB.Build.cs` | 스팀 모듈 없음 |
| `ProjectB.uproject` 플러그인 | 스팀 관련 없음 (OnlineSubsystem · OnlineSubsystemSteam 꺼짐) |
| `Config/DefaultEngine.ini` | 스팀 설정 없음 |
| `steam_appid.txt` | 없음 (`Binaries/` 는 .gitignore 라 저장소엔 원래 안 들어간다) |
| 저장 위치 | `ProjectSavedDir()/SaveGames/` 에 `Progress.txt` · `Run.txt`(중단 저장) · `Ranking.txt`. 설정은 `GameUserSettings.ini` (Saved/Config) |

즉 **게임 쪽 준비는 끝나 있고, 스팀 SDK 를 실제로 부르는 부분만 비어 있다.** 연결은 `PDSteam.cpp` + 빌드 설정 몇 줄이면 된다. 다른 화면 코드는 안 건드린다.

## 2. 방식 고르기 (추천: 엔진에 든 Steamworks SDK 직접)

| | A. Steamworks SDK 직접 (추천) | B. OnlineSubsystemSteam |
|---|---|---|
| 붙이는 법 | Build.cs 에 `AddEngineThirdPartyPrivateStaticDependencies(Target, "Steamworks")`, `SteamAPI_Init` · `SteamUserStats()->SetAchievement` · `StoreStats` | uproject 에 플러그인 둘, DefaultEngine.ini 에 `[OnlineSubsystemSteam]`, `IOnlineAchievements::QueryAchievements` 뒤 `WriteAchievements` |
| 우리 함수와 맞음 | 그대로 맞는다 (이름 하나 → 바로 켜기) | 비동기 질의 → 쓰기, 완료 대리자. 우리 함수 모양에 껍데기가 더 필요 |
| 코드량 | `PDSteam.cpp` 80줄 안팎 | 비슷하거나 많음 + ini |
| 덤 | 꼭 필요한 것만 | 세션 · 친구 · 음성 등 안 쓰는 것까지 따라옴 |

혼자 하는 게임이고 쓰는 것이 도전 과제 · 오버레이 · 클라우드뿐이라 A 가 단순하다. 오버레이는 스팀 클라이언트로 켜면 SDK 초기화만으로 뜨고, 클라우드는 Auto-Cloud(코드 없음)다. 기술 계획(02 6절)은 OnlineSubsystemSteam 으로 적혀 있으니 A 로 가면 ADR 을 새로 남긴다.

## 3. App ID 가 생기면 할 코드 작업

1. **빌드 설정**: Build.cs 에 Steamworks 서드파티 의존 (Win64 · Mac). 패키지에 `steam_api64.dll` (Windows) · `libsteam_api.dylib` (Mac) 이 실리는지 확인 (엔진 Steamworks 모듈의 RuntimeDependencies). 엔진에 든 SDK 버전을 `Engine/Source/ThirdParty/Steamworks/` 에서 확인한다.
2. **초기화 · 종료**: 게임 시작 때 한 번 `SteamAPI_Init` (모듈 시작 또는 GameMode BeginPlay), 끝날 때 `SteamAPI_Shutdown`. 실패하면 `IsAvailable() = false` 로 두고 끝.
3. **콜백 펌프**: 매 프레임(또는 0.1초마다) `SteamAPI_RunCallbacks()` — 위젯 Tick 이나 GameMode Tick.
4. **`UnlockAchievement`**: 스팀이 있으면 `SetAchievement(ApiName)` + `StoreStats()`. 없으면 아무것도 안 함.
5. **`SyncAchievements`**: 지금은 저장할 때마다 불린다. 매번 27개를 다 보내고 `StoreStats` 하면 잦은 저장 호출이 된다 → `PDSteam.cpp` 안에서 **처음 한 번만**(통계를 받은 뒤) 비트를 보며 `GetAchievement` 로 안 켜진 것만 켜고 `StoreStats` 한 번. 그 뒤엔 바뀐 비트만. 부르는 쪽은 그대로 둔다.
6. **SDK 버전 주의**: 1.61 보다 옛 SDK 면 `RequestCurrentStats()` 후 `UserStatsReceived_t` 콜백을 받은 다음에만 `SetAchievement` 가 먹는다. 1.61 부터는 자동. 받기 전에 온 해금은 줄 세워 뒀다가 받은 뒤 보낸다 (어차피 Sync 가 다시 보냄).
7. **스팀 밖에서 켰을 때**: Shipping 에서만 `SteamAPI_RestartAppIfNecessary(AppId)` 를 넣을지 정한다 (넣으면 exe 를 직접 켜도 스팀으로 다시 켜짐). 개발 빌드는 넣지 않는다.
8. **`steam_appid.txt`**: 개발 때만 실행 파일 옆(`Binaries/Win64/`, 패키지 exe 옆)에 앱 ID 한 줄. **Shipping 패키지 · 스팀 업로드에는 넣지 않는다** (스팀이 앱 ID 를 넘겨준다). 저장소에 넣지 말고 개발 PC 에서 만들거나, 개발용 패키징 스크립트가 넣게 한다.
9. **(골라서) 게임 언어 = 스팀 언어**: `SteamApps()->GetCurrentGameLanguage()` (`koreana` · `english` · `japanese` · `schinese` · `tchinese`) 를 첫 실행 때 게임 언어로. 사용자가 설정에서 고른 것이 있으면 그걸 우선.

### 480 (Spacewar) 으로 미리 시험할 때
480 으로는 **초기화 · 오버레이 · 스팀 없을 때 안전 동작**까지만 볼 수 있다. 480 에는 Spacewar 자체 업적(`ACH_WIN_ONE_GAME` 등)만 있어서 우리 `ACH_CLEAR_30` 같은 이름은 `SetAchievement` 가 false 를 돌려준다. **우리 업적이 켜지는지는 우리 App ID 에 27개를 등록한 뒤에만 시험할 수 있다.**

### 스팀이 안 켜져 있을 때 (지금 설계로 이미 안전)
- `SteamAPI_Init` 실패 → 모든 함수가 아무것도 안 함. 게임은 `Progress.txt` 로 그대로 진행 · 표시 (도감 판, 알림).
- 다음에 스팀으로 켜면 `SyncAchievements` 가 그동안 이룬 것을 한꺼번에 보낸다 (오프라인 달성 복구).
- 시험 항목: 스팀 꺼짐 · 스팀 켜짐(소유) · 스팀 오프라인 모드 · 다른 계정으로 켜기(진행 파일은 PC 기준이라 다른 계정에도 비트가 넘어가 Sync 로 켜짐 — 받아들일지 정한다, 아래 4절).

## 4. 정할 것 (임씨)

| 질문 | 추천 |
|---|---|
| A(SDK 직접) vs B(OnlineSubsystemSteam) | A |
| 스팀 밖에서 exe 를 켜면 스팀으로 다시 켜기 (`RestartAppIfNecessary`) | 넣기 (스팀 판만 팔 거면 표준) |
| Steam DRM 래핑 | 안 함 (위 다시 켜기로 충분, 언리얼 exe 와 가끔 문제) |
| 같은 PC 다른 스팀 계정: 진행 파일 하나를 같이 쓰나 | 클라우드(Auto-Cloud)가 계정별로 파일을 바꿔 주니 그대로 둠 |
| 게임 첫 언어를 스팀 언어로 | 넣기 |

## 5. 임씨가 준비할 것 (스팀웍스)

1. **Steamworks 파트너 가입 · 앱 등록비($100) → App ID 받기.** 받으면 번호만 알려 주면 코드 쪽은 바로 붙인다.
2. **도전 과제 27개 등록** (앱 관리 → 통계 및 도전 과제): 기획서 23 의 등록표 그대로
   - API 이름: `ACH_CLEAR_30` … `ACH_MUTANT_BOSS` (코드와 한 글자도 다르면 안 켜진다)
   - 이름 · 설명: 기본 영어 + koreana · japanese · schinese · tchinese (등록표의 이름 표 · 설명 표)
   - 숨김: 22 `ACH_SECRET_CHANNEL` 하나
   - 아이콘: `DOC/assets/achievements/ach_XX.png`(달성) · `ach_XX_off.png`(미달성), 256 × 256 PNG
   - 진행률 통계(stat)는 안 만든다 (게임이 셈)
   - 다 넣은 뒤 **변경 사항 게시(Publish)** 해야 실제로 켜진다
3. **Steam 클라우드 → Auto-Cloud**: 바이트 한도 1 MB · 파일 10개 정도로 충분. 경로(실제 패키지에서 저장 위치를 한 번 확인한 뒤 확정):
   - Windows: 루트 `WinAppDataLocal`, 하위 `ProjectB/Saved/SaveGames`, 패턴 `*.txt`
   - macOS: 루트 재정의 `MacAppSupport` → `Epic/ProjectB/Saved/SaveGames`
4. **디포 · 빌드 올리기**: Windows · macOS 디포 둘, 실행 옵션(`BarAlice.exe` / `BarAlice.app`, D-527), SteamPipe(ContentBuilder)로 Shipping 패키지 올리기, 테스트용 베타 브랜치.
5. **개발 PC 시험 계정**: 앱을 가진(개발자 키) 스팀 계정으로 로그인한 스팀 클라이언트.
6. 계정 정보 · 키는 저장소에 넣지 않는다 (03 2절).

## 6. 붙인 뒤 확인 목록
- 스팀으로 켜서 오버레이(Shift+Tab) 뜸
- 업적 하나 켜기 (예: 첫 조커) → 스팀 알림 + 게임 알림 둘 다
- 스팀 끄고 업적 이룸 → 스팀으로 다시 켜면 켜짐 (Sync)
- 스팀 없이 exe 직접 실행 → 다시 켜기 넣었으면 스팀이 켜짐, 안 넣었으면 그냥 진행
- 클라우드: PC A 에서 진행 → PC B 에서 이어짐
- Windows · macOS 둘 다
