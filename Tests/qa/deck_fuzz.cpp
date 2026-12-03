// 덱 칵테일 (D-519 → D-524) 무작위 시험 (QA 55 이슈 #180, 개발 #187): 더블 샷 · 블렌드를 아무 때나 · 아무 문양으로 여러 번 마시고
// 뽑기 · 버리기 · 와일드를 섞어 불변식을 본다 (더블 샷 3번, 한 문양 3/4 상한, 칸 안 씀, 저장 · 불러오기)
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
	long Steps = 0, Refills = 0, Drinks = 0, Blocked = 0, Redirected = 0, MaxDs = 0, MaxShare = 0;
	for (int Seed = 0; Seed < 3000; ++Seed)
	{
		std::mt19937 R(Seed * 7 + 1);
		FPDGame G(Seed);
		G.NewGame(true);
		int CycleSeenRefill = G.DeckRefills;
		for (int T = 0; T < 300; ++T)
		{
			if (R() % 25 == 0) // 마시기: 아무 칵테일 · 아무 문양 (상한에 걸리면 TakeReward 가 다른 문양으로)
			{
				const EPDCharm J = (R() % 2) ? EPDCharm::Blend : EPDCharm::DoubleShot;
				const int Suit = R() % 4;
				const bool bOk = G.DeckSuitOk((int)J, Suit), bAny = G.DeckCharmOffer((int)J);
				G.Phase = EPDPhase::Reward; G.Rewards = {{true, (int)J}};
				const auto LeftBefore = G.DeckLeftBySuit(); const int NBefore = (int)G.Deck.size(); const size_t DBefore = G.DeckDrinks.size();
				int CycAfter = 0; const int After = G.DeckSuitAfter((int)J, Suit, &CycAfter);
				G.TakeReward(0, Suit);
				if (!G.Charms.empty()) Bad(Seed, "deck charm took a slot");
				if (!bAny) { if (G.DeckDrinks.size() != DBefore) Bad(Seed, "drank while blocked"); Blocked++; }
				else
				{
					if (G.DeckDrinks.size() != DBefore + 1) Bad(Seed, "drink not recorded");
					const int Got = G.DeckDrinks.back().Suit;
					if (bOk && Got != Suit) Bad(Seed, "ok suit redirected");
					if (!bOk) { Redirected++; if (Got == Suit) Bad(Seed, "blocked suit drunk"); }
					const auto Cy = G.DeckCycleBySuit();
					if (bOk && (Cy[Suit] != After || G.DeckCycle() != CycAfter)) Bad(Seed, "preview mismatch");
					const auto LA = G.DeckLeftBySuit();
					if (J == EPDCharm::Blend) { if ((int)G.Deck.size() != NBefore) Bad(Seed, "blend changed deck size"); for (int K = 0; K < 4; ++K) if (K != Got && LA[K] > LeftBefore[K]) Bad(Seed, "blend grew other suit"); }
					else { if ((int)G.Deck.size() != NBefore + 13) Bad(Seed, "ds not +13"); if (LA[Got] != LeftBefore[Got] + 13) Bad(Seed, "ds suit not +13"); }
					Drinks++;
				}
			}
			const int Op = R() % 10;
			if (Op < 6) { G.Phase = EPDPhase::Reward; G.Rewards = {{false, (int)EPDInstant::Draw2}}; G.TakeReward(0); }
			else if (Op < 9) { if (!G.Hand.empty()) G.Discard(R() % G.Hand.size()); }
			else { G.Phase = EPDPhase::Reward; G.Rewards = {{false, (int)EPDInstant::Wild}}; G.TakeReward(0); }
			Steps++;
			const Bag Cyc = G.DeckSet.empty() ? Std() : BagOf(G.DeckSet);
			if (!Sub(BagOf(G.Deck), Cyc)) Bad(Seed, "deck has card not in cycle");
			if (G.DeckRefills != CycleSeenRefill) { Refills++; CycleSeenRefill = G.DeckRefills; }
			const int Ds = G.DeckDrinkCount((int)EPDCharm::DoubleShot);
			MaxDs = std::max<long>(MaxDs, Ds);
			if (Ds > DoubleShotMax) Bad(Seed, "double shot over max");
			if (G.DeckCycle() != 52 + 13 * Ds) Bad(Seed, "cycle size != 52 + 13 x ds");
			const auto Cy = G.DeckCycleBySuit();
			int Sum = 0; for (int K = 0; K < 4; ++K) { Sum += Cy[K]; if (Cy[K] * DeckSuitCapDen > G.DeckCycle() * DeckSuitCapNum) Bad(Seed, "suit over 3/4"); MaxShare = std::max<long>(MaxShare, 100L * Cy[K] / G.DeckCycle()); }
			if (Sum != G.DeckCycle()) Bad(Seed, "cycle suit sum != cycle");
		}
		const std::string Sv = G.SaveRun(); FPDGame L(1); L.NewGame(true);
		if (!L.LoadRun(Sv) || L.DeckCycleBySuit() != G.DeckCycleBySuit() || L.Deck.size() != G.Deck.size() || BagOf(L.Deck) != BagOf(G.Deck)) Bad(Seed, "save/load deck mismatch");
		if (L.DeckDrinks.size() != G.DeckDrinks.size()) Bad(Seed, "save/load drinks mismatch");
		else for (size_t K = 0; K < L.DeckDrinks.size(); ++K) if (L.DeckDrinks[K].J != G.DeckDrinks[K].J || L.DeckDrinks[K].Suit != G.DeckDrinks[K].Suit) Bad(Seed, "save/load drink differs");
	}
	std::printf("steps=%ld refills=%ld drinks=%ld blocked=%ld redirected=%ld maxds=%ld maxshare=%ld%% fails=%d\n", Steps, Refills, Drinks, Blocked, Redirected, MaxDs, MaxShare, Fail);
	return Fail ? 1 : 0;
}
