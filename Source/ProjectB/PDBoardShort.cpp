// 홍보 쇼츠 촬영 (-pdshort=N, 개발 빌드만, DOC/design/67 · 이슈 #275).
// 조커 한 종을 판에 세워 보여 준다. N = 0~9 기본 조커 (EPDJoker 순서), 10~39 상위 조커 (UpperBase + 상위 번호).
//   기본 조커: 레시피 족보를 판에 따로따로 깔아 두고 → 2.5초에 조커 만들기 (깨어나는 연출) → 주변 대각선 네 칸에 카드를 놓아 능력을 보여 준다.
//   상위 조커: 재료 조커 둘을 판에 세워 두고 → 2.5초에 합치기 (상위 조커 연출) → 같은 식.
// 웨이브 12 (30 모드, 보스 아님)를 1배속으로 계속 돌린다. 목숨 999, 진행 저장 안 함, 배경 음악 끔(-pdshortmusic 이면 켬). ShortLen 초 뒤 꺼진다.
//   N = 50 규칙편: 빈 판에 카드 한 장 → 스트레이트가 자라고 → 플러시 · 풀하우스 → 셋을 모아 방울 조커 (DOC/design/67 4절 1편).
//   N = 60 트레일러편 (12/29 임씨: 연작 1번): 장면 셋을 한 번에 찍고 편집이 잘라 붙인다.
//     A 상위 조커 깨우기 (첫 2초 훅) → B 적이 오는 판에 카드를 빠르게 놓아 족보 셋 → 방울 조커 → C 30 웨이브 최종 보스를 꽉 찬 판으로 막기.
//     상위 조커는 -pdtrailerupper=U (0~29, 기본 0). 장면 표시는 a-* · b-* · c-*.
// 촬영은 tools/shorts/record_short.ps1. 순간마다 로그 "PDSHORT <이름> <초>" (-pdshortshots 면 스크린샷 Saved/Screenshots/PDShort_<N>_<이름>).
//   -pdshortframes (기본): 게임이 1/60초씩 한 장씩 그리고 게임 모드가 그 프레임을 ffmpeg 으로, 효과음은 게임 시각에 맞춰 합성해 wav 로 쓴다 (PDShortCapture.cpp).
//   빼면 예전처럼 실시간: 밖에서 창을 녹화하고 게임 소리는 AudioMixer 로 녹음 (12/28 시안: PC 가 60프레임을 못 따라가 끊김)
#include "PDBoardDraw.h"

#if !UE_BUILD_SHIPPING
#include "Misc/App.h"

namespace
{
constexpr float ShortCraftAt = 7.5f; // 조커 만들기 · 합치기 시각 (판이 보이고 나서. 처음 3초는 녹화가 끊기기 쉬워 비워 둔다, 12/28)
constexpr float ShortLen = 29.f;     // 이만큼 찍고 끈다
constexpr float ShortRuleLen = 38.f; // 12/30 임씨 "너무 빠르다": 카드 · 족보 · 조커를 하나씩 천천히 (32 → 38)
constexpr float ShortRuleDelay = 6.f; // 규칙편 첫 카드 전 빈 판 (판이 서고 3~5초는 녹화가 끊긴다, 12/28)
// 흰 시작 표는 ShortT 3초 (PDBoardPaint.cpp, make_short.py SYNC_AT): 판이 선 직후는 녹화가 끊겨 표를 놓친다 (12/28 3차 녹화)
constexpr int32 ShortBossJoker = 36, ShortBossWave = 10; // 재버워키편은 5웨이브마다 오는 보스 웨이브(보스 체력 그대로)
constexpr int32 ShortWave = 12;      // 30 모드 웨이브 12: 적이 넉넉하고 보스가 아니다
constexpr int32 ShortRuleId = 50, ShortRuleWave = 10; // 12/30: 적이 더 몰려오게 (6 → 10) // 규칙편: 빈 판에서 시작하니 약한 웨이브
constexpr int32 ShortTrailerId = 60;
// 실제 판 값 (12/30, 봇 30 모드 16판 웨이브 11 중앙값): 기본 조커 Lv5 위력 450, 상위 조커 Lv6 위력 1300. 졸병 체력은 게임 그대로
inline void ShortRealJoker(FPDTower& T) { const bool bUp = IsUpperJoker(T.Joker); T.JLevel = bUp ? 6 : 5; T.Mult = bUp ? 1300.f : 450.f; }

int32 PathNearShort(const FPDGame& G, int32 X, int32 Y)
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

// 족보 하나를 이루는 카드 묶음. Idx = 같은 족보가 레시피에 여러 번 나올 때 몇 번째인지 (무늬 · 숫자를 바꿔 서로 안 섞이게)
std::vector<FPDCard> ShortHandCards(EPDHand H, int32 Idx)
{
	const EPDSuit S[4] = {EPDSuit::Heart, EPDSuit::Diamond, EPDSuit::Club, EPDSuit::Spade};
	auto C = [](int R, EPDSuit Su) { FPDCard Cd; Cd.Rank = R; Cd.Suit = Su; return Cd; };
	switch (H)
	{
	case EPDHand::Pair: { const int R = Idx == 0 ? 7 : 12; return {C(R, EPDSuit::Spade), C(R, EPDSuit::Heart)}; }
	case EPDHand::TwoPair: return {C(9, EPDSuit::Spade), C(9, EPDSuit::Heart), C(4, EPDSuit::Diamond), C(4, EPDSuit::Club)};
	case EPDHand::Triple: { const int R = Idx == 0 ? 13 : 5; return {C(R, EPDSuit::Spade), C(R, EPDSuit::Heart), C(R, EPDSuit::Diamond)}; }
	case EPDHand::Straight: return {C(3, EPDSuit::Spade), C(4, EPDSuit::Heart), C(5, EPDSuit::Diamond), C(6, EPDSuit::Club), C(7, EPDSuit::Spade)};
	case EPDHand::Flush: { const EPDSuit Su = S[Idx % 4]; return {C(2, Su), C(6, Su), C(9, Su), C(11, Su), C(13, Su)}; }
	case EPDHand::FullHouse: { const int A = Idx == 0 ? 8 : 10, B = Idx == 0 ? 3 : 6; return {C(A, EPDSuit::Spade), C(A, EPDSuit::Heart), C(A, EPDSuit::Diamond), C(B, EPDSuit::Club), C(B, EPDSuit::Spade)}; }
	case EPDHand::Four: return {C(11, EPDSuit::Spade), C(11, EPDSuit::Heart), C(11, EPDSuit::Diamond), C(11, EPDSuit::Club)};
	case EPDHand::StraightFlush: return {C(5, EPDSuit::Club), C(6, EPDSuit::Club), C(7, EPDSuit::Club), C(8, EPDSuit::Club), C(9, EPDSuit::Club)};
	default: return {C(10, EPDSuit::Spade), C(10, EPDSuit::Heart)};
	}
}

// 빈 칸이고, 위아래좌우에 (Self 말고) 타워가 없는 칸
bool ShortFree(const FPDGame& G, const std::vector<int32>& Self, int32 X, int32 Y)
{
	if (X < 0 || Y < 0 || X >= Cols || Y >= Rows || !G.Buildable(X, Y) || G.Towers.count(CellKey(X, Y))) return false;
	for (const int32 D : {0, 1, 2, 3})
	{
		const int32 NX = X + (D == 0) - (D == 1), NY = Y + (D == 2) - (D == 3);
		if (NX < 0 || NY < 0 || NX >= Cols || NY >= Rows) continue;
		const int32 K = CellKey(NX, NY);
		if (G.Towers.count(K) && std::find(Self.begin(), Self.end(), K) == Self.end()) return false;
	}
	return true;
}

// 길 앞쪽 가까운 정도 0~1 (1 = 입구 바로 옆): 칸 둘레 1칸 안 길 칸 중 가장 앞선 거리로. 길 옆이 아니면 0
float EarlyPath(const FPDGame& G, int32 X, int32 Y)
{
	float Best = -1.f;
	for (float D = 0.f; D < G.Path.Length; D += 0.5f)
	{
		const FPDPoint P = G.Path.At(D);
		if (FMath::Abs(P.X - X) <= 1.2f && FMath::Abs(P.Y - Y) <= 1.2f) { Best = D; break; }
	}
	return Best < 0.f || G.Path.Length <= 0.f ? 0.f : 1.f - Best / G.Path.Length;
}

// 출구에 가까울수록 높게 (0~12, 길 옆일 때만): 12/30 5차 spotsf 3 6 vs 출구 14 4.5 — 길 순서(EarlyPath)는 앞쪽 길이 옆을 지나면 앞쪽으로 쳐서 출구 반대편에 깔렸다
int32 ExitBias(const FPDGame& G, int32 X, int32 Y)
{
	if (PathNearShort(G, X, Y) <= 0 || G.Path.Length <= 0.f) return 0;
	const FPDPoint E = G.Path.At(G.Path.Length - 1.5f);
	return FMath::Max(0, 12 - FMath::RoundToInt(1.5f * FMath::Sqrt((X + 0.5f - E.X) * (X + 0.5f - E.X) + (Y + 0.5f - E.Y) * (Y + 0.5f - E.Y))));
}

// 카드 묶음을 한 줄(가로 또는 세로)로 다른 묶음과 맞닿지 않게 깐다. Start 가 있으면 거기서만 시작.
// 아니면 놓을 수 있는 자리 중 길에 가깝고 판 위 두 줄이 아닌 곳 (위 두 줄은 족보 글자가 WAVE 간판과 겹친다, 12/28 시험 녹화). 놓은 칸들, 못 놓으면 빈 목록
// Bias: 1 = 적이 먼저 지나가는 길 앞쪽 옆, 2 = 출구 쪽 길 옆을 더 좋아한다 (트레일러: 싸움이 카드 옆에서 나게, 12/29 2차 · 12/30)
std::vector<int32> ShortLay(FPDGame& G, const std::vector<FPDCard>& Cards, int32 StartX = -1, int32 StartY = -1, int32 Bias = 0)
{
	const int32 L = (int32)Cards.size();
	std::vector<int32> Best;
	int32 BestV = INT32_MIN;
	for (int32 Y = 0; Y < Rows; ++Y)
		for (int32 X = 0; X < Cols; ++X)
			for (int32 Dir = 0; Dir < 2; ++Dir)
			{
				if (StartX >= 0 && (X != StartX || Y != StartY)) continue;
				std::vector<int32> Cells;
				bool bOk = true;
				int32 V = 0;
				for (int32 I = 0; I < L && bOk; ++I)
				{
					const int32 CX = X + (Dir == 0 ? I : 0), CY = Y + (Dir == 1 ? I : 0);
					bOk = ShortFree(G, Cells, CX, CY);
					if (bOk) { Cells.push_back(CellKey(CX, CY)); V += FMath::Min(PathNearShort(G, CX, CY), 6) - (CY < 2 ? 20 : 0) + (Bias == 1 ? FMath::RoundToInt(8.f * EarlyPath(G, CX, CY)) : Bias == 2 ? ExitBias(G, CX, CY) : 0); }
				}
				if (bOk && V > BestV) { BestV = V; Best = Cells; }
			}
	for (int32 I = 0; I < (int32)Best.size(); ++I)
	{
		FPDTower T; T.Card = Cards[I]; T.X = Best[I] % Cols; T.Y = Best[I] / Cols; T.Mult = 1.f;
		G.Towers[Best[I]] = T;
	}
	return Best;
}
}

