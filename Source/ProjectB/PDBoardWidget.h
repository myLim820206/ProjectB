#pragma once

#include "CoreMinimal.h"
#include "Brushes/SlateColorBrush.h"
#include "Widgets/SCompoundWidget.h"
#include "PDCore.h"

struct FPDAtlas;

// 포커 디펜스 화면 전체. 1280 x 720 기준 좌표로 그리고 창 크기에 맞춰 확대한다.
// 그래픽은 도형과 선뿐이고, 네온 빛번짐은 굵고 옅은 선 위에 가늘고 밝은 선을 겹쳐 흉내 낸다 (DOC/art/15-art-style.md).
// Slate 이펙트(빛줄기, 파티클, 파동, 별빛, 몸 조각, 흔들림, 배너)는 이 위젯이 그리고, 나이아가라 월드 이펙트는 요청만 쌓는다.
// 파일: PDBoardWidget.cpp 틱·입력 / PDBoardFx.cpp 이펙트 / PDBoardPaint.cpp 그리기 / PDBoardDraw.h 그리기 도우미
class SPDBoardWidget : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SPDBoardWidget) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	// 쇼츠 촬영 (-pdshort, PDBoardShort.cpp): 게임 모드가 이 동안 게임 소리를 녹음한다 (AudioMixer 출력 녹음)
	bool ShortRecording() const { return ShortT >= 0.f && !bShortDone; }
	bool ShortFinished() const { return bShortDone; }
	int32 ShortJokerId() const { return ShortJoker; }
	// -pdshortframes: 실시간 녹화 대신 게임이 1/60초씩 한 장씩 그리고, 게임 모드가 그 프레임과 효과음을 파일로 쓴다 (PDShortCapture.cpp)
	bool ShortFrames() const { return bShortFrames; }
	float ShortTime() const { return ShortT; }

	virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InDeltaTime) override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override; // 빠른 두 번째 클릭도 클릭으로 (숨은 채널 7번 등)
	virtual FReply OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override; // 잠금 해제 쪽 넘기기 (D-261), 트리 확대 (D-376)
	virtual FReply OnTouchGesture(const FGeometry& MyGeometry, const FPointerEvent& GestureEvent) override; // 트랙패드 두 손가락 스크롤 (#195): 쪽 넘기기는 모아서 한 쪽씩, 확대는 움직인 만큼
	virtual FReply OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override; // 트리 끌기 끝 (D-376)
	// 터치 (D-543, 스팀덱 화면): 탭 = 왼쪽 클릭 (손을 뗄 때), 누르고 있는 동안 = 마우스 올리기 (툴팁), 끌기 = 올린 채 옮기기 · 트리 옮기기. 손을 떼면 올리기를 끈다
	virtual FReply OnTouchStarted(const FGeometry& MyGeometry, const FPointerEvent& TouchEvent) override;
	virtual FReply OnTouchMoved(const FGeometry& MyGeometry, const FPointerEvent& TouchEvent) override;
	virtual FReply OnTouchEnded(const FGeometry& MyGeometry, const FPointerEvent& TouchEvent) override;
	virtual FReply OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent) override; // 패드 스틱 · 트리거 (D-533, PDBoardPad.cpp)
	virtual FCursorReply OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const override; // 패드로 조작하는 동안은 윈도우 마우스 커서를 숨긴다 (D-533)

	// 게임이 낸 소리를 꺼내 간다 (게임 모드가 매 프레임 재생)
	std::vector<PD::FPDSoundEvent> TakeSounds()
	{
		std::vector<PD::FPDSoundEvent> Out;
		Out.swap(Game.Sounds);
		return Out;
	}

	// 월드 이펙트 층 (D-092): 판 뒤 3D 월드에서 나이아가라로 재생할 이펙트 요청.
	// 위치는 "화면 가운데를 0으로 한 판 좌표(px)", 아래가 +Y. 게임 모드가 정사영 카메라로 1 월드 단위 = 판 1px 로 맞춘다
	// Hit·Death 는 공통, Imp* 는 발사체 무리별 타격 (D-094), 그 뒤는 그 밖의 사건 (D-100). 순서는 게임 모드의 에셋 이름 표와 같다
	enum class EWorldFx : uint8 { Hit, Death, ImpSpark, ImpBlast, ImpFrost, ImpZap, ImpGlitter, ImpStarburst,
		Muzzle, Crit, Splash, Place, Synergy, Fuse, JokerFuse, Leak, Count };
	struct FWorldFx
	{
		EWorldFx Kind;
		FVector2f Pos;
		FLinearColor Col;
		float Scale; // 맞음·타격: 위력 (1~6), 죽음: 몸 크기 (작은 적 0.7, 보스 4), 총구: 레벨, 치명타: 횟수, 범위: 반지름 칸, 족보: 1 + 점수/40, 합성: 새 레벨
		FVector2f Dir; // 판 좌표 방향 (단위 벡터, 아래가 +Y). 원뿔로 튀는 이펙트가 쓴다
	};
	TArray<FWorldFx> TakeWorldFx()
	{
		TArray<FWorldFx> Out;
		Swap(Out, WorldFx);
		return Out;
	}
	// 정사영 카메라 폭 (월드 단위 = 판 px). 창 전체 폭을 판 배율로 나눈 값
	float GetWorldViewWidth() const { return ViewSize.X / FMath::Max(0.01f, ViewScale); }

	// 소리 크기 0~1 (설정에서 끄면 0). 게임 모드가 소리마다 곱한다 (D-110)
	float GetVolume() const { return Settings.bSound ? Settings.Volume : 0.f; }
	float GetMusicVolume() const { return Settings.bSound && !bShortMute ? Settings.MusicVolume : 0.f; } // bShortMute: 쇼츠 촬영 (설정은 건드리지 않는다: 저장되면 안 되니까) // 배경 음악 (D-117)
	int32 JukeTrack = 0;                   // 주크박스 곡 (D-319, 설정에 저장). 인게임 음악 = 재즈 JukeTrack 번
	void JukeStep(int32 Dir);              // 곡 넘기기 (주크박스 ◀ ▶ · 설정)
	float JukeSwitchAt = -10.f;            // 곡을 바꾼 때 (레코드가 빠졌다 들어가는 0.7초)
	int32 JukeSwitchDir = 1;
	bool WantMenuMusic() const { return Game.Phase == PD::EPDPhase::Title || Game.Phase == PD::EPDPhase::Clear; } // 시작 · 클리어 화면은 메뉴 음악 (D-264)
	bool WantBossMusic() const { return Game.Phase == PD::EPDPhase::Wave && Game.NextBossWave() == Game.Wave; } // 보스 웨이브 동안은 보스 음악 (D-188)

	// 메뉴의 [게임 종료]. 게임 모드가 채운다 (월드가 있어야 PIE·패키지 모두 바르게 끝낼 수 있어서)
	TFunction<void()> OnQuit;

