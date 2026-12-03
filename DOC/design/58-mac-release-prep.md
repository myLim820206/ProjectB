# 58. 맥 버전 스팀 출시 준비

작성: 2026-12-03, 기획
상태: 확정 (D-526). 인텔 맥 지원 여부만 임씨 확인 대기 (추천: 애플 실리콘 전용)
관련: DOC/design/45 (2월 출시 일정표, D-512), DOC/dev/42 (스팀 연동), DOC/design/46 (상점 페이지), DOC/design/03 (스팀 출시 체크리스트), D-326 (Windows + macOS 출시), D-525 (맥 레티나 등 수정, PR #198)

## 1. 결론

- **맥 버전도 2/18 윈도우와 같은 날 낸다.** App ID 는 하나, 맥은 디포만 하나 더. 한 번 사면 두 OS 다 받는다 (스팀 기본). 스팀에 따로 낼 돈은 없다.
- **맥에서만 새로 드는 돈: 애플 개발자 프로그램 연 $99** (한국 결제는 원화로 약 13만 원대, 결제 화면 금액이 기준). 스팀이 맥 앱은 **애플 공증(notarization)** 을 받은 것만 받기 때문에 피할 수 없다.
- **애플 실리콘(M1 이상) 전용, macOS 14 Sonoma 이상** 을 추천한다. 인텔 맥은 시험할 기계가 없고, 애플도 인텔 지원을 끝내 가는 중이다 (5절).
- 게임 패드 조작은 없다 (윈도우와 같음). 마우스 · 트랙패드만.
- 임씨가 지금 할 일: **이번 주(12/5까지) 애플 개발자 프로그램 개인 가입 · 결제.** 승인에 보통 하루이틀 걸린다. 그다음 맥북에서 인증서를 만든다 (3절).

## 2. 지금 상태 (12/3)

| 항목 | 상태 |
|---|---|
| 맥 빌드 | 맥북(M5)에서 에디터 바이너리 `-game` 으로 실행 확인. clang 빌드 에러 수정은 PR #198 (머지 대기) |
| 맥 화면 문제 | 레티나 · 첫 실행 언어 · 트랙패드 · 노치 전체 화면 · 목숨 글자 5건 수정 (PR #198, D-525). 트랙패드는 손 시험 남음 |
| 맥 쉬핑 패키지(.app) | 스크립트는 있음 (`tools/package/package_mac_shipping.sh`), **아직 한 번도 못 만듦** (자동 모드가 막음) |
| 서명 · 공증 | 없음 (애플 개발자 계정 없음) |
| 스팀 SDK | 윈도우 · 맥 둘 다 아직 안 붙임 (DOC/dev/42, App ID 대기) |
| 상점 페이지 | 12/1 결정 "Windows 만, 맥은 서명 · 공증 확인 뒤 추가" (DOC/design/46 9절) |
| 엔진 빌드 도구 | Xcode 27 에서 .app 마지막 단계가 깨지는 문제를 `tools/mac/patch-ubt-stdin.sh` 로 우회 중. 엔진을 업데이트하면 다시 실행 |

## 3. 임씨가 직접 해야 하는 것 (★, 대신 못 함)

| 순서 | 할 일 | 언제 | 걸리는 시간 |
|---|---|---|---|
| 1 | ★ **애플 개발자 프로그램 가입 (개인)**: 이중 인증이 켜진 애플 계정으로, 아이폰 · 맥의 'Apple Developer' 앱에서 신분증 확인 후 결제 $99/년. 이름은 본명(신분증 이름)으로 들어간다 | 12/5까지 | 승인 보통 1~2일 |
| 2 | ★ **Developer ID Application 인증서** 만들기: 맥북 Xcode → 설정 → Accounts → 팀 선택 → Manage Certificates → + → Developer ID Application. 맥북 키체인에 들어간다. (계정 주인만 만들 수 있다) | 승인 뒤 바로 (12/9까지) | 5분 |
| 3 | ★ **공증용 앱 암호**: appleid.apple.com → 로그인 및 보안 → 앱 암호 만들기. 맥북 터미널에서 `xcrun notarytool store-credentials "projectb-notary" --apple-id <애플계정> --team-id <팀ID>` 한 번 실행하고 암호를 붙여 넣는다. 이후 스크립트는 이 이름만 쓴다 (암호는 저장소 · 채팅에 남기지 않는다) | 2와 같이 | 5분 |
| 4 | ★ 스팀웍스에서 **맥 디포 · 맥 실행 옵션** 추가, 앱 관리 → 플랫폼에서 **macOS** 체크 + "64 Bit Binaries Included" · "App Bundles Are Notarized" 체크 | 첫 맥 빌드 업로드 전 (12월 중) | 10분 |
| 5 | ★ 상점 페이지에 **macOS 표시 · 맥 시스템 요구 사항** 넣기 (4절 표) | 스토어 심사 제출(12/15) 때, 늦으면 1월 초 | — |
| 6 | ★ 매년 애플 개발자 갱신 ($99). 갱신이 끊겨도 이미 공증된 빌드는 계속 켜지지만, 새 패치를 공증할 수 없다 | 매년 12월 | — |

- **개인 vs 회사 가입**: 개인을 추천. 회사(조직)로 하려면 D-U-N-S 번호가 필요해 몇 주 걸린다. 개인으로 하면 인증서에 본명이 찍히지만, 스팀 상점의 개발 · 배급 이름("Bar Alice")과는 관계없다. 플레이어는 거의 볼 일이 없다.
- 맥 앱스토어에는 내지 않는다 (스팀만). 앱스토어용 샌드박스는 스팀과 같이 못 쓴다.

## 4. 기술 결정과 할 일

### 4.1 대상 맥

| 항목 | 정한 것 | 이유 |
|---|---|---|
| CPU | **애플 실리콘 (arm64) 전용** (추천, 임씨 확인 대기) | 인텔 맥이 없어 시험 못 함. 시험 안 한 인텔 빌드를 팔면 리뷰가 나빠진다. 애플은 2020년부터 인텔 맥을 바꿔 왔고 새 macOS 는 인텔 지원을 줄이는 중. 유니버설로 바꾸려면 엔진 설정 한 줄이지만 크기 2배 + 인텔 QA 필요 |
| 최소 macOS | **macOS 14 Sonoma** (패키지의 실제 `LSMinimumSystemVersion` 확인 뒤 확정) | UE 5.8 에디터 최소가 14.5, 스팀 클라이언트 최소가 12 (2025/10부터). 엔진이 패키지에 적는 최소값보다 낮게 적으면 안 된다 |
| 그래픽 | Metal (엔진 기본) | — |
| 조작 | 마우스 · 트랙패드 (PR #198 트랙패드 스크롤) | 패드 지원 없음 (윈도우도 같음) |

### 4.2 상점 맥 시스템 요구 사항 (안, 쉬핑 .app 로 재 본 뒤 확정)

| | 최소 | 권장 |
|---|---|---|
| 운영체제 | macOS 14 Sonoma | macOS 15 이상 |
| 프로세서 | Apple M1 | Apple M1 이상 |
| 메모리 | 8 GB 통합 메모리 | 8 GB 이상 |
| 그래픽 | Apple M1 (Metal) | — |
| 저장 공간 | 2 GB (패키지 크기 + 여유, 확인 필요) | 2 GB |
| 기타 | "Apple Silicon 맥 전용. 인텔 맥은 지원하지 않습니다" | — |

영어 칸: OS / Processor / Memory / Graphics / Storage / Additional Notes "Requires a Mac with Apple silicon (M1 or later). Intel Macs are not supported."

### 4.3 개발 할 일 (이슈로 나눔)

1. **맥 쉬핑 .app 만들기**: `package_mac_shipping.sh` 를 맥북에서 돌린다 (Remote Control, 임씨 승인 필요). 결과 크기 · `Info.plist`(번들 ID, 버전, 최소 OS, 아이콘, HighDPI) 확인. 번들 ID 는 `com.baralice.ProjectB` 같은 한 가지로 정해 고정 (바꾸면 맥이 다른 앱으로 본다).
2. **서명 · 공증 스크립트** `tools/package/sign_notarize_mac.sh`:
   - 번들 안의 모든 dylib · 실행 파일을 안쪽부터 `codesign --force --options runtime --timestamp --sign "Developer ID Application: …"` (하드닝 런타임 필수)
   - 엔타이틀먼트 파일 (`Build/Mac/Resources/ProjectB.entitlements`): `com.apple.security.cs.disable-library-validation` (스팀 라이브러리 · 오버레이), `com.apple.security.cs.allow-dyld-environment-variables` (스팀 오버레이 주입). **샌드박스(`app-sandbox`)는 넣지 않는다** (스팀과 안 맞음). 엔진이 필요하면 `allow-jit` · `allow-unsigned-executable-memory` 는 실제로 켜 보고 필요할 때만
   - zip 으로 묶어 `xcrun notarytool submit … --keychain-profile "projectb-notary" --wait` → "Accepted" 확인 → `xcrun stapler staple ProjectB.app` → `stapler validate` · `spctl -a -vv` 로 확인
   - 서명한 뒤에는 번들 안을 건드리지 않는다 (`steam_appid.txt` 를 .app 안에 넣지 않음)
3. **스팀 SDK 맥 쪽** (DOC/dev/42 와 같은 작업, 이슈 #105 와 같이): 엔진 Steamworks 모듈이 `libsteam_api.dylib` 를 번들에 싣는지, arm64 조각이 있는지 (`lipo -info`) 확인. 이 dylib 도 우리 인증서로 다시 서명.
4. **저장 위치 확인**: 맥 패키지에서 `~/Library/Application Support/Epic/ProjectB/Saved/SaveGames/` 가 맞는지 실제로 본다. 스팀 클라우드 Auto-Cloud 의 맥 경로(루트 재정의 `MacAppSupport` → `Epic/ProjectB/Saved/SaveGames`, DOC/dev/42 5절)를 이 값으로 확정. 윈도우 ↔ 맥 이어하기가 되는지 시험.
5. **스팀 업로드 (SteamPipe)**: 맥 디포는 **맥북에서** 맥용 steamcmd 로 올린다. 윈도우에서 올리면 실행 권한 · 심볼릭 링크가 깨질 수 있다. 실행 옵션: OS = macOS, 실행 파일 = `ProjectB.app`. 베타 브랜치에 먼저 올려 스팀으로 받아 켜 본다.
6. **업적 · 오버레이**: 맥에서도 같은 API 이름 27개라 코드 추가 없음. 오버레이(Shift+Tab)가 서명 · 엔타이틀먼트 뒤에도 뜨는지만 시험.

### 4.4 맥 QA 목록

- 공증된 .app 을 인터넷에서 받은 것처럼 (격리 속성 붙여) 켰을 때 경고 없이 켜짐, 스팀으로 받아 켜도 켜짐
- 30 · 60 · 100 · 무한 한 판씩 끝까지, 중단 저장 · 이어하기
- 5개 언어 화면 (첫 실행 언어 = 맥 언어, PR #198)
- 전체 화면 · 창 모드 · 노치 맥북 · 외부 모니터 (레티나 / 일반)
- 트랙패드 스크롤 · 두 손가락 · 마우스 휠 (PR #198 손 시험 남은 것)
- 스팀: 오버레이, 업적 하나 켜기, 오프라인 모드, 스팀 끄고 실행
- 클라우드: 윈도우에서 하던 판을 맥에서 이어하기, 반대도
- 성능: M1 (가능하면 8 GB) 에서 후반 웨이브 이펙트 많을 때 60fps 근처인지. M1 기계가 없으면 맥북 M5 에서 재고 최소 사양은 보수적으로 적는다
- 잠자기 · 깨우기, Cmd+Q · Cmd+Tab

## 5. 인텔 맥 (임씨 확인 대기)

| | 애플 실리콘 전용 (추천) | 유니버설 (인텔도) |
|---|---|---|
| 일 | 지금 그대로 | 엔진 설정을 유니버설로, 빌드 시간 · 크기 약 2배 |
| QA | 맥북 하나로 됨 | 인텔 맥이 없어 시험 못 함 (빌려야 함) |
| 손님 | 2020년 말 이후 맥 | 2019년 이전 맥까지. 스팀 맥 사용자 중 인텔은 줄어드는 중이고, 이 게임 대상층(최근 맥 · 가벼운 인디)은 대부분 애플 실리콘 |
| 나중에 | 요청이 많으면 패치로 유니버설 추가 가능 | — |

## 6. 2월 일정표에 넣기 (DOC/design/45 에 반영)

| 날짜 (서울) | 맥 할 일 | 누가 |
|---|---|---|
| 12/3 ~ 12/5 | ★ 애플 개발자 개인 가입 · 결제. PR #198 머지 | 임씨 |
| ~12/9 | ★ Developer ID 인증서 · 공증 앱 암호 (3절 2 · 3) | 임씨 |
| 12/8 ~ 12/12 | 맥 쉬핑 .app 첫 패키징, 서명 · 공증 스크립트, 첫 공증 성공 | 개발 (맥북, ★ 승인) |
| 12/4 ~ 12/18 | 스팀 SDK 붙이기 (윈도우 · 맥 같이, App ID 나오면), 맥 저장 경로 확정 | 개발 |
| **12/15** | ★ 스토어 심사 제출 때 **macOS 표시 + 맥 사양**. 12/12까지 공증이 안 되면 맥 표시는 빼고 내고 1월 초에 더한다 (공개 뒤에도 고칠 수 있음) | 임씨 |
| 12월 중 | ★ 스팀웍스 맥 디포 · 실행 옵션 · 플랫폼 체크. 베타 브랜치에 맥 빌드 첫 업로드 | 임씨 · 개발 |
| 1/5 ~ 1/22 | 맥 QA 전체 (4.4) + 윈도우 ↔ 맥 클라우드 | QA (맥북) |
| 1/12 ~ 1/27 | 정식판 쉬핑 빌드 확정 때 **윈도우 · 맥 같은 커밋**으로 둘 다 말기 | 개발 |
| **1/28** | ★ 빌드 심사 제출: 윈도우 · 맥 디포 둘 다 | 임씨 |
| 2/10 ~ 2/16 | 최종 점검에 맥북 실행 포함 | QA |
| **2/18** | 윈도우 · 맥 같이 출시 | 임씨 |

- 맥이 늦어져도 **윈도우 출시는 미루지 않는다.** 1/28까지 맥 빌드가 공증 · QA 를 못 넘으면 맥 표시를 내리고 윈도우만 2/18에 내고, 맥은 출시 뒤 패치로 추가한다 (스팀은 나중에 OS 를 더할 수 있다).
- 맥 빌드는 맥북에서만 만들 수 있다. 출시 주에 맥북이 켜져 있어야 급한 패치를 맥에도 낼 수 있다.

## 7. 출처 (2026-12-03 확인)

- 스팀 플랫폼 문서 (맥: 64비트 · 공증 필수, 엔타이틀먼트 2개, 샌드박스 안 맞음, 체크 2개): https://partner.steamgames.com/doc/store/application/platforms
- UE 맥 개발 요구 사항 (5.8: Xcode 26.0 이상, 에디터 macOS 14.5 이상, M1 이상): https://dev.epicgames.com/documentation/en-us/unreal-engine/macos-development-requirements-for-unreal-engine
- 스팀 클라이언트 macOS 12 이상 (2025/10/15부터): https://www.macrumors.com/2025/08/06/steam-client-requires-macOS-12-october-15/
- 애플 개발자 가입: https://developer.apple.com/kr/programs/enroll/
- 애플 공증: https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution
