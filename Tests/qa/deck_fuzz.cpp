// 덱 칵테일 (D-519) 무작위 시험 (QA 55, 이슈 #180): 더블 샷 · 블렌드를 아무 때나 · 아무 문양으로 마시고 뽑기 · 버리기 · 와일드를 섞어 불변식을 본다
// clang++ -std=c++17 -O2 -w -o /tmp/deck_fuzz Tests/qa/deck_fuzz.cpp Source/ProjectB/PDCore.cpp Source/ProjectB/PDSynth.cpp && /tmp/deck_fuzz
#include "../../Source/ProjectB/PDCore.h"
#include <cstdio>
#include <map>
#include <random>
#include <algorithm>
using namespace PD;
static int Fail = 0;
static void Bad(int Seed, const char* W) { if (Fail++ < 30) std::printf("FAIL seed=%d %s\n", Seed, W); }
using Bag = std::map<std::pair<int,int>, int>;
static Bag BagOf(const std::vector<FPDCard>& V) { Bag B; for (auto& C : V) if (!C.IsWild()) B[{C.Rank, (int)C.Suit}]++; return B; }
static Bag Std() { Bag B; for (int S = 0; S < 4; ++S) for (int R = 2; R <= 14; ++R) B[{R, S}] = 1; return B; }
static bool Sub(const Bag& A, const Bag& B) { for (auto& KV : A) { auto It = B.find(KV.first); if (It == B.end() || It->second < KV.second) return false; } return true; }
int main()
{
	long Steps = 0, Refills = 0, BothSame = 0, BothDiff = 0, BlendFirst = 0;
	for (int Seed = 0; Seed < 3000; ++Seed)
	{
		std::mt19937 R(Seed * 7 + 1);
		FPDGame G(Seed);
		G.NewGame(true);
		const int Order = R() % 3; // 0 DS then BL, 1 BL then DS, 2 only one
		const int S1 = R() % 4, S2 = (Seed % 2) ? S1 : (int)(R() % 4);
		const int T1 = 1 + R() % 80, T2 = T1 + R() % 80;
		int CycleSeenRefill = G.DeckRefills;
		for (int T = 0; T < 300; ++T)
		{
			auto Take = [&](EPDCharm J, int Suit) {
				G.Phase = EPDPhase::Reward; G.Rewards = {{true, (int)J}};
				const auto LeftBefore = G.DeckLeftBySuit(); const int NBefore = (int)G.Deck.size();
				const int After = G.DeckSuitAfter((int)J, Suit);
				int CycAfter = 0; G.DeckSuitAfter((int)J, Suit, &CycAfter);
				G.TakeReward(0, Suit);
				const auto Cy = G.DeckCycleBySuit();
				if (Cy[Suit] != After) Bad(Seed, "DeckSuitAfter preview mismatch");
				if (G.DeckCycle() != CycAfter) Bad(Seed, "cycle preview mismatch");
				int Sum = 0; for (int K = 0; K < 4; ++K) Sum += Cy[K];
				if (Sum != G.DeckCycle()) Bad(Seed, "cycle suit sum != cycle");
				const auto LA = G.DeckLeftBySuit();
				if (J == EPDCharm::Blend) { if ((int)G.Deck.size() != NBefore) Bad(Seed, "blend changed deck size"); for (int K = 0; K < 4; ++K) if (K != Suit && LA[K] > LeftBefore[K]) Bad(Seed, "blend grew other suit"); }
				else { if ((int)G.Deck.size() != NBefore + 13) Bad(Seed, "ds not +13"); if (LA[Suit] != LeftBefore[Suit] + 13) Bad(Seed, "ds suit not +13"); }
			};
			if (Order == 0) { if (T == T1) Take(EPDCharm::DoubleShot, S1); if (T == T2) Take(EPDCharm::Blend, S2); }
			if (Order == 1) { if (T == T1) Take(EPDCharm::Blend, S1); if (T == T2) Take(EPDCharm::DoubleShot, S2); }
			if (Order == 2) { if (T == T1) Take((Seed & 4) ? EPDCharm::Blend : EPDCharm::DoubleShot, S1); }
			// random op: draw, discard, wild reward
			const int Op = R() % 10;
			if (Op < 6) { G.Phase = EPDPhase::Reward; G.Rewards = {{false, (int)EPDInstant::Draw2}}; G.TakeReward(0); }
			else if (Op < 9) { if (!G.Hand.empty()) G.Discard(R() % G.Hand.size()); }
			else { G.Phase = EPDPhase::Reward; G.Rewards = {{false, (int)EPDInstant::Wild}}; G.TakeReward(0); }
			Steps++;
			const Bag Cyc = G.DeckSet.empty() ? Std() : BagOf(G.DeckSet);
			if (!Sub(BagOf(G.Deck), Cyc)) Bad(Seed, "deck has card not in cycle");
			if (G.DeckRefills != CycleSeenRefill) { Refills++; CycleSeenRefill = G.DeckRefills; }
			const int Dc = G.DeckCycle(); if (Dc != 52 && Dc != 65) Bad(Seed, "odd cycle size");
			if (G.DeckSuit[0] >= 0 && G.DeckSuit[1] >= 0) { if (G.DeckSuit[0] == G.DeckSuit[1]) BothSame++; else BothDiff++; }
		}
		// save/load roundtrip
		const std::string Sv = G.SaveRun(); FPDGame L(1); L.NewGame(true);
		if (!L.LoadRun(Sv) || L.DeckCycleBySuit() != G.DeckCycleBySuit() || L.Deck.size() != G.Deck.size() || BagOf(L.Deck) != BagOf(G.Deck)) Bad(Seed, "save/load deck mismatch");
		for (int K = 0; K < 4; ++K) if (std::abs(L.Mods.DeckDmg[K] - G.Mods.DeckDmg[K]) > 1e-5f) Bad(Seed, "save/load DeckDmg");
		(void)BlendFirst;
	}
	std::printf("steps=%ld refills=%ld bothsame-steps=%ld bothdiff-steps=%ld fails=%d\n", Steps, Refills, BothSame, BothDiff, Fail);
}
