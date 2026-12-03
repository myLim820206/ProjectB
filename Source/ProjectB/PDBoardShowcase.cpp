// 스팀 상점 촬영 (-pdshowcase, 개발 빌드만, DOC/design/46 5 · 6 · 7절).
// 30 모드 새 판을 간단한 봇이 실제로 진행한다: 카드를 한 장씩 놓고(놓는 연출이 보이게 사이를 둔다), 합성 · 조커 만들기 · 상위 조커 · 먹이기 · 스킬 트리 · 칵테일 고르기.
// 정해 둔 순간마다 스크린샷 Saved/Screenshots/PDShow_NNN_<장면> (장면: board · joker · upper · fuse · boss · cocktail · clear · over). 화면 녹화는 밖에서 한다.
// 촬영용이라 진행 저장은 하지 않는다 (SaveProgress 가 bShowcase 면 바로 돌아간다). 봇은 Tests/core_test.cpp BotTest 를 줄인 것 (위력 비교만).
//   -pdshowcase              기본: 상위 조커 · 칵테일 모두 열림, 영구 강화 8종 10레벨 (30웨이브 끝까지 가는 판)
//   -pdshowspeed=N           웨이브 배속 (기본 2). 놓는 동안은 늘 1배속
//   -pdshowgap=초            행동 사이 간격 (기본 0.45)
#include "PDBoardDraw.h"

#if !UE_BUILD_SHIPPING
namespace
{
// 칸 주변(체비쇼프 2칸) 길 칸 수: 길에서 먼 칸은 위력이 같아도 쏠 일이 없다
int32 PathNear(const FPDGame& G, int32 X, int32 Y)
{
	int32 N = 0;
	for (int32 Dy = -2; Dy <= 2; ++Dy)
		for (int32 Dx = -2; Dx <= 2; ++Dx)
		{
			const int32 NX = X + Dx, NY = Y + Dy;
			if (NX >= 0 && NY >= 0 && NX < Cols && NY < Rows && G.Path.IsPath(NX, NY)) ++N;
		}
	return N;
}
double PowerOf(const FPDGame& G) { return (double)G.Power(); }
}

void SPDBoardWidget::ShowShot(const TCHAR* Scene)
{
	if (FParse::Param(FCommandLine::Get(), TEXT("pdrecord"))) return; // 녹화 중에는 녹화 프레임이 그 프레임의 스크린샷 자리를 쓴다
	FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PDShow_%03d_%s"), ShowShotN++, Scene), true, false);
}

