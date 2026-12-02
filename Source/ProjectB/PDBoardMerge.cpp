// 조커 합치기 고르기 (D-514 · D-515): 상위 조커 · 같은 조커 합치기 모두 판 어디서나.
// 예전엔 맞닿은 두 칸 사이에 금색 [상위 조커] · 분홍 [조커 합치기] 버튼이 떴다. 이제 짝이 있는 조커 칸에 점(상위 = 금색 왕관 점, 같은 종류 = 분홍 점)을 찍고,
// '조커' 목록의 줄이나 칸 메뉴에서 고르기 모드로 들어가 재료 둘을 직접 고른다. 둘 중 클릭한 칸에 합쳐진다 (조커 만들기 D-195 와 같은 방식).
// 화면 규칙: DOC/design/18 1-1절.
#include "PDBoardDraw.h"

namespace
{
bool HasK(const std::vector<int>& Cs, int K) { return std::find(Cs.begin(), Cs.end(), K) != Cs.end(); }
}

bool SPDBoardWidget::MergeAllowed(const FPDJokerMerge& M) const
{
	if (CraftUpper >= 0) return M.Upper == CraftUpper;
	if (CraftSame >= 0) return M.Upper < 0 && M.Joker == CraftSame;
	return true; // 칸에서 시작: 같은 종류 · 상위 조커 둘 다 (둘째로 고른 조커가 정한다, D-515)
}

std::vector<int> SPDBoardWidget::MergeCands() const
{
	std::vector<int> Out;
	for (const FPDJokerMerge& M : Game.JokerMerges())
		if (MergeAllowed(M))
			for (int K : M.Cells) if (!HasK(Out, K)) Out.push_back(K);
	return Out;
}

std::vector<int> SPDBoardWidget::MergePartners(int32 Cell) const
{
	std::vector<int> Out;
	for (const FPDJokerMerge& M : Game.JokerMerges())
	{
		if (!MergeAllowed(M) || !HasK(M.Cells, Cell)) continue;
		for (int K : M.Cells) if (K != Cell && !HasK(Out, K)) Out.push_back(K);
	}
	return Out;
}

std::vector<int> SPDBoardWidget::MergeShort() const
{
	// ★ 레벨이 모자라 JokerMerges 에 안 든 짝: 상위 조커 모드면 그 재료 두 종류, 칸에서 시작했으면 첫 재료와 레시피가 맞는 종류
	std::vector<int> Out;
	const std::vector<int> Cands = MergeCands();
	auto Pairs = [&](int32 JK, int32 Up) { // JK 종류 조커가 상위 조커 Up 의 재료인가
		if (Up < 0 || !Game.UpperOpen(Up) || !UpperStar(Up)) return false;
		const FPDUpperDef& D = UpperDef(Up);
		return JK == (int32)D.A || JK == (int32)D.B;
	};
	const int32 P0 = MergePick(0);
	const int32 PJ = P0 >= 0 && Game.Towers.count(P0) ? Game.Towers.at(P0).Joker : -1;
	if (CraftSame >= 0 || Game.Mods.Key(EPDKeystone::Circus)) return Out;
	for (const auto& KV : Game.Towers)
	{
		const FPDTower& T = KV.second;
		if (!T.IsJoker() || T.Joker < 0 || T.Joker >= (int32)EPDJoker::Count || HasK(Cands, KV.first)) continue;
		bool bShort = false;
		if (CraftUpper >= 0) bShort = Pairs(T.Joker, CraftUpper);
		else if (PJ >= 0 && PJ < (int32)EPDJoker::Count && PJ != T.Joker) bShort = Pairs(T.Joker, UpperOf((EPDJoker)PJ, (EPDJoker)T.Joker));
		if (bShort) Out.push_back(KV.first);
	}
	return Out;
}

int32 SPDBoardWidget::MergeIndex(int32 A, int32 B) const
{
	if (A < 0 || B < 0 || A == B) return -1;
	const std::vector<int> Want{FMath::Min(A, B), FMath::Max(A, B)};
	const std::vector<FPDJokerMerge> Ms = Game.JokerMerges();
	for (int32 I = 0; I < (int32)Ms.size(); ++I)
	{
		if (!MergeAllowed(Ms[I])) continue;
		std::vector<int> Cs = Ms[I].Cells;
		std::sort(Cs.begin(), Cs.end());
		if (Cs == Want) return I;
	}
	return -1;
}

void SPDBoardWidget::MergeStart(int32 Upper, int32 Same, int32 Cell)
{
	if (!InCraft()) ToggleCraft();
	CraftJoker = -1;
	MergeOff();
	CraftUpper = Upper;
	CraftSame = Upper >= 0 ? -1 : Same;
	bMergeFree = CraftUpper < 0 && CraftSame < 0;
	if (Cell >= 0 && HasK(MergeCands(), Cell)) CraftPicks.push_back({Cell});
	MergeAutoPick();
	if (MergeCands().empty()) { MergeOff(); UiSound(EPDSound::Denied); return; }
	RuleLog(FString::Printf(TEXT("merge start upper=%d same=%d cell=%d picks=%d"), CraftUpper, CraftSame, Cell, (int32)CraftPicks.size()));
	UiSound(EPDSound::Move);
}