private:
	struct FCanvas; // 그리기 도우미 (PDBoardDraw.h)
	void PaintAll(FCanvas& C, FCanvas& F) const; // C = 고정 화면, F = 흔들림을 받는 판
	void PaintField(FCanvas& F, bool bStatic) const; // 판, 족보 장판, 타워, 적. bStatic: 캐시되는 정적 층만 / 아니면 움직이는 층만 (D-137)
	void PaintShots(FCanvas& F) const;     // 날아가는 발사체
	void PaintEffects(FCanvas& F) const;   // 빛줄기, 별빛, 몸 조각, 파동, 파티클
	void PaintBoardUi(FCanvas& F) const;   // 족보 이름표, 합성·먹이기·조커 버튼, 타워 정보, 떠오르는 글자, 배너
	void PaintPanels(FCanvas& C) const;    // 손패, 오른쪽 상태 패널, 부적
	void PaintScreens(FCanvas& C) const;   // 부적 고르기, 조커 도감, 골드 강화 창
	void PaintTree(FCanvas& C) const;      // 스킬 트리 창
	void PaintHandGuide(FCanvas& C) const; // 왼쪽 족보 패널
	void PaintHud(FCanvas& C) const;       // 위쪽 상태 띠 (D-119)
	void PaintCloseButton(FCanvas& C, const FLinearColor& Col) const; // 도감·트리 창 닫기 버튼
	void PaintMenu(FCanvas& C) const;      // Esc 메뉴 창
	void MenuSelect(int32 Item);           // 메뉴 항목 실행
	void TitleSelect(int32 Item);          // 시작 화면 항목 실행 (D-153)
	// 랭킹 (D-168): 게임 오버마다 기록 하나 (웨이브·처치·최고 판 위력·날짜), 상위 20개를 Saved/SaveGames/Ranking.txt 에
	struct FRankEntry { int32 Wave = 0; int32 Kills = 0; float Power = 0.f; int64 Time = 0; int32 Mode = 3; }; // Mode = EPDMode (예전 기록은 무한)
	TArray<FRankEntry> Ranking;
	bool bRanking = false;                 // 랭킹 창
	int32 RankTab = 3;                     // 랭킹 탭 = 모드 (D-229, 0 30 · 1 60 · 2 100 · 3 무한)
	TArray<int32> RankList(int32 Mode) const; // 그 모드 기록 번호 (순위 순)
	// 모드 (D-229): 시작 화면 '게임 시작' → 모드 고르기 창. 30 을 깨면 60·무한, 60 을 깨면 100 이 열린다
	bool bModeSel = false;
	int32 ModeSel = 0;
	uint32 ModesCleared = 0;               // 클리어한 모드 (1 << EPDMode), 진행 파일에 저장
	uint32 DevModesOpen = 0;               // 개발 빌드 -pdunlock: 모드 · 강화 상한만 화면에서 연다. 저장 · 도전 과제 · 목표에는 안 들어간다 (#222)
	uint32 ModesOpenMask() const { return ModesCleared | DevModesOpen; }
	int32 UpgCap() const { return (ModesOpenMask() >> (int32)PD::EPDMode::W100) & 1u ? PD::UpgradeMaxCleared : PD::UpgradeMax; } // 영구 강화 상한 (D-238)
	bool ModeOpen(int32 M) const;
	void StartMode(int32 M);
	void PaintModeSel(FCanvas& C) const;
	// 넥스트 페스트 데모 (D-507, PDBoardDemo.cpp): 정식판 안내 창 (잠긴 것을 눌렀을 때) · 데모 종료 화면 (판 끝 결과 화면 다음). 정식판에서는 늘 -1
	bool bCleanShot = false;               // 시험용 촬영(-pdearly): 배속 표시를 숨기고 마우스를 화면 밖에
	// 스팀 상점 촬영 (-pdshowcase, PDBoardShowcase.cpp, DOC/design/46): 봇이 30 모드를 진행하며 장면마다 스크린샷. 개발 빌드만
	bool bShowcase = false;                // 켜지면 진행 저장 안 함
	float ShowT = -1.f, ShowActT = 0.f, ShowWaveT = 0.f, ShowRewardT = 0.f, ShowEndT = 0.f, ShowPendingT = 0.f;
	int32 ShowShotN = 0, ShowWaveShot = -1, ShowBossShot = -1, ShowFeedWave = -10, ShowJokerWave = -10;
	bool bShowFused = false, bShowRewardShot = false, bShowEndShot = false;
	const TCHAR* ShowPending = TEXT("");
	void TickShowcase(float InDeltaTime);
	bool ShowAct();
	void ShowShot(const TCHAR* Scene);
	// 홍보 쇼츠 촬영 (-pdshort=N, PDBoardShort.cpp, DOC/design/67): 조커 한 종을 판에 세워 만들기 · 능력 장면. 개발 빌드만
	float ShortT = -1.f, ShortNextT = 0.f;
	float ShortClearShowT = -1.f; // 쇼츠: 이 시각(ShortT)까지 클리어 화면을 늦춘다 (보스 터지는 모습을 보이게, 12/30 7차)
	float ShortTimeScale = 1.f; // 고정 프레임 촬영의 느린 화면: 한 프레임에 게임이 1/60 × 이만큼 간다 (ShortT 는 영상 시각 그대로, 12/30 6차)
	double ShortStartSec = 0.0;
	int32 ShortJoker = -1, ShortSpot = -1, ShortStep = 0, ShortSupportN = 0;
	bool bShortDone = false, bShortMute = false, bShortFrames = false;
	void TickShort(float InDeltaTime);
	void ShortStage();
	void ShortCraft();
	bool ShortPlaceSupport();
	std::vector<int32> ShortSpots() const;
	void ShortMark(const TCHAR* Name);
	void ShortStageRule();
	bool TickShortRule();
	void ShortStageTrailer(int32 Scene);
	void TickShortTrailer();
	int32 DemoCard = -1;                   // -1 없음, 0 정식판 안내 창, 1 데모 종료 화면
	bool bDemoCleared = false;             // 종료 화면 위에 '30 모드 클리어!'
	void OpenDemoCard(int32 Kind);
	int32 DemoBtnCount() const { return DemoCard == 1 ? 3 : 2; }
	int32 DemoBtnKind(int32 I) const { return DemoCard == 1 ? I : I == 0 ? 0 : 2; } // 0 위시리스트, 1 다시 하기, 2 나가기 · 닫기
	FVector2f DemoBtnPos(int32 I) const;
	FVector2f DemoWishPos() const;         // 시작 화면 작은 '정식판 위시리스트' 버튼
	static constexpr float DemoWishW = 300.f, DemoWishH = 34.f;
	void DemoAction(int32 Kind);
	void DemoCardClick(FVector2f P, bool bRight);
	void DemoCardKey(const FKey& K);
	void PaintDemoCard(FCanvas& C) const;
	void PaintDemoTitleWish(FCanvas& C) const;
	static void DemoLock(FCanvas& C, float CX, float Y, const FLinearColor& Col, float S = 1.f); // 자물쇠 그림 (Y = 고리 위 끝)
	int32 NewlyOpened = -1;                // 방금 클리어로 열린 모드 (클리어 화면 안내, -1 = 없음)
	// 영구 강화 (D-230): 판이 끝나면 칩, 시작 화면 '영구 강화'에서 8종을 칩으로 올린다 (진행 파일에 저장)
	int32 MetaChips = 0;
	int32 LastChips = 0;                   // 방금 끝난 판에서 받은 칩
	int32 LastBonus = 0;                   // 그중 모드 첫 클리어 덤 (D-321)
	PD::FPDAchStats GoalStats;             // 목표 해금 (D-321 ④) · 도전 과제 (B8) 진행: 판 수 · 누적 처치 · 최고 레벨 · 최고 처치 · 족보 · 합성 레벨 · 무한 최고 (진행 파일), 모드 · 도감은 따로 있는 값으로 채운다
	uint32 AchBits = 0;                    // 이룬 도전 과제 (1 << EPDAch, 진행 파일)
	TArray<int32> AchToast;                // 화면 위에 띄울 새 도전 과제 (맨 앞이 지금)
	float AchToastT = 0.f;
	float AchToastDur = 3.2f;              // 지금 알림 한 장의 시간: 줄이 길면(셋 이상) 2초로 줄인다 (#222)
	bool AchToastCorner() const;           // 판 끝 · 시작 화면 · 덮는 창이 떠 있으면 화면 오른쪽 아래 구석에 (#220)
	void CheckAchievements();              // 이룬 도전 과제를 남기고 스팀에 알린다 (PDSteam)
	void PaintAchToast(FCanvas& C) const;
	TArray<int32> NewGoals;                // 방금 이룬 목표 (영수증 줄)
	TArray<FString> NowAffordable;         // 이번 판으로 새로 살 수 있게 된 것 (영수증 아래, 3개까지)
	void SyncGoalStats();                  // 도감 · 모드 값을 GoalStats 로
	int32 ApplyGoals();                    // 이룬 목표의 칵테일을 연다 (새로 이룬 목표 수)
	TArray<FString> AffordableNames() const; // 지금 칩으로 살 수 있는 잠긴 것 이름 (칵테일 · 조커 · 상위 조커)
	void PaintRunUnlocks(FCanvas& C, float Y) const; // 판 끝 영수증 아래: 이룬 목표 · 이제 살 수 있어요
	bool MetaBuy(int32 U, int32 N);        // N레벨까지 살 수 있는 만큼 (산 레벨이 있으면 true)
	// 잠금 해제 (D-239): 시작 화면 메뉴. 칵테일·조커를 하나씩 칩으로
	bool bUnlock = false;
	int32 UnlockTab = 0;                   // 0 칵테일, 1 조커, 2 상위 조커 (D-261)
	int32 UnlockPage = 0;                  // 가운데 판의 쪽 (한 쪽 30줄)
	int32 UnlCount(int32 Tab) const;
	int32 UnlPages() const;
	int32 UnlTabs() const { return bCodex ? 4 : 3; } // 도감은 보스 판까지 넷 (D-337), 잠금 해제는 셋
	int32 UnlSideTab(int32 Side) const { if (UnlTabs() == 4) return (UnlockTab + (Side == 0 ? 3 : 1)) % 4; return Side == 0 ? (UnlockTab == 0 ? 1 : 0) : (UnlockTab == 2 ? 1 : 2); } // 양옆 작은 판이 보여 주는 탭
	uint32 SavedBossKilled = 0, SavedBossSeen = 0;
	uint32 SavedHands = 0;                 // 족보 · 합성 · 변이 보스가 바뀌면 판 중에도 바로 저장 (#221)
	int32 SavedFuse = 0;
	bool bSavedMut = false;
	int32 UnlRowAt(FVector2f P) const;     // 마우스 아래 줄 = 항목 번호, 없으면 -1
	void UnlSetTab(int32 T) { UnlockTab = T; UnlockPage = 0; }
	void UnlFlip(int32 Dir) { UnlockPage = FMath::Clamp(UnlockPage + Dir, 0, UnlPages() - 1); }
	bool BuyCharm(int32 J);
	bool BuyJoker(int32 J);
	bool BuyUpper(int32 U);                // 상위 조커 (D-241): 재료 조커 둘이 열려 있어야
	void PaintUnlock(FCanvas& C) const;
	static void Wrap2(FCanvas& C, const FString& S, float X, float Y, const FLinearColor& Col, float Px, float MaxW); // 글자 두 줄 (D-239)
	void PaintUpgrades(FCanvas& C) const;
	int32 LastRankPos = -1;                // 방금 판이 몇 위로 들어갔나 (-1 = 못 들어감)
	bool bRankRecorded = false;            // 이번 게임 오버를 이미 기록했다
	float PeakPower = 0.f;                 // 이번 판 최고 판 위력
	void LoadRanking();
	void SaveRanking() const;
	void RecordRun();
	void PaintRanking(FCanvas& C) const;
	bool bPaused = false;                  // 일시정지 (D-169): 위쪽 띠 버튼 또는 P. 멈춘 동안에도 카드 놓기·합성은 된다
	// 도움말 (D-217): 게임하면서 상황에 맞춰 뜨는 작은 카드. 한 번 본 것은 진행 파일에 남아 다시 안 뜬다. 설정에서 끄기·처음부터
	enum class EHint : uint8 { Place, Synergy, FirstHand, StartWave, Fuse, Chain, Joker, Feed, HandFull, Swap, Boss, Shop, Reward, Upper, Sell, UpperHow, Menu, CellMenu, Codex, Count }; // Upper: 상위 조커 (D-231). Sell·UpperHow: 판매·상위 조커 조건 (D-243). Menu·CellMenu·Codex: 톱니바퀴 메뉴 · 타워 메뉴 버튼 · 도감 책자 (D-355). 순서 = 저장된 비트, 새 것은 Count 앞에
	uint32 HintSeen = 0;                   // 본 도움말 (1 << EHint)
	int32 HintNow = -1;                    // 지금 뜬 도움말 (-1 = 없음)
	int32 ForceHint = -1;                  // 시험용 -pdhint=N / all: 도움말 카드를 강제로 띄움 (쉬핑 제외, 언어별 촬영)
	bool bForceHintAll = false;            // -pdhint=all: 2초마다 다음 카드 + 게임 안 스크린샷
	float ForceHintT = 0.f;
	float HintAge = 0.f;
	int32 HintSwaps0 = 0;                  // 자리바꿈 도움말을 띄울 때 자리바꿈 수
	uint32 HintEv = 0;                     // 이번 틱에 난 사건 (1 << FPDEvent::EKind)
	mutable FBox2f HintOkRect, HintOffRect, HintCardRect;
	void UpdateHints(float Dt);
	void FinishHint();                     // 지금 도움말을 본 것으로
	bool HintTarget(int32 H, FBox2f& Out) const; // 가리킬 자리
	void PaintHint(FCanvas& C) const;
	void PaintLogoBadge(FCanvas& C, float CX, float Y, float K) const; // 작은 네온 로고 (D-274 → 시작 화면과 같은 배치 C, D-346)
	void PaintBarBack(FCanvas& C) const;   // 벽돌 벽 + 바닥선 (D-274)
	static void NeonText(FCanvas& C, const FString& S, float X, float Y, const FLinearColor& Col, float Px, int32 Align, float B); // 속 빈 네온 글자 (D-275)
	// 네온 바 화면 공용 (D-293): 매단 전구 간판(글자마다 밝기 가능) · 두 겹 튜브 버튼 · 바 영수증(아래 끝 Y 를 돌려준다)
	static void BulbSign(FCanvas& C, float CX, float Y, float W, float H, const FString& S, const FLinearColor& Col, float Px, float Time, const TArray<float>* LetterB = nullptr, bool bWires = true, float Alpha = 1.f);
	static void Bulb(FCanvas& C, FVector2f P, float R, bool bOn, const FLinearColor& Col); // 동그란 전구 (D-294)
	static void TubeBtn(FCanvas& C, float X, float Y, float W, float H, const FString& S, bool bOn, const FLinearColor& Col, float Pulse, float Px = 16.f);
	static float Receipt(FCanvas& C, float CX, float Y, const TArray<TPair<FString, FString>>& RcRows, const FString& Total, const FString& Sub);
	void PaintLevelUp(FCanvas& C) const;   // 레벨업 이펙트 (D-273): 가운데 마키 간판 → 위 레벨 자리로 날아가 매달림
	void PaintTitle(FCanvas& C) const;     // 시작 화면
	static void PaintAliceSign(FCanvas& C, float TX, float TY, float TW, const float* NB, const float* PB, float CB, float Wall, float AngleDeg = 0.f); // BAR Alice 간판 (AngleDeg: 가운데를 축으로 기울이기, D-454) (시작 화면 · 인게임 족보 메뉴판, D-453)
	void PaintLoading(FCanvas& C) const;   // 로딩 화면
	int32 MenuHoverAt(FVector2f P) const;  // 메뉴 창에서 이 위치의 항목 (-1 = 없음)
	void RestartRun();                     // 새 판 시작 (게임 오버·메뉴 공통)
	// 중단 저장 (D-162): Saved/SaveGames/Run.txt. 준비 단계는 1초마다(바뀌었으면), 웨이브 직전 상태는 시작할 때, 게임 오버면 지운다
	bool ContinueRun();                    // 저장한 판 이어하기
	void WriteRunSave(const std::string& S);
	void DeleteRunSave();
	bool bHasRunSave = false;              // 이어할 판이 있다
	bool bLoadContinue = false;            // 로딩이 끝나면 이어하기 (아니면 새 판)
	int32 LastSaveSerial = 0;
	float SaveCooldown = 0.f;
	std::string LastRunSave;
	// 합성 위치 고르기: [합성]·[조커] 버튼을 누르면 재료 칸 중 하나를 클릭해 결과가 놓일 칸을 고른다
	std::vector<int> PickCells;            // 고르는 중인 재료 칸 (비어 있으면 고르는 중 아님)
	bool bPickJoker = false;               // 조커 합성을 고르는 중
	void StartPick(const std::vector<int>& Cells, bool bJoker);
	void FinishPick(int32 Cell);           // 고른 칸으로 합성 (-1 = 기본 칸)
	int32 FindPickIndex() const;           // 고르는 재료와 같은 족보·조커 묶음 번호 (-1 = 사라짐)
	// 조커 만들기 (D-195): 왼쪽 '조커' 줄·[조커 만들기] 버튼·C 키로 켠다 (HandFilter == JokerFilterId). 재료(족보·합성 타워)를 레시피 길이(2~4개)만큼 클릭해 고른다
	std::vector<std::vector<int>> CraftPicks; // 고른 재료 칸 묶음 (판이 바뀌어도 칸으로 다시 찾는다)
	bool InCraft() const;
	std::vector<int> CraftNodeIdx() const;   // CraftPicks → JokerNodes 번호 (못 찾은 재료는 빠진다)
	// 조커 목록 (D-210): 조커 줄을 누르면 왼쪽 족보 목록 자리가 만들 수 있는 조커(+하나만 모자란 조커) 목록으로 바뀐다.
	// 조커를 고르면 게임이 고른 가장 좋은 재료가 판에 표시되고, 재료 칸 클릭 = 그 칸에 조커, 흐린 후보 클릭 = 재료 바꾸기
	// Upper >= 0 이면 상위 조커 줄 (D-237): Best = 고를 수 있는 재료 조커 칸 (각각 한 칸, D-514 판 어디서나)
	// Same >= 0 이면 같은 조커 합치기 줄 (D-515): 그 종류가 판에 둘 이상, Best = 그 종류 칸
	struct FJokerEntry { int32 J = 0; bool bMake = false; PD::EPDHand Missing = PD::EPDHand::Count; std::vector<std::vector<int>> Best; int32 Upper = -1; int32 Same = -1; };
	std::vector<FJokerEntry> JokerList;
	uint64 JokerListSig = 0;
	int32 CraftJoker = -1;                   // 고른 조커 (-1 = 목록만 보는 중)
	int32 CraftUpper = -1;                   // 고른 상위 조커 (D-237, -1 = 없음). CraftPicks = 고른 조커 칸 (한 칸씩, 둘까지)
	// 조커 합치기 고르기 (D-514 · D-515): 판 어디서나 조커 둘을 직접 고르고, 둘 중 클릭한 칸에 합친다. 조커 목록(InCraft) 안의 모드.
	// CraftUpper >= 0 = 그 상위 조커만, CraftSame >= 0 = 그 종류 같은 조커 합치기만, bMergeFree = 칸에서 시작 (둘째 조커가 같은 종류면 합치기, 다르면 상위 조커)
	int32 CraftSame = -1;
	bool bMergeFree = false;
	bool InMerge() const { return CraftUpper >= 0 || CraftSame >= 0 || bMergeFree; }
	void MergeOff() { CraftUpper = -1; CraftSame = -1; bMergeFree = false; CraftPicks.clear(); }
	bool MergeAllowed(const PD::FPDJokerMerge& M) const;
	std::vector<int> MergeCands() const;              // 지금 모드에서 고를 수 있는 조커 칸
	std::vector<int> MergePartners(int32 Cell) const; // 그 칸과 짝이 되는 칸 (지금 모드 안에서)
	int32 MergeIndex(int32 A, int32 B) const;         // 두 칸의 JokerMerges 번호 (-1 = 지금 모드에서 안 됨)
	int32 MergePick(size_t I) const { return I < CraftPicks.size() && !CraftPicks[I].empty() ? CraftPicks[I][0] : -1; }
	void MergeStart(int32 Upper, int32 Same, int32 Cell); // 모드 켜기 (Cell >= 0 이면 첫 재료로). 재료가 하나뿐이면 저절로 고른다
	void MergeAutoPick();
	void MergeClick(int32 Cell);
	void MergeDo(int32 Cell);                         // 고른 둘을 Cell 에 합친다
	void MergeTick();                                 // 판이 바뀌면 고른 칸 정리, 짝이 없으면 모드 끄기
	void PaintMergeDots(FCanvas& F) const;            // 짝이 있는 조커 칸: 상위 = 금색 왕관 점, 같은 종류 = 분홍 점
	void RefreshJokerList();
	int32 JokerListAt(FVector2f P) const;    // 왼쪽 목록 줄: -2 = 돌아가기, -1 = 없음, 그 밖 = JokerList 번호
	void CraftSelect(int32 Entry);
	void CraftClick(int32 Cell);
	void CraftRightClick(int32 Cell);
	void ToggleCraft();
	// 먹이기 모드 (D-494, 예전 조커 고르기 D-213): 먹이기 줄로 켠다. 먹일 수 있는 족보 전부가 덩어리로 밝아지고, 족보 칸 클릭 = 먹이기 (판 위 모든 조커가 받는다)
	bool InFeed() const;
	void ToggleFeed();
	void FeedClick(int32 Cell, bool bRight);
	void DoFeed(int32 Syn);                  // 먹이기 (연출용 칸 위치를 남기고)
	// 먹이기 전후 (사본에서 먹여 본다): 먹는 조커 수, 조커마다 경험치, 레벨이 오를 조커 칸, 판 위력 전후, 사라지는 카드 수
	struct FFeedPreview { bool bOk = false; int32 Jokers = 0; float Xp = 0.f; TArray<int32> Ups; float BoardB = 0.f, BoardA = 0.f; int32 Gone = 0; };
	FFeedPreview PreviewFeed(int32 Syn) const;
	void PaintHandMenuTip(FCanvas& C) const; // 족보 메뉴판 설명 툴팁 (D-496)
	void PaintHandTip(FCanvas& C) const;     // 손패 카드 툴팁 (판 위 UI 다음에 그려 네온이 위로 비치지 않게, D-214)
	void PaintFuseCursorTag(FCanvas& C) const; // 합성 모드 커서 꼬리표: 마우스 오른쪽 버튼 = 취소 (D-373)
	void PaintSplash(FCanvas& C) const;        // 회사 로고 부트 스플래시 (D-385, 시안 tools/neon/logo_jollybaldy_type.py K)
	void TickSplash(float Dt);
	void EndSplash() { if (bSplash) { bSplash = false; SplashT = SplashLen; } }
	bool bMenu = false;                    // 메뉴 창 (Esc). 여는 동안 게임은 멈춘다
	// ---- 설정 (D-110): GameUserSettings.ini [ProjectB.Settings]. 화면 모드는 엔진 GameUserSettings 가 저장
	struct FSettings
	{
		int32 WindowMode = 2; // 0 창, 1 전체화면, 2 테두리 없는 전체화면 (기본, D-158)
		bool bWorldFx = true; // 나이아가라 월드 이펙트
		bool bShake = true;   // 화면 흔들림·번쩍임
		bool bBigText = false; // 큰 글자 (D-542): 모든 글 12px 이상. 스팀덱에서 처음 켜면 켜짐
		int32 Cine = 0;       // 완성 연출 (D-314): 0 전부 · 1 조커만 · 2 끔
		bool bSound = true;
		float Volume = 0.8f;
		float MusicVolume = 0.6f; // 배경 음악 (D-117)
		int32 FrameCap = 0;       // 프레임 제한 (D-120): 0 = 60, 1 = 120, 2 = 제한 없음
		bool bVSync = false;      // 수직 동기화
		int32 CardTheme = 0;      // 카드 색 (D-154): 0 네온, 1 흑백, 2 빨강·하양
		int32 Lang = -1;          // 언어 (D-159, EPDLang). -1 = 아직 없음 → 시스템 언어로
		bool bHints = true;       // 도움말 (D-217)
	};
	FSettings Settings;
	bool bSettings = false;                // 설정 창 (메뉴에서 연다, 여는 동안 메뉴도 열려 있어 게임은 멈춤)
	int32 SetSel = 0;                      // 키보드로 고른 설정 줄
	void LoadUserData();                   // 설정 + 진행(도감·최고 기록) 불러오기
	void SaveSettings() const;
	void SaveProgress();                   // 도감·최고 기록 저장 (Saved/SaveGames/Progress.txt)
	void ApplyWindowMode(int32 Mode);
	void ApplyFrameSettings() const;       // 프레임 제한·수직 동기화를 엔진에 (t.MaxFPS, r.VSync)
	void SetSound(bool bOn);
	void SettingsClick(FVector2f P);
	void SettingsKey(const FKey& K);
	void SettingsChange(int32 Row, int32 Delta); // 줄 값 바꾸기 (Delta: -1/+1, 0 = 켜기·끄기 뒤집기)
	void PaintSettings(FCanvas& C) const;
	uint32 SavedDiscovered = 0;
	uint32 SavedUpper = 0;
	int32 SavedBest = 0;
	int32 MenuSel = 0;                     // 키보드로 고른 메뉴 항목
	int32 TitleSel = 0;                    // 시작 화면에서 고른 항목 (D-153)
	float LoadT = -1.f;                    // 로딩 화면 남은 시간 (음수 = 없음). 끝나면 새 판
	int32 LoadTip = 0;                     // 로딩 화면 도움말 번호
	void HandleEvents();
	void UiSound(PD::EPDSound S);           // 화면 조작 소리 (음소거면 안 냄)
	void UpdateFx(float Dt);
	void UpdatePreview();
	FVector2f ToDesign(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) const;
	void Click(FVector2f P, bool bRight);
	void DoFuse(int32 SynergyIdx, int32 Cell = -1); // 합성 + 빨려 들어가는 연출 준비 (Cell = 결과 칸, -1 = 기본)
	int32 HoveredSynergy() const;      // 마우스가 올라간 타워의 족보 번호
	// 판 위 합성·먹이기·조커 버튼은 그 족보 타워(또는 버튼)에 마우스가 있을 때만 보이고 눌린다 (D-113). 평소엔 작은 점
	bool SynRevealed(int32 SynergyIdx) const;
	bool JokerRevealed(const PD::FPDJokerGroup& Gr) const;
	int32 TreeHoverAt(FVector2f P) const; // 트리 창에서 이 위치의 노드 (-1 = 없음)
	// 트리 확대 · 옮기기 (D-376): 노드 자리(트리 좌표) ↔ 화면. 가운데(640, 392) 기준 TreeZoom 배, TreePan 만큼 밀기
	float TreeZoom = 1.f;
	FVector2f TreePan = FVector2f(0.f, 0.f);
	bool bTreeDrag = false;
	FVector2f TreeDragFrom = FVector2f(0.f, 0.f), TreePanFrom = FVector2f(0.f, 0.f);
	FVector2f TreeToScreen(FVector2f P) const { return FVector2f(640.f, 392.f) + (P - FVector2f(640.f, 392.f)) * TreeZoom + TreePan; }
	FVector2f ScreenToTree(FVector2f P) const { return FVector2f(640.f, 392.f) + (P - FVector2f(640.f, 392.f) - TreePan) / TreeZoom; }
	void ClampTreePan() { TreePan.X = FMath::Clamp(TreePan.X, -900.f * TreeZoom, 900.f * TreeZoom); TreePan.Y = FMath::Clamp(TreePan.Y, -470.f * TreeZoom, 470.f * TreeZoom); } // 트리 끝(가운데에서 ±880, ±450, D-378)까지 가운데로 끌어올 수 있게
	TArray<FVector2f> PendingFuseCells; // 합성 직전 족보 칸 위치 (연출용)

	// ---- 이펙트
	struct FParticle
	{
		FVector2f P, V;
		float Life, MaxLife, Size, Drag, Gravity;
		FLinearColor Col;
		bool bStreak;
	};
	struct FBeam
	{
		FVector2f A, B;
		float T, MaxT, Width;
		FLinearColor Col;
		int32 Style = 0; // 0 보통(레벨 2면 쌍줄), 1 레일건, 2 번개, 3 로열 왕관, 4 체셔 웃음
		int32 Lv = 1;
	};
	// 퍼지는 파동. 모양이 여러 가지라 맞을 때마다 동그라미만 퍼지지 않는다 (R1 < R0 이면 안으로 빨려 든다, T 음수면 늦게)
	enum class EWave : uint8_t { Circle, Poly, Suit, Broken, Star, Rays };
	struct FRing
	{
		FVector2f C;
		float R0, R1, T, MaxT, Width;
		FLinearColor Col;
		EWave Shape = EWave::Circle;
		int32 N = 0;      // Poly: 변 수, Suit: 무늬 번호, Broken: 조각 수, Star: 뿔 수, Rays: 빛줄기 수
		float Rot = 0.f;  // 시작 각
		float Spin = 0.f; // 초당 회전
	};
	struct FFloatText
	{
		FString S;
		FVector2f P;
		float T, MaxT, Size;
		FLinearColor Col;
		float Sum = 0.f; // 쌓이는 "+N 경험치" 글자의 합 (D-497)
		int32 HandTag = -1; // 족보 글자 (EPDHand): 같은 자리에서 자라는 족보는 새 글자로 바꾼다 (스트레이트 3! 4! 5! 겹침, 12/30)
	};
	struct FCellFlash
	{
		int Key;
		float T;
		FLinearColor Col;
	};
	// 번쩍이는 별빛 (네 갈래 빛살 + 부드러운 빛 덩어리)
	struct FFlare
	{
		FVector2f C;
		float T, MaxT, Size, Rot; // T 가 음수면 그만큼 늦게 나타난다
		FLinearColor Col;
		int32 Spokes = 4; // 빛살 갈래 수 (0 = 빛 덩어리만, 2 = 한 줄)
	};
	// 몸 조각: 돌며 날아가는 짧은 선
	struct FShard
	{
		FVector2f P, V;
		float A, AV, Len, Life, MaxLife;
		FLinearColor Col;
	};
	TArray<FFlare> Flares;
	TArray<FShard> Shards;
	TMap<int32, float> HitFlash; // 적 Id → 맞은 순간 번쩍임 남은 시간
	TMap<int32, float> HpShown;  // 적 Id → 천천히 줄어드는 체력 막대 (깎인 만큼 흰색으로 보임)
	void HitFx(FVector2f P, float Power, int32 Crits, float Dmg);                  // 맞는 순간 공통: 적 번쩍임, 피해 숫자, 작은 흰 섬광
	void ImpactFx(PD::EPDShot K, FVector2f P, FVector2f Dir, FLinearColor Col, int32 Lv, float Power); // 발사체마다 다른 타격 효과
	// 조커 · 상위 조커 발사체 40종 (D-488, PDJokerShots.cpp): 조커마다 다른 실루엣 · 색 · 움직임 · 착탄. Fx = 조커 번호 0~39
	struct FStamp // 착탄 도장: 조커 실루엣이 커지며 사라짐
	{
		FVector2f P;
		float T, MaxT, Ang, S0, S1;
		int32 Fx;
		bool bSecond;
	};
	TArray<FStamp> Stamps;
	struct FShotSnap { PD::EPDShot Kind; float X, Y, VX, VY; int32 Fx; }; // 틱 직전 조커 발사체 (닿음 사건에서 쏜 조커를 찾는다)
	TArray<FShotSnap> ShotSnaps;
	static FLinearColor JokerFxColor(int32 Fx);
	int32 JokerFxAt(int32 Key) const;                        // 그 칸 타워의 조커 번호 (-1 = 조커 아님)
	int32 JokerFxOf(const PD::FPDProjectile& Pr) const;
	int32 JokerFxOfImpact(const PD::FPDEvent& E) const;
	void SnapShots();
	FVector2f JokerShotPos(const PD::FPDProjectile& Pr, int32 Fx, int32 Copy, float& OutU, float& OutAng) const;
	void PaintJokerShot(FCanvas& F, const PD::FPDProjectile& Pr, int32 Fx) const;
	void PaintStamps(FCanvas& F) const;
	static void DrawJokerShape(FCanvas& F, const TArray<TArray<FVector2f>>& L, const FLinearColor& Col, bool bWhiteCore);
	void JokerTrail(const PD::FPDProjectile& Pr, int32 Fx);
	void JokerImpactFx(int32 Fx, FVector2f P, FVector2f Dir, float Power);
	void UpdateStamps(float Dt);
	void BurstCone(FVector2f P, FVector2f Dir, float Spread, int N, FLinearColor Col, float SpeedMin, float SpeedMax, float Life, float Size, bool bStreak, float Gravity = 0.f);
	void AddShards(FVector2f P, int N, FLinearColor Col, float SpeedMin, float SpeedMax, float LenMin, float LenMax, float Life);
	void DeathFx(FVector2f P, PD::EPDEnemy Type);                                   // 죽는 순간
	void CritFx(FVector2f P, int32 N); // 치명타 흰 불꽃
	void Burst(FVector2f P, int N, FLinearColor Col, float SpeedMin, float SpeedMax, float Life, float Size, bool bStreak = false, float Gravity = 0.f);
	// PendingFuseCells 에서 P 로 빨려 드는 입자 (합성·조커 합성·먹이기). 색은 I % Every 가 0 이면 ColB, 아니면 ColA
	void SuckIn(FVector2f P, int PerCell, float Jitter, float Life, float SizeMin, float SizeMax, const FLinearColor& ColA, const FLinearColor& ColB, int Every, bool bKeep = false); // bKeep: 칸 위치를 남겨 다음 조커도 쓴다 (먹이기 D-494)

	PD::FPDGame Game;
	FSlateColorBrush WhiteBrush = FSlateColorBrush(FLinearColor::White);

	// 입력과 미리보기
	int32 Sel = -1;
	// 칸 메뉴 상자 (D-312, D-313): 타워 클릭 = 툴팁이 그 자리에 고정되며 메뉴가 된다. 위 = 툴팁(줄여서) 또는 줄에 마우스를 올린 할 일의 전후 비교, 아래 = 할 일 줄
	enum class ECellAct : uint8 { Fuse, Feed, Merge, Craft, Sell, NoFuse }; // NoFuse: 누를 수 없는 '합성 불가' 줄, A = 족보 번호, B = 까닭 (D-371). Merge: A = 상위 조커 번호 (-1 = 같은 종류), B = 조커 종류 → 고르기 모드로 (D-514)
	struct FCellAct { ECellAct Kind = ECellAct::Sell; int32 A = -1, B = 0; std::vector<int> Cells; FString Label, Right; FLinearColor Col = FLinearColor::White; };
	struct FTipLine { FString S; FLinearColor Col; float Px = 11.f; bool bBold = false; };
	int32 MenuCell = -1;                     // 메뉴를 연 칸 (-1 = 닫힘)
	FVector2f MenuPos = FVector2f::ZeroVector; // 처음 뜬 자리에 고정
	TArray<FCellAct> MenuActs;               // 할 일 줄 (Tick 마다 다시 만든다: 족보 번호가 바뀌어도 맞게)
	void OpenCellMenu(int32 Cell);
	void CloseCellMenu() { MenuCell = -1; MenuActs.Reset(); }
	void BuildCellActs(int32 Cell, TArray<FCellAct>& Out) const;
	float CellMenuH(int32 Rows) const;
	float CellMenuY() const;
	uint64 MenuSig = 0;                      // 할 일 줄을 다시 만들 때 (판이 바뀌었을 때만)
	int32 CellMenuRowAt(FVector2f P) const;  // 할 일 줄 번호 (-1 = 줄 아님)
	bool CellMenuHit(FVector2f P) const;     // 상자 안
	void DoCellAct(int32 Row);
	void CellTipLines(int32 Cell, int32 Row, TArray<FTipLine>& Out) const;
	void PaintCellMenu(FCanvas& F) const;
	// 채널 TV (D-316, D-318): 오른쪽 위 TV 의 다이얼을 누르면 채널이 바뀐다. CH1 다음 웨이브 · CH2 포커 중계 · CH3 지직 · 숨은 채널(다이얼을 빠르게 7번)
	int32 TvChannel = 0;                     // 0~2, 3 = 숨은 채널 (설정에 저장)
	float TvSwitchAt = -10.f;                // 채널을 바꾼 때 (0.2초 지직)
	TArray<float> TvDialClicks;              // 다이얼 누른 때 (숨은 채널)
	bool bTvSecret = false;                  // 숨은 채널을 찾은 적 있음 (진행 파일, 도전 과제 B8)
	struct FTvMix { PD::EPDEnemy T = PD::EPDEnemy::Normal; int32 N = 0; };
	TArray<FTvMix> TvMix;                    // 다음 웨이브 적 (종류별 마리 수, 보스 먼저)
	int32 TvMixWave = -1;
	FString TvTitle;                         // CH1 다음 화 제목 (사용자 2026-11-16: TV 드라마 예고처럼 '왕의 습격')
	float TvTitleAt = -10.f;                 // 제목이 바뀐 때 (한 글자씩 찍힘)
	void TvDial();
	void PaintTv(FCanvas& C) const;
	void PaintAliceTvBody(FCanvas& C) const; // TV 몸통 · 안테나 · 배속 버튼 · 다이얼 · 스피커 (D-456, 예전 tv.png)
	void PaintAliceRPanel(FCanvas& C) const;  // 오른쪽 아래 줄 · 칵테일 칸 · 스킬 · 시작 버튼 (D-456, 예전 rpanel.png)
	void PaintJukebox(FCanvas& C) const;     // 주크박스 간판 (D-319): 예전 남은 적 간판 자리
	// 완성 연출 (D-314, D-315): 합성 · 조커 · 상위 조커 · 조커 레벨 10 · 같은 조커 합치기 · 상위 조커 레벨 10마다. 도는 동안 게임은 멈추고, 클릭하면 바로 건너뛴다
	enum class ECine : uint8 { Fuse, Joker, Upper, JokerLv, Merge, UpperLv };
	struct FCine { ECine Kind = ECine::Fuse; float T = 0.f, Dur = 1.f; int32 Cell = -1; PD::FPDCard Card; int32 Level = 1, Joker = -1; bool bNew = false, bSame = false; TArray<FVector2f> Mats; uint32 Seed = 0; }; // bSame: 같은 상위 조커끼리 합치기 (두 장 다 그 조커)
	TArray<FCine> Cines;                     // 줄 서 있는 연출 (맨 앞이 지금)
	TArray<FCine> CineTails;                 // 끝난 연출의 꽃가루 · 폭죽 꼬리 (게임은 다시 돌고, 파티클만 마저 떨어진다)
	bool CineActive() const { return Cines.Num() > 0; }
	void QueueCine(const PD::FPDEvent& E);
	void UpdateCine(float Dt);
	void SkipCine() { if (Cines.Num()) Cines.RemoveAt(0); }
	void PaintCine(FCanvas& C) const;
	void PaintCineOne(FCanvas& C, const FCine& Cn, bool bTail) const;
	void UpdateCineTails(float Dt);
	int32 HoverX = -1, HoverY = -1;
	FVector2f Mouse = FVector2f(0.f, 0.f);
	// ---- 입력 계층 (D-533, PDBoardPad.cpp): 마우스 · 패드 · (나중에) 터치가 같은 포인터(Mouse)와 같은 누르기(Click)를 쓴다.
	// 패드는 Mouse 를 움직이는 '스냅 커서'라서 툴팁 · 칸 메뉴 · 미리보기 같은 마우스 올리기 코드가 그대로 돈다
	enum class EPDInput : uint8 { Mouse, Pad, Touch };
	EPDInput InputSrc = EPDInput::Mouse;     // 마지막으로 쓴 입력 (커서 그림 · 버튼 그림 D-541)
	// 안내 글 두 벌 (D-541): 패드를 쓰는 중이면 패드 글 ({A} 같은 버튼 그림 토큰, FCanvas::KeyLine), 아니면 키보드 · 마우스 글. 둘 다 언어팩을 거친다
	const TCHAR* KeyT(const TCHAR* Kbd, const TCHAR* Pad) const { return InputSrc == EPDInput::Pad ? Pad : Kbd; }
	bool PadUi() const { return InputSrc == EPDInput::Pad; }
	FVector2D LastMouseScreen = FVector2D(-1.0, -1.0); // 진짜 마우스 위치 (Slate 가 합성해 보내는 제자리 마우스 이동은 패드 커서를 빼앗지 않게)
	FVector2f PadL = FVector2f(0.f, 0.f), PadR = FVector2f(0.f, 0.f); // 왼쪽 · 오른쪽 스틱 (-1 ~ 1, 위 = +Y)
	float PadStickT = 0.f;                   // 왼쪽 스틱을 민 시간 (가속)
	FVector2f TouchFrom = FVector2f(0.f, 0.f); // 터치 (D-543): 누른 자리 · 시각 · 끌었나 · 손가락 번호
	double TouchT0 = 0.0;
	bool bTouchMoved = false;
	int32 TouchId = -1;
	bool bPadSnapping = false;               // 스틱을 놓은 뒤 칸 · 카드 가운데로 끌리는 중
	void PointerMoved();                     // Mouse 가 바뀐 뒤: 메뉴 · 시작 화면 고른 줄, 판 HoverX/Y (마우스 · 패드 같이)
	void SetPointer(FVector2f P, EPDInput Src);
	FReply KeyAction(const FKey& K, bool bShift); // 키보드 동작 (패드 목록 화면도 이 길로)
	FReply PadKey(const FKey& K, bool bRepeat, bool bShift);
	bool PadListScreen() const;              // 방향키 + Enter 로 다루는 화면 (시작 · 메뉴 · 설정 · 모드 · 랭킹 · 결과 · 데모 창)
	void PadBack();                          // B: 취소 · 닫기 (메뉴는 안 연다, 메뉴는 ≡)
	void PadSnap(FVector2f Dir);             // 십자키: 그 방향의 다음 눌리는 곳으로
	void PadTargets(TArray<FVector2f>& Out) const; // 지금 화면의 눌리는 곳 가운데들
	void CellMenuTargets(TArray<FVector2f>& Out) const; // 칸 메뉴 줄 가운데 (PDBoardMenu.cpp)
	void CdxTargets(TArray<FVector2f>& Out) const;      // 도감 · 잠금 해제 책자의 눌리는 곳 (PDBoardCodex.cpp)
	void TickPad(float Dt);
	bool PadCursorShown() const;
	void PaintPadCursor(FCanvas& C) const;
	std::vector<PD::FPDSynergy> Preview; // 고른 카드를 마우스 칸에 놓으면 생길 족보
	std::vector<PD::FPDJokerGroup> JGroups; // 조커 합성 가능한 묶음 (매 프레임 갱신)
	// 룰 로그 (D-358): 쉬핑에서도 남는 파일 Saved/Logs/PDRules.log (지난 실행은 PDRules-prev.log). 버그 잡는 동안만
	mutable TArray<FString> RuleBuf;
	mutable bool bRuleLogOpen = false;
	void RuleLog(const FString& S) const;  // 한 줄 쌓기 (틱 끝에 파일로)
	void FlushRuleLog() const;
	FString LayoutTag() const;                // 레이아웃 검사 (D-365): 지금 화면 이름 (단계 · 열린 창 · 언어)
	void LayoutCheckEnd(FCanvas& C) const;    // 모은 자리를 판정해 로그에 쓰고, 찾은 곳을 빨간 테두리로
	void RuleLogNodes(const TCHAR* Why) const; // 조커 재료 후보 · 고른 재료 · 만들 수 있는 조커를 통째로
	bool bCodex = false;                   // 조커 도감 화면
	// 도감 책자 (D-354, PDBoardCodex.cpp): 왼쪽 쪽 = 고른 항목 크게, 오른쪽 쪽 = 12줄 목록, 오른쪽 옆면 탭 넷(칵테일 · 조커 · 상위 조커 · 보스). 쪽 · 탭을 바꾸면 장이 휘며 넘어간다
	struct FCdxView { int32 Tab = 0, Page = 0, Pick = 0; };
	struct FCdxItem { FString Name, Desc, Note, Right; int32 Price = 0; bool bKnown = true, bHave = false, bOpen = false, bMat = true, bGoal = false, bLocked = false; }; // bLocked: 데모에서 정식판 몫 (자물쇠, D-507)
	FCdxView CdxOld, CdxNew;               // 넘기기 전 · 뒤 (넘기는 동안 양쪽 쪽과 넘어가는 장의 두 면이 이걸로 그려진다)
	int32 CdxPick = -1;                    // 클릭으로 고른 항목 (왼쪽 상세), -1 = 쪽 첫 항목
	float CdxFlipT0 = -10.f, CdxTabT0 = -10.f, CdxLandT = -10.f;
	int32 CdxFlipDir = 1, CdxFlipN = 1, CdxTabFrom = 0;
	int32 CdxPages(int32 Tab) const;
	int32 CdxRowAt(FVector2f P) const;     // 오른쪽 쪽 줄 = 항목 번호, 없으면 -1
	FCdxItem CdxItem(int32 Tab, int32 K) const;
	FCdxView CdxNow() const;               // 지금 쪽 + 왼쪽에 보일 항목 (마우스 > 클릭 > 쪽 첫 항목)
	float CdxFlipLen() const;
	bool CdxFlipping() const;
	void CdxGo(int32 Tab, int32 Page);     // 탭 · 쪽 바꾸기 + 넘김 시작
	// 잠금 해제(시작 화면)도 같은 책자 (D-356): bShop = 잠금 해제 (탭 셋, 가격 · [열기] 버튼), 아니면 도감 (탭 넷, 발견 · 가진 것)
	void CdxOpen(int32 Tab, bool bShop = false) { if (bShop) bUnlock = true; else bCodex = true; UnlockTab = Tab; UnlockPage = 0; CdxPick = -1; CdxFlipT0 = CdxTabT0 = CdxLandT = -10.f; CdxTabFrom = Tab; }
	bool CdxShop() const { return !bCodex; }
	// 도전 과제 판 (D-504): 탭 번호는 늘 4, 옆면 자리는 도감 다섯째 · 잠금 해제 넷째 (잠금 해제에는 보스 판이 없다)
	static constexpr int32 CdxAchTab = 4;
	int32 CdxTabs() const { return CdxShop() ? 4 : 5; }
	int32 CdxTabAt(int32 Slot) const { return CdxShop() && Slot == 3 ? CdxAchTab : Slot; } // 옆면 자리 → 탭
	int32 CdxSlotOf(int32 Tab) const { return CdxShop() && Tab == CdxAchTab ? 3 : Tab; }
	int32 CdxNextTab() const { return CdxTabAt((CdxSlotOf(UnlockTab) + 1) % CdxTabs()); } // Tab 키
	bool CdxCanBuy(const FCdxItem& It) const;
	void CdxClick(FVector2f P, bool bRight);
	void PaintCodexBook(FCanvas& C) const;
	void PaintCdxPage(FCanvas& C, int32 Side, const FCdxView& V) const;
	void PaintCdxSheet(FCanvas& C, float U, const FCdxView& Front, const FCdxView& Back) const;
	// 스프라이트 아틀라스 (D-140): 타워 카드·조커를 게임 시작 때 지금 네온 코드로 텍스처 한 장에 구워 두고, 판에선 사각형으로 찍는다
	TSharedPtr<FPDAtlas> Atlas;
	void BakeAtlas();
	// 시안 그림 조각 (D-403): Content/UIArt/*.png 를 실행 중에 읽어 붓으로 (tools/ui_art/cut_ref.py 가 만든다). 없으면 nullptr → 코드 그림으로 대신
	enum class EUiArt : uint8 { Sign, Logo, GlassOn, GlassOff, Tv, RPanel, RPanelKo, TitleLogo, Count };
	TArray<FSlateBrush> UiArt;
	void LoadUiArt();
	const FSlateBrush* Art(EUiArt A) const;
	// 칵테일 잔 60장 (D-424, tools/ui_art/cocktails.py): 잔 = 칵테일 번호 % 12, 색 = 번호 % 5. 발(바닥) 가운데 (GX, BY), 그림 높이 H. 그림이 없으면 false
	TArray<FSlateBrush> CockArt;
	bool CocktailArt(FCanvas& C, int32 Id, float GX, float BY, float H, float Alpha) const;
	// 도전 과제 아이콘 27 × 2장 (D-503, Content/UIArt/ach_XX.png · ach_XX_off.png, 256 불투명). 처음 쓸 때 읽는다. 없으면 nullptr
	TArray<FSlateBrush> AchArt;
	const FSlateBrush* AchBrush(int32 I, bool bOn) const;
	void AchIcon(FCanvas& C, int32 I, bool bOn, bool bHide, float X, float Y, float S, float Alpha = 1.f) const; // 왼쪽 위 (X, Y), 한 변 S. 숨은 과제는 ? 칸
	// 시작 화면 전구 벽빛 (D-465, 시안 tools/neon/title_wall_mock.py lamp G): 간판 관 모양을 색별로 크게 흐린 빛을 처음 한 번 구워(160 × 90)
	// 더하기로 찍고, 벽돌 면 반사율 · 어두운 줄눈을 위에 그린다. 글자 묶음 밝기를 따라 깜빡인다
	TArray<FSlateBrush> TitleLight;
	float TitleLightNorm[3] = {0.f, 0.f, 0.f};
	void PaintTitleWall(FCanvas& C, float TX, float TY, float TW, const float* NB, const float* PB, float CB) const;
	bool SaveAtlasAsset(); // 에디터 F8 또는 -pdbakeatlas: 배율 1 로 구워 Content/Sprites/T_PDAtlas 로 저장 (D-145, D-367). 둘 다 저장되면 true
	bool bBakeAtlasDone = false; // -pdbakeatlas 로 한 번 구웠음
	bool bForceBake = false; // 에셋이 있어도 굽기 (에셋을 새로 만들 때)
	bool UseAtlas() const; // 구운 그림을 쓸 수 있고 디버그로 끄지 않았나 (F6)
	void BakeBoardBg(uint64 Sig); // 판 배경 (격자·길) 굽기, 새 판마다 (D-143)
	void BakeTiled(UObject* Dst, int32 W, int32 H, const TSharedRef<SWidget>& Painter); // 조각으로 나눠 굽기
	UObject* PixelsToTexture(UObject* Existing, UObject* RT, int32 W, int32 H, TArray<FColor>* OutPx = nullptr); // 렌더 타깃 바이트 → sRGB 텍스처
	uint64 BoardBgSig() const;
	FVector2f ShakeOff = FVector2f(0.f, 0.f); // 판 흔들림 (틱에서 정함)
