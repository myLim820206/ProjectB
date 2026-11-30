// 넥스트 페스트 데모 화면 (D-507, DOC/design/44 4 · 5절, 이슈 #101 · #102).
// 정식판 안내 창(잠긴 모드 · 칩 상점을 눌렀을 때)과 데모 종료 화면(판 끝 결과 화면 다음 한 장)은 같은 틀이다:
// 제목 '정식판에서 계속' + 정식판에만 있는 것 네 줄 + [위시리스트에 추가] (+ 종료 화면은 [다시 하기]) + [나가기 · 닫기].
// 정식판(PD_DEMO=0)에서는 DemoCard 가 늘 -1 이라 아무것도 그리지 않는다.
#include "PDBoardDraw.h"
#include "PDSteam.h"

namespace
{
constexpr float DemoW = 820.f, DemoH = 540.f, DemoX = DesignW / 2.f - DemoW / 2.f, DemoY = 90.f;
constexpr float DemoBtnW = 236.f, DemoBtnH = 46.f, DemoBtnGap = 18.f, DemoBtnY = DemoY + DemoH - 74.f;
const FLinearColor DemoGold = FLinearColor(FColor::FromHex(TEXT("ffd26e")));
}

void SPDBoardWidget::OpenDemoCard(int32 Kind)
{
	if (!PD::DemoBuild) return;
	DemoCard = Kind;
	bDemoCleared = Kind == 1 && Game.Phase == EPDPhase::Clear;
	UiSound(EPDSound::Move);
}

FVector2f SPDBoardWidget::DemoBtnPos(int32 I) const
{
	const int32 N = DemoBtnCount();
	const float Total = N * DemoBtnW + (N - 1) * DemoBtnGap;
	return FVector2f(DesignW / 2.f - Total / 2.f + I * (DemoBtnW + DemoBtnGap), DemoBtnY);
}

FVector2f SPDBoardWidget::DemoWishPos() const
{
	const FVector2f Q = TitleBtnPos((int32)ETitleItem::Quit, bHasRunSave); // 버튼 묶음 아래 ('최고 기록' 줄 밑)
	return FVector2f(TitleBtnX, Q.Y + TitleBtnH + 44.f);
}

void SPDBoardWidget::DemoAction(int32 Kind)
{
	if (Kind == 0) { PDSteam::OpenFullGameStore(); UiSound(EPDSound::Win); return; } // 위시리스트: 창은 그대로 둔다 (돌아와서 다시 하기 · 나가기)
	const int32 Was = DemoCard;
	DemoCard = -1;
	if (Was != 1) { UiSound(EPDSound::Move); return; } // 정식판 안내 창: 닫기만
	if (Kind == 1) { RestartRun(); return; } // 다시 하기 (30 모드 그대로)
	Game.NewGame(false); // 나가기 = 시작 화면
	TitleSel = bHasRunSave ? (int32)ETitleItem::Continue : (int32)ETitleItem::Start;
	UiSound(EPDSound::Move);
}

void SPDBoardWidget::DemoCardClick(FVector2f P, bool bRight)
{
	if (bRight) { if (DemoCard == 0) DemoAction(2); return; } // 오른쪽 클릭: 안내 창만 닫는다 (종료 화면은 버튼으로)
	for (int32 I = 0; I < DemoBtnCount(); ++I)
	{
		const FVector2f B = DemoBtnPos(I);
		if (InRect(P, B.X, B.Y, DemoBtnW, DemoBtnH)) { DemoAction(DemoBtnKind(I)); return; }
	}
	if (DemoCard == 0 && !InRect(P, DemoX, DemoY, DemoW, DemoH)) DemoAction(2); // 안내 창 바깥 = 닫기
}

void SPDBoardWidget::DemoCardKey(const FKey& K)
{
	if (K == EKeys::Escape) DemoAction(2);
	else if (K == EKeys::W) DemoAction(0);
	else if ((K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::R) && DemoCard == 1) DemoAction(1);
	else if (K == EKeys::Enter && DemoCard == 0) DemoAction(2);
}

void SPDBoardWidget::DemoLock(FCanvas& C, float CX, float Y, const FLinearColor& Col, float S)
{
	C.Glow(FCanvas::RoundRectPoints(CX - 8.f * S, Y + 9.f * S, 16.f * S, 12.f * S, 2.f * S), Col, 1.3f, 0.3f);
	C.Lines({FVector2f(CX - 5.f * S, Y + 9.f * S), FVector2f(CX - 5.f * S, Y + 4.f * S), FVector2f(CX, Y), FVector2f(CX + 5.f * S, Y + 4.f * S), FVector2f(CX + 5.f * S, Y + 9.f * S)}, Col, 1.3f);
}

void SPDBoardWidget::PaintDemoTitleWish(FCanvas& C) const
{
	if (!PD::DemoBuild) return;
	const FVector2f P = DemoWishPos();
	const bool bH = InRect(Mouse, P.X, P.Y, DemoWishW, DemoWishH);
	TubeBtn(C, P.X, P.Y, DemoWishW, DemoWishH, Tr(TEXT("정식판 위시리스트")), bH, DemoGold, 0.5f + 0.5f * FMath::Sin(Clock * 4.f), 13.f);
	C.TextCentered(TEXT("체험판 · 30 모드"), P.X + DemoWishW / 2.f, P.Y + DemoWishH + 16.f, Hex(TEXT("8a94a6")), 11.f, false, DemoWishW);
}