void SPDBoardWidget::MergeAutoPick()
{
	// 재료가 하나뿐이면 저절로 고른다 (DOC/design/18 1-1절)
	if (CraftPicks.size() == 1)
	{
		const std::vector<int> Ps = MergePartners(MergePick(0));
		if (Ps.size() == 1) CraftPicks.push_back({Ps[0]});
		return;
	}
	if (!CraftPicks.empty()) return;
	const std::vector<int> Cands = MergeCands();
	if (CraftUpper >= 0)
	{
		const FPDUpperDef& D = UpperDef(CraftUpper);
		std::vector<int> A, B;
		for (int K : Cands) (Game.Towers.at(K).Joker == (int32)D.A ? A : B).push_back(K);
		if (A.size() == 1) CraftPicks.push_back({A[0]});
		if (B.size() == 1) CraftPicks.push_back({B[0]});
	}
	else if (CraftSame >= 0 && Cands.size() == 2) { CraftPicks.push_back({Cands[0]}); CraftPicks.push_back({Cands[1]}); }
}

void SPDBoardWidget::MergeClick(int32 Cell)
{
	for (size_t P = 0; P < CraftPicks.size(); ++P)
		if (MergePick(P) == Cell)
		{
			if (CraftPicks.size() == 2) { MergeDo(Cell); return; } // 둘 다 골랐으면 클릭한 칸에 합친다
			CraftPicks.erase(CraftPicks.begin() + P);              // 하나만 골랐으면 빼기
			UiSound(EPDSound::Move);
			return;
		}
	if (!HasK(MergeCands(), Cell)) { UiSound(EPDSound::Denied); return; }
	const int32 P0 = MergePick(0), P1 = MergePick(1);
	if (CraftPicks.empty()) { CraftPicks.push_back({Cell}); MergeAutoPick(); }
	else if (CraftPicks.size() == 1) { if (MergeIndex(P0, Cell) >= 0) CraftPicks.push_back({Cell}); else { CraftPicks = {{Cell}}; MergeAutoPick(); } }
	else if (MergeIndex(P0, Cell) >= 0) CraftPicks[1] = {Cell}; // 둘째를 바꾼다
	else if (MergeIndex(P1, Cell) >= 0) CraftPicks = {{P1}, {Cell}};
	else { CraftPicks = {{Cell}}; MergeAutoPick(); }
	UiSound(EPDSound::Move);
}

void SPDBoardWidget::MergeDo(int32 Cell)
{
	const int32 I = MergeIndex(MergePick(0), MergePick(1));
	if (I < 0) { UiSound(EPDSound::Denied); return; }
	PendingFuseCells.Reset();
	for (size_t P = 0; P < CraftPicks.size(); ++P) PendingFuseCells.Add(CellCenter(MergePick(P)));
	RuleLog(FString::Printf(TEXT("merge (%d,%d)+(%d,%d) -> (%d,%d)"), MergePick(0) % Cols, MergePick(0) / Cols, MergePick(1) % Cols, MergePick(1) / Cols, Cell % Cols, Cell / Cols));
	if (Game.MergeJokers(I, Cell)) { MergeOff(); HandFilter = -1; } // 합친 뒤 모드는 꺼진다 (연달아 실수 방지)
	else { PendingFuseCells.Reset(); UiSound(EPDSound::Denied); }
}

void SPDBoardWidget::MergeTick()
{
	if (!InMerge()) return;
	const std::vector<int> Cands = MergeCands();
	if (Cands.empty()) { MergeOff(); return; } // 더는 못 합치면 목록으로
	CraftPicks.erase(std::remove_if(CraftPicks.begin(), CraftPicks.end(), [&Cands](const std::vector<int>& Pk) { return Pk.empty() || !HasK(Cands, Pk[0]); }), CraftPicks.end());
	if (CraftPicks.size() > 2) CraftPicks.resize(2);
	if (CraftPicks.size() == 2 && MergeIndex(MergePick(0), MergePick(1)) < 0) CraftPicks.pop_back();
}

void SPDBoardWidget::PaintMergeDots(FCanvas& F) const
{
	// 짝이 판 어딘가에 있는 조커 칸 (D-514 · D-515): 왼쪽 위에 상위 = 작은 금색 왕관 점, 같은 종류 = 분홍 점 (둘 다면 나란히)
	const FLinearColor Gold = Hex(TEXT("ffd26e"));
	TSet<int32> Up, Same;
	for (const FPDJokerMerge& M : Game.JokerMerges()) for (int K : M.Cells) (M.Upper >= 0 ? Up : Same).Add(K);
	if (Up.Num() == 0 && Same.Num() == 0) return;
	for (const auto& KV : Game.Towers)
	{
		const bool bU = Up.Contains(KV.first), bS = Same.Contains(KV.first);
		if (!bU && !bS) continue;
		const FVector2f C0 = CellPx((float)(KV.first % Cols), (float)(KV.first / Cols));
		const float Tw = 0.5f + 0.5f * FMath::Sin(Clock * 3.f + KV.first * 0.9f);
		float X = C0.X + 9.f;
		const float Y = C0.Y + 9.f;
		if (bU) // 작은 왕관 (뾰족 셋)
		{
			const float W = 5.f, H = 4.5f;
			F.Box(X - W - 1.5f, Y - H - 2.f, 2.f * W + 3.f, H + 5.f, Hex(TEXT("06060b"), 0.75f));
			F.Glow({{X - W, Y + 1.5f}, {X - W, Y - H}, {X - W * 0.5f, Y - H * 0.4f}, {X, Y - H * 1.15f}, {X + W * 0.5f, Y - H * 0.4f}, {X + W, Y - H}, {X + W, Y + 1.5f}, {X - W, Y + 1.5f}}, Gold, 1.3f, 0.7f + 0.5f * Tw);
			X += 14.f;
		}
		if (bS)
		{
			F.Box(X - 4.5f, Y - 4.5f, 9.f, 9.f, Hex(TEXT("06060b"), 0.75f));
			F.Glow(FCanvas::CirclePoints(FVector2f(X, Y - 0.5f), 2.6f, 10), JokerPink, 1.6f, 0.7f + 0.5f * Tw);
		}
	}
}
