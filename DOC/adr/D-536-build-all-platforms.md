# D-536. 쉬핑 빌드는 PC 마다 스크립트 하나로 전 플랫폼

- 날짜: 2026-12-04
- 상태: 확정 ([DOC/dev/64](../dev/64-build-all-platforms.md), 이슈 #240)

## 결정
- 쉬핑 빌드 스크립트를 PC 마다 하나로 줄인다. 윈도우 PC `tools/build/build_all.bat` = Windows(스팀 + 스팀덱) [+ Android], 맥북 `tools/build/build_all.sh` = Mac [+ iOS]. 플랫폼을 안 적으면 켜 둔 플랫폼 전부를 한 번에 만든다.
- 결과는 두 PC 모두 `Build/Shipping/<플랫폼>/` + 옆에 `<플랫폼>.build.txt` (빌드 시각 · PC · 커밋 · 변경 여부 · main 보다 뒤처짐). 새 빌드가 성공했을 때만 플랫폼 폴더를 바꿔 끼우고(`Build/_work` 에서 만듦), 스크립트가 만든 게 아닌 폴더는 알려만 주고 지우지 않는다.
- 스팀덱은 따로 빌드하지 않고 윈도우 빌드를 Proton 으로 쓴다.
- Android · iOS 는 자리만 둔다 (`ENABLE_ANDROID=0`, `ENABLE_IOS=0`). SDK · 서명 준비 뒤 1 로 켠다.
- 배포 폴더 정리 규칙은 그대로 한 곳에 모은다: PDB · dSYM 빼기(D-282), 매니페스트 txt(D-529), 룰 로그(D-372), steam_appid.txt(D-530), 실행기 버전 정보(D-527), VC++ 런타임(D-165).
- 맥은 `-package` 를 넣고(없으면 .app 에 데이터가 빠짐), UBT 패치(D-347)가 빠졌으면 다시 건다.
- 아틀라스 굽기(D-367)는 기본에서 빼고 `bake` 옵션으로만. 아틀라스는 저장소에 들어 있다.
- 옛 스크립트 `tools/package_shipping.bat`, `tools/package/package_win_shipping.bat`, `tools/package/package_mac_shipping.sh` 는 지운다. D-082 · D-165 · D-282 · D-367 · D-372 · D-527 · D-529 · D-530 에 적힌 스크립트 이름은 이 스크립트로 바뀐다 (결정 내용은 그대로).

## 이유
- 임씨 12/4: "빌드 한 번에 모든 플랫폼 빌드 다 나오는 형태가 되어야", "맥은 맥북에서 돌릴께".
- 스크립트가 세 개로 갈라져 규칙이 서로 달랐다 (윈도우 둘 중 하나만 VC++ 런타임 · PDB · 로그 정리, 맥은 `-package` 없음). 날짜 사본 폴더(`BarAlice_1203` 등)가 쌓였다.
- 애플 규칙상 Mac · iOS 는 맥에서만 만들 수 있어 한 대로는 불가능하다.

## 대안
- 한 PC 에서 전부: 맥 · iOS 를 윈도우에서 못 만들어 불가.
- 지금 바로 GitHub self-hosted runner 로 두 PC 동시 실행: 버튼 하나가 되지만 등록 · 상시 켜 두기가 필요해 임씨가 원할 때로 미룸 (스크립트는 그대로 쓸 수 있게 만듦).
- 플랫폼별 스크립트 유지: 규칙이 다시 갈라진다.