void SPDBoardWidget::ShortMark(const TCHAR* Name)
{
	UE_LOG(LogTemp, Display, TEXT("PDSHORT %s %.2f"), Name, ShortT);
	// 4K 스크린샷은 녹화를 잠깐 멈추게 해서 (12/28 3차 녹화) -pdshortshots 일 때만
	static const bool bShots = FParse::Param(FCommandLine::Get(), TEXT("pdshortshots"));
	if (bShots) FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PDShort_%02d_%s"), ShortJoker, Name), true, false);
}

// 조커 자리 후보 (좋은 순): 길 가까이, 대각선 네 칸이 모두 지을 수 있는 칸 (주변 카드 자리)
std::vector<int32> SPDBoardWidget::ShortSpots() const
{
	std::vector<std::pair<int32, int32>> C;
	for (int32 Y = 1; Y + 1 < Rows; ++Y)
		for (int32 X = 1; X + 1 < Cols; ++X)
		{
			bool bOk = Game.Buildable(X, Y);
			for (int32 Dy = -1; Dy <= 1 && bOk; Dy += 2) for (int32 Dx = -1; Dx <= 1 && bOk; Dx += 2) bOk = Game.Buildable(X + Dx, Y + Dy);
			if (bOk) C.push_back({-(PathNearShort(Game, X, Y) * 10 - FMath::Abs(X - Cols / 2) - (Y < 2 ? 200 : 0)), CellKey(X, Y)}); // 길 옆, 그다음 판 가운데 (위 두 줄은 피함)
		}
	std::sort(C.begin(), C.end());
	std::vector<int32> Out;
	for (const auto& P : C) Out.push_back(P.second);
	return Out;
}

