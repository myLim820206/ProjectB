// 패드 조작 (D-533): 스팀덱 · 엑스박스 · 플스 패드로 게임 전체를 한다.
// 방식 = '스냅 커서'. 패드는 마우스와 같은 포인터(Mouse)를 움직이고 A 는 왼쪽 클릭(Click)과 같다. 그래서 툴팁 · 칸 메뉴 · 놓기 미리보기 ·
// 합성 꼬리표처럼 마우스 올리기에 기대는 코드가 고치지 않고 그대로 돈다. 나중에 터치(길게 누르기 = 올리기, 탭 = 클릭)도 같은 길(SetPointer · Click)을 쓴다.
//   왼쪽 스틱  커서 (가속, 놓으면 칸 · 카드 가운데로 끌림)      십자키  그 방향의 다음 눌리는 곳으로 한 칸씩
//   A  누르기 (왼쪽 클릭)    B  취소 · 닫기    Y  오른쪽 클릭 (칸 메뉴 · 카드 버리기 · 재료 빼기), 보상 화면은 건너뛰기    X  자리바꿈
//   LB / RB  손패 카드 이전 / 다음 (도감 · 잠금 해제: 쪽, 트리: 축소 / 확대)    LT / RT  족보 메뉴판 줄로 커서 이동 (도감: 탭)
//   ≡ 메뉴    ⧉ 일시정지    L3 배속    R3 조커 레시피 창 (D-535)    오른쪽 스틱  스킬 트리 옮기기
// 시작 · 메뉴 · 설정 · 모드 고르기 · 랭킹 · 결과 화면은 원래 키보드(방향키 + Enter)로 되던 곳이라 십자키 · 스틱 = 방향키, A = Enter, B = Esc 로 바꿔 넘긴다.
// Steam Input 기본 설정(게임패드)은 패드를 XInput 으로 넘겨 주므로 스팀덱(Proton)에서도 이 엔진 패드 키로 들어온다. 버튼 그림 · 공식 설정은 D2.
#include "PDBoardDraw.h"
#include "InputCoreTypes.h"

namespace
{
constexpr float PadDead = 0.22f;                           // 스틱 데드존
constexpr float PadSpeedMin = 320.f, PadSpeedMax = 1150.f; // 커서 속도 (설계 px/초): 밀기 시작 → PadAccelT 뒤 최고
constexpr float PadAccelT = 0.45f;
constexpr float PadSnapK = 16.f;                           // 스틱을 놓은 뒤 칸 가운데로 끌리는 세기 (1/초)

FVector2f DeadZone(FVector2f V)
{
	const float L = V.Size();
	if (L < PadDead) return FVector2f(0.f, 0.f);
	return V / L * FMath::Min(1.f, (L - PadDead) / (1.f - PadDead));
}
bool IsDPad(const FKey& K) { return K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_DPad_Right; }
bool IsStickDir(const FKey& K) { return K == EKeys::Gamepad_LeftStick_Up || K == EKeys::Gamepad_LeftStick_Down || K == EKeys::Gamepad_LeftStick_Left || K == EKeys::Gamepad_LeftStick_Right; }
// 방향 → 방향키 (목록 화면) · 방향 벡터 (커서 화면, 아래 = +Y)
FKey DirKey(const FKey& K)
{
	if (K == EKeys::Gamepad_DPad_Up || K == EKeys::Gamepad_LeftStick_Up) return EKeys::Up;
	if (K == EKeys::Gamepad_DPad_Down || K == EKeys::Gamepad_LeftStick_Down) return EKeys::Down;
	if (K == EKeys::Gamepad_DPad_Left || K == EKeys::Gamepad_LeftStick_Left) return EKeys::Left;
	return EKeys::Right;
}
FVector2f DirVec(const FKey& K)
{
	const FKey D = DirKey(K);
	return D == EKeys::Up ? FVector2f(0.f, -1.f) : D == EKeys::Down ? FVector2f(0.f, 1.f) : D == EKeys::Left ? FVector2f(-1.f, 0.f) : FVector2f(1.f, 0.f);
}
FVector2f RectMid(float X, float Y, float W, float H) { return FVector2f(X + W / 2.f, Y + H / 2.f); }
}

