# 23. 도전 과제 (B8)

최종 수정: 2026-11-29
관련: D-321 ④ · D-329 (목표 해금 10종), D-316 (숨은 채널), D-331, D-341 (27종 확정), D-502 (무한 75 · 100, 변이 붙은 보스, 스팀 등록표), D-504 (게임 안 도전 과제 판)

게임은 진행 파일(`Progress.txt` 의 `Ach=`)에 따로 남기고, 이룰 때 `PDSteam::UnlockAchievement` 로 스팀에 알린다. 지금 `PDSteam.cpp` 는 빈 구현이라 App ID 가 생기면 그 파일만 채운다. 앞 10개는 칩 대신 칵테일을 여는 목표 해금과 같은 조건이다. 확인은 저장할 때마다 한다 (판 끝 · 구매 · 숨은 채널 · 도감이 바뀔 때).

| # | 스팀 이름 | 이름 | 조건 | 숨김 | 목표 해금 칵테일 |
|---|---|---|---|---|---|
| 1 | ACH_CLEAR_30 | 첫 손님 배웅 | 30 모드 클리어 | | 풀하우스 펀치 (풀하우스 공격 ×2.25) |
| 2 | ACH_CLEAR_60 | 두 번째 잔 | 60 모드 클리어 | | 로열 플러시 (로열 · 스트레이트 플러시 공격 ×1.5 더) |
| 3 | ACH_CLEAR_100 | 마감까지 | 100 모드 클리어 | | 골든 플러시 (스트레이트 플러시 · 로열 위력 +60%, 예전 이름 하이 롤러 — 60 최종 보스와 겹쳐 바꿈, D-340) |
| 4 | ACH_FIRST_JOKER | 첫 조커 | 조커 처음 만들기 | | 조커스 와일드 (조커 위력 +30%) |
| 5 | ACH_FIRST_UPPER | 왕관의 무게 | 상위 조커 처음 만들기 | | 빅 조커 (조커 사거리 +30%) |
| 6 | ACH_ALL_JOKERS | 조커 수집가 | 기본 조커 10종 모두 만들기 | | 블루 블레이저 (합성 타워 공격 +30%) |
| 7 | ACH_LEVEL_30 | 늦은 밤의 고수 | 한 판에 레벨 30 | | 웰컴 드링크 (레벨업마다 목숨 +1) |
| 8 | ACH_KILLS_1000 | 천 명의 병정 | 한 판에 1,000마리 | | 바운티 헌터 (처치 경험치 +25%) |
| 9 | ACH_BOSSES_9 | 아홉 손님 상대 | 보스 9종 처치 (D-340, 예전 누적 10,000마리) | | 보스 킬러 (보스 피해 +40%) |
| 10 | ACH_RUNS_10 | 단골손님 | 10판 끝내기 | | 바텐더의 손 (손패 +1, 웨이브마다 카드 +1) |
| 11 | ACH_ENDLESS_75 | 끝나지 않는 밤 | 무한 모드 75웨이브 (D-502, 예전 150) | | |
| 12 | ACH_ENDLESS_100 | 새벽이 올 때까지 | 무한 모드 100웨이브 (D-502, 예전 200) | | |
| 13 | ACH_ROYAL_FLUSH | 로열 플러시 | 로열 스트레이트 플러시 만들기 | | |
| 14 | ACH_FIVE_CARD | 파이브 카드 | 파이브 카드 만들기 (와일드 카드 · 다시 채운 덱의 같은 카드, D-489) | | |
| 15 | ACH_ALL_HANDS | 족보 완성 | 족보 10종 모두 만들어 보기 | | |
| 16 | ACH_FUSE_MAX | 최고 합성 | 합성 Lv4 | | |
| 17 | ACH_UPPERS_10 | 상위 조커 열 장 | 상위 조커 10종 발견 | | |
| 18 | ACH_ALL_UPPERS | 상위 조커 도감 완성 | 상위 조커 30종 발견 | | |
| 19 | ACH_CHARMS_30 | 칵테일 서른 잔 | 칵테일 30종 열기 | | |
| 20 | ACH_ALL_CHARMS | 모든 칵테일 | 칵테일 62종 열기 (D-519 덱 칵테일 2종 포함, 둘은 처음부터 열림) | | |
| 21 | ACH_UPGRADE_MAX | 영구 강화 끝 | 영구 강화 8종 모두 20레벨 | | |
| 22 | ACH_SECRET_CHANNEL | 숨은 채널 | 채널 TV 다이얼을 빠르게 7번 | **숨김** | |
| 23 | ACH_RUNS_50 | 바의 터줏대감 | 50판 끝내기 | | |
| 24 | ACH_TOTAL_KILLS_100K | 십만 명의 병정 | 모든 판 합쳐 100,000마리 | | |
| 25 | ACH_ALL_BOSSES | 모든 손님 상대 | 일반 보스 19종 모두 처치 (D-337) | | |
| 26 | ACH_ALL_FINAL_BOSSES | 마지막 손님 셋 | 최종 보스 셋(바운서 · 하이롤러 · 더 하우스) 처치 | | |
| 27 | ACH_MUTANT_BOSS | 변이 손님 | 변이가 붙은 보스 처치 (D-502, 예전 '변이 셋' 무한 300웨이브 뒤). 100 모드 85 · 90 · 95웨이브, 무한 85웨이브부터 나온다 | | |