void SPDBoardWidget::ShortStage()
{
	Game.Towers.clear();
	Game.Enemies.clear();
	Game.Projectiles.clear();
	const std::vector<int32> Spots = ShortSpots();
	ShortSpot = Spots.empty() ? CellKey(Cols / 2, Rows / 2) : Spots[0];
	const int32 SX = ShortSpot % Cols, SY = ShortSpot / Cols;
	if (IsUpperJoker(ShortJoker))
	{
		// 재료 조커 둘: 하나는 자리에, 하나는 떨어진 곳에 (합치면 자리로 모인다)
		const FPDUpperDef& D = UpperDef(ShortJoker - UpperBase);
		FPDTower A; A.Card = {14, EPDSuit::Spade}; A.X = SX; A.Y = SY; A.Joker = (int)D.A; A.JLevel = 1; A.Mult = 6.f; // 재료는 갓 만든 Lv1 (12/30 거울 나라: Lv10 재료 스타 · 광대가 조커 전에 다 잡음)
		Game.Towers[ShortSpot] = A;
		int32 BK = -1, BD = -1;
		for (int32 Y = 0; Y < Rows; ++Y)
			for (int32 X = 0; X < Cols; ++X)
			{
				const int32 Dd = FMath::Abs(X - SX) + FMath::Abs(Y - SY);
				if (Dd < 3 || Dd > 6 || !ShortFree(Game, {}, X, Y)) continue;
				const int32 V = PathNearShort(Game, X, Y) * 4 - Dd;
				if (V > BD) { BD = V; BK = CellKey(X, Y); }
			}
		if (BK >= 0) { FPDTower B = A; B.X = BK % Cols; B.Y = BK / Cols; B.Joker = (int)D.B; Game.Towers[BK] = B; }
	}
	else
	{
		// 레시피 족보를 묶음마다 따로: 첫 묶음은 조커 자리에서 시작 (만들어진 조커가 그 자리에 선다)
		const std::vector<EPDHand>& R = JokerRecipe((EPDJoker)ShortJoker);
		int32 Seen[(int)EPDHand::Count] = {};
		for (int32 I = 0; I < (int32)R.size(); ++I)
		{
			const std::vector<FPDCard> Cards = ShortHandCards(R[I], Seen[(int)R[I]]++);
			std::vector<int32> Cells;
			if (I == 0) for (const int32 Sp : Spots) { Cells = ShortLay(Game, Cards, Sp % Cols, Sp / Cols); if (!Cells.empty()) { ShortSpot = Sp; break; } }
			else Cells = ShortLay(Game, Cards);
			if (Cells.empty()) UE_LOG(LogTemp, Warning, TEXT("PDSHORT lay-fail joker %d hand %d"), ShortJoker, (int32)R[I]);
		}
	}
	Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
}

// 2.5초: 조커 만들기 / 상위 조커 합치기. 실패하면 조커를 그 자리에 바로 세운다 (로그 PDSHORT craft-fail)
void SPDBoardWidget::ShortCraft()
{
	bool bDone = false;
	if (IsUpperJoker(ShortJoker))
	{
		const std::vector<FPDJokerMerge> Ms = Game.JokerMerges();
		for (int32 I = 0; I < (int32)Ms.size() && !bDone; ++I)
			if (Ms[I].Upper == ShortJoker - UpperBase) bDone = Game.MergeJokers(I, ShortSpot);
	}
	else
	{
		const std::vector<int> Picks = Game.BestJokerPicks((EPDJoker)ShortJoker);
		bDone = !Picks.empty() && (Game.JokerCraft(Picks, ShortSpot) || Game.JokerCraft(Picks, -1));
	}
	if (!bDone)
	{
		UE_LOG(LogTemp, Warning, TEXT("PDSHORT craft-fail %d"), ShortJoker);
		Game.Towers.clear();
		FPDTower T; T.Card = {14, EPDSuit::Spade}; T.X = ShortSpot % Cols; T.Y = ShortSpot / Cols; T.Joker = ShortJoker; T.Mult = 12.f;
		Game.Towers[ShortSpot] = T;
	}
	// 조커 자리가 바뀌었으면 (기본 칸) 따라간다
	if (!Game.Towers.count(ShortSpot) || !Game.Towers[ShortSpot].IsJoker())
		for (const auto& KV : Game.Towers) if (KV.second.Joker == ShortJoker) { ShortSpot = KV.first; break; }
	if (Game.Towers.count(ShortSpot)) ShortRealJoker(Game.Towers[ShortSpot]); // 만들자마자 실제 판 값 (12/30 흰 토끼: Lv10 로 올려 "10초 → 7초" 띠가 자막과 달랐음)
	Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
	UE_LOG(LogTemp, Display, TEXT("PDSHORT spot %d %d"), ShortSpot % Cols, ShortSpot / Cols); // 편집이 조커 칸을 가까이 잡는 기준 (make_short.py)
	ShortMark(TEXT("craft"));
}

// 연출이 끝나면 대각선 네 칸에 서로 족보가 안 되는 카드를 한 장씩 (주변 타워를 돕거나 따라 하는 조커가 보이게)
bool SPDBoardWidget::ShortPlaceSupport()
{
	static const int32 Rk[4] = {2, 8, 12, 5};
	static const EPDSuit Su[4] = {EPDSuit::Spade, EPDSuit::Heart, EPDSuit::Diamond, EPDSuit::Club};
	const int32 SX = ShortSpot % Cols, SY = ShortSpot / Cols;
	while (ShortSupportN < 4)
	{
		const int32 I = ShortSupportN++;
		const int32 X = SX + ((I & 1) ? 1 : -1), Y = SY + ((I & 2) ? 1 : -1);
		if (X < 0 || Y < 0 || X >= Cols || Y >= Rows || !Game.Buildable(X, Y) || Game.Towers.count(CellKey(X, Y))) continue;
		FPDTower T; T.Card = {Rk[I], Su[I]}; T.X = X; T.Y = Y; T.Mult = 3.f;
		Game.Towers[CellKey(X, Y)] = T;
		Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
		return true;
	}
	return false;
}

// 규칙편 (N = 50): 스트레이트 · 플러시 · 풀하우스 자리를 미리 정해 두고 시간표대로 한 장씩 놓는다 (손패에 넣고 Place: 놓는 연출 · 소리가 그대로)
namespace
{
struct FShortPut { float T; int32 Cell; FPDCard Card; const TCHAR* Mark; };
TArray<FShortPut> GShortPuts;
std::vector<int32> GShortSC, GShortFC; // 규칙편 스트레이트 · 플러시 자리 (조커가 되고 비면 다시 채운다)
}
void SPDBoardWidget::ShortStageRule()
{
	Game.Towers.clear();
	Game.Enemies.clear();
	Game.Projectiles.clear();
	GShortPuts.Reset();
	const std::vector<int32> Spots = ShortSpots();
	auto C = [](int R, EPDSuit Su) { FPDCard Cd; Cd.Rank = R; Cd.Suit = Su; return Cd; };
	// 자리 잡기: 판에 임시로 깔아 칸만 얻고 지운다
	const std::vector<FPDCard> St = {C(5, EPDSuit::Club), C(6, EPDSuit::Diamond), C(7, EPDSuit::Spade), C(8, EPDSuit::Heart), C(9, EPDSuit::Spade)};
	const std::vector<FPDCard> Fl = ShortHandCards(EPDHand::Flush, 0), Fh = ShortHandCards(EPDHand::FullHouse, 1);
	std::vector<int32> SC;
	SC = ShortLay(Game, St);
	const std::vector<int32> FC = ShortLay(Game, Fl), HC = ShortLay(Game, Fh);
	Game.Towers.clear();
	if (SC.size() < 5 || FC.size() < 5 || HC.size() < 5) { UE_LOG(LogTemp, Warning, TEXT("PDSHORT rule lay-fail")); return; }
	ShortSpot = SC[2];
	GShortSC = SC; GShortFC = FC;
	UE_LOG(LogTemp, Display, TEXT("PDSHORT spotfl %d %d"), FC[2] % Cols, FC[2] / Cols); // 편집: 플러시 · 풀하우스 장면이 둘을 잡게 (12/30 시안)
	UE_LOG(LogTemp, Display, TEXT("PDSHORT spotfh %d %d"), HC[2] % Cols, HC[2] / Cols);
	const int32 Order[5] = {2, 3, 1, 0, 4}; // 7 → 8 → 6 (3장 스트레이트) → 5 → 9
	const float StT[5] = {ShortRuleDelay + 1.0f, ShortRuleDelay + 3.0f, ShortRuleDelay + 4.2f, ShortRuleDelay + 5.6f, ShortRuleDelay + 6.8f};
	const TCHAR* StM[5] = {TEXT("place1"), TEXT("place2"), TEXT("straight3"), TEXT("place4"), TEXT("straight5")};
	for (int32 I = 0; I < 5; ++I) GShortPuts.Add({StT[I], SC[Order[I]], St[Order[I]], StM[I]});
	for (int32 I = 0; I < 5; ++I) GShortPuts.Add({ShortRuleDelay + 9.0f + 0.5f * I, FC[I], Fl[I], I == 4 ? TEXT("flush") : nullptr});
	for (int32 I = 0; I < 5; ++I) GShortPuts.Add({ShortRuleDelay + 13.5f + 0.5f * I, HC[I], Fh[I], I == 4 ? TEXT("fullhouse") : nullptr});
}