// 한 번에 행동 하나. 했으면 true
bool SPDBoardWidget::ShowAct()
{
	// 1) 상위 조커: 판 위력이 10% 넘게 깎이지 않으면 (촬영용이라 보여 주는 쪽으로)
	{
		const std::vector<FPDJokerMerge> Ms = Game.JokerMerges();
		const double Base = PowerOf(Game);
		int32 BestI = -1;
		double BestP = Base * 0.9;
		for (int32 I = 0; I < (int32)Ms.size(); ++I)
		{
			if (Ms[I].Upper < 0) continue;
			FPDGame Copy = Game;
			Copy.bMuted = true;
			if (!Copy.MergeJokers(I)) continue;
			const double P = PowerOf(Copy);
			if (P > BestP) { BestP = P; BestI = I; }
		}
		if (BestI >= 0 && Game.MergeJokers(BestI)) { ShowPending = TEXT("upper"); ShowPendingT = 2.2f; return true; }
	}
	// 2) 조커 만들기: 열린 조커마다 가장 좋은 재료, 위력이 30% 넘게 깎이지 않으면 (조커는 자라므로). 상위 조커는 판 어디서나 합치므로 자리 덤은 없음 (D-514)
	if (Game.Wave >= ShowJokerWave + 2) // 조커는 두 웨이브에 하나까지 (재료 족보가 판에 남아 보이게)
	{
		const double Before = PowerOf(Game);
		double BestGain = -0.3 * Before;
		std::vector<int> BestPicks;
		int32 BestCell = -1;
		for (int32 J = 0; J < (int32)EPDJoker::Count; ++J)
		{
			if (!Game.JokerOpen(J) || Game.JokerMissing((EPDJoker)J) > 0) continue;
			const std::vector<int> Picks = Game.BestJokerPicks((EPDJoker)J);
			if (Picks.empty()) continue;
			FPDGame Copy = Game;
			Copy.bMuted = true;
			if (!Copy.JokerCraft(Picks, -1)) continue;
			const double Gain = PowerOf(Copy) - Before;
			if (Gain > BestGain) { BestGain = Gain; BestPicks = Picks; BestCell = -1; }
		}
		if (!BestPicks.empty() && Game.JokerCraft(BestPicks, BestCell)) { ShowJokerWave = Game.Wave; ShowPending = TEXT("joker"); ShowPendingT = 2.2f; return true; }
	}
	// 3) 먹이기: 준비 단계마다 한 번. 위력을 15% 넘게 깎지 않는 족보 중 경험치가 가장 많은 것 (손에 카드가 있어 빈칸을 다시 채울 수 있을 때)
	if (!Game.Hand.empty() && Game.Wave >= ShowFeedWave + 3 && Game.Synergies.size() >= 6) // 판에 족보가 보이게 먹이기는 드물게 (12/1 1차 촬영: 판이 비어 보임)
	{
		const double Before = PowerOf(Game);
		int32 BestS = -1;
		float BestXp = 0.f;
		for (const FPDFeed& Fd : Game.FeedTargets())
		{
			FPDGame Copy = Game;
			Copy.bMuted = true;
			if (!Copy.Feed(Fd.Syn)) continue;
			if (PowerOf(Copy) >= Before * 0.85 && Fd.Xp > BestXp) { BestXp = Fd.Xp; BestS = Fd.Syn; }
		}
		if (BestS >= 0 && Game.Feed(BestS)) { ShowFeedWave = Game.Wave; return true; }
	}
	// 4) 합성: 위력이 오르는 족보 (첫 합성은 장면으로 찍는다)
	for (int32 I = 0; I < (int32)Game.Synergies.size(); ++I)
	{
		if (!Game.CanFuse(I)) continue;
		const FPDGame::FPowerPreview Pv = Game.PreviewPower(FPDGame::EPowerAction::Fuse, I);
		if (Pv.After > Pv.Before * 1.02f && Game.Fuse(I))
		{
			if (!bShowFused) { bShowFused = true; ShowPending = TEXT("fuse"); ShowPendingT = 1.2f; }
			return true;
		}
	}
	// 5) 카드 한 장 놓기: 손패 × 후보 칸 중 (판 위력 × 길 가까움) 이 가장 큰 곳
	if (!Game.Hand.empty())
	{
		double BestV = -1.0;
		int32 BI = -1, BK = -1;
		for (int32 Y = 0; Y < Rows; ++Y)
			for (int32 X = 0; X < Cols; ++X)
			{
				const int32 K = CellKey(X, Y);
				if (!Game.Buildable(X, Y) || Game.Towers.count(K)) continue;
				const int32 Near = PathNear(Game, X, Y);
				int32 Band = 0; // 이 칸 좌우 2열 안 타워 수: 판 한쪽에 몰리지 않게 (12/1 3차: 오른쪽이 비어 보임)
				for (const auto& KV : Game.Towers) Band += FMath::Abs(KV.second.X - X) <= 2;
				bool bNextTo = false;
				for (const int32 NK : {K - 1, K + 1, K - Cols, K + Cols}) bNextTo = bNextTo || Game.Towers.count(NK);
				if (Near == 0 && !bNextTo) continue; // 길 옆 또는 타워 옆 (족보 덩어리가 커지게)
				for (int32 I = 0; I < (int32)Game.Hand.size(); ++I)
				{
					FPDTowerMap Tw = Game.Towers;
					FPDTower T;
					T.Card = Game.Hand[I];
					T.X = X;
					T.Y = Y;
					Tw[K] = T;
					const double V = (double)BoardPower(Tw, Game.CharmMask(), &Game.Mods) * (1.0 + 0.04 * Near) / (1.0 + 0.04 * Band) + ((X * 31 + Y * 17) % 7) * 1e-6;
					if (V > BestV) { BestV = V; BI = I; BK = K; }
				}
			}
		if (BI >= 0 && Game.Place(BI, BK % Cols, BK / Cols)) return true;
	}
	// 6) 스킬 트리: 위력이 가장 많이 오르는 노드 하나
	if (Game.PointsLeft() > 0)
	{
		const double Before = PowerOf(Game);
		int32 Best = -1;
		double BestP = -1.0;
		for (int32 Id = 0; Id < TreeNodeCount(); ++Id)
		{
			if (Game.CanBuy(Id) != FPDGame::EBuy::Ok) continue;
			FPDGame Copy = Game;
			Copy.bMuted = true;
			if (!Copy.BuyNode(Id)) continue;
			const double P = PowerOf(Copy);
			if (P > BestP) { BestP = P; Best = Id; }
		}
		if (Best >= 0 && BestP >= Before && Game.BuyNode(Best)) return true;
	}
	return false;
}