게임 안에서 보기 (D-504): 도감 책자(J)의 다섯째 탭 '도전 과제', 시작 화면 잠금 해제 책자의 넷째 탭. 아이콘 · 이름 · 설명 · 진행(`23 / 30`) · 앞 10개 보상 칵테일. 숨은 22번은 이루기 전 `???`. 달성 알림에도 아이콘. 알림 자리는 오른쪽 아래, 손패 오른쪽 빈자리 (D-506). 아이콘은 `Content/UIArt/ach_XX(_off).png` (여기 `DOC/assets/achievements/` 의 복사본).

보스 과제 3종(25~27)은 보스 확장(D-335) 때 더했다. 도감 보스 판에 만난 · 잡은 보스가 남는다 (D-337).

무한 업적(11 · 12 · 27)을 D-502 에서 낮춘 까닭: 무한은 15웨이브 뒤 적 체력이 웨이브마다 ×1.19 (D-499) 이고 봇은 중앙 63웨이브에서 끝난다 (QA 39). 150웨이브는 63웨이브보다 체력이 약 360만 배라 영구 강화(레벨에 비례)로 따라갈 수 없었다. 근거: 프로젝트 파일 `qa/41-qa-achievements.md`. 실제 달성 검증 · 지금 밸런스 현실성은 [QA 60](60-qa-achievements-all.md) (12/4).

## 스팀 등록표 (D-502)

Steamworks 관리 페이지 → 도전 과제에 아래대로 넣는다. API 이름은 코드 `PD::AchApiName` 과 같아야 한다 (시험 `Tests/core_test.cpp` 이 이름 겹침을 본다). 이름은 언어팩(`tools/lang/strings.tsv`)과 같은 글을 쓴다. 숨김은 22번 하나 (숨긴 업적은 이루기 전까지 이름 · 설명이 안 보인다). 진행률 통계(stat)는 쓰지 않는다 (게임이 진행 파일로 셈).

스팀 언어 코드: 한국어 `koreana`, 영어 `english`, 일본어 `japanese`, 간체 `schinese`, 번체 `tchinese`. 기본 언어는 영어.

### 이름