bool SPDBoardWidget::TickShortRule()
{
	while (GShortPuts.Num() > 0 && ShortT >= GShortPuts[0].T)
	{
		const FShortPut P = GShortPuts[0];
		GShortPuts.RemoveAt(0);
		Game.Hand = {P.Card};
		if (Game.Place(0, P.Cell % Cols, P.Cell / Cols)) { Game.Towers[P.Cell].Mult = 3.f; Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods); } // 촬영용: 빈 판이라 적이 새지 않게 조금 세게
		Game.Hand.clear();
		if (P.Mark) { if (FCString::Strcmp(P.Mark, TEXT("place1")) == 0) UE_LOG(LogTemp, Display, TEXT("PDSHORT spot %d %d"), P.Cell % Cols, P.Cell / Cols); ShortMark(P.Mark); }
	}
	if (ShortStep == 0 && ShortT >= ShortRuleDelay + 18.5f)
	{
		ShortStep = 1;
		const std::vector<int> Picks = Game.BestJokerPicks(EPDJoker::Bell);
		const bool bOk = !Picks.empty() && (Game.JokerCraft(Picks, ShortSpot) || Game.JokerCraft(Picks, -1));
		if (!bOk) UE_LOG(LogTemp, Warning, TEXT("PDSHORT craft-fail rule"));
		for (auto& KV : Game.Towers) if (KV.second.IsJoker()) { ShortSpot = KV.first; ShortRealJoker(KV.second); break; }
		UE_LOG(LogTemp, Display, TEXT("PDSHORT spot2 %d %d"), ShortSpot % Cols, ShortSpot / Cols);
		ShortMark(TEXT("craft"));
	}
	else if (ShortStep == 1 && !CineActive())
	{
		ShortStep = 3;
		ShortMark(TEXT("cine-end"));
		for (auto& KV : Game.Towers) if (KV.second.IsJoker()) ShortRealJoker(KV.second); // 규칙편: 실제 판 웨이브 11 조커 값
		Shake = FMath::Max(Shake, 0.6f); FlashT = 0.25f; FlashCol = FLinearColor(1.f, 0.95f, 0.85f);
		// 재료가 빠진 자리를 새 족보로 다시 채운다: 조커 옆에서 판이 다시 바빠지게 (12/28 시험 녹화: 조커 하나만 남아 적이 샘)
		auto C = [](int R, EPDSuit Su) { FPDCard Cd; Cd.Rank = R; Cd.Suit = Su; return Cd; };
		const FPDCard St2[5] = {C(10, EPDSuit::Spade), C(11, EPDSuit::Heart), C(12, EPDSuit::Diamond), C(13, EPDSuit::Club), C(14, EPDSuit::Spade)};
		const FPDCard Fl2[5] = {C(3, EPDSuit::Spade), C(7, EPDSuit::Spade), C(10, EPDSuit::Spade), C(12, EPDSuit::Spade), C(14, EPDSuit::Spade)};
		float T = ShortT + 0.3f;
		for (int32 I = 0; I < 5 && I < (int32)GShortSC.size(); ++I) if (!Game.Towers.count(GShortSC[I])) { GShortPuts.Add({T, GShortSC[I], St2[I], nullptr}); T += 0.22f; }
		for (int32 I = 0; I < 5 && I < (int32)GShortFC.size(); ++I) if (!Game.Towers.count(GShortFC[I])) { GShortPuts.Add({T, GShortFC[I], Fl2[I], nullptr}); T += 0.22f; }
	}
	if (ShortStep >= 3) Game.Speed = 2; // 끝은 2배속으로 판이 바쁘게
	return true;
}

