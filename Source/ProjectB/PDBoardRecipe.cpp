// 조커 레시피 창 (D-535, DOC/design/63, 시안 tools/neon/joker_recipe_mock.py).
// Tab · 패드 R3 · 메뉴판 '조커/먹이' 머리글 오른쪽 [레시피] 단추로 연다. 보기 전용 (고르기 · 목표 없음), 웨이브 중엔 멈춘다.
// 조커 탭 = 기본 10종 한 줄씩 (그림 · 이름 · 재료 칩 · 상태), 판에 있는 재료 족보 칩은 채우고 ✓.
// 상위 조커 탭 = 30칸 (3열 × 10, 도감 순): 재료 조커 그림 둘 · 이름 · "A + B" · ★, 판에 재료 조커 둘이 다 있으면 초록.
// "만들 수 있음" 줄 · 초록 칸을 누르면 창을 닫고 조커 만들기 · 합치기로 바로 간다.
#include "PDBoardDraw.h"
#include "InputCoreTypes.h"

namespace
{
constexpr float RcX = 276.f, RcY = 96.f, RcW = 740.f, RcH = 466.f; // 판 위 (판 262 ~ 1030 × 86 ~ 566)
constexpr float RcTabW = 104.f, RcTabH = 28.f, RcTabY = RcY + 20.f;
inline float RcTabX(int32 I) { return RcX + RcW - 236.f + I * 112.f; }
constexpr float RcRowY0 = RcY + 70.f, RcRowH = 36.5f;                         // 조커 탭 줄
constexpr float RcUY0 = RcY + 70.f, RcURowH = 36.f, RcUColW = (RcW - 40.f) / 3.f; // 상위 조커 칸
constexpr float RcBtnW = 80.f, RcBtnH = 20.f;
inline float RcBtnX() { return PDDraw::LX + 150.f; }
inline float RcBtnY() { return PDDraw::HandMenuTop(PDDraw::HandMenuOrder[10]) - 19.f - RcBtnH / 2.f; } // '조커/먹이' 머리글 줄 (GY) 가운데
inline FVector2f RcUCell(int32 U) { return FVector2f(RcX + 20.f + (U / 10) * RcUColW, RcUY0 + (U % 10) * RcURowH); }
}

bool SPDBoardWidget::RecipeCanOpen() const
{
	return (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave) && !bMenu && !bSettings && !bTree && !bUpg && !bCodex && !CineActive() && LoadT <= 0.f;
}

void SPDBoardWidget::RecipeRefresh()
{
	FRecipeInfo R;
	for (const FPDJokerNode& N : Game.JokerNodes()) if (N.Kind < EPDHand::Count) ++R.Avail[(int)N.Kind];
	for (int32 J = 0; J < (int32)EPDJoker::Count; ++J)
	{
		if (!Game.JokerOpen(J)) continue;
		if (!Game.BestJokerPicks((EPDJoker)J).empty()) R.Make |= 1u << J;
		else if (Game.JokerMissing((EPDJoker)J) == 1) R.Near |= 1u << J;
	}
	for (const auto& KV : Game.Towers) if (KV.second.Joker >= 0 && KV.second.Joker < (int32)EPDJoker::Count) R.OnBoard |= 1u << KV.second.Joker;
	for (const FPDJokerMerge& M : Game.JokerMerges()) if (M.Upper >= 0 && MergeAllowed(M)) R.UMake |= 1u << M.Upper;
	// 줄 순서: 열린 것 먼저, 그 안에서 재료가 많은(뽑기 쉬운) 순, 같으면 번호 순. 판 상황으로는 바뀌지 않는다 (자리를 외울 수 있게)
	TArray<int32> Ord;
	for (int32 J = 0; J < (int32)EPDJoker::Count; ++J) Ord.Add(J);
	Ord.StableSort([this](int32 A, int32 B)
	{
		const bool OA = Game.JokerOpen(A), OB = Game.JokerOpen(B);
		if (OA != OB) return OA;
		return JokerRecipe((EPDJoker)A).size() > JokerRecipe((EPDJoker)B).size();
	});
	for (int32 I = 0; I < Ord.Num(); ++I) R.Order[I] = Ord[I];
	RecipeInfo = R;
}

void SPDBoardWidget::ToggleRecipe()
{
	if (bRecipe) { bRecipe = false; UiSound(EPDSound::Move); return; }
	if (!RecipeCanOpen()) { UiSound(EPDSound::Denied); return; }
	RecipeRefresh();
	bRecipe = true;
	Sel = -1; SellCell = -1; bSwapMode = false; SwapFrom = -1;
	if (MenuCell >= 0) CloseCellMenu();
	UiSound(EPDSound::Move);
}

bool SPDBoardWidget::RecipeBtnHit(FVector2f P) const
{
	return !InCraft() && InRect(P, RcBtnX(), RcBtnY(), RcBtnW, RcBtnH);
}

int32 SPDBoardWidget::RecipeRowAt(FVector2f P) const
{
	if (RecipeTab == 0)
	{
		if (!InRect(P, RcX + 14.f, RcRowY0 - 2.f, RcW - 28.f, RcRowH * (int32)EPDJoker::Count)) return -1;
		const int32 Slot = (int32)((P.Y - RcRowY0 + 2.f) / RcRowH);
		return Slot >= 0 && Slot < (int32)EPDJoker::Count ? RecipeInfo.Order[Slot] : -1;
	}
	for (int32 U = 0; U < UpperJokerCount; ++U)
	{
		const FVector2f Q = RcUCell(U);
		if (InRect(P, Q.X, Q.Y, RcUColW - 10.f, RcURowH - 4.f)) return U;
	}
	return -1;
}

void SPDBoardWidget::RecipeClick(FVector2f P, bool bRight)
{
	if (bRight || !InRect(P, RcX, RcY, RcW, RcH)) { bRecipe = false; UiSound(EPDSound::Move); return; } // 창 밖 · 오른쪽 클릭 = 닫기
	for (int32 I = 0; I < 2; ++I)
		if (InRect(P, RcTabX(I), RcTabY, RcTabW, RcTabH)) { if (RecipeTab != I) { RecipeTab = I; UiSound(EPDSound::Move); } return; }
	const int32 K = RecipeRowAt(P);
	if (K < 0) return;
	if (RecipeTab == 0 && ((RecipeInfo.Make >> K) & 1u)) // 만들 수 있음: 조커 만들기를 그 조커로 (조커 목록 줄 누르기와 같음)
	{
		bRecipe = false;
		if (!InCraft()) ToggleCraft();
		RefreshJokerList();
		for (int32 E = 0; E < (int32)JokerList.size(); ++E)
			if (JokerList[E].bMake && JokerList[E].Upper < 0 && JokerList[E].Same < 0 && JokerList[E].J == K) { CraftSelect(E); return; }
		return;
	}
	if (RecipeTab == 1 && ((RecipeInfo.UMake >> K) & 1u)) { bRecipe = false; MergeStart(K, -1, -1); return; } // 합칠 수 있음: 합치기 모드
	UiSound(EPDSound::Denied);
}

bool SPDBoardWidget::RecipeKey(const FKey& K)
{
	if (K == EKeys::Tab || K == EKeys::Escape) { bRecipe = false; UiSound(EPDSound::Move); }
	else if (K == EKeys::Left || K == EKeys::A || K == EKeys::Right || K == EKeys::D)
	{
		const int32 T = K == EKeys::Left || K == EKeys::A ? 0 : 1;
		if (T != RecipeTab) { RecipeTab = T; UiSound(EPDSound::Move); }
	}
	else if (K == EKeys::M) SetSound(!Settings.bSound);
	return true; // 창이 열린 동안 다른 키는 먹는다 (판 키가 뒤에서 돌지 않게)
}

void SPDBoardWidget::RecipeTargets(TArray<FVector2f>& Out) const
{
	for (int32 I = 0; I < 2; ++I) Out.Add(FVector2f(RcTabX(I) + RcTabW / 2.f, RcTabY + RcTabH / 2.f));
	if (RecipeTab == 0) for (int32 S = 0; S < (int32)EPDJoker::Count; ++S) Out.Add(FVector2f(RcX + RcW / 2.f, RcRowY0 + (S + 0.5f) * RcRowH - 2.f));
	else for (int32 U = 0; U < UpperJokerCount; ++U) { const FVector2f Q = RcUCell(U); Out.Add(FVector2f(Q.X + (RcUColW - 10.f) / 2.f, Q.Y + (RcURowH - 4.f) / 2.f)); }
}

void SPDBoardWidget::PaintRecipeButton(FCanvas& C) const
{
	const float X = RcBtnX(), Y = RcBtnY();
	const bool bH = InRect(Mouse, X, Y, RcBtnW, RcBtnH);
	C.BtnFill(X, Y, RcBtnW, RcBtnH, RadPill(RcBtnH), JokerPink, bH);
	C.Glow(FCanvas::RoundRectPoints(X, Y, RcBtnW, RcBtnH, RcBtnH / 2.f), WithAlpha(JokerPink, bH ? 1.f : 0.8f), bH ? 1.5f : 1.2f, bH ? 0.6f : 0.35f);
	const bool bPad = InputSrc == EPDInput::Pad;
	const FString Key = bPad ? FString(TEXT("{R3}")) : FString(TEXT("Tab")); // 패드: 버튼 그림 (D-541)
	const float KW = FCanvas::MeasureKeys(Key, 9.f, false), NW = FCanvas::Measure(TrS(TEXT("레시피")), FCanvas::Font(11.f, true)).X;
	const bool bKey = NW + KW + 22.f <= RcBtnW; // 긴 번역(Recipes)은 키 글자를 빼고 이름을 다 보이게
	const FLinearColor NC = bH ? FLinearColor::White : Hex(TEXT("f0e6f0"));
	if (bKey) { C.Text(TEXT("레시피"), X + 8.f, Y + 14.5f, NC, 11.f, 0, true); C.Text(Key, X + RcBtnW - 8.f, Y + 14.f, Hex(TEXT("8a94a6")), 9.f, 2, false); }
	else C.TextCentered(TEXT("레시피"), X + RcBtnW / 2.f, Y + RcBtnH / 2.f, NC, 11.f, true, RcBtnW - 12.f);
}

void SPDBoardWidget::PaintRecipe(FCanvas& C) const
{
	if (!bRecipe) return;
	const FLinearColor Fg = Hex(TEXT("cfd8e6")), Sub = Hex(TEXT("8a94a6")), Dim = Hex(TEXT("5f6878")), Lav = Hex(TEXT("a896e1"));
	const FLinearColor Mint = Hex(TEXT("9cffb0")), Gold = Hex(TEXT("ffd96a"));
	auto Check = [&C](float X, float Y, const FLinearColor& Col) { C.Lines({FVector2f(X - 4.f, Y), FVector2f(X - 1.f, Y + 3.f), FVector2f(X + 5.f, Y - 4.f)}, Col, 1.6f); };
	C.Box(0.f, 0.f, DesignW, DesignH, Hex(TEXT("06060b"), 0.8f));
	C.RoundFill(RcX, RcY, RcW, RcH, RadPanel, Hex(TEXT("06060b"), 0.99f));
	C.Glow(FCanvas::RoundRectPoints(RcX, RcY, RcW, RcH, RadPanel), JokerPink, 1.8f, 0.6f);
	C.Lines(FCanvas::RoundRectPoints(RcX + 5.f, RcY + 5.f, RcW - 10.f, RcH - 10.f, RadPanel - 3.f), WithAlpha(JokerPink, 0.4f), 0.7f);
	C.Text(TEXT("조커 레시피"), RcX + 26.f, RcY + 41.f, JokerPink, 22.f, 0, true, 150.f);
	const float TitleW = FMath::Min(150.f, FCanvas::Measure(TrS(TEXT("조커 레시피")), FCanvas::Font(22.f, true)).X);
	Check(RcX + 26.f + TitleW + 20.f, RcY + 34.f, Mint);
	C.Text(TEXT("= 지금 판에 있는 재료"), RcX + 26.f + TitleW + 30.f, RcY + 39.f, Sub, 11.f, 0, false, RcTabX(0) - (RcX + TitleW + 90.f));
	// 탭 (클릭 · ←→ · 패드 LB/RB)
	for (int32 I = 0; I < 2; ++I)
	{
		const float X = RcTabX(I);
		const bool bOn = I == RecipeTab, bH = !bOn && InRect(Mouse, X, RcTabY, RcTabW, RcTabH);
		if (bOn) C.RoundFill(X, RcTabY, RcTabW, RcTabH, 9.f, WithAlpha(JokerPink, 0.12f));
		C.Glow(FCanvas::RoundRectPoints(X, RcTabY, RcTabW, RcTabH, 9.f), WithAlpha(bOn ? JokerPink : bH ? Fg : Lav, bOn ? 1.f : 0.55f), bOn ? 1.4f : 1.f, bOn ? 0.5f : 0.f);
		C.TextCentered(I == 0 ? TrF(TEXT("조커  %d"), (int32)EPDJoker::Count) : TrF(TEXT("상위 조커  %d"), UpperJokerCount), X + RcTabW / 2.f, RcTabY + RcTabH / 2.f, bOn ? FLinearColor::White : bH ? Fg : Sub, 12.f, bOn, RcTabW - 10.f);
	}
	const bool bPad = InputSrc == EPDInput::Pad;
	C.Text(bPad ? TEXT("LB") : TEXT("←"), RcTabX(0) - 8.f, RcY + 39.f, Dim, 10.f, 2);
	C.Text(bPad ? TEXT("RB") : TEXT("→"), RcTabX(1) + RcTabW + 6.f, RcY + 39.f, Dim, 10.f, 0);
	C.Lines({FVector2f(RcX + 20.f, RcY + 60.f), FVector2f(RcX + RcW - 20.f, RcY + 60.f)}, WithAlpha(Lav, 0.35f), 0.8f);
	const int32 Hov = RecipeRowAt(Mouse);
	FString Info; // 아래 안내 줄: 마우스 · 커서가 올라간 조커 능력
	if (RecipeTab == 0)
	{
		for (int32 Slot = 0; Slot < (int32)EPDJoker::Count; ++Slot)
		{
			const int32 K = RecipeInfo.Order[Slot];
			const float Y = RcRowY0 + Slot * RcRowH;
			const bool bOpen = Game.JokerOpen(K), bMake = (RecipeInfo.Make >> K) & 1u, bNear = (RecipeInfo.Near >> K) & 1u, bH = K == Hov;
			const std::vector<EPDHand>& Rec = JokerRecipe((EPDJoker)K);
			const std::vector<bool> Have = RecipeHave(Rec, RecipeInfo.Avail);
			const int32 NH = (int32)std::count(Have.begin(), Have.end(), true);
			if (bMake) C.RoundFill(RcX + 14.f, Y - 2.f, RcW - 28.f, RcRowH - 2.f, RadSmall, WithAlpha(Mint, bH ? 0.12f : 0.06f));
			else if (bH) C.RoundFill(RcX + 14.f, Y - 2.f, RcW - 28.f, RcRowH - 2.f, RadSmall, WithAlpha(Fg, 0.05f));
			if (bH) C.Glow(FCanvas::RoundRectPoints(RcX + 14.f, Y - 2.f, RcW - 28.f, RcRowH - 2.f, RadSmall), WithAlpha(bMake ? Mint : Lav, 0.8f), 1.1f, 0.3f);
			C.JokerTower(K, RcX + 40.f, Y + 16.f, 11.f, bOpen ? 0.95f : 0.3f, 0.f);
			C.Text(JokerName(K), RcX + 64.f, Y + 22.f, bOpen ? (bH ? FLinearColor::White : Fg) : Dim, 14.f, 0, true, 140.f); // 재료 수 글은 뺌: 칩 수로 보인다 (영어가 너무 작아짐)
			float X = RcX + 214.f;
			for (int32 I = 0; I < (int32)Rec.size(); ++I)
			{
				const FLinearColor Hc = HandColor(Rec[I]);
				const bool bOk = bOpen && Have[I];
				const FString Nm = TrS(HandShort(Rec[I]));
				const float W = FCanvas::Measure(Nm, FCanvas::Font(11.f, false)).X + (bOk ? 26.f : 16.f);
				if (bOk) C.RoundFill(X, Y + 6.f, W, 20.f, 10.f, WithAlpha(Hc, 0.16f));
				C.Glow(FCanvas::RoundRectPoints(X, Y + 6.f, W, 20.f, 10.f), WithAlpha(bOpen ? Hc : Dim, bOk ? 1.f : 0.55f), 1.1f, bOk ? 0.35f : 0.f);
				C.Text(Nm, X + 8.f, Y + 20.5f, bOk ? Hc : bOpen ? Sub : Dim, 11.f, 0, false);
				if (bOk) Check(X + W - 10.f, Y + 16.f, Mint);
				X += W + 6.f;
			}
			const float SX = RcX + RcW - 28.f;
			if (!bOpen)
			{
				C.Text(TEXT("잠김"), SX, Y + 21.f, Dim, 11.f, 2, false, 70.f);
				DemoLock(C, SX - FCanvas::Measure(TrS(TEXT("잠김")), FCanvas::Font(11.f, false)).X - 14.f, Y + 6.f, Dim, 0.7f);
			}
			else if (bMake) C.Text(TEXT("만들 수 있음"), SX, Y + 21.f, Mint, 12.f, 2, true, 110.f);
			else if (bNear) C.Text(TEXT("1개 모자람"), SX, Y + 21.f, Gold, 12.f, 2, true, 110.f);
			else C.Text(FString::Printf(TEXT("%d / %d"), NH, (int32)Rec.size()), SX, Y + 21.f, Sub, 12.f, 2, false);
			if (bH) Info = bOpen ? FString(BaseJokerAbility(K)) : FString(Tr(TEXT("잠금 해제 메뉴에서 연다")));
		}
	}
	else
	{
		for (int32 U = 0; U < UpperJokerCount; ++U)
		{
			const FVector2f Q = RcUCell(U);
			const FPDUpperDef& D = UpperDef(U);
			const bool bLocked = !Game.UpperOpen(U) || !Game.JokerOpen((int32)D.A) || !Game.JokerOpen((int32)D.B);
			const bool bMake = (RecipeInfo.UMake >> U) & 1u, bH = U == Hov;
			const float W = RcUColW - 10.f, H = RcURowH - 4.f;
			if (bMake) { C.RoundFill(Q.X, Q.Y, W, H, RadSmall, WithAlpha(Mint, bH ? 0.14f : 0.08f)); C.Glow(FCanvas::RoundRectPoints(Q.X, Q.Y, W, H, RadSmall), WithAlpha(Mint, 0.9f), 1.1f, 0.35f); }
			else if (bH) C.Glow(FCanvas::RoundRectPoints(Q.X, Q.Y, W, H, RadSmall), WithAlpha(Lav, 0.7f), 1.f, 0.2f);
			for (int32 J = 0; J < 2; ++J)
			{
				const int32 Jk = (int32)(J == 0 ? D.A : D.B);
				const bool bOn = (RecipeInfo.OnBoard >> Jk) & 1u;
				C.JokerTower(Jk, Q.X + 15.f + J * 26.f, Q.Y + 16.f, 8.f, bLocked ? 0.25f : bOn ? 0.95f : 0.4f, 0.f);
			}
			C.TextCentered(TEXT("+"), Q.X + 28.f, Q.Y + 16.f, Dim, 10.f, false);
			const bool bDemoHide = PD::DemoBuild && !Game.UpperOpen(U); // 데모 (D-507): 못 만드는 상위 조커는 이름을 가린다
			const bool bStar = UpperStar(U);
			const float NameW = W - 60.f - (bLocked ? 22.f : 0.f) - (bStar ? 14.f : 0.f);
			const FString UName = bDemoHide ? FString(TEXT("???")) : TrS(UpperName(U));
			const FLinearColor UCol = bLocked ? Dim : bMake ? Mint : (bH ? FLinearColor::White : Fg);
			int32 NCut = INDEX_NONE; // 큰 글자 (#261): 긴 이름(Tweedledum and Tweedledee)은 두 줄로, 재료 줄은 뺀다 (재료는 왼쪽 조커 그림 둘로 보인다)
			if (GPDMinTextPx > 0.f && FCanvas::Measure(UName, FCanvas::FontRaw(GPDMinTextPx * 0.875f, true)).X > NameW)
				for (int32 Ci = 1; Ci + 1 < UName.Len(); ++Ci)
					if (UName[Ci] == TEXT(' ') && (NCut == INDEX_NONE || FMath::Abs(Ci * 2 - UName.Len()) < FMath::Abs(NCut * 2 - UName.Len()))) NCut = Ci;
			const FString UIng = FString::Printf(TEXT("%s + %s"), *TrS(JokerName((int32)D.A)), *TrS(JokerName((int32)D.B)));
			const float IngW = W - 66.f - (bLocked ? 22.f : 0.f) - (bStar ? 14.f : 0.f); // 자물쇠 · ★ 자리는 뺀다
			// 큰 글자 (#261): 재료 줄이 안 들어가면 빼고 이름만 가운데 (재료는 왼쪽 조커 그림 둘로 보인다)
			const bool bNoIng = GPDMinTextPx > 0.f && FCanvas::Measure(UIng, FCanvas::FontRaw(GPDMinTextPx * 0.875f, false)).X > IngW;
			if (NCut == INDEX_NONE && bNoIng) C.Text(UName, Q.X + 58.f, Q.Y + 21.f, UCol, 12.f, 0, true, NameW);
			else if (NCut != INDEX_NONE)
			{
				C.Text(UName.Left(NCut), Q.X + 58.f, Q.Y + 14.f, UCol, 12.f, 0, true, NameW);
				C.Text(UName.Mid(NCut + 1), Q.X + 58.f, Q.Y + 28.f, UCol, 12.f, 0, true, NameW);
			}
			else
			{
				C.Text(UName, Q.X + 58.f, Q.Y + 15.f, UCol, 12.f, 0, true, NameW);
				C.Text(UIng, Q.X + 58.f, Q.Y + 28.f, bLocked ? Dim : Sub, 9.f, 0, false, IngW);
			}
			if (bStar) C.Text(TEXT("★"), Q.X + W - 6.f, Q.Y + 21.f, WithAlpha(Gold, bLocked ? 0.4f : 1.f), 12.f, 2, true);
			if (bLocked) DemoLock(C, Q.X + W - (bStar ? 28.f : 14.f), Q.Y + 7.f, Dim, 0.65f);
			if (bH) Info = bDemoHide ? FString(Tr(TEXT("정식판에서 만날 수 있는 상위 조커"))) : bLocked ? FString(Tr(TEXT("잠금 해제 메뉴에서 연다"))) : FString(JokerAbility(UpperBase + U));
		}
	}
	// 아래: 안내 (올린 조커 능력 또는 키) + 웨이브 멈춤 표시
	const bool bWave = Game.Phase == EPDPhase::Wave;
	const float InfoW = RcW - 48.f - (bWave ? 170.f : 0.f);
	if (!Info.IsEmpty()) C.Text(Info, RcX + 24.f, RcY + RcH - 16.f, Fg, 11.f, 0, false, InfoW);
	else C.Text(bPad ? TEXT("{R3} {B}: 닫기    {LB} {RB}: 탭    {A}: 만들 수 있는 조커 누르기") : TEXT("Tab · Esc · 오른쪽 클릭: 닫기    ←→: 탭    만들 수 있는 조커 클릭: 만들기"), RcX + 24.f, RcY + RcH - 16.f, Sub, 11.f, 0, false, InfoW);
	if (bWave)
	{
		const float BX = RcX + RcW - 168.f, BY = RcY + RcH - 34.f;
		C.RoundFill(BX, BY, 146.f, 24.f, 12.f, WithAlpha(Gold, 0.1f));
		C.Glow(FCanvas::RoundRectPoints(BX, BY, 146.f, 24.f, 12.f), WithAlpha(Gold, 0.8f), 1.f, 0.3f);
		C.Lines({FVector2f(BX + 14.f, BY + 7.f), FVector2f(BX + 14.f, BY + 17.f)}, Gold, 1.6f);
		C.Lines({FVector2f(BX + 19.f, BY + 7.f), FVector2f(BX + 19.f, BY + 17.f)}, Gold, 1.6f);
		C.Text(TEXT("웨이브 멈춤 중"), BX + 28.f, BY + 16.5f, Gold, 11.f, 0, true, 110.f);
	}
}