| # | API 이름 | koreana | english | japanese | schinese | tchinese |
|---|---|---|---|---|---|---|
| 1 | ACH_CLEAR_30 | 첫 손님 배웅 | Seeing Off the First Guest | 最初の客を見送って | 送走第一位客人 | 送走第一位客人 |
| 2 | ACH_CLEAR_60 | 두 번째 잔 | The Second Glass | 二杯目 | 第二杯 | 第二杯 |
| 3 | ACH_CLEAR_100 | 마감까지 | Until Closing Time | 閉店まで | 直到打烊 | 直到打烊 |
| 4 | ACH_FIRST_JOKER | 첫 조커 | First Joker | 初めてのジョーカー | 第一张小丑 | 第一張小丑 |
| 5 | ACH_FIRST_UPPER | 왕관의 무게 | Weight of the Crown | 王冠の重み | 王冠之重 | 王冠之重 |
| 6 | ACH_ALL_JOKERS | 조커 수집가 | Joker Collector | ジョーカーコレクター | 小丑收藏家 | 小丑收藏家 |
| 7 | ACH_LEVEL_30 | 늦은 밤의 고수 | Late Night Master | 深夜の達人 | 深夜高手 | 深夜高手 |
| 8 | ACH_KILLS_1000 | 천 명의 병정 | A Thousand Soldiers | 千人の兵士 | 一千名士兵 | 一千名士兵 |
| 9 | ACH_BOSSES_9 | 아홉 손님 상대 | Nine Guests Served | 9人の客の相手 | 招待九位客人 | 招待九位客人 |
| 10 | ACH_RUNS_10 | 단골손님 | Regular | 常連客 | 常客 | 常客 |
| 11 | ACH_ENDLESS_75 | 끝나지 않는 밤 | The Endless Night | 終わらない夜 | 无尽之夜 | 無盡之夜 |
| 12 | ACH_ENDLESS_100 | 새벽이 올 때까지 | Until Dawn | 夜明けまで | 直到黎明 | 直到黎明 |
| 13 | ACH_ROYAL_FLUSH | 로열 플러시 | Royal Flush | ロイヤル・フラッシュ | 皇家同花顺 | 皇家同花順 |
| 14 | ACH_FIVE_CARD | 파이브 카드 | Five of a Kind | ファイブカード | 五条 | 五條 |
| 15 | ACH_ALL_HANDS | 족보 완성 | Every Hand | 役コンプリート | 集齐牌型 | 集齊牌型 |
| 16 | ACH_FUSE_MAX | 최고 합성 | Top Fusion | 最高合成 | 最高合成 | 最高合成 |
| 17 | ACH_UPPERS_10 | 상위 조커 열 장 | Ten Upper Jokers | 上位ジョーカー10枚 | 十张高级小丑 | 十張高級小丑 |
| 18 | ACH_ALL_UPPERS | 상위 조커 도감 완성 | Upper Joker Codex | 上位ジョーカー図鑑完成 | 高级小丑图鉴完成 | 高級小丑圖鑑完成 |
| 19 | ACH_CHARMS_30 | 칵테일 서른 잔 | Thirty Cocktails | カクテル30杯 | 三十杯鸡尾酒 | 三十杯雞尾酒 |
| 20 | ACH_ALL_CHARMS | 모든 칵테일 | Every Cocktail | すべてのカクテル | 全部鸡尾酒 | 全部雞尾酒 |
| 21 | ACH_UPGRADE_MAX | 영구 강화 끝 | Fully Upgraded | 永久強化完了 | 永久强化完成 | 永久強化完成 |
| 22 | ACH_SECRET_CHANNEL | 숨은 채널 | Hidden Channel | 隠しチャンネル | 隐藏频道 | 隱藏頻道 |
| 23 | ACH_RUNS_50 | 바의 터줏대감 | Pillar of the Bar | バーの主 | 酒吧元老 | 酒吧元老 |
| 24 | ACH_TOTAL_KILLS_100K | 십만 명의 병정 | A Hundred Thousand Soldiers | 十万人の兵士 | 十万名士兵 | 十萬名士兵 |
| 25 | ACH_ALL_BOSSES | 모든 손님 상대 | Every Guest Served | すべての客の相手 | 招待所有客人 | 招待所有客人 |
| 26 | ACH_ALL_FINAL_BOSSES | 마지막 손님 셋 | The Last Three Guests | 最後の客3人 | 最后三位客人 | 最後三位客人 |
| 27 | ACH_MUTANT_BOSS | 변이 손님 | Mutant Guest | 変異した客 | 变异客人 | 變異客人 |

### 설명

1~10 은 게임 안 목표 글(`GoalText`)의 번역을 문장으로 다듬었다.