// 트레일러편 (N = 60)
namespace
{
int32 GTrailerUpper = 28; // 트레일러 C 의 상위 조커. 12/30 임씨 "제일 강한 조커": 28 꿈꾸는 붉은 왕 = 웨이브 30 졸병 처치 1등 (Lv20, 씨앗 6: 386 · 2등 거울 나라 295 · 말하는 꽃들 244)
float GTrailerAt = 0.f; // 지금 장면이 시작한 ShortT
int32 GTrailerScene = 0;
float GShortCineEnd = -1.f; // 조커편: 조커 연출이 끝난 시각
bool GShortCleared = false;
int32 GTrailerSfCell = -1;
int32 GTrailerJokerA = -1; // 트레일러 C: 상위 조커가 깨어날 칸 // 트레일러 C: 스트레이트 플러시의 빈 칸과 들어갈 카드
FPDCard GTrailerSfCard;
void ShortPut(FPDGame& G, const FShortPut& P)
{
	G.Hand = {P.Card};
	if (G.Place(0, P.Cell % Cols, P.Cell / Cols)) G.Towers[P.Cell].Mult = 3.f;
	G.Hand.clear();
}
}
void SPDBoardWidget::ShortStageTrailer(int32 Scene)
{
	Game.Towers.clear();
	Game.Enemies.clear();
	Game.Projectiles.clear();
	GShortPuts.Reset();
	GTrailerAt = ShortT;
	GTrailerScene = Scene;
	auto C = [](int R, EPDSuit Su) { FPDCard Cd; Cd.Rank = R; Cd.Suit = Su; return Cd; };
	if (Scene == 0)
	{
		// A: 재료 조커 둘 + 둘레에 족보 몇 개 (판이 비어 보이지 않게)
		ShortJoker = UpperBase + GTrailerUpper;
		ShortStage();
		ShortJoker = ShortTrailerId;
		for (const EPDHand Hd : {EPDHand::Straight, EPDHand::Triple, EPDHand::Flush, EPDHand::Pair})
			for (const int32 K : ShortLay(Game, ShortHandCards(Hd, 1))) Game.Towers[K].Mult = 3.f;
		Game.Wave = ShortWave - 1;
	}
	else if (Scene == 1)
	{
		// B: 적이 오는 빈 판에 스트레이트 · 플러시 · 풀하우스를 빠르게 (규칙편보다 두세 배 빠르게)
		const std::vector<FPDCard> St = {C(5, EPDSuit::Club), C(6, EPDSuit::Diamond), C(7, EPDSuit::Spade), C(8, EPDSuit::Heart), C(9, EPDSuit::Spade)};
		const std::vector<FPDCard> Fl = ShortHandCards(EPDHand::Flush, 0), Fh = ShortHandCards(EPDHand::FullHouse, 1);
		const std::vector<int32> SC = ShortLay(Game, St), FC = ShortLay(Game, Fl), HC = ShortLay(Game, Fh);
		if (SC.size() < 5 || FC.size() < 5 || HC.size() < 5) { Game.Towers.clear(); UE_LOG(LogTemp, Warning, TEXT("PDSHORT trailer lay-fail")); return; }
		// 이미 깔린 족보 몇 개 (길 앞쪽 옆): 빈 판이 아니라 막고 있는 판에 카드를 더하는 그림 (12/30 임씨: 카드가 더 있어야 디펜스 느낌)
		std::vector<int32> Pre;
		for (const EPDHand Hd : {EPDHand::TwoPair, EPDHand::Triple, EPDHand::Straight, EPDHand::Pair, EPDHand::Triple, EPDHand::Flush})
			for (const int32 K : ShortLay(Game, ShortHandCards(Hd, 1), -1, -1, 1)) Pre.push_back(K);
		for (const std::vector<int32>* V : {&SC, &FC, &HC}) for (const int32 K : *V) Game.Towers.erase(K); // 시간표로 놓을 칸은 비운다
		for (const int32 K : Pre) if (Game.Towers.count(K)) Game.Towers[K].Mult = 4.f;
		ShortSpot = SC[2];
		const float T0 = ShortT + 0.4f;
		const int32 Order[5] = {2, 3, 1, 0, 4};
		for (int32 I = 0; I < 5; ++I) GShortPuts.Add({T0 + 0.3f * I, SC[Order[I]], St[Order[I]], I == 0 ? TEXT("b-place1") : I == 4 ? TEXT("b-straight") : nullptr});
		for (int32 I = 0; I < 5; ++I) GShortPuts.Add({T0 + 2.0f + 0.22f * I, FC[I], Fl[I], I == 4 ? TEXT("b-flush") : nullptr});
		if (FC.size() >= 5) UE_LOG(LogTemp, Display, TEXT("PDSHORT spotfl %d %d"), FC[2] % Cols, FC[2] / Cols); // 플러시 가운데 칸 (편집이 그쪽을 잡는다, 12/30 6차)
		for (int32 I = 0; I < 5; ++I) GShortPuts.Add({T0 + 3.5f + 0.22f * I, HC[I], Fh[I], I == 4 ? TEXT("b-fullhouse") : nullptr});
		UE_LOG(LogTemp, Display, TEXT("PDSHORT spotb %d %d"), SC[2] % Cols, SC[2] / Cols);
		Game.Wave = 14 - 1; // 적이 줄지어 오게 (12/29 1차: 웨이브 8 은 적이 거의 없음)
	}
	else
	{
		// C (12/30 임씨와 정한 흐름): 적이 출구 코앞까지 몰아치고 목숨 1 → 스트레이트 플러시에 딱 한 장이 비어 있다가
		// 그 카드가 들어가며 판이 세져 적이 우르르 쓸려 나가고(몰아치는 적을 때려잡는 맛) → 이어서 최종 보스 등장.
		// 카드는 출구 쪽 길 옆에 몰고, 위기 동안은 약하게 (적이 출구까지 온다. 빠져나가도 목숨은 그대로 1)
		// 스트레이트 플러시를 먼저 출구 쪽 길 옆 좋은 자리에 (12/30 4차: 마지막에 깔아 맨 윗줄로 밀려 WAVE 간판과 겹침)
		const std::vector<FPDCard> Sf = ShortHandCards(EPDHand::StraightFlush, 0);
		const std::vector<int32> SfC = ShortLay(Game, Sf, -1, -1, 2);
		GTrailerSfCell = -1;
		if (SfC.size() == 5)
		{
			for (const int32 K : SfC) Game.Towers[K].Mult = 2.f; // 실제 판 보통 카드 위력 (봇 30 모드 웨이브 29 평균 1~2.5, 12/30: 게임에 없는 약화 없앰)
			GTrailerSfCell = SfC[4]; GTrailerSfCard = Sf[4];
			UE_LOG(LogTemp, Display, TEXT("PDSHORT spotsf %d %d"), SfC[4] % Cols, SfC[4] / Cols);
		}
		else UE_LOG(LogTemp, Warning, TEXT("PDSHORT trailer lay-fail sf"));
		{
			// 재료 조커 둘 (12/30 임씨 "조커가 만들어져서 시원시원하게 사냥, 특수 타워 느낌"): 딱 한 장 뒤에 둘이 합쳐져 상위 조커가 깨어난다.
			// A 는 출구 쪽 길 옆, B 는 3~6칸 떨어진 곳. 위기 동안은 약하게
			const FPDUpperDef& D = UpperDef(GTrailerUpper);
			int32 AK = -1, AV = -1;
			for (int32 Y = 2; Y < Rows; ++Y)
				for (int32 X = 0; X < Cols; ++X)
				{
					if (!ShortFree(Game, {}, X, Y) || CellKey(X, Y) == GTrailerSfCell) continue;
					const int32 V = ExitBias(Game, X, Y) * 2 + FMath::Min(PathNearShort(Game, X, Y), 6);
					if (V > AV) { AV = V; AK = CellKey(X, Y); }
				}
			GTrailerJokerA = AK;
			if (AK >= 0)
			{
				FPDTower A; A.Card = {14, EPDSuit::Spade}; A.X = AK % Cols; A.Y = AK / Cols; A.Joker = (int)D.A; A.JLevel = 1; A.Mult = 400.f; // 갓 만든 기본 조커 (봇 실제 판 Lv1 위력 280~460)
				Game.Towers[AK] = A;
				int32 BK = -1, BD = -1;
				for (int32 Y = 2; Y < Rows; ++Y)
					for (int32 X = 0; X < Cols; ++X)
					{
						const int32 Dd = FMath::Abs(X - A.X) + FMath::Abs(Y - A.Y);
						if (Dd < 3 || Dd > 6 || !ShortFree(Game, {}, X, Y) || CellKey(X, Y) == GTrailerSfCell) continue;
						const int32 V = PathNearShort(Game, X, Y) * 4 - Dd;
						if (V > BD) { BD = V; BK = CellKey(X, Y); }
					}
				if (BK >= 0) { FPDTower B = A; B.X = BK % Cols; B.Y = BK / Cols; B.Joker = (int)D.B; Game.Towers[BK] = B; }
				else UE_LOG(LogTemp, Warning, TEXT("PDSHORT trailer lay-fail jokerB"));
			}
			else UE_LOG(LogTemp, Warning, TEXT("PDSHORT trailer lay-fail jokerA"));
		}
		int32 Idx = 0;
		for (const EPDHand Hd : {EPDHand::Four, EPDHand::FullHouse, EPDHand::Flush, EPDHand::Straight, EPDHand::FullHouse, EPDHand::Triple, EPDHand::TwoPair, EPDHand::Straight, EPDHand::Triple, EPDHand::Pair})
			for (const int32 K : ShortLay(Game, ShortHandCards(Hd, Idx++ % 2), -1, -1, 2)) Game.Towers[K].Mult = 2.f;
		if (GTrailerSfCell >= 0) Game.Towers.erase(GTrailerSfCell); // 딱 한 장 빈 자리 (다른 카드를 다 깐 뒤에 비워야 그 칸을 안 뺏긴다)
		const FPDPoint Ex = Game.Path.At(Game.Path.Length - 2.5f);
		UE_LOG(LogTemp, Display, TEXT("PDSHORT spotexit %.1f %.1f"), Ex.X, Ex.Y);
		Game.Lives = 4; // 새는 만큼 실제로 준다 (씨앗 7 실제 값 촬영에서 3 이 샘 → 1 에서 끝, 12/30 d3ac4ef: 20 → 17) (12/30: 1 에서 멈추던 것 없앰). 예전: 몰려 새면서 1 까지 줄어든다 (12/30 임씨: 기승전결의 '승'). 씨앗 7 길에선 3 이 샌다 (5차: 6 → 3)
		Game.Wave = 30 - 1;
	}
	Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
	Game.Phase = EPDPhase::Build;
	Game.StartWave();
	if (Scene == 2) { Game.PendingAdvance(36, 0.2f, 0.85f); Game.PendingBossFirst(); } // 12/30: 졸병 · 보스 체력은 게임 그대로 (예전 ×0.0008 은 게임에 없는 성능) // 졸병은 카드 한 장에 우르르 쓰러질 체력 (12/30 4차 시험: ×0.003 은 6초에 걸쳐 45마리), 36마리는 출구 쪽 길에 바로
	ShortMark(Scene == 0 ? TEXT("a-start") : Scene == 1 ? TEXT("b-start") : TEXT("c-start"));
}

