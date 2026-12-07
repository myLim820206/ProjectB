# 결정 기록 (ADR)

결정 한 건당 한 장으로 남긴다. 번호는 예전 의사결정 기록의 D-번호를 이어 쓴다.

- **옛 기록**: D-001 ~ D-478 은 [D-001-478-legacy-log.md](D-001-478-legacy-log.md) 한 장에 표로 있다. 더 고치지 않는다 (그 안의 결정을 뒤집을 때도 새 ADR 을 쓴다).
- **새 기록**: `D-<번호>-<짧은-영문-이름>.md`. 새 ADR 을 쓰기 전에 **main 의 최신 번호를 확인**하고 다음 번호를 쓴다.
- **뒤집기**: 옛 결정을 바꾸면 새 기록을 만들고, 옛 기록의 상태를 `폐기 (D-xxx 로 대체)` 로 고친다. 옛 표 안의 결정이면 새 기록에 무엇을 대체하는지 적는다.

## 양식

```markdown
# D-000. 제목

- 날짜: YYYY-MM-DD
- 상태: 확정 | 폐기 (D-xxx 로 대체)
- 대체: (있으면) D-xxx

## 결정
## 이유
## 대안
```

## 목록
| 번호 | 제목 | 상태 |
|---|---|---|
| D-001 ~ D-478 | [옛 의사결정 기록](D-001-478-legacy-log.md) | 보관 (읽기 전용) |
| D-479 | [저장소를 DOC/ 구조로 정리](D-479-repo-structure.md) | 확정 |
| D-480 | [방울 멈춤을 둔화와 따로 둔다](D-480-bell-stop-separate.md) | 확정 |
| D-481 | [간판 마티니 잔을 손으로 설계한 선으로 다시 그린다](D-481-sign-martini-redraw.md) | 일부 대체 (D-482) |
| D-482 | [간판 마티니 잔: −8° 기울이고 관끼리 띄운다](D-482-sign-martini-tilt-gaps.md) | 일부 대체 (D-483) |
| D-483 | [간판 마티니 잔을 인게임 시안 비율로](D-483-sign-martini-mockup-ratio.md) | 확정 |
| D-484 | [간판 마티니: 술 선은 한 줄, 빨대는 술 선 위에서 끝](D-484-sign-martini-liquid-line.md) | 확정 |
| D-485 | [간판 마티니: 다리 · 받침도 잔과 같이 기울인다](D-485-sign-martini-stem-axis.md) | 확정 |
| D-486 | [족보 메뉴판 접기를 없앤다](D-486-hand-menu-no-fold.md) | 확정 |
| D-487 | [조커 레시피를 하나로, 재료 2 · 3 · 4개](D-487-joker-recipe-tiers.md) | 일부 대체 (D-490) |
| D-488 | [조커 발사체를 조커마다 다르게 (40종)](D-488-joker-shots-distinct.md) | 확정 |
| D-489 | [조커는 족보에 안 들어간다, 시작 자리바꿈 2번](D-489-joker-not-wild.md) | 일부 대체 (D-514) |
| D-490 | [모자 장수 · 스타는 더 세게 + 행운의 한 장, 할리퀸은 투 페어](D-490-hatter-star-harlequin.md) | 확정 |
| D-491 | [만능 제거 뒤 조커 덤을 올린다 (1.2 → 약 3)](D-491-joker-bonus-up.md) | 폐기 (D-492 로 대체) |
| D-492 | [만능 제거 유지: 조커 덤 10 + 모드 체력 증가 재조정](D-492-joker-bonus-mode-growth.md) | 확정 |
| D-493 | [모드별 목표 클리어율: 30 모드 95% · 60 모드 70% · 100 모드 30%](D-493-mode-clear-targets.md) | 확정 |
| D-494 | [먹이기: 판 아무 족보나, 모든 조커가 경험치](D-494-feed-shared-xp.md) | 확정 |
| D-495 | [족보 메뉴판 로고를 시작 화면 간판과 똑같이](D-495-hand-menu-logo-same-as-title.md) | 일부 대체 (D-498) |
| D-496 | [족보 메뉴판 줄은 한 줄 크게, 설명은 툴팁으로](D-496-hand-menu-one-line-tooltip.md) | 확정 |
| D-497 | [처치 경험치도 판 위 모든 조커가 각자 (양 2/3)](D-497-kill-xp-shared.md) | 확정 |
| D-498 | [족보 메뉴판 로고 관 선을 1.5배 → 1배로](D-498-hand-menu-logo-thinner-tube.md) | 확정 |
| D-499 | [무한 모드 체력 증가율 1.18 → 1.19](D-499-endless-growth-119.md) | 대체 (D-518) |
| D-500 | [조커를 합치면 경험치는 0 부터 (레벨은 높은 쪽, 상위 · 같은 종류 모두)](D-500-upper-merge-xp-zero.md) | 확정 |
| D-501 | [게임 아이콘: 필기체 Alice + 왼쪽 위 BAR](D-501-game-icon.md) | 확정 |
| D-502 | [도전 과제: 무한 75 · 100웨이브, 변이 붙은 보스, 스팀 등록표](D-502-achievements-endless-steam-sheet.md) | 확정 |
| D-503 | [스팀 업적 아이콘: A 간판 스타일](D-503-achievement-icons.md) | 확정 |
| D-504 | [도전 과제를 게임 안에서 보기: 도감 책자 판 + 알림 아이콘](D-504-achievements-in-game.md) | 확정 |
| D-505 | [스팀 상품 이미지: 게임 화면 + 간판 로고, 가운데 벽돌 벽 띠](D-505-steam-store-images.md) | 확정 |
| D-506 | [도전 과제 달성 알림을 오른쪽 아래로](D-506-ach-toast-bottom-right.md) | 확정 |
| D-507 | [넥스트 페스트 데모 범위: 30 모드 + 상위 조커 가장 강한 2종](D-507-next-fest-demo-scope.md) | 폐기 (D-513 로 대체) |
| D-508 | [데모는 별도 Target + 컴파일 상수, 저장은 SaveGames/Demo](D-508-demo-build-target.md) | 확정 |
| D-509 | [넥스트 페스트는 2027년 2월 회차에 나간다](D-509-next-fest-feb-2027.md) | 폐기 (D-512 로 대체) |
| D-510 | [판에 적 길 입구 · 출구 표시: 하늘색 아치 문 + 금 간 빨간 하트](D-510-path-entry-exit-markers.md) | 폐기 (D-511 로 대체) |
| D-511 | [길 입구 · 출구 표시를 셰브론으로 (하늘색 › 입구, 빨간 › 출구)](D-511-path-markers-chevrons.md) | 확정 |
| D-512 | [넥스트 페스트를 기다리지 않고 2027년 2월에 정식 출시한다](D-512-release-feb-2027-no-next-fest.md) | 확정 |
| D-513 | [데모는 내지 않는다](D-513-no-demo.md) | 확정 |
| D-514 | [상위 조커는 판 어디서나 합친다 (맞닿기 조건 없앰)](D-514-upper-merge-anywhere.md) | 일부 대체 (D-515) |
| D-515 | [같은 조커 합치기도 판 어디서나 (맞닿기 조건 없앰)](D-515-same-joker-merge-anywhere.md) | 일부 대체 (D-516) |
| D-516 | [같은 조커 합치기 ×1.1 · 레벨 평균, 상위 일반 ×1.5 · ★ ×1.8 (★ 레벨 조건 없음)](D-516-merge-efficiency-rebalance.md) | 확정 |
| D-517 | [★ 상위 조커 11종에 레벨 10 · 40 스킬](D-517-star-upper-level-skills.md) | 확정 |
| D-518 | [판 어디서나 합치기 뒤 모드 체력 증가율 60 1.225 · 100 1.1425 · 무한 1.2275](D-518-mode-growth-after-merge-anywhere.md) | 확정 (무한 값은 D-532 로 대체) |
| D-519 | [덱에 문양을 더하는 칵테일 2종 (더블 샷 · 블렌드)](D-519-deck-suit-cocktails.md) | 확정 |
| D-520 | [덱 칵테일 잔 그림 (더블 샷 = 지거, 블렌드 = 두 색 소용돌이)](D-520-deck-cocktail-glass-art.md) | 확정 |
| D-522 | [★ 상위 조커 공통: 적 최대 체력 비례 추가 피해 (100 모드 게임체인저)](D-522-star-max-hp-damage.md) | 확정 |
| D-523 | [광대 · 모자 장수 · 스타 레시피: 판에서 나오는 큰 족보 둘](D-523-rare-joker-recipes.md) | 확정 |
| D-524 | [더블 샷 · 블렌드를 칸 안 쓰는 즉시 보상으로, 낮은 확률로 다시 나옴](D-524-deck-cocktail-instant-repeat.md) | 확정 |
| D-525 | [맥은 레티나 해상도 그대로 그린다 (HighDPI), 첫 실행 언어는 OS 언어](D-525-mac-retina-highdpi.md) | 확정 |
| D-526 | [맥 버전을 2/18 윈도우와 같이 출시한다 (애플 실리콘 전용, 공증)](D-526-mac-steam-launch.md) | 폐기 (D-531 로 대체, 기술 결정은 유효) |
| D-527 | [출시 실행 파일 이름은 BarAlice (BarAlice.exe · BarAlice.app)](D-527-exe-name-bar-alice.md) | 확정 |
| D-528 | [조커 만들기 때 합성 타워 재료 칸에 기억한 족보 이름을 띄운다](D-528-craft-fused-hand-label.md) | 확정 |
| D-529 | [쉬핑 패키지 폴더에서 언리얼 매니페스트 txt 를 지운다](D-529-shipping-no-manifest-txt.md) | 확정 |
| D-530 | [스팀은 엔진에 든 Steamworks SDK 를 직접 부른다](D-530-steamworks-sdk-direct.md) | 확정 |
| D-531 | [플랫폼 순서: 스팀덱 먼저 (2/18 전 착수) → 맥 4월 → 아이폰 → 안드로이드](D-531-platform-order-deck-mac-ios-android.md) | 확정 |
| D-532 | [무한 모드 체력 증가율 1.2275 → 1.2](D-532-endless-growth-12.md) | 확정 |
| D-533 | [패드 조작은 마우스 포인터를 움직이는 스냅 커서로](D-533-pad-snap-cursor.md) | 확정 |
| D-534 | [일시정지 버튼을 '?' 왼쪽에 다시 둔다](D-534-pause-button.md) | 확정 |
| D-535 | [조커 레시피 창 (Tab · 패드 R3)](D-535-joker-recipe-window.md) | 확정 |
| D-536 | [쉬핑 빌드는 PC 마다 스크립트 하나로 전 플랫폼](D-536-build-all-platforms.md) | 확정 |
| D-537 | [두 족보에 걸친 다리 족보도 인정한다](D-537-bridge-hands.md) | 확정 |
| D-538 | [영상 · 임시 촬영물은 Git 에 올리지 않는다](D-538-no-media-in-git.md) | 확정 |
| D-539 | [성능 시험 빌드 BarAlicePerf (쉬핑 + F3 · F4)](D-539-perf-test-build.md) | 확정 |
| D-540 | [판 안내 줄은 판 아래 띠로, 고르기 칸 딱지는 툴팁 안으로](D-540-board-guide-below.md) | 확정 |
| D-541 | [패드 버튼 그림 두 벌 (엑스박스 · 스팀덱) + 안내 글 패드판](D-541-pad-button-glyphs.md) | 확정 |
| D-542 | [큰 글자: 모든 글 12px 이상 (설정, 덱 기본 켬)](D-542-big-text-floor.md) | 확정 |
| D-543 | [터치: 탭 = 누르기, 누르고 있는 동안 = 올리기 (툴팁)](D-543-touch-input.md) | 확정 |