| # | koreana | english | japanese | schinese | tchinese |
|---|---|---|---|---|---|
| 1 | 30 모드를 클리어한다 | Clear 30 Mode | 30モードをクリアする | 通关30模式 | 通關30模式 |
| 2 | 60 모드를 클리어한다 | Clear 60 Mode | 60モードをクリアする | 通关60模式 | 通關60模式 |
| 3 | 100 모드를 클리어한다 | Clear 100 Mode | 100モードをクリアする | 通关100模式 | 通關100模式 |
| 4 | 조커를 처음 만든다 | Make your first joker | 初めてジョーカーを作る | 首次制作小丑 | 首次製作小丑 |
| 5 | 상위 조커를 처음 만든다 | Make your first upper joker | 初めて上位ジョーカーを作る | 首次制作高级小丑 | 首次製作高級小丑 |
| 6 | 기본 조커 10종을 모두 만든다 | Make all 10 basic jokers | 基本ジョーカー10種をすべて作る | 制作全部10种基础小丑 | 製作全部10種基礎小丑 |
| 7 | 한 판에 레벨 30을 찍는다 | Reach level 30 in one run | 1回のプレイでレベル30に到達する | 单局达到30级 | 單局達到30級 |
| 8 | 한 판에 적 1,000마리를 처치한다 | Defeat 1,000 enemies in one run | 1回のプレイで敵を1,000体撃破する | 单局击败1,000个敌人 | 單局擊敗1,000個敵人 |
| 9 | 서로 다른 보스 9종을 처치한다 | Defeat 9 different bosses | 異なるボスを9種撃破する | 击败9种不同的首领 | 擊敗9種不同的首領 |
| 10 | 10판을 끝낸다 | Finish 10 runs | 10回プレイを終える | 完成10局 | 完成10局 |
| 11 | 무한 모드에서 75웨이브에 이른다 | Reach wave 75 in Endless Mode | エンドレスモードでウェーブ75に到達する | 在无尽模式中到达第75波 | 在無盡模式中到達第75波 |
| 12 | 무한 모드에서 100웨이브에 이른다 | Reach wave 100 in Endless Mode | エンドレスモードでウェーブ100に到達する | 在无尽模式中到达第100波 | 在無盡模式中到達第100波 |
| 13 | 로열 스트레이트 플러시를 만든다 | Make a Royal Straight Flush | ロイヤルストレートフラッシュを作る | 组成皇家同花顺 | 組成皇家同花順 |
| 14 | 파이브 카드를 만든다 | Make a Five of a Kind | ファイブカードを作る | 组成五条 | 組成五條 |
| 15 | 족보 10종을 모두 만들어 본다 | Make all 10 poker hands | 役10種をすべて作る | 组成全部10种牌型 | 組成全部10種牌型 |
| 16 | 타워를 레벨 4까지 합성한다 | Fuse a tower up to level 4 | タワーをレベル4まで合成する | 将塔合成至4级 | 將塔合成至4級 |
| 17 | 상위 조커 10종을 발견한다 | Discover 10 upper jokers | 上位ジョーカーを10種発見する | 发现10种高级小丑 | 發現10種高級小丑 |
| 18 | 상위 조커 30종을 모두 발견한다 | Discover all 30 upper jokers | 上位ジョーカー30種をすべて発見する | 发现全部30种高级小丑 | 發現全部30種高級小丑 |
| 19 | 칵테일 30종을 연다 | Unlock 30 cocktails | カクテルを30種解放する | 解锁30种鸡尾酒 | 解鎖30種雞尾酒 |
| 20 | 칵테일 62종을 모두 연다 | Unlock all 62 cocktails | カクテル62種をすべて解放する | 解锁全部62种鸡尾酒 | 解鎖全部62種雞尾酒 |
| 21 | 영구 강화 8종을 모두 20레벨까지 올린다 | Raise all 8 permanent upgrades to level 20 | 永久強化8種をすべてレベル20にする | 将全部8种永久强化升至20级 | 將全部8種永久強化升至20級 |
| 22 | 채널 TV 다이얼을 빠르게 7번 돌린다 | Turn the TV dial 7 times quickly | TVのダイヤルを素早く7回回す | 快速转动电视旋钮7次 | 快速轉動電視旋鈕7次 |
| 23 | 50판을 끝낸다 | Finish 50 runs | 50回プレイを終える | 完成50局 | 完成50局 |
| 24 | 모든 판을 합쳐 적 100,000마리를 처치한다 | Defeat 100,000 enemies across all runs | 全プレイ合計で敵を100,000体撃破する | 累计击败100,000个敌人 | 累計擊敗100,000個敵人 |
| 25 | 일반 보스 19종을 모두 처치한다 | Defeat all 19 regular bosses | 通常ボス19種をすべて撃破する | 击败全部19种普通首领 | 擊敗全部19種普通首領 |
| 26 | 최종 보스 셋(바운서 · 하이롤러 · 더 하우스)을 처치한다 | Defeat all three final bosses (Bouncer, High Roller, The House) | 最終ボス3体（バウンサー・ハイローラー・ザ・ハウス）を撃破する | 击败三位最终首领（保镖、豪赌客、庄家） | 擊敗三位最終首領（保鑣、豪賭客、莊家） |
| 27 | 변이가 붙은 보스를 처치한다 | Defeat a mutated boss | 変異したボスを撃破する | 击败变异首领 | 擊敗變異首領 |