// ShortStep: 0 A 기다림 · 1 A 연출 · 2 B 카드 · 3 B 연출 · 4 C 보스 · 5 끝
void SPDBoardWidget::TickShortTrailer()
{
	while (GShortPuts.Num() > 0 && ShortT >= GShortPuts[0].T)
	{
		const FShortPut P = GShortPuts[0];
		GShortPuts.RemoveAt(0);
		ShortPut(Game, P);
		Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
		if (P.Mark) ShortMark(P.Mark);
	}
	auto LogCrowd = [this](const TCHAR* Name)
	{
		// 보스(가중 60) · 졸병 가운데 자리 → 편집이 그쪽을 가까이 잡는다
		float SX = 0.f, SY = 0.f, N = 0.f;
		for (const FPDEnemy& E : Game.Enemies)
		{
			if (E.bDead) continue;
			const FPDPoint P = Game.Path.At(E.D);
			const float Wt = EnemyDef(E.Type).bBoss ? 60.f : 1.f;
			SX += P.X * Wt; SY += P.Y * Wt; N += Wt;
		}
		if (N > 0.f) UE_LOG(LogTemp, Display, TEXT("PDSHORT %s %.1f %.1f"), Name, SX / N, SY / N);
	};
	// ShortStep: 2 B 카드 · 3 B 조커 연출 · 4 C 기다림 · 5 C 위기 · 6 C 깨우기 연출 · 7 C 뒤집기 · 8 끝
	if (ShortStep == 2 && GShortPuts.Num() == 0 && ShortT >= GTrailerAt + 5.6f)
	{
		ShortStep = 3;
		const std::vector<int> Picks = Game.BestJokerPicks(EPDJoker::Bell);
		if (Picks.empty() || !(Game.JokerCraft(Picks, ShortSpot) || Game.JokerCraft(Picks, -1))) UE_LOG(LogTemp, Warning, TEXT("PDSHORT craft-fail trailer"));
		for (auto& KV : Game.Towers) if (KV.second.IsJoker()) { ShortSpot = KV.first; KV.second.JLevel = FMath::Max(KV.second.JLevel, 10); break; }
		UE_LOG(LogTemp, Display, TEXT("PDSHORT spotb2 %d %d"), ShortSpot % Cols, ShortSpot / Cols);
		ShortMark(TEXT("b-craft"));
	}
	else if (ShortStep == 3 && !CineActive()) { ShortMark(TEXT("b-cine-end")); ShortNextT = ShortT + 1.0f; ShortStep = 4; }
	else if (ShortStep == 4 && ShortT >= ShortNextT) { ShortStageTrailer(2); ShortStep = 5; }
	else if (ShortStep == 5)
	{
		Game.Speed = 2; // 위기: 적이 빠르게 몰아쳐 출구 코앞까지
		if (ShortT >= GTrailerAt + 5.5f)
		{
			LogCrowd(TEXT("spotc1"));
			ShortStep = 6;
			// 딱 한 장: 빈 칸에 카드가 들어가 스트레이트 플러시 → 잠깐 느리게 → 재료 조커 둘이 합쳐져 상위 조커가 깨어난다
			if (GTrailerSfCell >= 0) ShortPut(Game, {ShortT, GTrailerSfCell, GTrailerSfCard, nullptr});
			Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
			ShortMark(TEXT("c-turn"));
			ShortNextT = ShortT;
			if (bShortFrames) ShortTimeScale = 0.25f;
		}
	}
	else if (ShortStep == 6)
	{
		static int32 Sub6 = 0;
		if (Sub6 == 0 && ShortT >= ShortNextT + 0.5f)
		{
			Sub6 = 1;
			ShortTimeScale = 1.f;
			if (GTrailerJokerA >= 0) ShortSpot = GTrailerJokerA;
			ShortJoker = UpperBase + GTrailerUpper;
			ShortCraft(); // 합치기 연출 (조커 이름 · 능력 화면). 로그 spot = 조커 칸
			ShortJoker = ShortTrailerId;
			ShortMark(TEXT("c-craft"));
		}
		else if (Sub6 == 1 && ShortT >= ShortNextT + 0.8f && !CineActive())
		{
			Sub6 = 2;
			// 깨어난 조커가 주인공: 조커만 아주 세게, 나머지 카드는 거들기만 (특수 타워가 혼자 쓸어버리는 맛)
			for (auto& KV : Game.Towers)
			{
				if (KV.second.IsJoker()) { KV.second.Mult = 3914.f; KV.second.JLevel = 15; } // 봇 실제 판(30 모드 씨앗 7) 웨이브 29 꿈꾸는 붉은 왕 그대로 (12/30: 게임에 없는 성능 금지)
			}
			Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
			Shake = FMath::Max(Shake, 0.8f); FlashT = 0.3f; FlashCol = FLinearColor(1.f, 0.95f, 0.85f);
			ShortMark(TEXT("c-cine-end"));
			ShortNextT = ShortT;
			ShortStep = 7;
		}
	}
	else if (ShortStep == 7)
	{
		// 12/30 임씨 "마무리가 없어, 기승전결": 전 = 졸병 싹쓸이, 보스만 남음 → 결 = 집중 공격에 보스가 터지고 CHEERS(클리어) 화면 → 끝
		static int32 Sub = 0;
		static float KillT = -1.f, ClearT = -1.f;
		if (ShortTimeScale < 1.f && ShortT >= ShortNextT + 0.7f) { ShortTimeScale = 1.f; Shake = FMath::Max(Shake, 0.8f); FlashT = 0.3f; FlashCol = FLinearColor(1.f, 0.95f, 0.85f); ShortMark(TEXT("c-burst")); }
		if (Sub == 0 && ShortT >= ShortNextT + 1.0f) { Sub = 1; LogCrowd(TEXT("spotc2")); }
		if (Sub == 1 && ShortT >= ShortNextT + 4.0f) // 조커 사냥 4초
		{
			Sub = 2;
			Game.PendingClear(); // 이제 보스만
			LogCrowd(TEXT("spotboss"));
			ShortMark(TEXT("c-focus"));
		}
		// 12/30 5차: 보스 체력 바탕이 커서 4% 로도 5만이 남고, 1/3 아래 기절에 카드가 멈춰 11초를 때려도 안 쓰러졌다
		// → 1.8초에 걸쳐 체력 상한을 0 쪽으로 내리고(맞는 대로 줄어 보이게), 촬영 중엔 카드 기절을 바로 푼다
		static float BossX = -1.f, BossY = -1.f; // 12/30: 보스는 실제 공격으로만 쓰러진다 (체력 상한 · 기절 풀기 없앰), 편집이 마지막 몇 초만 자른다
		if (Sub == 2)
		{
			for (const FPDEnemy& E : Game.Enemies) if (!E.bDead && EnemyDef(E.Type).bBoss) { const FPDPoint P = Game.Path.At(E.D); BossX = P.X; BossY = P.Y; } // 터지는 자리 (편집이 크게 잡는다)
		}
		if (Sub == 2 && !Game.BossAlive()) { Sub = 3; KillT = ShortT; Shake = FMath::Max(Shake, 0.9f); FlashT = 0.35f; FlashCol = FLinearColor(1.f, 0.9f, 0.7f); UE_LOG(LogTemp, Display, TEXT("PDSHORT spotkill %.1f %.1f"), BossX, BossY); ShortMark(TEXT("c-bosskill")); }
		if (Sub == 3 && Game.Phase == EPDPhase::Clear && ShortClearShowT < 0.f) ShortClearShowT = ShortT + 1.3f; // 보스가 터지는 1.3초 뒤에 CHEERS (12/30 7차: 격파와 클리어가 같은 순간)
		if (Sub == 3 && ShortClearShowT >= 0.f && ShortT >= ShortClearShowT) { Sub = 4; ClearT = ShortT; ShortMark(TEXT("c-clear")); }
		if (Sub == 3 && ShortT >= KillT + 5.0f) { Sub = 4; ClearT = ShortT; UE_LOG(LogTemp, Warning, TEXT("PDSHORT trailer no-clear")); }
		if (Sub < 4 && ShortT >= ShortNextT + 45.0f) UE_LOG(LogTemp, Warning, TEXT("PDSHORT trailer no-clear (timeout, boss %s)"), Game.BossAlive() ? TEXT("alive") : TEXT("dead"));
		if ((Sub == 4 && ShortT >= ClearT + 3.2f) || ShortT >= ShortNextT + 45.0f || Game.Phase == EPDPhase::Over) { ShortStep = 8; bShortDone = true; ShortMark(TEXT("end")); }
	}
}

