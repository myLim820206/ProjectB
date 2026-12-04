// 도전 과제 27종 실제 달성 시험 (QA 60, 이슈 #219): 규칙 코어로 각 업적의 재료를 "게임 안 행동"으로 만들어 보고
// (카드 놓기 · 합성 · 보스 처치 · 모드 보스 차례), 그 값을 FPDAchStats 에 넣어 AchMet 이 켜지는지 본다.
// 위젯(SaveProgress → CheckAchievements → 알림 · PDSteam)은 언리얼이 있어야 해서 여기서는 못 돌린다 → 보고서 DOC/design/60 의 코드 경로 표.
//   g++ -std=c++17 -O2 -Wall -Wextra -Werror -o /tmp/ach_qa Tests/qa/ach_qa.cpp Source/ProjectB/PDCore.cpp Source/ProjectB/PDSynth.cpp && /tmp/ach_qa
#include "../../Source/ProjectB/PDCore.h"
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>
using namespace PD;
static int Fails = 0;
static void Check(bool b, const std::string& W) { std::printf("%s %s\n", b ? "  ok " : "FAIL ", W.c_str()); Fails += !b; }

// 판에서 가로로 N칸 연달아 놓을 수 있는 첫 줄
static bool FindRow(const FPDGame& G, int N, int& OX, int& OY)
{
	for (int Y = 0; Y < Rows; ++Y)
		for (int X = 0; X + N <= Cols; ++X)
		{
			bool Ok = true;
			for (int I = 0; I < N && Ok; ++I) Ok = G.Buildable(X + I, Y) && !G.Towers.count(CellKey(X + I, Y));
			if (Ok) { OX = X; OY = Y; return true; }
		}
	return false;
}

// 손패를 Cards 로 바꾸고 한 줄에 차례로 놓는다. 이번에 생긴 Synergy 사건 족보 비트 + 판 위 족보 비트 (위젯 PDBoardFx · Tick 과 같은 두 경로)
static uint32_t PlaceLine(FPDGame& G, const std::vector<FPDCard>& Cards)
{
	int X = 0, Y = 0;
	if (!FindRow(G, (int)Cards.size(), X, Y)) return 0;
	uint32_t Bits = 0;
	for (size_t I = 0; I < Cards.size(); ++I)
	{
		G.Hand = {Cards[I]};
		G.Events.clear();
		G.Place(0, X + (int)I, Y);
		for (const FPDEvent& E : G.Events) if (E.Kind == FPDEvent::EKind::Synergy) Bits |= 1u << (int)E.Hand;
	}
	for (const FPDSynergy& S : G.Synergies) Bits |= 1u << (int)S.Kind;
	return Bits;
}

static FPDGame Fresh(EPDMode M = EPDMode::W30)
{
	FPDGame G(7);
	G.Mode = M;
	G.NewGame(true);
	G.bMuted = true;
	return G;
}