26번의 최종 보스 이름은 언어팩(`바운서` · `하이롤러` · `더 하우스`) 번역과 같다.

### 아이콘

스팀은 업적마다 **이룸 · 못 이룸 그림 두 장**을 받는다. 못 이룸은 이룸 그림을 흑백 · 어둡게 한 것. 크기 · 형식은 등록할 때 Steamworks 안내를 따른다. 화풍은 [DOC/art](../art/README.md) 규칙(네온 바, 어두운 벽돌 바탕)을 따르고, 파일은 `DOC/assets/achievements/ach_XX.png` · `ach_XX_off.png` (XX = 번호 두 자리)로 둔다. 256 × 256 PNG, A 간판 스타일(벽돌 벽 위 네온 그림만, D-503). 다시 만들기: `python3 tools/neon/achievement_icons.py all DOC/assets/achievements A` (한눈에 보기: 번호 · 이름 · 조건이 같이 있는 [achievement-icons-labeled.png](../assets/images/achievement-icons-labeled.png)).

| # | 이름 | 달성 | 미달성 | 그림 |
|---|---|---|---|---|
| 1 | 첫 손님 배웅 | <img src="../assets/achievements/ach_01.png" width="64"> | <img src="../assets/achievements/ach_01_off.png" width="64"> | 문 앞 네온 "OPEN" 간판, 숫자 30 |
| 2 | 두 번째 잔 | <img src="../assets/achievements/ach_02.png" width="64"> | <img src="../assets/achievements/ach_02_off.png" width="64"> | 마티니 잔 두 개, 숫자 60 |
| 3 | 마감까지 | <img src="../assets/achievements/ach_03.png" width="64"> | <img src="../assets/achievements/ach_03_off.png" width="64"> | 꺼져 가는 "CLOSED" 네온, 숫자 100 |
| 4 | 첫 조커 | <img src="../assets/achievements/ach_04.png" width="64"> | <img src="../assets/achievements/ach_04_off.png" width="64"> | 조커 카드 한 장 |
| 5 | 왕관의 무게 | <img src="../assets/achievements/ach_05.png" width="64"> | <img src="../assets/achievements/ach_05_off.png" width="64"> | 왕관 쓴 조커 카드 |
| 6 | 조커 수집가 | <img src="../assets/achievements/ach_06.png" width="64"> | <img src="../assets/achievements/ach_06_off.png" width="64"> | 부채꼴로 편 조커 카드 열 장 |
| 7 | 늦은 밤의 고수 | <img src="../assets/achievements/ach_07.png" width="64"> | <img src="../assets/achievements/ach_07_off.png" width="64"> | 달과 시계 (새벽 3시), 숫자 30 |
| 8 | 천 명의 병정 | <img src="../assets/achievements/ach_08.png" width="64"> | <img src="../assets/achievements/ach_08_off.png" width="64"> | 카드병정 무리, 1,000 |
| 9 | 아홉 손님 상대 | <img src="../assets/achievements/ach_09.png" width="64"> | <img src="../assets/achievements/ach_09_off.png" width="64"> | 카드병정 보스 셋, 9 |
| 10 | 단골손님 | <img src="../assets/achievements/ach_10.png" width="64"> | <img src="../assets/achievements/ach_10_off.png" width="64"> | 바 의자 하나, 단골 컵 받침 |
| 11 | 끝나지 않는 밤 | <img src="../assets/achievements/ach_11.png" width="64"> | <img src="../assets/achievements/ach_11_off.png" width="64"> | 끝없이 이어지는 길과 밤하늘, 75 |
| 12 | 새벽이 올 때까지 | <img src="../assets/achievements/ach_12.png" width="64"> | <img src="../assets/achievements/ach_12_off.png" width="64"> | 창밖으로 동이 트는 바, 100 |
| 13 | 로열 플러시 | <img src="../assets/achievements/ach_13.png" width="64"> | <img src="../assets/achievements/ach_13_off.png" width="64"> | 같은 무늬 10 J Q K A |
| 14 | 파이브 카드 | <img src="../assets/achievements/ach_14.png" width="64"> | <img src="../assets/achievements/ach_14_off.png" width="64"> | 같은 숫자 카드 다섯 장 (와일드 하나) |
| 15 | 족보 완성 | <img src="../assets/achievements/ach_15.png" width="64"> | <img src="../assets/achievements/ach_15_off.png" width="64"> | 족보 메뉴판 |
| 16 | 최고 합성 | <img src="../assets/achievements/ach_16.png" width="64"> | <img src="../assets/achievements/ach_16_off.png" width="64"> | 레벨 4 별이 붙은 타워 카드 |
| 17 | 상위 조커 열 장 | <img src="../assets/achievements/ach_17.png" width="64"> | <img src="../assets/achievements/ach_17_off.png" width="64"> | 상위 조커 카드 열 장 |
| 18 | 상위 조커 도감 완성 | <img src="../assets/achievements/ach_18.png" width="64"> | <img src="../assets/achievements/ach_18_off.png" width="64"> | 상위 조커 도감 책 |
| 19 | 칵테일 서른 잔 | <img src="../assets/achievements/ach_19.png" width="64"> | <img src="../assets/achievements/ach_19_off.png" width="64"> | 칵테일 잔이 놓인 선반 반 칸 |
| 20 | 모든 칵테일 | <img src="../assets/achievements/ach_20.png" width="64"> | <img src="../assets/achievements/ach_20_off.png" width="64"> | 칵테일 잔이 꽉 찬 선반 |
| 21 | 영구 강화 끝 | <img src="../assets/achievements/ach_21.png" width="64"> | <img src="../assets/achievements/ach_21_off.png" width="64"> | 위쪽 끝까지 찬 강화 눈금 여덟 줄 |
| 22 | 숨은 채널 | <img src="../assets/achievements/ach_22.png" width="64"> | <img src="../assets/achievements/ach_22_off.png" width="64"> | 지직거리는 채널 TV (숨김) |
| 23 | 바의 터줏대감 | <img src="../assets/achievements/ach_23.png" width="64"> | <img src="../assets/achievements/ach_23_off.png" width="64"> | 이름 새긴 바 의자 |
| 24 | 십만 명의 병정 | <img src="../assets/achievements/ach_24.png" width="64"> | <img src="../assets/achievements/ach_24_off.png" width="64"> | 카드병정 큰 무리, 100,000 |
| 25 | 모든 손님 상대 | <img src="../assets/achievements/ach_25.png" width="64"> | <img src="../assets/achievements/ach_25_off.png" width="64"> | 카드병정 보스 아홉이 두 줄로, 19/19 |
| 26 | 마지막 손님 셋 | <img src="../assets/achievements/ach_26.png" width="64"> | <img src="../assets/achievements/ach_26_off.png" width="64"> | 바운서 · 하이롤러 · 더 하우스 실루엣 |
| 27 | 변이 손님 | <img src="../assets/achievements/ach_27.png" width="64"> | <img src="../assets/achievements/ach_27_off.png" width="64"> | 보라 네온 기운을 두른 보스 실루엣 |

## 클라우드 저장

코드 없이 Steamworks 의 **Steam Auto-Cloud** 로 한다. 올릴 파일: `Saved/SaveGames/` 아래 진행(`Progress.txt`) · 중단 저장 · 랭킹 파일 (윈도우 `%LOCALAPPDATA%/ProjectB/Saved/SaveGames`, 맥 `~/Library/Application Support/Epic/ProjectB/Saved/SaveGames` 쪽 — 패키지 뒤 실제 경로를 확인해서 Auto-Cloud 루트에 등록). 설정은 위의 `GameUserSettings.ini`(그래픽 · 음악 · 채널 · 곡)는 올리지 않는다(컴퓨터마다 다름).