void SPDBoardWidget::TickShort(float InDeltaTime)
{
	static int32 Arg = -2;
	if (Arg == -2) { Arg = -1; FParse::Value(FCommandLine::Get(), TEXT("pdshort="), Arg); }
	const bool bRule = Arg == ShortRuleId, bTrailer = Arg == ShortTrailerId;
	if (!bRule && !bTrailer && (Arg < 0 || Arg >= UpperBase + UpperJokerCount)) return;
	if (ShortT < 0.f)
	{
		if (Clock < 2.f) return;
		bShowcase = true; // 진행 저장 안 함
		ShortJoker = Arg;
		EndSplash();
		Settings.bHints = false; HintNow = -1; GPDDebug.bShow = false;
		bShortMute = !FParse::Param(FCommandLine::Get(), TEXT("pdshortmusic")); // 음악은 편집에서 따로 깐다
		Game.Mode = EPDMode::W30;
		Game.UpperUnlocked = 0x3FFFFFFFu;
		Game.JokerUnlocked = 0x3FFu;
		Game.CharmUnlocked = ~FPDCharmBits(0);
		for (int& U : Game.Upg) U = 10;
		if (bTrailer) { int32 Seed = 7; FParse::Value(FCommandLine::Get(), TEXT("pdtrailerseed="), Seed); Game.SeedRng((uint32_t)Seed); }
		else { int32 Seed = 1000 + Arg; FParse::Value(FCommandLine::Get(), TEXT("pdshortseed="), Seed); Game.SeedRng((uint32_t)Seed); } // 12/30: 편마다 길을 고정 (찍을 때마다 길이 달라 적이 화면 밖에 걸리기도 함). 안 좋은 길이면 -pdshortseed 로 바꿔 찍는다 // 길을 매번 같게
		RestartRun();
		LoadT = -1.f;
		Game.Hand.clear();
		Game.Lives = 999;
		Game.Wave = bRule ? ShortRuleWave - 1 : (ShortJoker == ShortBossJoker ? ShortBossWave - 1 : ShortWave - 1); // 재버워키: "보스부터 노린다" → 실제 보스 웨이브 10 (12/30)
		if (bTrailer)
		{
			FParse::Value(FCommandLine::Get(), TEXT("pdtrailerupper="), GTrailerUpper);
			GTrailerUpper = FMath::Clamp(GTrailerUpper, 0, UpperJokerCount - 1);
			ShortT = 0.f;
			ShortStageTrailer(1); // 판을 세우고 웨이브까지 시작한다 (12/30: A 장면은 빼고 위기 → 뒤집기로)
			ShortStep = 2;
		}
		else
		{
			if (bRule) ShortStageRule(); else ShortStage();
			// 조커편: 타워 위력은 판 그대로 (12/30: 게임에 없는 약화 · 강화 안 씀)
			Game.Phase = EPDPhase::Build;
			Game.StartWave();
			if (ShortJoker == ShortBossJoker) Game.PendingBossFirst(); // 보스가 졸병 뒤에 숨지 않게 먼저 나온다
			if (!bRule) Game.PendingAdvance(20, 0.15f, 0.7f); // 졸병 체력은 게임 그대로
			else Game.PendingAdvance(12, 0.1f, 0.5f); // 규칙편: 첫 카드 때 이미 적이 길 위에 (12/30 시안: 앞쪽이 빈 길) // 적 떼가 처음부터 길 위에, 조커가 나오면 우르르 쓰러질 체력
		}
		bShortFrames = FParse::Param(FCommandLine::Get(), TEXT("pdshortframes"));
		if (bShortFrames) { FApp::SetUseFixedTimeStep(true); FApp::SetFixedDeltaTime(1.0 / 60.0); } // 엔진(월드)도 같은 걸음으로
		ShortT = 0.f;
		ShortStartSec = FPlatformTime::Seconds();
		ShortMark(TEXT("start"));
		if (bShortFrames) ShortMark(TEXT("frames")); // make_short.py: 영상 첫 장 = ShortT 0 (흰 표를 찾지 않는다)
		return;
	}
	// 고정 프레임이면 게임 시각 (프레임마다 1/60초), 실시간 녹화면 실제 시각 (녹화 · 녹음과 맞춘다, 12/28 시험 녹화)
	ShortT = bShortFrames ? ShortT + 1.f / 60.f : (float)(FPlatformTime::Seconds() - ShortStartSec); // 영상 시각 (느린 화면이어도 한 프레임 = 1/60초)
	bCleanShot = true; Mouse = FVector2f(-500.f, -500.f); HoverX = HoverY = -1;
	Game.Speed = 1;
	if (!(bTrailer && GTrailerScene == 2)) Game.Lives = 999; // 트레일러 위기 장면은 목숨이 실제로 줄어 1 에서 멈춘다
	// 화면을 가리는 알림은 끈다 (PDBoardFx.cpp 에서도 ShortT 로 막음): 웨이브 띠, 웨이브 끝 띠, 플레이어 레벨업 간판 (12/28 시안). 조커 이름 · ★ 스킬 띠는 둔다
	if (BannerT > 0.f && (BannerText.StartsWith(TEXT("WAVE")) || (!bTrailer && BannerText.StartsWith(TEXT("BOSS"))) || BannerText.StartsWith(TEXT("PHASE")))) BannerT = 0.f;
	if (!bTrailer) BannerT = 0.f; // 조커편: 게임 띠(조커 이름 · 능력 설명)는 끈다. 이름 · 능력은 편집 자막 한 줄씩만 (12/30 임씨 "이것저것 설명이 나오냐")
	if (Game.Phase == EPDPhase::Reward) Game.TakeReward(-1);
	if (Game.Phase == EPDPhase::Build && !CineActive() && !GShortCleared) { Game.Hand.clear(); Game.StartWave(); } // 조커편: 다음 웨이브도 계속 몰려오고 쓰러지게 // 조커편 끝에 판을 비우면 다음 웨이브를 안 부른다
	if (bTrailer) TickShortTrailer();
	else if (bRule) TickShortRule();
	else if (ShortStep == 0 && ShortT >= ShortCraftAt) { ShortStep = 1; ShortCraft(); }
	else if (ShortStep == 1 && !CineActive())
	{
		ShortStep = 2; ShortNextT = ShortT + 0.8f; ShortMark(TEXT("cine-end"));
		GShortCineEnd = ShortT;
		// 조커가 주인공 (12/30 임씨 트레일러: 특수 타워처럼 시원하게 사냥): 조커만 아주 세게, 나머지는 거들기
		for (auto& KV : Game.Towers)
		{
			if (KV.second.IsJoker()) ShortRealJoker(KV.second);
		}
		// (적 떼 배치는 첫 공격 직전으로 옮김, 아래 bKick) 적 배치 연출: 조커가 나올 때 길 위에 떼가 있게 (12/30 거울 나라 · 흰 토끼: 입구에서 바로 죽어 빈 판)
		Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
		Shake = FMath::Max(Shake, 0.6f); FlashT = 0.25f; FlashCol = FLinearColor(1.f, 0.95f, 0.85f);
	}
	else if (ShortStep == 2 && ShortT >= ShortNextT) { ShortNextT = ShortT + 0.35f; if (!ShortPlaceSupport()) { ShortStep = 3; ShortMark(TEXT("support")); } }
	if (!bTrailer && !bRule)
	{
		Game.Speed = (ShortStep >= 1 && (GShortCineEnd < 0.f || ShortT < GShortCineEnd + 3.5f)) ? 1 : 2; // ×2 배속, 합치기 · 능력이 처음 나오는 3.5초는 보통 속도 (12/30 임씨 "너무 빠르다")
		if (ShortStep == 1 || (GShortCineEnd >= 0.f && ShortT < GShortCineEnd + 1.3f)) for (auto& KV : Game.Towers) if (KV.second.IsJoker() && KV.first == ShortSpot) KV.second.Cd = FMath::Max(KV.second.Cd, 0.2f); // 능력 자막이 뜨고 1초 뒤 (12/30 거울 나라: 0.2초 만에 컷이 바뀌어 놓침)
		static bool bSwarm = false; if (GShortCineEnd >= 0.f && !bSwarm && ShortT >= GShortCineEnd + 0.25f) {
			bSwarm = true; // 조커 칸에서 가장 가까운 길 자리 앞뒤 3.5칸에 (12/30: 떼가 입구 쪽에 몰려 화면 밖에서 터짐)
			float Dj = Game.Path.Length * 0.5f, Best = 1e9f;
			if (Game.Towers.count(ShortSpot)) { const FPDTower& J = Game.Towers[ShortSpot]; for (float D = 0.f; D < Game.Path.Length; D += 0.25f) { const FPDPoint P = Game.Path.At(D); const float Q = FMath::Square(P.X - (J.X + 0.5f)) + FMath::Square(P.Y - (J.Y + 0.5f)); if (Q < Best) { Best = Q; Dj = D; } } }
			const float L = FMath::Max(1.f, Game.Path.Length);
			const float A = FMath::Max(0.f, Dj - 3.5f), B = FMath::Min(L - 1.f, Dj + 3.5f);
			if (ShortJoker == ShortBossJoker) Game.BossPullNear(A + (B - A) * 0.5f); // 보스도 떼 한가운데로 (배치 연출, 체력 그대로)
			Game.EnemiesPullNear(25, A, B); // 이미 길에 나온 적도 (12/30 4e1014b: 대기 적이 없어 떼가 입구에 그대로)
			Game.PendingAdvance(25, FMath::Clamp(A / L, 0.02f, 0.9f), FMath::Clamp(B / L, 0.05f, 0.95f));
		} // 적 배치 연출: 첫 공격 직전에 길 위에 떼 // 첫 공격은 등장 연출이 끝난 뒤 (12/30 거울 나라: 연출에 가려 한 방에 쓸어버리는 장면이 안 보임). 위력은 그대로, 발사 시점만
		static bool bKick = false; // 주기 능력(종 · 회중시계)은 조커 등장 1초 뒤에 한 번 (12/30 흰 토끼: 등장 직후엔 화면이 조커만 잡아 멈춘 적이 안 보임). 시작점만 맞춤
		if (GShortCineEnd >= 0.f && !bKick && ShortT >= GShortCineEnd + 1.3f) { bKick = true; for (auto& KV : Game.Towers) if (KV.second.IsJoker()) KV.second.Timer = 1000.f; }
		static bool bEmpty = false; // 판이 빈 순간 (편집이 판 전체 조커의 빈 판 꼬리를 자른다, 12/30 스타 · 거울 나라)
		if (GShortCineEnd >= 0.f && !bEmpty && ShortT >= GShortCineEnd + 2.f) { bool bAny = false; for (const FPDEnemy& E : Game.Enemies) if (!E.bDead) { bAny = true; break; } if (!bAny) { bEmpty = true; ShortMark(TEXT("empty")); } }
		if (GShortCineEnd >= 0.f && !GShortCleared && ShortT >= GShortCineEnd + 9.f) { GShortCleared = true; Game.PendingClear(); ShortMark(TEXT("clear")); }
		if (GShortCineEnd >= 0.f && ShortT >= GShortCineEnd + 12.f && !bShortDone) { bShortDone = true; ShortMark(TEXT("end")); }
	}
	if (!bTrailer && ShortStep >= 3 && ShortT > (bRule ? ShortRuleLen : ShortLen)) { if (!bShortDone) { bShortDone = true; ShortMark(TEXT("end")); } }
	// 3초: 녹음 파일을 다 쓸 시간. 고정 프레임이면 게임 모드가 영상 · 소리를 다 쓰고 끈다 (못 끄면 30초 뒤 여기서)
	static float DoneAt = -1.f;
	if (bShortDone && DoneAt < 0.f) DoneAt = ShortT;
	if (bShortDone && ShortT > DoneAt + (bShortFrames ? 30.f : 3.f)) FPlatformMisc::RequestExit(false);
}
#endif