void SPDBoardWidget::PaintDemoCard(FCanvas& C) const
{
	if (DemoCard < 0) return;
	const FLinearColor Pink = Hex(TEXT("ff6aaa")), Fg = Hex(TEXT("dce4f0")), Dim = Hex(TEXT("8a94a6")), Lav = Hex(TEXT("a896e1"));
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Clock * 4.f);
	C.Box(0.f, 0.f, DesignW, DesignH, Hex(TEXT("06060b"), DemoCard == 1 ? 0.97f : 0.9f));
	C.Box(DemoX, DemoY, DemoW, DemoH, Hex(TEXT("0a0b14"), 0.96f));
	C.Glow(FCanvas::RoundRectPoints(DemoX, DemoY, DemoW, DemoH, RadPanel), WithAlpha(Pink, 0.85f), 1.8f, 0.6f);
	C.Glow(FCanvas::RoundRectPoints(DemoX + 6.f, DemoY + 6.f, DemoW - 12.f, DemoH - 12.f, RadSmall), WithAlpha(Lav, 0.5f), 1.f, 0.25f);
	float Y = DemoY + 40.f;
	if (bDemoCleared) { NeonText(C, Tr(TEXT("30 모드 클리어!")), DesignW / 2.f, Y + 6.f, DemoGold, 24.f, 1, 0.9f + 0.1f * Pulse); Y += 34.f; }
	else if (DemoCard == 0) { C.TextCentered(TEXT("데모에서는 30 모드만 할 수 있어요"), DesignW / 2.f, Y, Dim, 13.f, false, DemoW - 60.f); Y += 22.f; }
	C.TextCentered(TEXT("바 앨리스: 늦은 밤의 포커"), DesignW / 2.f, Y + 6.f, Fg, 15.f, true, DemoW - 60.f);
	Y += 50.f;
	NeonText(C, Tr(TEXT("정식판에서 계속")), DesignW / 2.f, Y, Pink, 36.f, 1, 1.f);
	Y += 22.f;
	C.Lines({FVector2f(DesignW / 2.f - 200.f, Y), FVector2f(DesignW / 2.f + 200.f, Y)}, WithAlpha(Lav, 0.5f), 1.f);
	Y += 24.f;
	// 정식판에만 있는 것 네 줄: 아이콘 칸(왼쪽) + 한 줄
	const float IX = DemoX + 150.f, TX = IX + 60.f, RowH = 62.f;
	static const TCHAR* Lines4[4] = {TEXT("60 · 100 · 무한 모드와 최종 보스"), TEXT("상위 조커 30종 전부"), TEXT("영구 강화 · 칵테일 해금"), TEXT("도전 과제 27종")};
	static const TCHAR* Subs4[4] = {TEXT("더 긴 판, 더 센 보스, 끝없는 밤"), TEXT("데모의 험프티 덤프티 · 바다코끼리와 목수 말고도 28종"), TEXT("판마다 모은 칩으로 강해지고 새 칵테일을 연다"), TEXT("스팀 도전 과제")};
	for (int32 R = 0; R < 4; ++R)
	{
		const float RY = Y + R * RowH, CY = RY + 20.f;
		switch (R)
		{
		case 0: NeonText(C, TEXT("∞"), IX, CY + 12.f, Pink, 30.f, 1, 0.9f); break;
		case 1: // 상위 조커 실루엣 셋 (데모에서 못 만드는 것)
			for (int32 K = 0; K < 3; ++K) { static const int32 Sil[3] = {29, 9, 23}; C.JokerTower(UpperBase + Sil[K], IX - 26.f + K * 26.f, CY, 11.f, 0.3f, 0.f); }
			break;
		case 2: C.Shape(EPDSuit::Diamond, IX, CY, 13.f, DemoGold, 1.6f, 0.6f); break;
		default: AchIcon(C, 0, true, false, IX - 18.f, CY - 18.f, 36.f); break;
		}
		C.Text(Lines4[R], TX, CY - 2.f, Fg, 17.f, 0, true, DemoW - (TX - DemoX) - 40.f);
		C.Text(Subs4[R], TX, CY + 18.f, Dim, 11.f, 0, false, DemoW - (TX - DemoX) - 40.f);
	}
	// 버튼: [위시리스트에 추가] (+ [다시 하기]) + [나가기 / 닫기]
	for (int32 I = 0; I < DemoBtnCount(); ++I)
	{
		const FVector2f B = DemoBtnPos(I);
		const int32 Kd = DemoBtnKind(I);
		const bool bH = InRect(Mouse, B.X, B.Y, DemoBtnW, DemoBtnH);
		const TCHAR* Label = Kd == 0 ? TEXT("위시리스트에 추가") : Kd == 1 ? TEXT("다시 하기") : DemoCard == 1 ? TEXT("나가기") : TEXT("닫기");
		const FLinearColor Col = Kd == 0 ? DemoGold : Kd == 1 ? BtnColPrimary() : DemoCard == 1 ? BtnColExit() : BtnColDefault();
		TubeBtn(C, B.X, B.Y, DemoBtnW, DemoBtnH, Tr(Label), bH || (Kd == 0 && !InRect(Mouse, DemoX, DemoBtnY, DemoW, DemoBtnH)), Col, Pulse, Kd == 0 ? 17.f : 16.f);
	}
	C.TextCentered(DemoCard == 1 ? TEXT("W: 위시리스트 · Enter: 다시 하기 · Esc: 나가기") : TEXT("W: 위시리스트 · Esc: 닫기"), DesignW / 2.f, DemoY + DemoH + 22.f, Dim, 11.f, false, DemoW);
}