int main()
{
	std::printf("[도전 과제 27종 실제 달성 시험]\n");
	const FPDCard W{0, EPDSuit::Wild};
	auto Sp = [](int R) { return FPDCard{R, EPDSuit::Spade}; };

	// 13 · 14 · 15 족보: 카드를 실제로 놓아서 Synergy 사건 / 판 위 족보로 HandsEver 비트가 서나
	uint32_t Hands = 0;
	{
		FPDGame G = Fresh();
		const uint32_t B = PlaceLine(G, {Sp(10), Sp(11), Sp(12), Sp(13), Sp(14)});
		Check((B >> (int)EPDHand::RoyalFlush) & 1u, "13 로열 플러시: 10♠ J♠ Q♠ K♠ A♠ 를 한 줄에 놓으면 RoyalFlush 족보");
		Hands |= B;
	}
	{
		FPDGame G = Fresh();
		const uint32_t B = PlaceLine(G, {{7, EPDSuit::Spade}, {7, EPDSuit::Heart}, {7, EPDSuit::Diamond}, {7, EPDSuit::Club}, W});
		Check((B >> (int)EPDHand::Five) & 1u, "14 파이브 카드: 7 넷 + 와일드를 한 줄에 놓으면 Five 족보");
		Hands |= B;
	}
	{
		FPDGame G = Fresh();
		const uint32_t B = PlaceLine(G, {{9, EPDSuit::Heart}, {9, EPDSuit::Heart}, {9, EPDSuit::Spade}, {9, EPDSuit::Diamond}, {9, EPDSuit::Club}});
		Check((B >> (int)EPDHand::Five) & 1u, "14 파이브 카드: 더블 샷 덱의 같은 카드(9♥ 둘) + 9 셋 = Five (D-489)");
	}
	{ // 나머지 족보 여덟을 놓아 보기
		const std::vector<std::vector<FPDCard>> Sets = {
			{Sp(5), Sp(6), Sp(7), Sp(8), Sp(9)},                                                                   // 스트레이트 플러시
			{{8, EPDSuit::Spade}, {8, EPDSuit::Heart}, {8, EPDSuit::Diamond}, {8, EPDSuit::Club}},               // 포카드
			{{3, EPDSuit::Spade}, {3, EPDSuit::Heart}, {3, EPDSuit::Diamond}, {6, EPDSuit::Club}, {6, EPDSuit::Heart}}, // 풀하우스
			{{2, EPDSuit::Heart}, {5, EPDSuit::Heart}, {9, EPDSuit::Heart}, {11, EPDSuit::Heart}, {13, EPDSuit::Heart}}, // 플러시
			{{2, EPDSuit::Heart}, {3, EPDSuit::Spade}, {4, EPDSuit::Club}, {5, EPDSuit::Diamond}, {6, EPDSuit::Heart}},  // 스트레이트
			{{4, EPDSuit::Heart}, {4, EPDSuit::Spade}, {4, EPDSuit::Club}},                                       // 트리플
			{{10, EPDSuit::Heart}, {10, EPDSuit::Spade}, {12, EPDSuit::Club}, {12, EPDSuit::Diamond}},           // 투 페어
			{{13, EPDSuit::Heart}, {13, EPDSuit::Club}},                                                           // 원 페어
		};
		for (const auto& S : Sets) { FPDGame G = Fresh(); Hands |= PlaceLine(G, S); }
		FPDAchStats A; A.HandsEver = Hands;
		Check(AchMet(EPDAch::RoyalFlush, A) && AchMet(EPDAch::FiveCard, A) && AchMet(EPDAch::AllHands, A), "15 족보 완성: 놓아 본 10종으로 AllHands · RoyalFlush · FiveCard 모두 켜짐 (비트 " + std::to_string(Hands) + ")");
	}

	// 16 최고 합성: Lv3 원 페어를 합성하면 Fuse 사건 A=4 (위젯이 MaxFuseLevel 로 센다)
	{
		FPDGame G = Fresh();
		int X = 0, Y = 0;
		FindRow(G, 3, X, Y);
		for (int I = 0; I < 2; ++I) { FPDTower T; T.Card = {12, I ? EPDSuit::Heart : EPDSuit::Spade}; T.X = X + I; T.Y = Y; T.Level = 3; G.Towers[CellKey(X + I, Y)] = T; }
		G.Hand = {{2, EPDSuit::Club}};
		G.Place(0, X + 2, Y); // 족보 다시 계산
		int Idx = -1;
		for (int I = 0; I < (int)G.Synergies.size(); ++I) if (G.Synergies[I].Kind == EPDHand::Pair && G.Towers.at(G.Synergies[I].Cells[0]).Level == 3) Idx = I;
		G.Events.clear();
		const bool bFused = Idx >= 0 && G.Fuse(Idx);
		int A4 = 0;
		for (const FPDEvent& E : G.Events) if (E.Kind == FPDEvent::EKind::Fuse) A4 = std::max(A4, E.A);
		FPDAchStats A; A.MaxFuseLevel = A4;
		Check(bFused && A4 == MaxLevel && AchMet(EPDAch::FuseMax, A), "16 최고 합성: Lv3 Q 페어 합성 → Fuse 사건 A=" + std::to_string(A4) + " → FuseMax");
	}

	// 9 · 25 · 26 · 27 보스: 보스 22종을 하나씩 실제 피해로 쓰러뜨려 BossKilled 비트, 변이 하나 붙은 보스로 bMutKill
	{
		FPDGame G = Fresh();
		G.StartWave();
		G.ClearWaveForTest();
		for (int T = (int)EPDEnemy::ShieldBoss; T <= (int)EPDEnemy::House; ++T)
		{
			G.Enemies.push_back(G.SpawnTestEnemy((EPDEnemy)T, 50.f, 10));
			G.HitTest(G.Enemies.back(), 1e9f);
		}
		FPDAchStats A; A.BossKilled = G.BossKilled;
		Check(AchMet(EPDAch::Bosses9, A) && AchMet(EPDAch::AllBosses, A) && AchMet(EPDAch::AllFinals, A) && !G.bMutKill, "9 · 25 · 26 보스 22종 처치 → 비트 22개, 변이 없으면 27 은 아직");
		FPDGame G2 = Fresh();
		G2.StartWave();
		G2.ClearWaveForTest();
		FPDEnemy E = G2.SpawnTestEnemy(EPDEnemy::Twins, 50.f, 90);
		E.Mut = MutHard;
		G2.Enemies.push_back(E);
		G2.HitTest(G2.Enemies.back(), 1e9f);
		A.bMutKill = G2.bMutKill;
		Check(AchMet(EPDAch::MutBoss, A), "27 변이 손님: 변이(단단함) 붙은 쌍둥이 처치 → bMutKill");
	}

	// 보스 차례표: 모드마다 일반 보스 19종 · 최종 보스 · 변이 보스가 처음 나오는 웨이브 (25 · 26 · 27 현실성)
	{
		static const char* MN[4] = {"30", "60", "100", "무한"};
		for (int M = 0; M < 4; ++M)
		{
			FPDGame G = Fresh((EPDMode)M);
			const int Last = M == 3 ? 100 : ModeGoal((EPDMode)M);
			int First[BossKinds]; std::fill(First, First + BossKinds, 0);
			int FirstMut = 0;
			for (int Wv = 5; Wv <= Last; Wv += 5)
				for (const FPDBossSlot& S : G.BossWave(Wv))
				{
					const int B = BossBit(S.T);
					if (B >= 0 && !First[B]) First[B] = Wv;
					if (S.Mut && !FirstMut) FirstMut = Wv;
				}
			int NReg = 0, LastReg = 0;
			std::string Miss;
			for (int B = 0; B < BossKinds - 3; ++B) { if (First[B]) { NReg++; LastReg = std::max(LastReg, First[B]); } else Miss += std::to_string(B) + " "; }
			std::printf("  [표] %s 모드: 일반 보스 %d/19 (마지막 새 보스 %d웨이브)%s%s, 최종 보스 %s, 첫 변이 보스 %s\n", MN[M], NReg, LastReg, Miss.empty() ? "" : ", 없음 비트 ", Miss.c_str(),
				M == 0 ? (First[19] ? "바운서" : "-") : M == 1 ? (First[20] ? "하이롤러" : "-") : M == 2 ? (First[21] ? "더 하우스" : "-") : "없음",
				FirstMut ? (std::to_string(FirstMut) + "웨이브").c_str() : "없음");
			if (M == 2) Check(NReg == 19 && First[21] && FirstMut == 85, "25 · 26 · 27: 100 모드 하나로 일반 보스 19종 + 더 하우스 + 변이 보스(85웨이브)가 다 나온다");
			if (M == 3) Check(NReg == 19 && FirstMut == 85, "무한 모드도 100웨이브까지 일반 19종, 변이는 85웨이브부터");
		}
	}

	// 19 · 20 · 21 칩 경제: 모두 여는 데 드는 칩
	{
		long Charm = 0, Joker = 0, Upper = 0, Upg = 0;
		int NBuy = 0, NGoal = 0, NFree = 0;
		for (int J = 0; J < (int)EPDCharm::Count; ++J)
		{
			if ((CharmFreeMask >> J) & 1u) NFree++;
			else if (CharmGoal(J) >= 0) NGoal++;
			else { NBuy++; Charm += CharmPrice(J); }
		}
		for (int J = 0; J < (int)EPDJoker::Count; ++J) if (!((JokerStarterMask >> J) & 1u)) Joker += JokerPrice(J);
		for (int U = 0; U < UpperJokerCount; ++U) if (!((UpperStarterMask >> U) & 1u)) Upper += UpperPrice(U);
		for (int L = 0; L < UpgradeMax; ++L) Upg += UpgradeCost(L);
		Upg *= (int)EPDUpgrade::Count;
		std::printf("  [표] 칵테일 %d종 = 처음 %d + 목표 %d + 칩 %d (칩 %ld) · 조커 칩 %ld · 상위 조커 칩 %ld · 영구 강화 8종 20레벨 칩 %ld · 합 %ld\n", (int)EPDCharm::Count, NFree, NGoal, NBuy, Charm, Joker, Upper, Upg, Charm + Joker + Upper + Upg);
		Check(NFree + NGoal + NBuy == 62 && (int)EPDCharm::Count == 62, "20 모든 칵테일: 62종이 모두 처음 · 목표 · 칩 중 하나로 열린다 (칩으로도 목표로도 못 여는 칵테일 없음)");
		Check((int)EPDUpgrade::Count == 8 && UpgradeMax == 20, "21 영구 강화: 8종 · 20레벨");
	}

	// 17 · 18 상위 조커 30종: 재료 조커 둘을 판에 두면 30종 모두 합칠 수 있고, 합치면 UpperFound 비트가 서나 (봇이 90판 동안 못 만든 거울 나라 · 꿈꾸는 붉은 왕 포함)
	{
		uint32_t Found = 0;
		std::string Bad;
		for (int U = 0; U < UpperJokerCount; ++U)
		{
			FPDGame G = Fresh();
			G.UpperUnlocked = (1u << UpperJokerCount) - 1u;
			const FPDUpperDef& D = UpperDef(U);
			int X = 0, Y = 0;
			FindRow(G, 3, X, Y);
			auto PutJ = [&](int Cx, EPDJoker K) { FPDTower T; T.Card = {0, EPDSuit::Wild}; T.X = Cx; T.Y = Y; T.Joker = (int)K; T.JLevel = 12; T.Mult = 2.f; G.Towers[CellKey(Cx, Y)] = T; };
			PutJ(X, D.A); PutJ(X + 2, D.B); // 떨어져 있어도 (D-514)
			int Mi = -1;
			const std::vector<FPDJokerMerge> Ms = G.JokerMerges();
			for (int I = 0; I < (int)Ms.size(); ++I) Mi = I;
			const bool bOk = Mi >= 0 && G.MergeJokers(Mi);
			Found |= G.UpperFound;
			if (!bOk || !((G.UpperFound >> U) & 1u)) Bad += std::to_string(U) + " ";
		}
		FPDAchStats A; A.UpperFound = Found;
		Check(Bad.empty() && AchMet(EPDAch::Uppers10, A) && AchMet(EPDAch::AllUppers, A), "17 · 18 상위 조커: 30종 모두 재료 둘을 합치면 만들어지고 도감 비트가 선다" + (Bad.empty() ? std::string() : " (안 된 번호 " + Bad + ")"));
	}

	// 판을 넘겨도 업적 재료가 남나: 새 판(NewGame) · 이어하기(SaveRun → LoadRun) 뒤에도 도감 · 보스 · 변이 기록 유지
	{
		FPDGame G = Fresh();
		G.Discovered = 0x3FF; G.UpperFound = 0x7; G.BossKilled = 0x1FF; G.bMutKill = true;
		const std::string Run = G.SaveRun();
		G.NewGame(true);
		const bool bNew = G.Discovered == 0x3FF && G.UpperFound == 0x7 && G.BossKilled == 0x1FF && G.bMutKill;
		FPDGame H = Fresh();
		H.Discovered = 0x3FF; H.UpperFound = 0x7; H.BossKilled = 0x1FF; H.bMutKill = true;
		const bool bLoad = H.LoadRun(Run) && H.Discovered == 0x3FF && H.UpperFound == 0x7 && H.BossKilled == 0x1FF && H.bMutKill;
		Check(bNew && bLoad, "새 판 · 이어하기 뒤에도 만든 조커 · 상위 조커 · 잡은 보스 · 변이 처치 기록이 지워지지 않음");
	}

	// 1 ~ 27 판정 함수 자체: 하나씩만 채운 통계로 그 업적 하나만(+ 그 업적에 딸린 것만) 켜지나
	{
		FPDAchStats Z;
		int On = 0;
		for (int I = 0; I < (int)EPDAch::Count; ++I) On += AchMet((EPDAch)I, Z);
		Check(On == 0, "빈 통계에서는 27종 모두 꺼짐");
		FPDAchStats A;
		A.ModesCleared = 7; A.Discovered = 0x3FF; A.UpperFound = (1u << UpperJokerCount) - 1u; A.BestLevel = 30; A.BestKills = 1000; A.BossKilled = (1u << BossKinds) - 1u; A.RunsPlayed = 50;
		A.EndlessBest = 100; A.HandsEver = (1u << (int)EPDHand::Count) - 1u; A.MaxFuseLevel = MaxLevel; A.CharmsOpen = (int)EPDCharm::Count; A.bUpgradesMax = true; A.bSecretChannel = true; A.TotalKills = 100000; A.bMutKill = true;
		int All = 0;
		for (int I = 0; I < (int)EPDAch::Count; ++I) All += AchMet((EPDAch)I, A);
		Check(All == 27, "모든 재료를 문턱값 그대로 채우면 27종 모두 켜짐 (문턱 바로 위가 아니라 정확히 문턱에서)");
		FPDAchStats B = A; B.EndlessBest = 74; B.BestLevel = 29; B.BestKills = 999; B.RunsPlayed = 9; B.TotalKills = 99999; B.CharmsOpen = 29; B.MaxFuseLevel = 3;
		const bool bOff = !AchMet(EPDAch::Endless75, B) && !AchMet(EPDAch::Level30, B) && !AchMet(EPDAch::Kills1000, B) && !AchMet(EPDAch::Runs10, B) && !AchMet(EPDAch::TotalKills100k, B) && !AchMet(EPDAch::Charms30, B) && !AchMet(EPDAch::FuseMax, B);
		Check(bOff, "문턱 하나 아래면 꺼짐 (무한 74 · 레벨 29 · 999마리 · 9판 · 99,999마리 · 칵테일 29 · 합성 3)");
	}

	std::printf("\n%s (실패 %d)\n", Fails ? "실패 있음" : "모두 통과", Fails);
	return Fails ? 1 : 0;
}
