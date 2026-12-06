# 64. 빌드 한 번에 전 플랫폼 (D-536)

쉬핑 빌드는 **PC 마다 스크립트 하나**다. 윈도우 PC 에서 한 번, 맥북에서 한 번 돌리면 지금 낼 수 있는 플랫폼이 전부 나온다.
맥 · 아이폰 빌드는 애플 규칙상 맥에서만 만들 수 있어서 한 대로 다 할 수는 없다.

| PC | 명령 | 나오는 것 |
|---|---|---|
| 윈도우 (MainPC `E:\work\ProjectB`) | `tools\build\build_all.bat` | `Build\Shipping\Windows\BarAlice.exe` = 스팀 윈도우 + **스팀덱** (Proton 으로 같은 빌드를 돌린다) · 나중에 `Build\Shipping\Android\` |
| 맥북 (`/Users/limc/Work/GitHub/ProjectB`) | `tools/build/build_all.sh` | `Build/Shipping/Mac/BarAlice.app` · 나중에 `Build/Shipping/IOS/` |

에디터와 게임을 닫고 돌린다. 처음에는 셰이더 컴파일로 오래 걸린다. 끝나면 플랫폼별 결과 한 줄씩(ok · FAILED · skipped)이 나온다.

## 결과 폴더 (두 PC 가 같은 모양)
```
Build/Shipping/
  Windows/            ← 스팀 윈도우 디포에 이 폴더째 올린다 (스팀덱도 이것)
  Windows.build.txt   ← 빌드 시각 · PC · 커밋 · 커밋 제목 · 변경 여부 · main 보다 뒤처졌는지
  Mac/BarAlice.app    ← (맥북) 서명 · 공증 뒤 맥 디포
  Mac.build.txt
  Android/  IOS/      ← 켜면 생긴다