bool SPDBoardWidget::PadListScreen() const
{
	if (LoadT > 0.f || bSplash || DemoCard >= 0 || bRanking || bSettings || bMenu) return true;
	if (Game.Phase == EPDPhase::Title) return !bUnlock && !bUpg; // 시작 화면 · 모드 고르기 (잠금 해제 · 영구 강화는 커서)
	return Game.Phase == EPDPhase::Clear || Game.Phase == EPDPhase::Over;
}

bool SPDBoardWidget::PadCursorShown() const { return InputSrc == EPDInput::Pad && !PadListScreen(); }

void SPDBoardWidget::SetPointer(FVector2f P, EPDInput Src)
{
	InputSrc = Src;
	Mouse = FVector2f(FMath::Clamp(P.X, 0.f, DesignW - 1.f), FMath::Clamp(P.Y, 0.f, DesignH - 1.f));
	PointerMoved();
}

FReply SPDBoardWidget::PadKey(const FKey& K, bool bRepeat, bool bShift)
{
	const bool bDir = IsDPad(K) || IsStickDir(K);
	if (bRepeat && !bDir) return FReply::Handled(); // 방향만 누르고 있으면 반복 (엔진 패드 반복)
	InputSrc = EPDInput::Pad;
	const bool bA = K == EKeys::Gamepad_FaceButton_Bottom, bB = K == EKeys::Gamepad_FaceButton_Right;
	if (PadListScreen())
	{
		if (bDir) { KeyAction(DirKey(K), bShift); return FReply::Handled(); } // 패드 키는 언제나 받았다고 돌려준다 (안 받으면 Slate 가 초점 이동을 시도)
		const bool bOverOnly = Game.Phase == EPDPhase::Over && LoadT <= 0.f && !bSplash && DemoCard < 0 && !bRanking && !bSettings && !bMenu;
		if (bOverOnly && !PD::DemoBuild && (bB || K == EKeys::Gamepad_Special_Right)) { Click(RectMid(OverMenuX, OverBtnY, OverBtnW, OverBtnH), false); return FReply::Handled(); } // 게임 오버: B = [메인 메뉴로]
		if (bA) KeyAction(EKeys::Enter, bShift);
		else if (bB || K == EKeys::Gamepad_Special_Right) KeyAction(EKeys::Escape, bShift); // ≡ 는 메뉴 닫기에도
		return FReply::Handled();
	}
	if (IsStickDir(K)) return FReply::Handled(); // 커서 화면에선 왼쪽 스틱은 아날로그 값으로 (TickPad)
	const bool bBook = bCodex || (Game.Phase == EPDPhase::Title && bUnlock);
	const bool bBoard = (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave) && !bCodex && !bTree && !bUpg;
	if (bRecipe) // 조커 레시피 창 (D-535): 십자키 = 탭 · 줄, A = 누르기, LB/RB = 탭, B · R3 · ≡ = 닫기
	{
		if (IsDPad(K)) PadSnap(DirVec(K));
		else if (bA) Click(Mouse, false);
		else if (bB || K == EKeys::Gamepad_RightThumbstick || K == EKeys::Gamepad_Special_Right) ToggleRecipe();
		else if (K == EKeys::Gamepad_LeftShoulder || K == EKeys::Gamepad_RightShoulder || K == EKeys::Gamepad_LeftTrigger || K == EKeys::Gamepad_RightTrigger)
		{
			const int32 T = K == EKeys::Gamepad_LeftShoulder || K == EKeys::Gamepad_LeftTrigger ? 0 : 1;
			if (T != RecipeTab) { RecipeTab = T; UiSound(EPDSound::Move); }
		}
		return FReply::Handled();
	}
	if (IsDPad(K)) { PadSnap(DirVec(K)); return FReply::Handled(); }
	if (bA) { Click(Mouse, false); return FReply::Handled(); }
	if (bB) { PadBack(); return FReply::Handled(); }
	if (K == EKeys::Gamepad_FaceButton_Top) // Y: 오른쪽 클릭 (칸 메뉴 · 카드 버리기 · 재료 빼기). 보상 화면은 건너뛰기 (S)
	{
		if (Game.Phase == EPDPhase::Reward && SuitPickIdx < 0) { KeyAction(EKeys::S, bShift); return FReply::Handled(); }
		Click(Mouse, true);
		return FReply::Handled();
	}
	if (K == EKeys::Gamepad_FaceButton_Left) { if (bBoard) KeyAction(EKeys::X, bShift); return FReply::Handled(); } // 자리바꿈
	if (K == EKeys::Gamepad_LeftShoulder || K == EKeys::Gamepad_RightShoulder)
	{
		const int32 D = K == EKeys::Gamepad_RightShoulder ? 1 : -1;
		if (bBook) CdxGo(UnlockTab, UnlockPage + D);
		else if (bTree) { TreeZoom = FMath::Clamp(TreeZoom * (D > 0 ? 1.15f : 1.f / 1.15f), 0.55f, 2.5f); if (FMath::IsNearlyEqual(TreeZoom, 1.f, 0.03f)) TreeZoom = 1.f; ClampTreePan(); }
		else if (bBoard && !Game.Hand.empty()) // 손패 카드 고르기 (숫자키 · 카드 클릭과 같음)
		{
			const int32 N = (int32)Game.Hand.size();
			Sel = Sel < 0 ? (D > 0 ? 0 : N - 1) : (Sel + D + N) % N;
			UiSound(EPDSound::Move);
		}
		return FReply::Handled();
	}
	if (K == EKeys::Gamepad_LeftTrigger || K == EKeys::Gamepad_RightTrigger)
	{
		const int32 D = K == EKeys::Gamepad_RightTrigger ? 1 : -1;
		if (bBook) { CdxGo(CdxTabAt((CdxSlotOf(UnlockTab) + D + CdxTabs()) % CdxTabs()), 0); return FReply::Handled(); }
		if (!bBoard) return FReply::Handled();
		// 족보 메뉴판 (조커 만들기 중엔 조커 목록) 줄로 커서를 옮긴다. A 로 그 줄을 누른다
		TArray<FVector2f> MenuRows; // 지역 이름 MenuRows: 전역 Rows(PDCore.h) 를 가리면 MSVC 쉬핑 C4459 오류
		if (InCraft()) for (int32 R = 0; R <= (int32)JokerList.size() && R < HandRowsN; ++R) MenuRows.Add(FVector2f(LX + LW / 2.f, HandRowY0 + (R + 0.5f) * HandRowH));
		else for (int32 R = 0; R < HandRowsN; ++R) MenuRows.Add(FVector2f(LX + LW / 2.f, HandMenuTop(HandMenuOrder[R]) + HandMenuRowH / 2.f));
		int32 Now = -1;
		for (int32 R = 0; R < MenuRows.Num(); ++R) if (FMath::Abs(Mouse.X - MenuRows[R].X) < LW / 2.f && FMath::Abs(Mouse.Y - MenuRows[R].Y) < 14.f) Now = R;
		if (MenuRows.IsEmpty()) return FReply::Handled();
		const int32 Next = Now < 0 ? (D > 0 ? 0 : MenuRows.Num() - 1) : (Now + D + MenuRows.Num()) % MenuRows.Num();
		SetPointer(MenuRows[Next], EPDInput::Pad); bPadSnapping = false;
		return FReply::Handled();
	}
	if (K == EKeys::Gamepad_Special_Right) // ≡: 메뉴 (덮는 창이 열려 있으면 닫기)
	{
		if (bBook || bTree || bUpg) PadBack();
		else if (bBoard || Game.Phase == EPDPhase::Reward) { bMenu = true; MenuSel = 0; Sel = -1; UiSound(EPDSound::Move); }
		return FReply::Handled();
	}
	if (K == EKeys::Gamepad_Special_Left) { if (bBoard) KeyAction(EKeys::P, bShift); return FReply::Handled(); } // ⧉: 일시정지
	if (K == EKeys::Gamepad_LeftThumbstick) { if (bBoard) KeyAction(EKeys::F, bShift); return FReply::Handled(); } // L3: 배속
	if (K == EKeys::Gamepad_RightThumbstick) { if (bBoard) ToggleRecipe(); return FReply::Handled(); } // R3: 조커 레시피 창 (D-535)
	return FReply::Handled(); // 그 밖: 비워 둔다
}

void SPDBoardWidget::PadBack()
{
	if (bRecipe) { ToggleRecipe(); return; } // 조커 레시피 창 (D-535)
	if (bCodex || (Game.Phase == EPDPhase::Title && bUnlock)) { CdxClick(Mouse, true); return; } // 오른쪽 클릭 = 닫기
	if (bUpg) { bUpg = false; return; }
	if (bTree) { bTree = false; bTreeDrag = false; return; }
	if (HintNow >= 0) { FinishHint(); UiSound(EPDSound::Move); return; } // 도움말 카드 [알겠어]
	if (Game.Phase == EPDPhase::Reward) { if (SuitPickIdx >= 0) { SuitPickIdx = -1; UiSound(EPDSound::Move); } return; }
	if (Game.Phase != EPDPhase::Build && Game.Phase != EPDPhase::Wave) return;
	// 판: Esc 와 같은 순서로 하나씩 끈다. 다 꺼져 있으면 아무것도 안 한다 (메뉴는 ≡)
	if (CineActive()) { SkipCine(); return; }
	if (!PickCells.empty()) { PickCells.clear(); return; }
	if (MenuCell >= 0) { CloseCellMenu(); UiSound(EPDSound::Move); return; }
	if (SellCell >= 0) { SellCell = -1; return; }
	if (bSwapMode) { bSwapMode = false; SwapFrom = -1; return; }
	if (Sel >= 0) { Sel = -1; return; }
	if ((InCraft() || InFeed()) && CellAt(Mouse) >= 0) { Click(Mouse, true); return; } // 판 위: 오른쪽 클릭과 같게 (재료 빼기 · 모드 끄기)
	if (InCraft() && (CraftJoker >= 0 || InMerge())) { CraftJoker = -1; MergeOff(); return; }
	if (InCraft()) { ToggleCraft(); return; }
	if (InFeed()) { ToggleFeed(); return; }
	if (HandFilter >= 0) { HandFilter = -1; return; }
}

void SPDBoardWidget::PadTargets(TArray<FVector2f>& Out) const
{
	auto Rect = [&Out](float X, float Y, float W, float H) { Out.Add(RectMid(X, Y, W, H)); };
	auto Box = [&Out](const FBox2f& B) { if (B.bIsValid && B.Max.X > B.Min.X) Out.Add(B.GetCenter()); };
	if (bCodex || (Game.Phase == EPDPhase::Title && bUnlock)) { CdxTargets(Out); return; }
	if (bRecipe) { RecipeTargets(Out); return; } // 조커 레시피 창 (D-535)
	if (bTree)
	{
		Rect(CdxCloseX, CdxCloseY, CdxCloseW, CdxCloseH);
		for (int32 Id = 0; Id < TreeNodeCount(); ++Id) Out.Add(TreeToScreen(TreeNodePos(Id)));
		return;
	}
	if (bUpg)
	{
		Rect(CdxCloseX, CdxCloseY, CdxCloseW, CdxCloseH);
		for (int32 U = 0; U < (int32)EPDUpgrade::Count; ++U)
			for (int32 K = 0; K < 4; ++K) { const FVector2f B = UpgButtonPos(U, K); Rect(B.X, B.Y, UpgBtnW, UpgBtnH); }
		return;
	}
	if (Game.Phase == EPDPhase::Reward)
	{
		if (SuitPickIdx >= 0) for (int32 S = 0; S < 4; ++S) { const FVector2f Q = SuitPickPos(S); Rect(Q.X, Q.Y, SuitPickW, SuitPickH); }
		else for (int32 I = 0; I < (int32)Game.Rewards.size(); ++I) { const FVector2f R = RewardPos(I); Rect(R.X, R.Y, RewardW, RewardH); }
		return;
	}
	if (Game.Phase != EPDPhase::Build && Game.Phase != EPDPhase::Wave) return;
	if (HintNow >= 0) { Box(HintOkRect); Box(HintOffRect); }
	if (SellCell >= 0) Box(SellBtnRect);
	CellMenuTargets(Out);
	for (int32 Y = 0; Y < Rows; ++Y)
		for (int32 X = 0; X < Cols; ++X) Out.Add(FVector2f(FX + (X + 0.5f) * CS, FY + (Y + 0.5f) * CS));
	const int32 N = (int32)Game.Hand.size();
	for (int32 I = 0; I < N; ++I) Rect(HandCardX(I, N), HandY, CardW, CardH);
	if (InCraft()) for (int32 R = 0; R <= (int32)JokerList.size() && R < HandRowsN; ++R) Out.Add(FVector2f(LX + LW / 2.f, HandRowY0 + (R + 0.5f) * HandRowH));
	else for (int32 R = 0; R < HandRowsN; ++R) Out.Add(FVector2f(LX + LW / 2.f, HandMenuTop(HandMenuOrder[R]) + HandMenuRowH / 2.f));
	if (!InCraft()) Out.Add(FVector2f(LX + 150.f + 40.f, HandMenuTop(HandMenuOrder[10]) - 19.f)); // [레시피] 단추 (D-535, PDBoardRecipe.cpp RcBtn)
	if (Game.Swaps > 0) Rect(SwapBtnX, SwapBtnY, SwapBtnW, SwapBtnH);
	if (Game.Phase == EPDPhase::Build) Rect(RBtnX, StartBtnY, RBtnW, StartBtnH);
	Rect(TreeBtnX, TreeBtnY, RBtnW, TreeBtnH); // 누르는 자리는 Click() 과 같게 (오른쪽 패널 폭)
	for (int32 K = 0; K < 2; ++K) Rect(SpdBtnX + K * SpdBtnGap, SpdBtnY, SpdBtnW, SpdBtnH);
	Out.Add(TvDialPos());
	Rect(SetOpenX, HudBtnY, HudBtnS, HudBtnS);
	Rect(PauseBtnX, HudBtnY, HudBtnS, HudBtnS);
}

void SPDBoardWidget::PadSnap(FVector2f Dir)
{
	TArray<FVector2f> Ts;
	PadTargets(Ts);
	int32 Best = -1;
	float BestScore = TNumericLimits<float>::Max();
	for (int32 I = 0; I < Ts.Num(); ++I)
	{
		const FVector2f D = Ts[I] - Mouse;
		const float Along = D.X * Dir.X + D.Y * Dir.Y, Perp = FMath::Abs(D.X * Dir.Y - D.Y * Dir.X);
		if (Along < 6.f || Perp > Along * 3.f) continue; // 그 방향 앞쪽 (옆으로 너무 비낀 곳은 빼고)
		const float Score = Along + Perp * 2.f;          // 곧장 앞에 있는 것 먼저 (판에서는 바로 옆 칸)
		if (Score < BestScore) { BestScore = Score; Best = I; }
	}
	if (Best >= 0) { SetPointer(Ts[Best], EPDInput::Pad); bPadSnapping = false; }
}

void SPDBoardWidget::TickPad(float Dt)
{
#if !WITH_EDITOR
	// 패드 입력은 키보드 초점을 가진 위젯으로만 온다. 스팀 오버레이 · 창 바꾸기 뒤 초점을 되찾는다 (마우스는 누르면 되찾지만 패드는 그럴 수 없다)
	static float FocusT = 0.f;
	if ((FocusT -= Dt) <= 0.f)
	{
		FocusT = 0.5f;
		if (FSlateApplication::Get().IsActive() && !HasKeyboardFocus()) FSlateApplication::Get().SetKeyboardFocus(SharedThis(this), EFocusCause::SetDirectly);
	}
#endif
	if (!HasKeyboardFocus()) PadL = PadR = FVector2f(0.f, 0.f); // 초점을 잃은 동안 스틱을 놓으면 0 이 안 온다: 커서가 혼자 흐르지 않게
	if (PadListScreen()) { PadStickT = 0.f; bPadSnapping = false; return; }
	const FVector2f L = DeadZone(PadL);
	if (L.X != 0.f || L.Y != 0.f)
	{
		PadStickT = FMath::Min(PadStickT + Dt, PadAccelT);
		const float Mag = L.Size(), Spd = FMath::Lerp(PadSpeedMin, PadSpeedMax, PadStickT / PadAccelT) * FMath::Max(0.12f, Mag * Mag); // 살짝 밀면 느리게 (칸 하나 맞추기)
		SetPointer(Mouse + FVector2f(L.X, -L.Y) / Mag * Spd * Dt, EPDInput::Pad);
		bPadSnapping = true;
	}
	else
	{
		PadStickT = 0.f;
		if (bPadSnapping && InputSrc == EPDInput::Pad) // 스틱을 놓으면 칸 · 손패 카드 가운데로 끌린다 (작은 칸을 정확히 맞추지 않아도 되게)
		{
			bool bHas = false;
			FVector2f Goal = Mouse;
			const bool bBoard = (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave) && !bCodex && !bTree && !bUpg && !bRecipe && MenuCell < 0;
			if (const int32 Cell = CellAt(Mouse); bBoard && Cell >= 0) { Goal = FVector2f(FX + (Cell % Cols + 0.5f) * CS, FY + (Cell / Cols + 0.5f) * CS); bHas = true; }
			else if (bBoard)
			{
				const int32 N = (int32)Game.Hand.size();
				for (int32 I = 0; I < N; ++I) if (InRect(Mouse, HandCardX(I, N), HandY, CardW, CardH)) { Goal = RectMid(HandCardX(I, N), HandY, CardW, CardH); bHas = true; }
			}
			if (!bHas) bPadSnapping = false;
			else
			{
				FVector2f P = Mouse + (Goal - Mouse) * FMath::Min(1.f, PadSnapK * Dt);
				if (FVector2f::Distance(P, Goal) < 0.5f) { P = Goal; bPadSnapping = false; }
				SetPointer(P, EPDInput::Pad);
			}
		}
	}
	const FVector2f R = DeadZone(PadR); // 오른쪽 스틱: 스킬 트리 옮기기 (끌기 자리)
	if (bTree && (R.X != 0.f || R.Y != 0.f)) { InputSrc = EPDInput::Pad; TreePan -= FVector2f(R.X, -R.Y) * 700.f * Dt; ClampTreePan(); }
}

FReply SPDBoardWidget::OnAnalogValueChanged(const FGeometry& MyGeometry, const FAnalogInputEvent& InAnalogInputEvent)
{
	const FKey K = InAnalogInputEvent.GetKey();
	const float V = InAnalogInputEvent.GetAnalogValue();
	if (K == EKeys::Gamepad_LeftX) PadL.X = V;
	else if (K == EKeys::Gamepad_LeftY) PadL.Y = V;
	else if (K == EKeys::Gamepad_RightX) PadR.X = V;
	else if (K == EKeys::Gamepad_RightY) PadR.Y = V;
	else if (!K.IsGamepadKey()) return SCompoundWidget::OnAnalogValueChanged(MyGeometry, InAnalogInputEvent);
	return FReply::Handled(); // 패드 아날로그는 다 받는다 (안 받으면 Slate 가 스틱으로 초점 이동을 하려 든다)
}

FCursorReply SPDBoardWidget::OnCursorQuery(const FGeometry& MyGeometry, const FPointerEvent& CursorEvent) const
{
	if (InputSrc == EPDInput::Pad) return FCursorReply::Cursor(EMouseCursor::None); // 패드 중엔 윈도우 화살표를 숨기고 패드 커서만
	return SCompoundWidget::OnCursorQuery(MyGeometry, CursorEvent);
}

void SPDBoardWidget::PaintPadCursor(FCanvas& C) const
{
	if (!PadCursorShown()) return;
	const FLinearColor Cc = Hex(TEXT("7fd6ff"));
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Clock * 5.f);
	const bool bBoard = (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave) && !bCodex && !bTree && !bUpg && !bRecipe;
	if (const int32 Cell = CellAt(Mouse); bBoard && Cell >= 0) // 커서가 든 칸 테두리 (포커스)
	{
		const float X = FX + (Cell % Cols) * CS, Y = FY + (Cell / Cols) * CS;
		C.Glow(FCanvas::RoundRectPoints(X + 1.f, Y + 1.f, CS - 2.f, CS - 2.f, 6.f), Cc, 1.6f, 0.35f + 0.35f * Pulse);
	}
	// 커서: 빛나는 고리 + 흰 점 (마우스 화살표와 모양이 달라 패드 커서임을 알 수 있게)
	C.Glow(FCanvas::CirclePoints(Mouse, 11.f, 24), Cc, 1.8f, 0.75f);
	C.FillPoly(FCanvas::CirclePoints(Mouse, 2.6f, 12), FLinearColor::White);
}

// ---- 터치 (D-543, 스팀덱 화면 · 나중 폰의 바탕): 패드와 같은 포인터(Mouse) · 누르기(Click) 길을 쓴다.
// 손가락을 대면 그 자리에 '마우스 올리기' (툴팁 · 합성 꼬리표 · 놓기 미리보기)가 뜨고, 떼면 사라진다. 그래서 길게 누르기 = 툴팁.
// 누르기(Click)는 손을 뗄 때, 조금만 움직였고(TouchSlop) 짧게(TouchTapT) 눌렀을 때만 → 툴팁을 보려고 길게 누르거나 끌어 본 것은 누르기가 아니다.
// 스킬 트리 빈 곳은 마우스처럼 끌어서 옮긴다 (D-376). 첫 손가락만 본다 (두 손가락 확대 · 쓸어 넘기기는 폰 M3).
namespace
{
constexpr float TouchSlop = 14.f;  // 설계 px: 이보다 움직이면 끌기
constexpr double TouchTapT = 0.45; // 초: 이보다 길면 길게 누르기 (툴팁만)
}

FReply SPDBoardWidget::OnTouchStarted(const FGeometry& MyGeometry, const FPointerEvent& TouchEvent)
{
	if (TouchId >= 0 && TouchId != (int32)TouchEvent.GetPointerIndex()) return FReply::Handled(); // 둘째 손가락은 무시
	TouchId = (int32)TouchEvent.GetPointerIndex();
	const FVector2f P = ToDesign(MyGeometry, TouchEvent);
	TouchFrom = P;
	TouchT0 = FPlatformTime::Seconds();
	bTouchMoved = false;
	SetPointer(P, EPDInput::Touch);
	if (bTree && TreeHoverAt(P) < 0) { bTreeDrag = true; TreeDragFrom = P; TreePanFrom = TreePan; } // 트리 빈 곳: 끌어서 옮기기
	return FReply::Handled().CaptureMouse(SharedThis(this)).SetUserFocus(SharedThis(this), EFocusCause::Mouse);
}

FReply SPDBoardWidget::OnTouchMoved(const FGeometry& MyGeometry, const FPointerEvent& TouchEvent)
{
	if ((int32)TouchEvent.GetPointerIndex() != TouchId) return FReply::Handled();
	const FVector2f P = ToDesign(MyGeometry, TouchEvent);
	if (FVector2f::Distance(P, TouchFrom) > TouchSlop) bTouchMoved = true;
	if (bTreeDrag && bTree) { InputSrc = EPDInput::Touch; Mouse = P; TreePan = TreePanFrom + (P - TreeDragFrom); ClampTreePan(); return FReply::Handled(); }
	SetPointer(P, EPDInput::Touch); // 누른 채 끌면 올린 자리가 따라간다 (툴팁을 옮겨 보기)
	return FReply::Handled();
}

FReply SPDBoardWidget::OnTouchEnded(const FGeometry& MyGeometry, const FPointerEvent& TouchEvent)
{
	if ((int32)TouchEvent.GetPointerIndex() != TouchId) return FReply::Handled();
	TouchId = -1;
	const FVector2f P = ToDesign(MyGeometry, TouchEvent);
	const bool bWasDrag = bTreeDrag;
	bTreeDrag = false;
	const bool bTap = !bTouchMoved && FPlatformTime::Seconds() - TouchT0 < TouchTapT;
	if (bTap)
	{
		InputSrc = EPDInput::Touch;
		Mouse = P;
		PointerMoved();
		Click(P, false);
		if (bWasDrag || bTree) bTreeDrag = false; // 트리 빈 곳 탭: Click 이 켠 끌기를 바로 끈다
	}
	// 손을 떼면 올리기를 끈다 (툴팁 · 미리보기가 손가락 자리에 남지 않게). 화면 밖으로 보낸다
	InputSrc = EPDInput::Touch;
	Mouse = FVector2f(-100.f, -100.f);
	HoverX = HoverY = -1;
	return FReply::Handled().ReleaseMouseCapture();
}