void SPDBoardWidget::TickShowcase(float InDeltaTime)
{
	static const bool bOn = FParse::Param(FCommandLine::Get(), TEXT("pdshowcase"));
	if (!bOn) return;
	static int32 WaveSpeed = 2;
	static float Gap = 0.45f;
	static float ShowSuitT = 0.f;
	if (ShowT < 0.f)
	{
		if (Clock < 2.f) return;
		bShowcase = true;
		FParse::Value(FCommandLine::Get(), TEXT("pdshowspeed="), WaveSpeed);
		FParse::Value(FCommandLine::Get(), TEXT("pdshowgap="), Gap);
		EndSplash();
		Settings.bHints = false; HintNow = -1; GPDDebug.bShow = false;
		Game.Mode = EPDMode::W30;
		Game.UpperUnlocked = 0x3FFFFFFFu;
		Game.JokerUnlocked = 0x3FFu;
		Game.CharmUnlocked = ~FPDCharmBits(0);
		for (int& U : Game.Upg) U = 10;
		RestartRun();
		LoadT = -1.f;
		ShowT = 0.f;
		ShowActT = 1.5f;
		return;
	}
	ShowT += InDeltaTime;
	bCleanShot = true; Mouse = FVector2f(-500.f, -500.f); HoverX = HoverY = -1;
	// 장면 사진: 연출이 끝나기를 조금 기다렸다 찍는다
	if (ShowPendingT > 0.f) { ShowPendingT -= InDeltaTime; if (ShowPendingT <= 0.f) ShowShot(ShowPending); }
	if (Game.Phase == EPDPhase::Reward)
	{
		ShowRewardT += InDeltaTime;
		if (ShowRewardT > 1.6f && !bShowRewardShot) { bShowRewardShot = true; ShowShot(TEXT("cocktail")); }
		if (SuitPickIdx >= 0) // 덱 칵테일 문양 고르기 (D-519 · D-524): 잠깐 보여 주고 손패 · 판에 많은 문양, 상한에 걸리면 다음 문양
		{
			ShowSuitT += InDeltaTime;
			if (ShowSuitT > 2.2f)
			{
				int32 Cnt[4] = {0, 0, 0, 0};
				for (const FPDCard& Cd : Game.Hand) if ((int32)Cd.Suit >= 0 && (int32)Cd.Suit < 4) ++Cnt[(int32)Cd.Suit];
				int32 Best = -1;
				for (int32 S = 0; S < 4; ++S) if (Game.DeckSuitOk(Game.Rewards[SuitPickIdx].Id, S) && (Best < 0 || Cnt[S] > Cnt[Best])) Best = S;
				ShowSuitT = 0.f;
				if (Best >= 0) PickDeckSuit(Best); else SuitPickIdx = -1;
			}
			return;
		}
		ShowSuitT = 0.f;
		if (ShowRewardT > 2.4f && PourIdx < 0)
		{
			int32 Pick = 0; // 덱 칵테일 먼저 (보여 줄 새 기능), 그다음 칵테일 (서비스 보상은 따를 술이 없다)
			for (int32 I = 0; I < (int32)Game.Rewards.size(); ++I) if (Game.Rewards[I].bCharm) { Pick = I; break; }
			for (int32 I = 0; I < (int32)Game.Rewards.size(); ++I) if (Game.Rewards[I].bCharm && IsDeckCharm(Game.Rewards[I].Id)) { Pick = I; break; }
			StartPour(Pick);
		}
		return;
	}
	ShowRewardT = 0.f; bShowRewardShot = false;
	if (Game.Phase == EPDPhase::Clear || Game.Phase == EPDPhase::Over)
	{
		ShowEndT += InDeltaTime;
		if (ShowEndT > 3.f && !bShowEndShot) { bShowEndShot = true; ShowShot(Game.Phase == EPDPhase::Clear ? TEXT("clear") : TEXT("over")); }
		if (ShowEndT > 8.f) FPlatformMisc::RequestExit(false);
		return;
	}
	if (Game.Phase == EPDPhase::Build)
	{
		Game.Speed = 1;
		ShowWaveT = 0.f;
		if (CineActive()) return;
		ShowActT -= InDeltaTime;
		if (ShowActT > 0.f) return;
		if (ShowAct()) { ShowActT = Gap; return; }
		if (Game.Wave == 0 && ShowShotN == 0) ShowShot(TEXT("board"));
		Game.StartWave();
		ShowActT = Gap;
		return;
	}
	if (Game.Phase == EPDPhase::Wave)
	{
		Game.Speed = WaveSpeed;
		ShowWaveT += InDeltaTime;
		const bool bBoss = Game.Wave % 5 == 0;
		// 웨이브마다 한가운데쯤 한 장 (보스 웨이브는 두 장)
		if (ShowWaveShot != Game.Wave && ShowWaveT > 6.f) { ShowWaveShot = Game.Wave; ShowShot(bBoss ? TEXT("boss") : TEXT("board")); }
		if (bBoss && ShowBossShot != Game.Wave && ShowWaveT > 12.f) { ShowBossShot = Game.Wave; ShowShot(TEXT("boss")); }
		// 웨이브 중에도 상위 조커 · 조커 · 합성은 한다 (카드는 놓지 않는다)
		ShowActT -= InDeltaTime;
		if (ShowActT <= 0.f && !CineActive())
		{
			ShowActT = 1.5f;
			const std::vector<FPDCard> Keep = Game.Hand;
			Game.Hand.clear();
			ShowAct();
			Game.Hand = Keep;
		}
	}
}
#endif