```
- **새 빌드가 성공했을 때만** 플랫폼 폴더를 바꿔 끼운다. 만드는 동안은 `Build/_work/` 에 쌓고, 실패하면 옛 빌드가 그대로 남는다. 바꿔 끼우기 전에 패키지 뿌리를 표시 파일(`BarAlice.exe` · `BarAlice.app` · `*.apk` · `*.ipa`)로 찾고, 없으면 옛 빌드를 건드리지 않고 멈춘다 (UAT 는 보관 폴더 이름이 플랫폼 이름과 같으면 하위 폴더를 안 만든다 — 12/4 첫 실행에서 `Engine` 폴더만 옮겨진 버그). 그래서 `BarAlice_1203` 같은 날짜 사본을 따로 만들 필요가 없다.
- `.build.txt` 는 배포 폴더 **옆**에 둔다 (안에 두면 스팀에 같이 올라간다).
- 스크립트가 만든 게 아닌 폴더(`BarAlice_1203`, `Windows_old_1110`, 옛 `Saved\PackagedShipping` 등)는 끝에 이름만 알려 주고 **지우지 않는다**. 필요 없으면 손으로 지운다.
- 시작할 때 커밋을 보여 주고, 커밋 안 한 변경이 있거나 `origin/main` 보다 뒤처졌으면 경고한다. git 상태는 건드리지 않는다 (pull · checkout 안 함). 최신 main 을 빌드하려면 먼저 `git pull`.

## 배포 폴더에서 자동으로 빼는 것
| 무엇 | 결정 |
|---|---|
| PDB · dSYM (디버그 기호) | D-282, `-nodebuginfo` + 남은 것 지움 |
| 언리얼 패키징 매니페스트 `Manifest_*.txt` | D-529 |
| 룰 로그 `Logs\` | D-372 |
| `steam_appid.txt` (스팀이 앱 ID 를 넘겨준다) | D-530. 시험할 땐 빌드 뒤 다시 둔다 (DOC/dev/42) |

윈도우는 실행기 `BarAlice.exe` 에 게임 exe 의 버전 정보(제품 이름 Bar Alice)를 넣는다 (D-527, `tools/build/copy_version_info.ps1`). VC++ 런타임 DLL 과 설치 프로그램도 같이 담는다 (D-165, `-prereqs -applocaldirectory`).

## 옵션
- 플랫폼만: `build_all.bat win` · `build_all.bat android` · `build_all.sh mac` · `build_all.sh ios`. 안 적으면 켜 둔 플랫폼 전부.
- 아틀라스 다시 굽기 (윈도우): `build_all.bat bake` → 먼저 `tools\bake_atlas.bat` (D-367). 아틀라스(`Content/Sprites/T_PDAtlas_vN`)는 저장소에 들어 있어서 평소엔 필요 없다. 그림 코드를 고치고 아틀라스를 안 구웠을 때만.
- 성능 시험 빌드 (윈도우, D-539): `build_all.bat perf` → 타깃 `BarAlicePerf`(쉬핑 + F4 부하 치트) → `Build\PerfTest\Windows\BarAlicePerf.exe`. `Build\Shipping` 은 그대로. 스팀에 올리지 않는다. F3 프레임 표시 · F4 부하 판.
- 엔진 위치가 다르면 폴더를 인자로 (`build_all.bat "D:\Epic\UE_5.8"`) 또는 환경 변수 `PB_UE`.
- 맥은 시작할 때 엔진 UBT 패치(D-347)가 빠져 있으면 `tools/mac/patch-ubt-stdin.sh` 를 다시 건다 (런처가 엔진을 확인 · 업데이트하면 풀린다).
- 맥은 `-package` 를 넣는다. 빼면 데이터 없는 .app 이 나와 `libtbb` 없음으로 죽는다 (DOC/dev/12).

## 안드로이드 켜기 (2027-09 예정, D-531)
지금은 자리만 있다. `android` 를 적어도 SDK 가 없으면 `skipped` 로 넘어간다.
1. 윈도우 PC 에 Android Studio + 언리얼 5.8 이 요구하는 SDK · NDK 버전 설치. 엔진의 `Engine\Extras\Android\SetupAndroid.bat` 실행 → `ANDROID_HOME`, `NDKROOT` 환경 변수가 잡힌다.
2. 프로젝트 설정 → 플랫폼 → Android: 패키지 이름(예: `com.baralice.game`, 정한 뒤 바꾸지 않는다), 최소 · 목표 SDK, 가로 고정, 아이콘. 구글 플레이는 `Generate Bundle (AAB)` 켜기, 서명 키스토어 설정 (키스토어 파일은 저장소에 넣지 않는다).
3. `build_all.bat` 맨 위 `set "ENABLE_ANDROID=0"` 을 `1` 로. 결과는 텍스처 형식 ASTC (`-cookflavor=ASTC`).

## 아이폰 켜기 (2027-08 예정, D-531)
1. 애플 개발자 가입(2월 말 예정, DOC/design/58) 뒤 맥북 Xcode 에서 iOS 배포 인증서 · 프로비저닝 프로파일.
2. 프로젝트 설정 → 플랫폼 → iOS: 번들 ID, 팀 ID, 프로파일, 가로 고정, 아이콘.
3. `build_all.sh` 맨 위 `ENABLE_IOS=0` 을 `1` 로.

## 나중에: 버튼 하나로 두 PC 동시에 (선택)
두 PC 를 GitHub Actions 의 self-hosted runner 로 등록하면 GitHub 의 버튼(또는 버전 태그) 하나로 두 대가 동시에 최신 main 을 받아 위 스크립트를 돌린다. 스크립트는 그대로 쓰면 된다. 빌드할 때 두 PC 가 켜져 있어야 한다. 임씨가 원할 때 붙인다.

## 은퇴한 스크립트
`tools/package_shipping.bat` (결과 `Saved\PackagedShipping`), `tools/package/package_win_shipping.bat`, `tools/package/package_mac_shipping.sh` 는 지웠다. 옛 ADR 에 이름이 남아 있으면 이 문서의 스크립트로 읽는다.
