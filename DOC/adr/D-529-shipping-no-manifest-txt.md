# D-529. 쉬핑 패키지 폴더에서 언리얼 매니페스트 txt 를 지운다

- 날짜: 2026-12-04
- 상태: 확정 (임씨 12/4 "빌드할때 빼줘 이제는 배포버전 준비해야하니까")

## 문제
`BuildCookRun -archive` 는 결과 폴더(`Build\Shipping\Windows\`, BarAlice.exe 옆)에 `Manifest_NonUFSFiles_Win64.txt`, `Manifest_UFSFiles_Win64.txt` 같은 스테이징 목록을 같이 복사한다. 게임 실행에는 필요 없고, 스팀에 그대로 올리면 유저 설치 폴더에 의미 없는 txt 가 남는다. 맥도 `Build/Shipping/Mac/` 에 `Manifest_*_Mac.txt` 가 생긴다.

## 결정
- 패키징 스크립트 끝에서 결과 폴더의 `Manifest_*.txt` 를 지운다.
  - `tools/package/package_win_shipping.bat` → `Build\Shipping\Windows\Manifest_*.txt`
  - `tools/package_shipping.bat` (옛 스크립트) → `Saved\PackagedShipping\Windows\Manifest_*.txt`
  - `tools/package/package_mac_shipping.sh` → `Build/Shipping/Mac/Manifest_*.txt`
- 스테이징 폴더(`Saved\StagedBuilds`)의 매니페스트는 언리얼이 다음 빌드 때 쓰므로 건드리지 않는다. 배포 폴더만 지운다.

## 대안
- UAT 옵션으로 안 만들게: `-archive` 가 매니페스트를 빼는 옵션이 없다. 고르지 않음.
- 스팀 업로드 스크립트(depot)에서 제외: 업로드 설정이 아직 없고(App ID 뒤), 로컬 폴더에도 남는다. 나중에 depot 설정을 만들 때 `Manifest_*.txt` 제외를 같이 넣으면 이중 안전.