public:
	int32 PaintAtlas(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const; // 아틀라스 굽는 그림
	int32 PaintBoardBg(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const; // 판 배경 굽는 그림
private:
	int32 SellCell = -1;                   // 판매 (D-221): 오른쪽 클릭한 타워 칸. 그 아래 [판매] 버튼을 누르면 판다
	mutable FBox2f SellBtnRect;
	int32 HandFilter = -1;                 // 족보 필터 (D-148): 왼쪽 족보 목록에서 고른 족보 (EPDHand). 판에서 그 족보만 밝게, 합성도 그 족보만
	int32 RClickCancels = 0;               // 합성 모드를 오른쪽 클릭으로 끈 횟수 (D-373): RClickTagUntil 번이 되면 커서 꼬리표를 안 띄운다 (설정 ini 에 저장)
	static constexpr int32 RClickTagUntil = 3;
	float FuseMissAt = -100.f;             // 합성 모드 헛클릭 시각 (D-373): 꼬리표 오른쪽 버튼이 빨갛게 번쩍
	bool bSwapMode = false;                // 자리바꿈 모드 (D-149): 옮길 타워 → 바꿀 자리 순서로 클릭
	int32 SwapFrom = -1;                   // 자리바꿈: 고른 타워 칸
	bool FilterPass(PD::EPDHand Kind) const { return HandFilter < 0 || (int32)Kind == HandFilter; }
	int32 CodexSel = 0;                    // 도감 오른쪽에 크게 보여 줄 조커 (D-119)
	bool bCodexUpper = false;              // 도감 상위 조커 쪽 (D-231)
	bool bCodexCharm = false;              // 도감 부적 쪽 (D-234)
	float PowerRef = 0.f;                  // 이번 웨이브 시작 때 판 위력 (위쪽 띠의 ±%)
	// 위력 정보 (D-119): 그릴 때 한 번 계산해 패널·타워 정보가 같이 쓴다
	mutable std::vector<std::pair<int, float>> PowerList; // 타워 칸 키, 위력 (큰 것부터)
	mutable float PowerSum = 0.f, PowerGain = 1.f;
	bool bTree = false;                    // 스킬 트리 화면 (K)
	bool bUpg = false;                     // 골드 강화 화면 (U)
	// 조커 레시피 창 (D-535, DOC/design/63, PDBoardRecipe.cpp): Tab · 패드 R3 · 메뉴판 [레시피] 단추. 보기 전용, 웨이브 중엔 멈춘다
	bool bRecipe = false;
	int32 RecipeTab = 0;                   // 0 조커 10종 · 1 상위 조커 30종 (다시 열면 마지막 탭)
	void ToggleRecipe();
	bool RecipeCanOpen() const;            // 판 단계이고 덮는 창이 없을 때
	void RecipeClick(FVector2f P, bool bRight);
	bool RecipeKey(const FKey& K);         // 창이 열려 있을 때 키 (받으면 true)
	int32 RecipeRowAt(FVector2f P) const;  // 조커 탭 = 조커 번호 0~9, 상위 탭 = 0~29, 없으면 -1
	void RecipeTargets(TArray<FVector2f>& Out) const; // 패드 십자키 (D-533)
	void PaintRecipe(FCanvas& C) const;
	void PaintRecipeButton(FCanvas& C) const; // 메뉴판 '조커/먹이' 머리글 오른쪽 [레시피] 단추
	bool RecipeBtnHit(FVector2f P) const;
	struct FRecipeInfo                     // 창을 열 때 한 번 센다 (열린 동안은 게임이 멈추고 판을 못 건드린다)
	{
		int Avail[(int)PD::EPDHand::Count] = {}; // 조커 재료로 쓸 수 있는 족보 · 합성 타워 수 (JokerNodes, 족보별)
		uint32 Make = 0, Near = 0;          // 기본 조커: 지금 만들 수 있음 · 하나 모자람 (비트)
		uint32 OnBoard = 0;                 // 판에 있는 기본 조커 종류 (비트)
		uint32 UMake = 0;                   // 지금 합칠 수 있는 상위 조커 (비트)
		int32 Order[(int)PD::EPDJoker::Count] = {}; // 조커 탭 줄 순서: 열린 것 먼저, 재료 많은 순
	};
	FRecipeInfo RecipeInfo;
	void RecipeRefresh();
	int32 TreeBuyId = -1;                  // 방금 찍은 노드 (연출)
	float TreeBuyT = 0.f;
	// 칵테일 따라 주기 (D-306): 고른 잔 위에서 셰이커가 흔들고(쉐킷) 기울여 따른 뒤(조로록) 보상을 받는다. 다시 누르면 바로 받기
	int32 PourIdx = -1;                    // 고른 칵테일 (-1 = 없음)
	int32 SuitPickIdx = -1;                // 덱 칵테일 문양 고르기 중인 보상 번호 (D-519, -1 = 아님)
	void FinishPour(int32 I);              // 따르기가 끝남: 덱 칵테일이면 문양 고르기, 아니면 받기
	void PickDeckSuit(int32 S);            // 문양 고르기: S 문양으로 받기 (0 ♠ 1 ♥ 2 ♦ 3 ♣)
	float PourAt = 0.f;                    // 시작 시각 (Clock)
	bool bPourSnd = false;                 // 따르는 소리를 냈나
	static constexpr float PourShakeT = 0.25f, PourTiltT = 1.5f, PourFlowT = 1.8f, PourEndT = 3.0f; // 내려옴 → 흔들기 → 기울이기 → 따르기 → 받기
	void StartPour(int32 I);
	float LevelUpAt = -100.f;               // 레벨업 이펙트 시작 시각 (Clock, 배속과 상관없음, D-273)
	int32 LevelUpFrom = 0, LevelUpTo = 0, LevelUpPts = 0;
	FString PreviewKey;

	// 이펙트 상태
	TArray<FParticle> Particles;
	TArray<FBeam> Beams;
	TArray<FRing> Rings;
	TArray<FFloatText> Floats;
	TArray<FCellFlash> CellFlashes;
	TMap<int32, TArray<FVector2f>> Trails; // 빠른 적 잔상
	float Shake = 0.f;
	float FlashT = 0.f;
	FLinearColor FlashCol = FLinearColor::White;
	float BannerT = 0.f, BannerMax = 1.f;
	float BannerAvoidY = -1.f; // 띠가 피할 판 위 높이 (설계 좌표). 조커가 생긴 칸 (12/30 임씨: 띠 이름 · 설명이 조커 칸 · 떠오르는 글자와 겹침). 띠가 끝나면 -1
	FString BannerText, BannerSub;
	FLinearColor BannerCol = FLinearColor::White;
	float Clock = 0.f;
	float ScrollAcc = 0.f, ScrollPageT = -10.f; // 트랙패드 스크롤 모음 · 마지막 쪽 넘김 시각 (#195)
	float TitleT = 0.f; // 시작 화면을 연 뒤 시간 (로고 켜짐 · 빠직, D-253)
	// 회사 로고 부트 스플래시 (D-385): 게임을 켜면 시작 화면 위에 한 번. 누르면 넘김. SplashHold 뒤 SplashLen 까지 사라지며 시작 화면이 비친다
	bool bSplash = true;
	float SplashT = 0.f;
	static constexpr float SplashHold = 3.6f, SplashLen = 4.1f;

	// 그릴 때 정한 화면 배율 (마우스 좌표 변환, 월드 이펙트 좌표에 씀)
	mutable float ViewScale = 1.f;
	mutable FVector2f ViewOffset = FVector2f(0.f, 0.f);
	mutable FVector2f ViewSize = FVector2f(1280.f, 720.f);
	float HiddenBottom = 0.f; // 창 아래 화면 밖으로 나간 높이 (로컬 단위). 노치 맥북 전체 화면에서 엔진은 창을 화면 높이로 알지만 실제 창은 노치 아래라 아래가 잘린다 (#196)

	// 월드 이펙트 요청 큐 (게임 모드가 매 프레임 꺼내 감)
	TArray<FWorldFx> WorldFx;
	void PushWorldFx(EWorldFx Kind, FVector2f DesignPos, const FLinearColor& Col, float Scale, FVector2f Dir = FVector2f(0.f, -1.f));
};
