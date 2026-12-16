# 기획 문서

현재 게임: 포커 디펜스 (게임 이름 바 앨리스). 규칙의 기준은 [14-poker-defense.md](14-poker-defense.md) 이고, 그 뒤 결정은 [ADR](../adr/README.md) 에 있다.

| 문서 | 내용 |
|---|---|
| [00-project-charter.md](00-project-charter.md) | 프로젝트 개요, 확정 사항 |
| [14-poker-defense.md](14-poker-defense.md) | 포커 디펜스 규칙과 버전별 변화 (중심 문서) |
| [balance-sim-results.md](balance-sim-results.md) | 봇 밸런스 시뮬레이션 결과 모음 (최신 결과, 낡은 결과 표시, 빈 곳, 다음 측정) |
| [16-skill-tree.md](16-skill-tree.md) | 스킬 트리와 골드 강화 |
| [17-modes-and-progression.md](17-modes-and-progression.md) | 모드(30 · 60 · 100 · 무한)와 판 밖 성장 |
| [18-upper-jokers.md](18-upper-jokers.md) | 상위 조커 30종 |
| [19-potions-jokers-list.md](19-potions-jokers-list.md) | 묘약 · 조커 기능 목록 |
| [25-joker-recipe-tiers.md](25-joker-recipe-tiers.md) | 조커 조합법 개편: 뽑기 난이도에 따라 재료 2 · 3 · 4개 (확정, D-487) |
| [26-qa-joker-recipe-d487.md](26-qa-joker-recipe-d487.md) | QA 보고서: 조합법 개편 · 발사체 차별화 뒤 검증 (문제 목록 · 추천) |
| [29-qa-joker-not-wild-d489-d490.md](29-qa-joker-not-wild-d489-d490.md) | QA 보고서: 조커 만능 제거 · 모자 장수 · 스타 · 할리퀸 조정 뒤 검증 (난이도 붕괴 원인 · 상위 조커) |
| [30-joker-power-after-d489.md](30-joker-power-after-d489.md) | 만능 제거 뒤 조커 힘 되돌리기 A·B·C 비교 → B (조커 덤 상향, 확정, D-491) |
| [31-qa-joker-bonus-d491.md](31-qa-joker-bonus-d491.md) | QA 보고서: 조커 덤 상향(D-491) 2.0 · 3.0 · 4.0 측정, 덤만으로 안 되는 이유 (겹친 족보 곱 · 체력 곡선) |
| [32-joker-rebalance-or-revert.md](32-joker-rebalance-or-revert.md) | 만능 제거 유지 + 모드 체력 재조정 vs 되돌리기 → 유지 (확정, D-492) |
| [33-qa-mode-growth-d492.md](33-qa-mode-growth-d492.md) | QA 보고서: 체력 재조정(D-492) 검증, 모드별 체력 증가율 맞춘 값 (30 1.43 · 60 1.185 · 100 1.105 · 무한 1.18) |
| [34-qa-mode-growth-d493.md](34-qa-mode-growth-d493.md) | QA 보고서: 새 목표(D-493) 체력 증가율 30 1.28 · 60 1.165 · 100 1.105 |
| [35-qa-joker-spec-before-leveling.md](35-qa-joker-spec-before-leveling.md) | QA 보고서: 조커 · 상위 조커 스펙 현황 (능력 · 레벨 · 판 몫 · 제작 빈도), 레벨링 테스트 제안 |
| [36-feed-shared-xp.md](36-feed-shared-xp.md) | 먹이기: 판 아무 족보나 먹이고 모든 조커가 경험치 (D-494), (a) 각자 vs (b) 나눔 시제. 7절 처치 경험치도 함께 (D-497) |
| [37-qa-feed-shared-leveling.md](37-qa-feed-shared-leveling.md) | QA 보고서: 먹이기 공유(D-494) 뒤 난이도 재확인 (60 1.17 · 100 1.11), 레벨링 갈래 (상한 · 레벨당 위력 · 곡선 · 처치 경험치 나눔) |
| [38-qa-kill-xp-shared-d497.md](38-qa-kill-xp-shared-d497.md) | QA 보고서: 처치 경험치 공유(D-497) 뒤 체력 증가율 30 1.37 · 60 1.19 · 100 1.1225, 조커 평균 레벨 14.5 |
| [39-qa-endless-and-bugs.md](39-qa-endless-and-bugs.md) | QA 보고서: 무한 생존 (1.18 = 중앙 68웨이브, 1.19 권장 = 63), 조합 · 먹이기 불변식 검사 194판 어긋남 0, 바다코끼리와 목수 ★ 누락 버그 |
| [40-qa-recheck-d499.md](40-qa-recheck-d499.md) | QA 보고서: 바다코끼리 ★ · 무한 1.19 (D-499) 뒤 재측정, 30 96% · 60 75% · 100 32% · 무한 중앙 63.5, 값 그대로 |
| [47-qa-upper-joker-chance.md](47-qa-upper-joker-chance.md) | QA 보고서: 상위 조커 30종 조합 가능 확률 (재료 같이 있음 · 맞닿음 · ★ 레벨), 16종은 재료(광대 · 모자 장수 · 스타)가 안 나와 0%, 다시 재는 법 `tools/sim/upper_chance.sh` |
| [48-qa-merge-anywhere-d514.md](48-qa-merge-anywhere-d514.md) | QA 보고서: 판 어디서나 합치기 (D-514 · D-515) 뒤 클리어 30 95% · 60 94% · 100 92% · 무한 74 (목표 초과), 원인 대부분 같은 조커 합치기, ×1.3 겹침 몫은 작음, ★ 는 레벨 때문에 감소 |
| [49-merge-rebalance-star-skills.md](49-merge-rebalance-star-skills.md) | 기획안 (확정 D-516 · D-517): 같은 조커 합치기 ×1.1 · 레벨 평균, 상위 ×1.5 · ★ ×1.8 레벨 조건 없음, ★ 레벨 10 · 30 스킬 22개 |
| [50-deck-suit-cocktails.md](50-deck-suit-cocktails.md) | 기획안 (확정 D-519): 덱에 문양을 더하는 칵테일 2종 (더블 샷 = 13장 추가 · 블렌드 = 13장 바꾸기, 마신 뒤 문양 고르기), 남은 장수 표시 · 시너지 · 족보 배수 대략 값 · 밸런스 순서 |
| [51-qa-overall-d514-d519.md](51-qa-overall-d514-d519.md) | QA 보고서: 오늘 바뀐 것 전반 (D-514 ~ D-519). 멈춤 0 · 시험 통과 · 5개 언어 이상 없음. P1 덱 칵테일을 먼저 마시면 100 모드 34 → 24%, P1 광대 · 모자 장수 · 스타 상위 16종 여전히 0 ~ 2%, ★ 게임체인저 약함. 5절: D-521 덤 ×1.2 뒤 100 모드 29% (×1.25 · ×1.3 도 같음, ×1.2 유지 추천) |
| [53-rare-joker-recipes.md](53-rare-joker-recipes.md) | 확정 D-523: 광대 · 모자 장수 · 스타 레시피를 트리플 둘 · 풀하우스 둘 · 포카드+풀하우스로. 족보 규칙은 그대로, 상위 16종 중 9종이 100 모드 4 ~ 29% 로 열림 |
| [54-qa-recipe-brand-d522-d523.md](54-qa-recipe-brand-d522-d523.md) | QA 보고서: D-523 레시피 뒤 광대 48 · 모자 장수 35 · 스타 20% (100), 클리어 99 · 69 · 30% · 무한 62 (목표 유지), ★ 게임체인저 +12%p. 여왕의 낙인 갈래 0 ~ 3%, 0.5% 유지 추천 |
| [55-qa-deck-cocktail-before-after.md](55-qa-deck-cocktail-before-after.md) | QA 보고서: 더블 샷 · 블렌드 있음 / 없음 720판. 규칙 버그 0 (무작위 시험 90만 단계), 클리어 99 · 69 · 32% · 무한 62 (차이 잡음 범위), 조커 레벨 속도 그대로, ★ 3 ~ 4웨이브 일찍. P2 광대 66 → 48% (100) |
| [57-qa-deck-cocktail-instant-d524.md](57-qa-deck-cocktail-instant-d524.md) | QA 보고서: 더블 샷 · 블렌드 즉시 보상 + 반복 (D-524) 1,080판. 버그 0, 클리어 98 · 68 · 34% · 무한 60.7 (목표 안, 10% 유지), 희귀 족보 그대로, P2 광대 68 → 41% (100) 더 커짐 |
| [66-qa-full-main-1205.md](66-qa-full-main-1205.md) | QA 보고서: 최신 main 전체 QA (12/5, #251). 새 버그 0, 다리 족보 · 업적 알림 · 더블 샷 · 블렌드 · 알림 위치 화면 확인 끝, 처음 상태 봇 30 97 · 60 53 · 100 7%, 무한 중앙 69, 촬영 인자 -pdqa |
| [62-qa-endless-growth-d532.md](62-qa-endless-growth-d532.md) | QA 보고서: 무한 체력 1.2 (D-532) 머지 뒤. 무한 봇 강화 0 중앙 70 · 20 78 · 40 85.5 · 80 94 · 150 110, 100웨이브 40 3% · 80 25% · 150 100%. 30 · 60 · 100 은 같은 씨앗 결과 똑같음, 버그 0 |
| [60-qa-achievements-all.md](60-qa-achievements-all.md) | QA 보고서: 업적 27종 실제 달성 (#219). 규칙상 27종 다 됨 (시험 Tests/qa/ach_qa.cpp), 알림 버그 #220 · #221 · #222, 무한 100 은 강화 150 에서도 20% → 기획 판단 (추천 무한 85) |
| [59-system-requirements.md](59-system-requirements.md) | 안 (실측 QA #202 뒤 확정): 상점 최소 · 권장 사양 윈도우 (최소 GTX 1050 Ti 4 GB · 8 GB) · 맥 (M1 · macOS 14), 엔진 무게 검토 (루멘 · 나나이트 · VSM 끔), 영어 칸 문구, 측정 방법 · 여유 배수 판단 |
| [58-mac-release-prep.md](58-mac-release-prep.md) | 확정 (D-526): 맥 버전 2/18 같이 출시. 애플 개발자 $99/년 · Developer ID 서명 · 공증, 애플 실리콘 전용 · macOS 14+, 맥 디포 · 사양 · QA 목록, 임씨 할 일, 2월 일정에 넣기 |
| [61-steam-deck-mobile-plan.md](61-steam-deck-mobile-plan.md) | 순서 확정 D-531 (덱 → 맥 → 아이폰 → 안드로이드): 스팀덱 Verified (패드 스냅 커서 · 글자 12px · 버튼 그림, 약 6주, 4월 신청) → 모바일 iOS · 안드로이드 (폰 전용 가로 배치 · 터치 · 성능 · 무료 체험 + 잠금 해제, iOS 8월 초 · 안드로이드 9월 중순), 남은 결정 6개 |
| [63-joker-recipe-window.md](63-joker-recipe-window.md) | 확정 (D-535): 조커 레시피 창 (Tab · 패드 R3 · 메뉴판 [레시피] 단추, 웨이브 중 멈춤, 기본 10 · 상위 30, 판에 있는 재료 ✓). 목표 고정은 뺌 |
| [65-overlap-hands.md](65-overlap-hands.md) | 확정 (D-537): 겹치는 족보 인정 (D-097 새 카드 규칙). 다리 족보 C (임씨 장면 J♥-J♠ 원 페어 인정, 부분 족보는 그대로), 봇 875판 클리어율 · 조커 확률 잡음 안. 모두 인정 A 는 모자 장수 · 방울 · 할리퀸 붕괴 |
| [56-deck-cocktail-instant-repeat.md](56-deck-cocktail-instant-repeat.md) | 확정 (D-524): 더블 샷 · 블렌드를 칸 안 쓰는 즉시 보상으로, 첫 창 보장 + 그 뒤 창마다 10%, 겹침 (더블 샷 3번 · 한 문양 3/4 상한), 덤 ×1.2 없앰, 족보 배수 대략 값 |
| [27-joker-not-wild.md](27-joker-not-wild.md) | 조커는 족보에 안 들어간다 (만능 제거) + 시작 자리바꿈 2번 (확정, D-489) |
| [28-hatter-star-harlequin.md](28-hatter-star-harlequin.md) | 모자 장수 · 스타 성능 상향 + 행운의 한 장(스트레이트 플러시 노림), 할리퀸 투 페어 (확정, D-490) |
| [22-bosses.md](22-bosses.md) | 보스 확장 |
| [23-achievements.md](23-achievements.md) | 도전 과제 |
| [21-bar-alice.md](21-bar-alice.md) | 게임 이름과 세계관 (바 앨리스) |
| [03-steam-release.md](03-steam-release.md) | Steam 출시 계획과 체크리스트 |
| [43-korea-rating-research.md](43-korea-rating-research.md) | 한국 등급분류(심의) · 한국어 출시 조사: 한국어 넣고 GCRB 등급 받기 추천 (약 18만~36만원, 15일) |
| [44-next-fest-demo.md](44-next-fest-demo.md) | (보류, 데모 안 냄 D-513) 넥스트 페스트 데모 범위: 별도 무료 데모 앱, 30 모드만, 상위 조커 험프티 덤프티 · 바다코끼리와 목수, 잠김 표시 · 종료 화면 · 개발 항목 (D-507) |
| [45-release-schedule-feb-2027.md](45-release-schedule-feb-2027.md) | 2027년 2월 정식 출시 일정표 (D-512): 12월 말~1/5 출시 예정 공개, 추천 출시일 2/18, 데모 없음(D-513), 임씨 할 일 날짜 |
| [46-steam-store-page.md](46-steam-store-page.md) | 스팀 상점 페이지 시안: 짧은 설명 · 상세 설명(한 · 영), 태그 20, 스크린샷 10장 목록, 45초 트레일러 콘티, 사양 · 언어 · 데모 페이지 문구 |
| [67-promo-shorts.md](67-promo-shorts.md) | 홍보용 세로 쇼츠 기획 (시안): 첫 묶음 5편, 편별 콘티 · 첫 2초 훅, 세로 담는 법, 만드는 법 (이슈 #275) |
| [68-license-review.md](68-license-review.md) | QA: 출시 전 라이선스 전체 검토 (12/16, #277). 살 유료 라이선스 없음, 언리얼 로열티 $1M 까지 0원 · 출시 신고서 필요, 스팀 AI 설문, 시안 그림 출처 확인 필요 |
| [04-roadmap.md](04-roadmap.md) | 로드맵과 다음 단계 |
| [20-sales-review.md](20-sales-review.md) | 판매 점검 2차 |
| [24-review-1116.md](24-review-1116.md) | 2026-11-16 작업 점검 메모 |

지난 기획(테트리스 포커, 스택 포커, 발라트로 역기획, 규칙 카드 등)은 [DOC/archive](../archive/README.md).
