// 포커 디펜스 화면: 틱, 입력(마우스·키보드), 메뉴, 합성 위치 고르기.
// 이펙트는 PDBoardFx.cpp, 그리기는 PDBoardPaint.cpp, 그리기 도우미는 PDBoardDraw.h
#include "PDBoardWidget.h"
#include "PDBoardDraw.h"
#include "PDSteam.h"

#include "InputCoreTypes.h"
#include "Engine/Engine.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Misc/Paths.h"
#include "Slate/WidgetRenderer.h"
#include "Engine/TextureRenderTarget2D.h"
#include "UObject/StrongObjectPtr.h"
#include "RenderingThread.h"
#include "RHICommandList.h"
#include "TextureResource.h"
#include "Engine/Texture2D.h"
#if WITH_EDITOR
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#endif
#include "Widgets/SLeafWidget.h"
#include "RenderTimer.h"
#include "DynamicRHI.h"
#include "Misc/CommandLine.h"
#include "UnrealClient.h"

#if !UE_BUILD_SHIPPING || PD_PERFTEST
static void PDDebugStress(PD::FPDGame& G);
#endif

// ---------------------------------------------------------------- 위젯
// 아틀라스를 굽는 동안만 쓰는 잎 위젯: 주인의 PaintAtlas 를 부른다
class SPDAtlasPainter : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SPDAtlasPainter) : _Owner(nullptr), _Mode(0) {} // 기본값 필수: 없으면 Mode 가 쓰레기 값이라 아틀라스에 판 배경이 그려졌다
	SLATE_ARGUMENT(const SPDBoardWidget*, Owner)
	SLATE_ARGUMENT(int32, Mode) // 0 아틀라스, 1 판 배경
	SLATE_END_ARGS()
	void Construct(const FArguments& A) { Owner = A._Owner; Mode = A._Mode; }
	virtual FVector2D ComputeDesiredSize(float) const override { return Mode ? FVector2D(PDDraw::BgW * PDDraw::AtlasK, PDDraw::BgH * PDDraw::AtlasK) : FVector2D(PDDraw::AtlasTex, PDDraw::AtlasTex); }
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
		int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		if (!Owner) return LayerId;
		return Mode ? Owner->PaintBoardBg(AllottedGeometry, OutDrawElements, LayerId) : Owner->PaintAtlas(AllottedGeometry, OutDrawElements, LayerId);
	}
private:
	const SPDBoardWidget* Owner = nullptr;
	int32 Mode = 0;
};

bool SPDBoardWidget::UseAtlas() const { return Atlas.IsValid() && Atlas->Ready() && !GPDDebug.bNoAtlas; }

void SPDBoardWidget::BakeAtlas()
{
	// 화면 배율이 바뀌면 같은 렌더 타깃에 다시 굽는다 (Slate 선 굵기는 화면 픽셀이라 배율마다 굽는 굵기가 다르다)
	const bool bFirst = !Atlas.IsValid();
	if (bFirst) Atlas = MakeShared<FPDAtlas>();
	Atlas->BakedScale = FMath::Max(0.25f, ViewScale);
	// 미리 만든 에셋이 있으면 그걸 쓴다 (D-145): 굽지 않으니 시작·창 크기 바뀜에도 멈추지 않는다
	UObject* Res = nullptr, *Res2 = nullptr; // 쪽 0 · 쪽 1 (카드병정, D-338)
	if (bFirst && !bForceBake)
	{
		UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Sprites/T_PDAtlas_v%d.T_PDAtlas_v%d"), AtlasVersion, AtlasVersion), nullptr, LOAD_NoWarn | LOAD_Quiet);
		UTexture2D* Tex2 = LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/Sprites/T_PDAtlasSoldier_v%d.T_PDAtlasSoldier_v%d"), AtlasVersion, AtlasVersion), nullptr, LOAD_NoWarn | LOAD_Quiet);
		if (Tex && Tex2) // 두 쪽이 다 있을 때만 에셋을 쓴다 (하나라도 없으면 둘 다 굽는다)
		{
			Tex->AddToRoot();
			Tex2->AddToRoot();
			Res = Tex;
			Res2 = Tex2;
			Atlas->bAsset = true;
			Atlas->bRebaked = true;
			Atlas->Frames = 3;
		}
	}
	UTextureRenderTarget2D* RT = Res ? nullptr : Cast<UTextureRenderTarget2D>(Atlas->RT);
	if (!Res)
	{
	if (!RT)
	{
		RT = FWidgetRenderer::CreateTargetFor(FVector2D(AtlasTex, AtlasTex), TF_Bilinear, false);
		if (!RT) { Atlas.Reset(); return; }
		RT->ClearColor = FLinearColor::Transparent;
		RT->AddToRoot(); // 게임 내내 쓴다
		Atlas->RT = RT;
		Atlas->Painter = SNew(SPDAtlasPainter).Owner(this);
		Atlas->Renderer = MakeShared<FWidgetRenderer>(true, true);
	}
	UTextureRenderTarget2D* RT2 = Cast<UTextureRenderTarget2D>(Atlas->RT2);
	if (!RT2)
	{
		RT2 = FWidgetRenderer::CreateTargetFor(FVector2D(AtlasTex, AtlasTex), TF_Bilinear, false);
		if (!RT2) { Atlas.Reset(); return; }
		RT2->ClearColor = FLinearColor::Transparent;
		RT2->AddToRoot();
		Atlas->RT2 = RT2;
	}
	Res = RT;
	Atlas->BakePage = 0;
	BakeTiled(RT, AtlasTex, (AtlasN0 + AtlasCols - 1) / AtlasCols * (int32)(AtlasCell * AtlasK), Atlas->Painter.ToSharedRef()); // 처음과 화면 크기가 바뀔 때만
	Atlas->Tex = PixelsToTexture(Atlas->Tex, RT, AtlasTex, AtlasTex, &Atlas->LastPixels);
	Res = Atlas->Tex ? Atlas->Tex : RT;
	Atlas->BakePage = 1; // 둘째 쪽: 카드병정 (D-338)
	BakeTiled(RT2, AtlasTex, (AtlasN1 + AtlasCols - 1) / AtlasCols * (int32)(AtlasCell * AtlasK), Atlas->Painter.ToSharedRef());
	Atlas->Tex2 = PixelsToTexture(Atlas->Tex2, RT2, AtlasTex, AtlasTex, &Atlas->LastPixels2);
	Res2 = Atlas->Tex2 ? Atlas->Tex2 : RT2;
	Atlas->BakePage = 0;
	Atlas->Frames = 0;
	}
	Atlas->BgSig = 0; // 판 배경도 다시
	if (!bFirst) return;
	UObject* RTRes = Res; // 붓이 쓰는 텍스처: 에셋 또는 구운 렌더 타깃
	Atlas->Brushes.SetNum(AtlasN);
	for (int32 I = 0; I < AtlasN; ++I)
	{
		FSlateBrush& B = Atlas->Brushes[I];
		B.SetResourceObject(AtlasPage(I) ? Res2 : RTRes); // 카드병정 칸은 둘째 텍스처 (D-338)
		B.ImageSize = FVector2D(AtlasCell * AtlasK, AtlasCell * AtlasK);
		B.DrawAs = ESlateBrushDrawType::Image;
		const FVector2f C = AtlasCellCenter(I) * AtlasK, H(AtlasCell * AtlasK * 0.5f, AtlasCell * AtlasK * 0.5f);
		B.SetUVRegion(FBox2f((C - H) / (float)AtlasTex, (C + H) / (float)AtlasTex));
	}
	// 보조 붓 (D-143): 칸 가운데의 일부만 쓰는 붓. Wd·Hd 는 설계 크기, (Ox, Oy) 는 칸 가운데 기준 왼쪽 위
	auto Sub = [&](int32 I, float Ox, float Oy, float Wd, float Hd) {
		FSlateBrush B;
		B.SetResourceObject(RTRes);
		B.ImageSize = FVector2D(Wd * AtlasK, Hd * AtlasK);
		B.DrawAs = ESlateBrushDrawType::Image;
		const FVector2f C = AtlasCellCenter(I), A = (C + FVector2f(Ox, Oy)) * AtlasK, Bm = (C + FVector2f(Ox + Wd, Oy + Hd)) * AtlasK;
		B.SetUVRegion(FBox2f(A / (float)AtlasTex, Bm / (float)AtlasTex));
		return B;
	};
	// 빗금: 칸(48) 안에서 들인 만큼만 (겹 0~2 의 들임 4·9·14, 변마다 들이거나 말거나)
	for (int32 Layer = 0; Layer < 3; ++Layer)
		for (int32 Mask = 0; Mask < 16; ++Mask)
		{
			const float M = 4.f + 5.f * Layer;
			const float L = Mask & 1 ? M : 0.f, R = Mask & 2 ? M : 0.f, U = Mask & 4 ? M : 0.f, D = Mask & 8 ? M : 0.f;
			Atlas->HatchBrushes.Add(Sub(AtlasHatch, -CS / 2.f + L, -CS / 2.f + U, CS - L - R, CS - U - D));
		}
	Atlas->BracketBrush = Sub(AtlasBracket, -CS / 2.f - BracketPad, -CS / 2.f - BracketPad, CS + BracketPad * 2.f, CS + BracketPad * 2.f);
	Atlas->LineBrush = Sub(AtlasLine, -LineHalf - 6.f, -LineH / 2.f, LineHalf * 2.f + 12.f, LineH);
	Atlas->LineAABrush = Sub(AtlasLineAA, -LineAAW / 2.f + 4.f, -LineAAH / 2.f, LineAAW - 8.f, LineAAH); // 양 끝 4px 은 빼고 (가로로 늘여도 끝이 흐려지지 않게)
}

// 조각 굽기 (D-143): 512 조각마다 그려서 큰 텍스처의 제자리로 복사, 조각마다 렌더가 끝날 때까지 기다린다
void SPDBoardWidget::BakeTiled(UObject* DstObj, int32 W, int32 H, const TSharedRef<SWidget>& Painter)
{
	UTextureRenderTarget2D* Dst = Cast<UTextureRenderTarget2D>(DstObj);
	if (!Atlas.IsValid() || !Dst) return;
	if (!Atlas->Scratch)
	{
		UTextureRenderTarget2D* S = FWidgetRenderer::CreateTargetFor(FVector2D(BakeTile, BakeTile), TF_Bilinear, false);
		if (!S) return;
		S->ClearColor = FLinearColor::Transparent;
		S->AddToRoot();
		Atlas->Scratch = S;
		Atlas->ScratchRenderer = MakeShared<FWidgetRenderer>(true, true);
	}
	UTextureRenderTarget2D* Scratch = Cast<UTextureRenderTarget2D>(Atlas->Scratch);
	FTextureRenderTargetResource* SR = Scratch->GameThread_GetRenderTargetResource();
	FTextureRenderTargetResource* DR = Dst->GameThread_GetRenderTargetResource();
	for (int32 Y = 0; Y < H; Y += BakeTile)
		for (int32 X = 0; X < W; X += BakeTile)
		{
			Atlas->TileOrigin = FVector2f((float)X, (float)Y);
			Painter->Invalidate(EInvalidateWidgetReason::Paint); // 지난 조각 그림을 다시 쓰지 않게
			Atlas->ScratchRenderer->DrawWidget(Scratch, Painter, FVector2D(BakeTile, BakeTile), 0.016f);
			const int32 Wc = FMath::Min(BakeTile, W - X), Hc = FMath::Min(BakeTile, H - Y);
			ENQUEUE_RENDER_COMMAND(PDCopyBakeTile)([SR, DR, X, Y, Wc, Hc](FRHICommandListImmediate& RHICmdList)
			{
				FRHITexture* ST = SR->TextureRHI.GetReference(); // 화면에서 쓰는 쪽 텍스처 (그리는 쪽과 다를 수 있다)
				FRHITexture* DT = DR->TextureRHI.GetReference();
				if (!ST || !DT) return;
				RHICmdList.Transition({FRHITransitionInfo(ST, ERHIAccess::Unknown, ERHIAccess::CopySrc), FRHITransitionInfo(DT, ERHIAccess::Unknown, ERHIAccess::CopyDest)});
				FRHICopyTextureInfo Info;
				Info.Size = FIntVector(Wc, Hc, 1);
				Info.DestPosition = FIntVector(X, Y, 0);
				RHICmdList.CopyTexture(ST, DT, Info);
				RHICmdList.Transition({FRHITransitionInfo(ST, ERHIAccess::CopySrc, ERHIAccess::SRVMask), FRHITransitionInfo(DT, ERHIAccess::CopyDest, ERHIAccess::SRVMask)});
			});
			FlushRenderingCommands(); // 다음 조각이 같은 조각 텍스처를 쓰기 전에
		}
	Atlas->TileOrigin = FVector2f(0.f, 0.f);
}

// 아틀라스 에셋 만들기 (D-145, 에디터 F8): 화면 배율 1 굵기로 새로 굽고 렌더 타깃을 텍스처로 만들어 Content/Sprites/T_PDAtlas 에 저장.
// 다음 실행부터 게임은 이 에셋을 쓴다. 그림 코드를 고치면 F8 을 다시 누르거나 tools\bake_atlas.bat (D-367)
bool SPDBoardWidget::SaveAtlasAsset()
{
	bool bAllOk = false;
#if WITH_EDITOR
	// 에셋을 쓰는 중이면 굽는 판으로 새로 만든다
	if (Atlas.IsValid() && Atlas->bAsset) { Atlas.Reset(); }
	bForceBake = true;
	const float OldScale = ViewScale;
	ViewScale = 1.f; // 굵기 기준: 화면 배율 1
	BakeAtlas();
	ViewScale = OldScale;
	bForceBake = false;
	UTextureRenderTarget2D* RT = Atlas.IsValid() ? Cast<UTextureRenderTarget2D>(Atlas->RT) : nullptr;
	if (!RT) return false;
	bAllOk = true;
	for (int32 Page = 0; Page < 2; ++Page) // 두 쪽을 따로 저장 (D-338): T_PDAtlas_vN · T_PDAtlasSoldier_vN
	{
	const FString AssetName = Page ? FString::Printf(TEXT("T_PDAtlasSoldier_v%d"), AtlasVersion) : FString::Printf(TEXT("T_PDAtlas_v%d"), AtlasVersion); // 형식 글자는 그대로 써야 한다 (UE 5.2+ Printf 검사)
	const FString PkgName = TEXT("/Game/Sprites/") + AssetName;
	// 렌더 타깃 바이트를 그대로 텍스처 원본으로 (sRGB 로 저장된 그대로, 알파는 미리 곱한 값). ConstructTexture2D 는 감마를 바꿔 하얗게 떠서 쓰지 않는다
	const TArray<FColor>& Px = Page ? Atlas->LastPixels2 : Atlas->LastPixels;
	if (Px.Num() != AtlasTex * AtlasTex) { bAllOk = false; continue; }
	UPackage* Pkg = CreatePackage(*PkgName);
	Pkg->FullyLoad(); // 게임이 불러 둔 옛 에셋이 있으면 다 불러야 덮어쓸 수 있다
	UTexture2D* Tex = FindObject<UTexture2D>(Pkg, *AssetName);
	if (!Tex) Tex = NewObject<UTexture2D>(Pkg, *AssetName, RF_Public | RF_Standalone);
	Tex->PreEditChange(nullptr);
	Tex->Source.Init(AtlasTex, AtlasTex, 1, 1, TSF_BGRA8, reinterpret_cast<const uint8*>(Px.GetData()));
	Tex->SRGB = true;
	Tex->CompressionSettings = TC_EditorIcon; // 무손실 (선이 가늘어 압축하면 번진다)
	Tex->LODGroup = TEXTUREGROUP_UI;
	Tex->MipGenSettings = TMGS_SimpleAverage; // 작게 그려도 깨끗하게
	Tex->NeverStream = true;
	Tex->PostEditChange();
	Pkg->MarkPackageDirty();
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	const bool bOk = UPackage::SavePackage(Pkg, Tex, *FPackageName::LongPackageNameToFilename(PkgName, FPackageName::GetAssetPackageExtension()), Args);
	UE_LOG(LogTemp, Log, TEXT("PDATLAS asset saved %s: %s"), *AssetName, bOk ? TEXT("ok") : TEXT("FAILED"));
	bAllOk = bAllOk && bOk;
	}
	Floats.Add({bAllOk ? FString::Printf(TEXT("아틀라스 에셋 저장: Content/Sprites/T_PDAtlas_v%d · T_PDAtlasSoldier_v%d"), AtlasVersion, AtlasVersion) : FString(TEXT("아틀라스 에셋 저장 실패")), FVector2f(DesignW / 2.f, DesignH / 2.f), 0.f, 2.5f, 18.f, bAllOk ? Hex(TEXT("9cffb0")) : Hex(TEXT("ff6a6a"))});
#endif
	return bAllOk;
}

// 렌더 타깃 바이트 → sRGB 텍스처 (D-145). 선형 렌더 타깃에 감마로 그려 바이트가 곧 화면 값이고, sRGB 로 읽어야 화면과 같다
// (렌더 타깃을 바로 읽으면 감마가 한 번 더 걸려 옅은 선이 하얗게 뜬다). 처음엔 새로 만들고, 다시 구울 땐 같은 텍스처를 고쳐 쓴다
UObject* SPDBoardWidget::PixelsToTexture(UObject* Existing, UObject* RTObj, int32 W, int32 H, TArray<FColor>* OutPx)
{
	UTextureRenderTarget2D* RT = Cast<UTextureRenderTarget2D>(RTObj);
	TArray<FColor> Px;
	if (!RT || !RT->GameThread_GetRenderTargetResource()->ReadPixels(Px) || Px.Num() != RT->SizeX * RT->SizeY) return Existing;
	if (RT->SizeX != W || RT->SizeY != H) { W = RT->SizeX; H = RT->SizeY; }
	UTexture2D* Tex = Cast<UTexture2D>(Existing);
	if (!Tex || Tex->GetSizeX() != W || Tex->GetSizeY() != H)
	{
		Tex = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8);
		if (!Tex) return Existing;
		Tex->SRGB = true;
		Tex->Filter = TF_Bilinear;
		Tex->LODGroup = TEXTUREGROUP_UI;
		Tex->AddToRoot();
	}
	if (FTexturePlatformData* PD = Tex->GetPlatformData())
	{
		void* Dst = PD->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(Dst, Px.GetData(), (SIZE_T)W * H * sizeof(FColor));
		PD->Mips[0].BulkData.Unlock();
		Tex->UpdateResource();
	}
	if (OutPx) *OutPx = MoveTemp(Px);
	return Tex;
}

// 판 배경 서명: 길이 바뀌면 (새 판) 다시 굽는다
uint64 SPDBoardWidget::BoardBgSig() const
{
	uint64 S = 1469598103934665603ull;
	for (const FPDPoint& P : Game.Path.Points) S = (S ^ (uint64)(P.X * 1000.f) ^ ((uint64)(P.Y * 1000.f) << 24)) * 1099511628211ull;
	return S ^ Game.Path.Points.size();
}

void SPDBoardWidget::BakeBoardBg(uint64 Sig)
{
	if (!Atlas.IsValid()) return;
	if (!Atlas->BgRT)
	{
		UTextureRenderTarget2D* RT = FWidgetRenderer::CreateTargetFor(FVector2D(BgW * AtlasK, BgH * AtlasK), TF_Bilinear, false);
		if (!RT) return;
		RT->ClearColor = FLinearColor::Transparent;
		RT->AddToRoot();
		Atlas->BgRT = RT;
		Atlas->BgBrush.ImageSize = FVector2D(BgW * AtlasK, BgH * AtlasK);
		Atlas->BgBrush.DrawAs = ESlateBrushDrawType::Image;
		Atlas->BgPainter = SNew(SPDAtlasPainter).Owner(this).Mode(1);
		Atlas->BgRenderer = MakeShared<FWidgetRenderer>(true, true);
	}
	BakeTiled(Atlas->BgRT, (int32)(BgW * AtlasK), (int32)(BgH * AtlasK), Atlas->BgPainter.ToSharedRef());
	Atlas->BgTex = PixelsToTexture(Atlas->BgTex, Atlas->BgRT, (int32)(BgW * AtlasK), (int32)(BgH * AtlasK));
	Atlas->BgBrush.SetResourceObject(Atlas->BgTex ? Atlas->BgTex : Atlas->BgRT);
	Atlas->BgSig = Sig;
	Atlas->BgFrames = 0;
}

void SPDBoardWidget::Construct(const FArguments& InArgs)
{
	SetCanTick(true);
	LoadUserData();
	LoadUiArt(); // 시안 그림 조각 (D-403)
	if (FParse::Param(FCommandLine::Get(), TEXT("pdnosplash")) || FParse::Param(FCommandLine::Get(), TEXT("pdbakeatlas"))) bSplash = false; // 회사 로고 건너뛰기 (D-385)
}

// 회사 로고 스플래시 (D-385): 글자가 튀어나올 때 톡, 광이 번쩍할 때 띵. 시작 화면이 아니면 바로 끝
namespace { constexpr float SplashLetterT0 = 0.7f, SplashLetterGap = 0.065f, SplashDingT = 2.2f; const TCHAR* const SplashWord = TEXT("JOLLY BALDY"); }
void SPDBoardWidget::TickSplash(float Dt)
{
	if (!bSplash) return;
	if (Game.Phase != EPDPhase::Title || LoadT > 0.f) { EndSplash(); return; }
	const float T0 = SplashT, T1 = SplashT + Dt;
	SplashT = T1;
	const int32 N = FCString::Strlen(SplashWord);
	for (int32 I = 0, K = 0; I < N; ++I)
	{
		if (SplashWord[I] == TEXT(' ')) continue;
		const float At = SplashLetterT0 + I * SplashLetterGap;
		if (T0 < At && T1 >= At && !Game.bMuted) Game.Sounds.push_back({EPDSound::Pop, K, 0, 0.7f});
		++K;
	}
	if (T0 < SplashDingT && T1 >= SplashDingT) UiSound(EPDSound::Ding);
	if (SplashT >= SplashLen) bSplash = false;
}


// ---------------------------------------------------------------- 설정·진행 저장 (D-110)
namespace
{
const TCHAR* const PDSetSection = TEXT("ProjectB.Settings");
// 데모 저장은 따로 (D-507, #100): 데모 앱과 정식판은 같은 Saved 폴더(%LOCALAPPDATA%/ProjectB)를 쓰므로 SaveGames/Demo 아래에 둔다. 정식판 진행과 섞이지 않는다
FString PDSaveDir() { return PD::DemoBuild ? FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames"), TEXT("Demo")) : FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("SaveGames")); }
FString PDProgressPath() { return FPaths::Combine(PDSaveDir(), TEXT("Progress.txt")); }
FString PDRankPath() { return FPaths::Combine(PDSaveDir(), TEXT("Ranking.txt")); } // 개인 랭킹 (D-168)
FString PDRunSavePath() { return FPaths::Combine(PDSaveDir(), TEXT("Run.txt")); } // 중단 저장 (D-162)
}

void SPDBoardWidget::LoadUserData()
{
	if (GConfig)
	{
		GConfig->GetBool(PDSetSection, TEXT("WorldFx"), Settings.bWorldFx, GGameUserSettingsIni);
		GConfig->GetBool(PDSetSection, TEXT("Shake"), Settings.bShake, GGameUserSettingsIni);
		if (!GConfig->GetBool(PDSetSection, TEXT("BigText"), Settings.bBigText, GGameUserSettingsIni)) Settings.bBigText = PDSteam::OnSteamDeck(); // 큰 글자 (D-542): 저장값이 없으면(처음) 덱에서만 켬
		GConfig->GetBool(PDSetSection, TEXT("Sound"), Settings.bSound, GGameUserSettingsIni);
		GConfig->GetFloat(PDSetSection, TEXT("Volume"), Settings.Volume, GGameUserSettingsIni);
		GConfig->GetFloat(PDSetSection, TEXT("MusicVolume"), Settings.MusicVolume, GGameUserSettingsIni);
		GConfig->GetInt(PDSetSection, TEXT("WindowMode"), Settings.WindowMode, GGameUserSettingsIni);
		GConfig->GetInt(PDSetSection, TEXT("FrameCap"), Settings.FrameCap, GGameUserSettingsIni);
		GConfig->GetInt(PDSetSection, TEXT("CardTheme"), Settings.CardTheme, GGameUserSettingsIni);
		GConfig->GetInt(PDSetSection, TEXT("TvChannel"), TvChannel, GGameUserSettingsIni); // 채널 TV (D-316)
		GConfig->GetInt(PDSetSection, TEXT("Cine"), Settings.Cine, GGameUserSettingsIni); // 완성 연출 (D-314)
		GConfig->GetInt(PDSetSection, TEXT("JukeTrack"), JukeTrack, GGameUserSettingsIni); // 주크박스 곡 (D-319)
		JukeTrack = FMath::Clamp(JukeTrack, 0, JazzTrackCount - 1);
		Settings.Cine = FMath::Clamp(Settings.Cine, 0, 2);
		if (TvChannel < 0 || TvChannel > 2) TvChannel = 0; // 숨은 채널은 저장해도 CH1 로 시작
		GConfig->GetInt(PDSetSection, TEXT("Lang"), Settings.Lang, GGameUserSettingsIni);
		Settings.CardTheme = FMath::Clamp(Settings.CardTheme, 0, 2);
		GPDCardTheme = Settings.CardTheme;
		GConfig->GetBool(PDSetSection, TEXT("VSync"), Settings.bVSync, GGameUserSettingsIni);
		GConfig->GetBool(PDSetSection, TEXT("Hints"), Settings.bHints, GGameUserSettingsIni);
		GConfig->GetInt(PDSetSection, TEXT("RClickCancels"), RClickCancels, GGameUserSettingsIni); // 합성 취소 꼬리표 (D-373)
	}
	Settings.FrameCap = FMath::Clamp(Settings.FrameCap, 0, 2);
	if (Settings.Lang < 0 || Settings.Lang >= (int32)EPDLang::Count) // 처음 켜면 (고른 언어가 없으면) 스팀 언어 (D-530), 스팀이 없으면 시스템 언어 (D-159)
	{
		const int32 SteamLang = PDSteam::GameLang();
		Settings.Lang = SteamLang >= 0 ? SteamLang : LangFromSystem();
	}
	GPDPadKind = PDSteam::OnSteamDeck() ? 1 : 0; // 패드 버튼 그림 (D-541): 덱이면 스팀덱 그림 (쉬핑에서도)
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("pdbigtext"))) Settings.bBigText = true; // 시험용: 큰 글자 켠 채 시작
	{ FString PK; if (FParse::Value(FCommandLine::Get(), TEXT("pdpad="), PK)) GPDPadKind = PK == TEXT("deck") ? 1 : 0; } // 시험용: -pdpad=deck · xbox
	{ int32 L = -1; if (FParse::Value(FCommandLine::Get(), TEXT("pdlang="), L)) Settings.Lang = FMath::Clamp(L, 0, (int32)EPDLang::Count - 1); } // 시험용: -pdlang=1 (영어) 등
#endif
	GPDLang = Settings.Lang;
	GPDMinTextPx = Settings.bBigText ? BigTextPx : 0.f; // 큰 글자 (D-542)
	ApplyFrameSettings();
	Settings.Volume = FMath::Clamp(Settings.Volume, 0.f, 1.f);
	Settings.MusicVolume = FMath::Clamp(Settings.MusicVolume, 0.f, 1.f);
	if (!GIsEditor && GEngine && GEngine->GetGameUserSettings()) // 실제 화면 모드는 엔진이 저장한 값
	{
		switch (GEngine->GetGameUserSettings()->GetFullscreenMode())
		{
		case EWindowMode::Fullscreen: Settings.WindowMode = 1; break;
		case EWindowMode::WindowedFullscreen: Settings.WindowMode = 2; break;
		default: Settings.WindowMode = 0; break;
		}
	}
	Game.bMuted = !Settings.bSound;
	// 진행: 도감(만들어 본 조커)과 최고 기록
	TArray<FString> Lines;
	bool bHadAch = false;
	LoadRanking(); // 개인 랭킹 (D-168)
	bHasRunSave = FPaths::FileExists(PDRunSavePath()); // 이어할 판 (D-162)
	if (bHasRunSave) TitleSel = (int32)ETitleItem::Continue;
	else TitleSel = (int32)ETitleItem::Start;
	Game.JokerUnlocked = JokerStarterMask; // 처음엔 조커 4종 (D-239)
	Game.UpperUnlocked = UpperStarterMask; // 상위 조커는 하나씩 연다 (D-241), 맛보기 2종은 처음부터 (D-320)
	if (FFileHelper::LoadFileToStringArray(Lines, *PDProgressPath()))
		for (const FString& L : Lines)
		{
			FString Key, Val;
			if (!L.Split(TEXT("="), &Key, &Val)) continue;
			if (Key == TEXT("Discovered")) Game.Discovered |= (uint32)FCString::Strtoui64(*Val, nullptr, 10);
			else if (Key == TEXT("BestWave")) Game.BestWave = FMath::Max(Game.BestWave, FCString::Atoi(*Val));
			else if (Key == TEXT("Hints")) HintSeen = (uint32)FCString::Strtoui64(*Val, nullptr, 10);
			else if (Key == TEXT("Modes")) ModesCleared = (uint32)FCString::Strtoui64(*Val, nullptr, 10);
			else if (Key == TEXT("Chips")) MetaChips = FMath::Max(0, FCString::Atoi(*Val));
			else if (Key == TEXT("Uppers")) Game.UpperFound |= (uint32)FCString::Strtoui64(*Val, nullptr, 10); // 상위 조커 도감 (D-231)
			else if (Key == TEXT("Charms")) Game.CharmUnlocked |= (FPDCharmBits)FCString::Strtoui64(*Val, nullptr, 10); // 연 칵테일 (D-233, D-239)
			else if (Key == TEXT("Jokers")) { Game.JokerUnlocked = (uint32)FCString::Strtoui64(*Val, nullptr, 10) | JokerStarterMask; } // 연 조커 (D-239)
			else if (Key == TEXT("UpperOpen")) Game.UpperUnlocked = (uint32)FCString::Strtoui64(*Val, nullptr, 10) | UpperStarterMask; // 연 상위 조커 (D-241), 맛보기 2종 (D-320)
			else if (Key == TEXT("Runs")) GoalStats.RunsPlayed = FMath::Max(0, FCString::Atoi(*Val)); // 목표 해금 진행 (D-321)
			else if (Key == TEXT("TotalKills")) GoalStats.TotalKills = FMath::Max(0ll, (long long)FCString::Strtoi64(*Val, nullptr, 10));
			else if (Key == TEXT("BestLevel")) GoalStats.BestLevel = FMath::Max(0, FCString::Atoi(*Val));
			else if (Key == TEXT("BestKills")) GoalStats.BestKills = FMath::Max(0, FCString::Atoi(*Val));
			else if (Key == TEXT("TvSecret")) bTvSecret = FCString::Atoi(*Val) != 0; // 숨은 채널 (D-316)
			else if (Key == TEXT("Ach")) { AchBits = (uint32)FCString::Strtoui64(*Val, nullptr, 10); bHadAch = true; } // 도전 과제 (B8)
			else if (Key == TEXT("HandsEver")) GoalStats.HandsEver = (uint32)FCString::Strtoui64(*Val, nullptr, 10);
			else if (Key == TEXT("MaxFuse")) GoalStats.MaxFuseLevel = FMath::Max(0, FCString::Atoi(*Val));
			else if (Key == TEXT("EndlessBest")) GoalStats.EndlessBest = FMath::Max(0, FCString::Atoi(*Val));
			else if (Key == TEXT("BossSeen")) Game.BossSeen |= (uint32)FCString::Strtoui64(*Val, nullptr, 10); // 도감 보스 판 (D-337)
			else if (Key == TEXT("BossKilled")) Game.BossKilled |= (uint32)FCString::Strtoui64(*Val, nullptr, 10);
			else if (Key == TEXT("MutKill") || Key == TEXT("Mut3")) Game.bMutKill = Game.bMutKill || FCString::Atoi(*Val) != 0; // 변이 붙은 보스 (D-502, 예전 저장의 Mut3 = 변이 셋도 포함)
			else if (Key == TEXT("Upg")) // 영구 강화 레벨 (D-230), 쉼표로 8개
			{
				TArray<FString> Parts;
				Val.ParseIntoArray(Parts, TEXT(","));
				for (int32 U = 0; U < Parts.Num() && U < (int32)EPDUpgrade::Count; ++U) Game.Upg[U] = FMath::Clamp(FCString::Atoi(*Parts[U]), 0, UpgradeMaxCleared);
			}
		}
	if (PD::DemoBuild) { ApplyDemoContent(Game); ModesCleared &= DemoModeMask; MetaChips = FMath::Max(0, MetaChips); } // 데모 (D-507, #99): 저장 파일의 해금 · 강화 값은 무시하고 데모 콘텐츠로 고정
	SavedDiscovered = Game.Discovered;
	SavedUpper = Game.UpperFound;
	SavedBest = Game.BestWave;
	SyncGoalStats();
	SavedHands = GoalStats.HandsEver; SavedFuse = GoalStats.MaxFuseLevel; bSavedMut = Game.bMutKill;
	if (!PD::DemoBuild) ApplyGoals(); // 예전 저장에서 이미 이룬 목표도 연다 (데모는 목표 해금 없음)
	if (!bHadAch && !PD::DemoBuild) for (int32 I = 0; I < (int32)EPDAch::Count; ++I) if (AchMet((EPDAch)I, GoalStats)) AchBits |= 1u << I; // 도전 과제 전 저장: 이미 이룬 것은 알림 없이 (스팀에는 다음 저장 때 SyncAchievements)
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("pdunlock")) && !PD::DemoBuild) DevModesOpen = 0xF; // 시험용: 모드 모두 열기 (데모에서는 안 됨). 진짜 ModesCleared 는 그대로라 클리어 업적 · 목표 칵테일이 생기지 않는다 (#222)
#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("pdsettings"))) bSettings = true; // 시험용: 환경 설정 창을 연 채 시작 (화면 찍어 보기, D-393)
	if (FParse::Param(FCommandLine::Get(), TEXT("pdlayout"))) GPDLayout.bOn = true;
	if (FParse::Param(FCommandLine::Get(), TEXT("pdlayoutquiet"))) GPDLayout.bOn = GPDLayout.bQuiet = true; // 시험용: 레이아웃 검사 로그만, 화면에는 안 그림 (언어별 촬영) // 시험용: 레이아웃 검사 (F2, D-365)를 켠 채 시작 → Saved/Logs/PDLayout.log (언어별 자동 촬영과 같이)
#endif
#endif
}

void SPDBoardWidget::SaveSettings() const
{
	if (!GConfig) return;
	GConfig->SetBool(PDSetSection, TEXT("WorldFx"), Settings.bWorldFx, GGameUserSettingsIni);
	GConfig->SetBool(PDSetSection, TEXT("BigText"), Settings.bBigText, GGameUserSettingsIni);
	GConfig->SetBool(PDSetSection, TEXT("Shake"), Settings.bShake, GGameUserSettingsIni);
	GConfig->SetBool(PDSetSection, TEXT("Sound"), Settings.bSound, GGameUserSettingsIni);
	GConfig->SetFloat(PDSetSection, TEXT("Volume"), Settings.Volume, GGameUserSettingsIni);
	GConfig->SetFloat(PDSetSection, TEXT("MusicVolume"), Settings.MusicVolume, GGameUserSettingsIni);
	GConfig->SetInt(PDSetSection, TEXT("WindowMode"), Settings.WindowMode, GGameUserSettingsIni);
	GConfig->SetInt(PDSetSection, TEXT("FrameCap"), Settings.FrameCap, GGameUserSettingsIni);
	GConfig->SetBool(PDSetSection, TEXT("VSync"), Settings.bVSync, GGameUserSettingsIni);
	GConfig->SetInt(PDSetSection, TEXT("CardTheme"), Settings.CardTheme, GGameUserSettingsIni);
	GConfig->SetInt(PDSetSection, TEXT("TvChannel"), TvChannel, GGameUserSettingsIni);
	GConfig->SetInt(PDSetSection, TEXT("Cine"), Settings.Cine, GGameUserSettingsIni);
	GConfig->SetInt(PDSetSection, TEXT("JukeTrack"), JukeTrack, GGameUserSettingsIni);
	GConfig->SetInt(PDSetSection, TEXT("Lang"), Settings.Lang, GGameUserSettingsIni);
	GConfig->SetBool(PDSetSection, TEXT("Hints"), Settings.bHints, GGameUserSettingsIni);
	GConfig->SetInt(PDSetSection, TEXT("RClickCancels"), RClickCancels, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}

void SPDBoardWidget::SaveProgress()
{
#if !UE_BUILD_SHIPPING
	if (bShowcase) return; // 촬영 판(-pdshowcase)은 모두 열어 둔 상태라 저장하지 않는다
#endif
	CheckAchievements(); // 저장할 때마다 도전 과제를 확인한다 (판 끝 · 구매 · 숨은 채널 · 도감이 바뀔 때)
	SavedDiscovered = Game.Discovered;
	SavedUpper = Game.UpperFound;
	SavedBest = FMath::Max3(SavedBest, Game.BestWave, Game.Wave);
	FString UpgS;
	for (int32 U = 0; U < (int32)EPDUpgrade::Count; ++U) { if (U) UpgS += TEXT(","); UpgS += FString::FromInt(Game.Upg[U]); }
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("Discovered=%u\nBestWave=%d\nHints=%u\nModes=%u\nChips=%d\nUpg=%s\nUppers=%u\nCharms=%llu\nJokers=%u\nUpperOpen=%u\nRuns=%d\nTotalKills=%lld\nBestLevel=%d\nBestKills=%d\nTvSecret=%d\nAch=%u\nHandsEver=%u\nMaxFuse=%d\nEndlessBest=%d\nBossSeen=%u\nBossKilled=%u\nMutKill=%d\n"), SavedDiscovered, SavedBest, HintSeen, ModesCleared, MetaChips, *UpgS, Game.UpperFound, (unsigned long long)Game.CharmUnlocked, Game.JokerUnlocked, Game.UpperUnlocked,
		GoalStats.RunsPlayed, GoalStats.TotalKills, GoalStats.BestLevel, GoalStats.BestKills, bTvSecret ? 1 : 0, AchBits, GoalStats.HandsEver, GoalStats.MaxFuseLevel, GoalStats.EndlessBest, Game.BossSeen, Game.BossKilled, Game.bMutKill ? 1 : 0), *PDProgressPath());
}

// 프레임 제한 (D-120): 판이 2D 라 60이면 충분. 제한이 없으면 그래픽카드가 초당 수백 장을 그린다
void SPDBoardWidget::ApplyFrameSettings() const
{
	static const float Caps[] = {60.f, 120.f, 0.f};
	if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) V->Set(Caps[Settings.FrameCap], ECVF_SetByGameSetting);
	if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) V->Set(Settings.bVSync ? 1 : 0, ECVF_SetByGameSetting);
	if (GEngine && GEngine->GetGameUserSettings() && !GIsEditor)
	{
		UGameUserSettings* U = GEngine->GetGameUserSettings();
		U->SetFrameRateLimit(Caps[Settings.FrameCap]);
		U->SetVSyncEnabled(Settings.bVSync);
		// 그래픽 품질 고정 (D-307): 엔진이 컴퓨터마다 다르게 정하면 블룸·후처리가 맥과 윈도우에서 달라 보인다.
		// 모든 품질 묶음을 최고(3)로, 해상도 배율 100% (가벼운 게임이라 낮출 필요가 없다)
		U->SetOverallScalabilityLevel(3);
		U->ApplyNonResolutionSettings();
		U->SaveSettings();
	}
}

void SPDBoardWidget::ApplyWindowMode(int32 Mode)
{
	Settings.WindowMode = (Mode % 3 + 3) % 3;
	SaveSettings();
	if (GIsEditor || !GEngine) return; // 에디터(PIE)에서는 창 모드를 바꾸지 않는다. 패키지 빌드에서만
	UGameUserSettings* U = GEngine->GetGameUserSettings();
	if (!U) return;
	const EWindowMode::Type M = Settings.WindowMode == 1 ? EWindowMode::Fullscreen : Settings.WindowMode == 2 ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed;
	U->SetFullscreenMode(M);
	// 창 모드 1280x720 은 화면 점 기준: 레티나 맥(HighDPI, #193)에서는 해상도가 픽셀이라 배율을 곱해야 창이 반으로 작아지지 않는다
	float Dpi = 1.f;
	if (FSlateApplication::IsInitialized()) if (const TSharedPtr<SWindow> Win = FSlateApplication::Get().FindWidgetWindow(AsShared())) Dpi = FMath::Max(1.f, Win->GetDPIScaleFactor());
	U->SetScreenResolution(M == EWindowMode::Windowed ? FIntPoint(FMath::RoundToInt(1280.f * Dpi), FMath::RoundToInt(720.f * Dpi)) : U->GetDesktopResolution());
	U->ApplySettings(false);
	U->SaveSettings();
}

void SPDBoardWidget::SetSound(bool bOn)
{
	Settings.bSound = bOn;
	Game.bMuted = !bOn;
	SaveSettings();
}

void SPDBoardWidget::SettingsChange(int32 Row, int32 Delta)
{
	switch ((ESetRow)Row)
	{
	case ESetRow::Lang: { const int32 N = (int32)EPDLang::Count; Settings.Lang = ((Settings.Lang + (Delta == 0 ? 1 : Delta)) % N + N) % N; GPDLang = Settings.Lang; SaveSettings(); break; }
	case ESetRow::Window: ApplyWindowMode(Settings.WindowMode + (Delta == 0 ? 1 : Delta)); break;
	case ESetRow::CardTheme: Settings.CardTheme = ((Settings.CardTheme + (Delta == 0 ? 1 : Delta)) % 3 + 3) % 3; GPDCardTheme = Settings.CardTheme; SaveSettings(); break;
	case ESetRow::Frame: Settings.FrameCap = ((Settings.FrameCap + (Delta == 0 ? 1 : Delta)) % 3 + 3) % 3; SaveSettings(); ApplyFrameSettings(); break;
	case ESetRow::VSync: Settings.bVSync = !Settings.bVSync; SaveSettings(); ApplyFrameSettings(); break;
	case ESetRow::WorldFx: Settings.bWorldFx = !Settings.bWorldFx; SaveSettings(); break;
	case ESetRow::Shake: Settings.bShake = !Settings.bShake; SaveSettings(); break;
	case ESetRow::BigText: Settings.bBigText = !Settings.bBigText; GPDMinTextPx = Settings.bBigText ? BigTextPx : 0.f; SaveSettings(); break;
	case ESetRow::Cine: Settings.Cine = ((Settings.Cine + (Delta == 0 ? 1 : Delta)) % 3 + 3) % 3; SaveSettings(); break;
	case ESetRow::Track: JukeStep(Delta == 0 ? 1 : Delta); return; // JukeStep 이 소리 · 저장
	case ESetRow::Sound: SetSound(!Settings.bSound); break;
	case ESetRow::Volume:
		Settings.Volume = FMath::Clamp(FMath::RoundToFloat((Settings.Volume + 0.1f * Delta) * 10.f) / 10.f, 0.f, 1.f);
		if (Settings.Volume > 0.f && !Settings.bSound) SetSound(true);
		else SaveSettings();
		break;
	case ESetRow::Music:
		Settings.MusicVolume = FMath::Clamp(FMath::RoundToFloat((Settings.MusicVolume + 0.1f * Delta) * 10.f) / 10.f, 0.f, 1.f);
		if (Settings.MusicVolume > 0.f && !Settings.bSound) SetSound(true);
		else SaveSettings();
		break;
	case ESetRow::Help: Settings.bHints = !Settings.bHints; if (!Settings.bHints) HintNow = -1; SaveSettings(); break;
	default: return;
	}
	UiSound(EPDSound::Move);
}

void SPDBoardWidget::SettingsClick(FVector2f P)
{
	if (!InRect(P, SetBoxX, SetBoxY, SetBoxW, SetBoxH)) { bSettings = false; return; } // 창 바깥 = 닫기
	if (FVector2f::Distance(P, FVector2f(SetCloseCX, SetCloseCY)) <= SetCloseR + 4.f) { bSettings = false; UiSound(EPDSound::Move); return; } // 닫기 ⓧ (D-384)
	for (int32 Row = 0; Row < (int32)ESetRow::Count; ++Row)
		for (int32 I = 0; I < SetBtnCount(Row); ++I)
		{
			const FVector2f B = SetBtnPos(Row, I);
			if (!InRect(P, B.X, B.Y, SetBtnW(Row, I), SetBtnH)) continue;
			SetSel = Row;
			if (Row == (int32)ESetRow::Lang) { Settings.Lang = I; GPDLang = I; SaveSettings(); UiSound(EPDSound::Move); }
			else if (Row == (int32)ESetRow::Window) { ApplyWindowMode(I); UiSound(EPDSound::Move); }
			else if (Row == (int32)ESetRow::CardTheme) { Settings.CardTheme = I; GPDCardTheme = I; SaveSettings(); UiSound(EPDSound::Move); }
				else if (Row == (int32)ESetRow::Frame) { Settings.FrameCap = I; SaveSettings(); ApplyFrameSettings(); UiSound(EPDSound::Move); }
				else if (Row == (int32)ESetRow::Cine) { Settings.Cine = I; SaveSettings(); UiSound(EPDSound::Move); }
				else if (Row == (int32)ESetRow::Track) JukeStep(I == 0 ? -1 : 1); // ◀ (이름 칸도) ▶
				else if (Row == (int32)ESetRow::Help && I == 1) { HintSeen = 0; HintNow = -1; SaveProgress(); UiSound(EPDSound::Move); } // 도움말 처음부터 (D-217)
			else if (SetBarRow(Row))
			{
				if (I == 1) // 막대: 누른 자리로
				{
					float& Vol = Row == (int32)ESetRow::Music ? Settings.MusicVolume : Settings.Volume;
					Vol = FMath::Clamp(FMath::RoundToFloat((P.X - B.X) / SetBtnW(Row, 1) * 10.f) / 10.f, 0.f, 1.f);
					if (Vol > 0.f && !Settings.bSound) SetSound(true);
					else SaveSettings();
					UiSound(EPDSound::Move);
				}
				else SettingsChange(Row, I == 0 ? -1 : 1);
			}
			else SettingsChange(Row, 0);
			return;
		}
}

void SPDBoardWidget::SettingsKey(const FKey& K)
{
	const int32 N = (int32)ESetRow::Count;
	if (K == EKeys::Escape) bSettings = false;
	else if (K == EKeys::Up || K == EKeys::W) SetSel = (SetSel + N - 1) % N;
	else if (K == EKeys::Down || K == EKeys::S) SetSel = (SetSel + 1) % N;
	else if (K == EKeys::Left || K == EKeys::A) SettingsChange(SetSel, -1);
	else if (K == EKeys::Right || K == EKeys::D) SettingsChange(SetSel, 1);
	else if (K == EKeys::Enter || K == EKeys::SpaceBar) SettingsChange(SetSel, 0);
	else if (K == EKeys::M) SetSound(!Settings.bSound);
}

void SPDBoardWidget::UpdatePreview()
{
	const bool bOk = Sel >= 0 && Sel < (int32)Game.Hand.size() && HoverX >= 0 && Game.CanPlace(HoverX, HoverY) && Game.Phase != EPDPhase::Title && Game.Phase != EPDPhase::Reward;
	const FString Key = bOk ? FString::Printf(TEXT("%d|%d|%d|%d|%d|%d"), Sel, HoverX, HoverY, (int32)Game.Towers.size(), Game.Discarded, (int32)Game.Hand.size()) : FString();
	if (Key == PreviewKey) return;
	PreviewKey = Key;
	Preview = bOk ? Game.PreviewSynergies(Sel, HoverX, HoverY) : std::vector<FPDSynergy>();
}

void SPDBoardWidget::Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float InRealDelta)
{
	SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, InRealDelta);
#if !UE_BUILD_SHIPPING
	const float InDeltaTime = bShortFrames && ShortT >= 0.f ? ShortTimeScale / 60.f : InRealDelta; // 쇼츠 고정 프레임 촬영 (-pdshortframes): 한 프레임 = 게임 1/60초 (PC 가 느려도 영상이 끊기지 않게, 12/28)
#else
	const float InDeltaTime = InRealDelta;
#endif
	// 노치 맥북 전체 화면 (#196): 엔진은 창을 화면 전체 높이로 잡지만 macOS 는 창을 노치 아래로 내려 아래쪽이 화면 밖으로 나간다. 나간 높이를 재서 판을 보이는 곳 가운데에 둔다
	HiddenBottom = 0.f;
	if (const TSharedPtr<SWindow> Win = FSlateApplication::Get().FindWidgetWindow(AsShared()); Win.IsValid() && Win->GetWindowMode() != EWindowMode::Windowed)
	{
		const FVector2D WPos = Win->GetPositionInScreen(), WSize = Win->GetSizeInScreen();
		const FDisplayMetrics& DM = FSlateApplication::Get().GetCachedDisplayMetricsByRef();
		for (const FMonitorInfo& M : DM.MonitorInfo)
		{
			const double CX = WPos.X + WSize.X * 0.5;
			if (CX < M.DisplayRect.Left || CX >= M.DisplayRect.Right || WPos.Y < M.DisplayRect.Top || WPos.Y >= M.DisplayRect.Bottom) continue;
			const double Over = WPos.Y + WSize.Y - M.DisplayRect.Bottom;
			if (Over > 0.5 && WSize.Y > 1.0) HiddenBottom = (float)(Over * AllottedGeometry.GetLocalSize().Y / WSize.Y);
			break;
		}
	}
	TickPad(InDeltaTime); // 패드 스틱 → 커서 (D-533)
	GPDDebug.Add(InDeltaTime); // 디버그 프레임 표시 (자르기 전 실제 프레임 시간)
	if (LoadT > 0.f) { LoadT -= InDeltaTime; if (LoadT <= 0.f) { LoadT = -1.f; if (!bLoadContinue || !ContinueRun()) RestartRun(); bLoadContinue = false; } } // 로딩 화면이 끝나면 새 판 또는 이어하기 (D-153, D-162)
	// 중단 저장 (D-162): 웨이브 직전 상태가 새로 생기면 바로, 준비 단계는 1초마다 바뀌었으면. 게임 오버면 지운다
	if (Game.SaveSerial != LastSaveSerial) { LastSaveSerial = Game.SaveSerial; WriteRunSave(Game.PreWaveSave); }
	if (Game.Phase == EPDPhase::Build && LoadT <= 0.f)
	{
		SaveCooldown -= InDeltaTime;
		if (SaveCooldown <= 0.f) { SaveCooldown = 1.f; WriteRunSave(Game.SaveRun()); }
	}
	else if ((Game.Phase == EPDPhase::Over || Game.Phase == EPDPhase::Clear) && bHasRunSave && !bShowcase) DeleteRunSave(); // 촬영 · 쇼케이스 판은 이어하기 저장을 안 지운다 (12/30 트레일러가 클리어까지 감)
	// 개인 랭킹 (D-168): 판 위력 최고값을 따라가고, 게임 오버가 되면 한 번 기록
	if (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave) { PeakPower = FMath::Max(PeakPower, PowerSum); bRankRecorded = false; }
	if ((Game.Phase == EPDPhase::Over || Game.Phase == EPDPhase::Clear) && !bRankRecorded)
	{
		bRankRecorded = true;
		if (!bShowcase) RecordRun(); // 촬영 · 쇼케이스 판은 랭킹에 안 남긴다
		NewlyOpened = -1;
		const TArray<FString> CouldBuy = AffordableNames(); // 판 전에 살 수 있던 것 (D-321 ③)
		LastChips = Game.RunChips(); // 영구 강화용 칩 (D-230)
		if (GoalStats.RunsPlayed == 0) LastChips = FMath::Max(LastChips, FirstRunMinChips); // 첫 판은 최소 50 (D-321)
		LastBonus = 0;
		if (Game.Phase == EPDPhase::Clear) // 클리어 (D-229): 다음 모드를 연다
		{
			if (!((ModesCleared >> (int32)Game.Mode) & 1u)) LastBonus = FirstClearBonus(Game.Mode); // 모드 첫 클리어 덤 (D-321)
			TArray<int32> Before;
			for (int32 M = 0; M < (int32)EPDMode::Count; ++M) if (ModeOpen(M)) Before.Add(M);
			ModesCleared |= 1u << (int32)Game.Mode;
			for (int32 M = 0; M < (int32)EPDMode::Count; ++M) if (ModeOpen(M) && !Before.Contains(M) && NewlyOpened < 0) NewlyOpened = M;
		}
		LastChips += LastBonus;
		MetaChips += LastChips;
		// 목표 해금 (D-321 ④): 판 수 · 처치 · 레벨을 쌓고 이룬 목표의 칵테일을 연다
		GoalStats.RunsPlayed++;
		GoalStats.TotalKills += Game.Kills;
		GoalStats.BestLevel = FMath::Max(GoalStats.BestLevel, Game.Level);
		GoalStats.BestKills = FMath::Max(GoalStats.BestKills, Game.Kills);
		if (Game.Mode == EPDMode::Endless) GoalStats.EndlessBest = FMath::Max(GoalStats.EndlessBest, Game.Wave);
		SyncGoalStats();
		if (!PD::DemoBuild) ApplyGoals(); // 데모는 목표 해금 없음 (D-507)
		NowAffordable.Reset();
		for (const FString& S : AffordableNames()) if (!CouldBuy.Contains(S) && NowAffordable.Num() < 3) NowAffordable.Add(S);
		SaveProgress();
	}
	if (AchToast.Num()) // 도전 과제 알림 (B8): 한 장이 시작될 때 시간을 정한다. 줄이 길면 한 장에 2초 (#222)
	{
		if (AchToastT <= 0.f) AchToastDur = AchToast.Num() >= 3 ? 2.f : 3.2f;
		AchToastT += InDeltaTime;
		if (AchToastT > AchToastDur) { AchToast.RemoveAt(0); AchToastT = 0.f; }
	}
	// 채널 TV CH1 (D-316): 다음(진행 중이면 지금) 웨이브의 적을 종류별로 센다. 웨이브가 바뀔 때만
	if (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave)
	{
		const int32 NW = Game.Phase == EPDPhase::Wave ? Game.Wave : Game.Wave + 1;
		if (NW != TvMixWave)
		{
			TvMixWave = NW;
			TvMix.Reset();
			for (const FPDEnemy& E : Game.PreviewWaveSpec(NW))
			{
				FTvMix* M = TvMix.FindByPredicate([&E](const FTvMix& X) { return X.T == E.Type; });
				if (M) ++M->N; else TvMix.Add({E.Type, 1});
			}
			TvMix.StableSort([](const FTvMix& A, const FTvMix& B) { return EnemyDef(A.T).bBoss && !EnemyDef(B.T).bBoss; });
			TvTitle = EpisodeTitle(Game, NW, TvMix);
			TvTitleAt = Clock;
		}
	}
	else TvMixWave = -1;
	// 칸 메뉴 상자 (D-312): 연 칸의 타워가 없어지거나, 다른 모드 · 창이 켜지면 닫는다. 할 일 줄은 매 프레임 다시 (족보 번호가 바뀌어도 맞게)
	if (MenuCell >= 0)
	{
		const bool bBoard = Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave;
		if (!bBoard || !Game.Towers.count(MenuCell) || Sel >= 0 || HandFilter >= 0 || bSwapMode || !PickCells.empty() || bMenu || bTree || bCodex || bSettings || bUpg || bRecipe) CloseCellMenu();
		else
		{
			uint64 Sig = 1469598103934665603ull; // 판이 바뀌었을 때만 다시 만든다 (리뷰: 매 프레임 만들면 비싸다)
			auto Mix = [&Sig](uint64 V) { Sig = (Sig ^ V) * 1099511628211ull; };
			for (const auto& KV : Game.Towers) { Mix((uint64)KV.first); Mix((uint64)KV.second.Level << 8 | (uint64)(KV.second.Joker + 1)); Mix((uint64)KV.second.JLevel); Mix((uint64)KV.second.Card.Rank << 4 | (uint64)KV.second.Card.Suit); }
			Mix(Game.Synergies.size()); Mix((uint64)MenuCell);
			if (Sig != MenuSig) { MenuSig = Sig; BuildCellActs(MenuCell, MenuActs); }
		}
	}
	// 자리바꿈 (D-149): 횟수가 없거나 보상·끝 화면이면 끈다, 고른 타워가 사라지면 다시 고르기
	if (bSwapMode && (Game.Swaps <= 0 || (Game.Phase != EPDPhase::Build && Game.Phase != EPDPhase::Wave))) { bSwapMode = false; SwapFrom = -1; }
	if (SwapFrom >= 0 && !Game.Towers.count(SwapFrom)) SwapFrom = -1;
	// 족보 필터 (D-148): 판에서 그 족보가 없어지면 (합성 등) 끈다
	if ((HandFilter == JokerFilterId || HandFilter == FeedFilterId) ? false : (HandFilter >= 0 && std::none_of(Game.Synergies.begin(), Game.Synergies.end(), [this](const FPDSynergy& S) { return (int32)S.Kind == HandFilter; }))) HandFilter = -1;
#if !UE_BUILD_SHIPPING
	// 자동 부하 시험 (D-138): -pdstress 로 켜면 2초 뒤 F4 판 + 10배속 + 프레임 제한 없음으로 웨이브를 계속 돌리고 45초 뒤 끈다 (로그 PDPERF)
	{
		static const bool bAutoStress = FParse::Param(FCommandLine::Get(), TEXT("pdstress"));
		static float StressT = -1.f;
		static bool bQaHold = false; // -pdqa= 장면: 웨이브를 돌리지 않고 그 화면에 머문다 (QA 66)
		static FString QaScene;
		if (bAutoStress)
		{
			if (StressT < 0.f && Clock > 2.f)
			{
				Game.Phase = EPDPhase::Build;
				LoadT = -1.f;
				PDDebugStress(Game);
				if (FParse::Param(FCommandLine::Get(), TEXT("pdpause"))) bPaused = true; // 시험용: 일시정지 화면
				if (FParse::Param(FCommandLine::Get(), TEXT("pdpadui"))) InputSrc = EPDInput::Pad; // 시험용: 패드 안내 글 · 버튼 그림 (D-541, -pdpad=deck 과 같이)
				if (FParse::Param(FCommandLine::Get(), TEXT("pdwalk"))) { Game.Towers.clear(); Game.RebuildMods(); } // 시험용: 타워 없이 적이 걷는 모습
				if (FParse::Param(FCommandLine::Get(), TEXT("pdhandtip")) && Game.Hand.size() > 0) Mouse = FVector2f(HandCardX(0, (int32)Game.Hand.size()) + CardW / 2.f, HandY + CardH / 2.f); // 시험용: 첫 손패 카드에 마우스
				{ FString HV; if (FParse::Value(FCommandLine::Get(), TEXT("pdhint="), HV)) { bForceHintAll = HV == TEXT("all"); ForceHint = bForceHintAll ? 0 : FMath::Clamp(FCString::Atoi(*HV), 0, (int32)EHint::Count - 1); GPDDebug.bShow = false; } } // 시험용: 도움말 카드 강제 (촬영)
				{ int32 MH = -1; if (FParse::Value(FCommandLine::Get(), TEXT("pdmenuhover="), MH) && MH >= 0) Mouse = FVector2f(LX + LW / 2.f, HandMenuTop(MH) + 15.f); } // 시험용: 족보 메뉴판 그 줄에 마우스 (툴팁 촬영, D-496)
				{ int32 RT = -1; if (FParse::Value(FCommandLine::Get(), TEXT("pdrecipe="), RT) && RT >= 0) { RecipeRefresh(); bRecipe = true; RecipeTab = FMath::Clamp(RT, 0, 1); } } // 시험용: 조커 레시피 창 (0 조커 · 1 상위, D-535)
				if (FParse::Param(FCommandLine::Get(), TEXT("pdbosses"))) // 시험용: 보스 13종을 길 위에 줄 세움 (느리게 걷는다)
				{
					const EPDEnemy Bs[13] = {EPDEnemy::ShieldBoss, EPDEnemy::SplitBoss, EPDEnemy::RegenBoss, EPDEnemy::Charger, EPDEnemy::Summoner, EPDEnemy::Phantom, EPDEnemy::Warlord, EPDEnemy::Berserker, EPDEnemy::Blinker, EPDEnemy::Devourer, EPDEnemy::Warden, EPDEnemy::Hexer, EPDEnemy::Breaker};
					for (int32 I = 0; I < 13; ++I) { FPDEnemy E; E.Type = Bs[I]; E.D = 3.f + I * 2.6f; E.Hp = E.MaxHp = E.BaseHp = 1e12f; E.Speed = 0.05f; E.Id = 900000 + I; E.Wave = 20; Game.Enemies.push_back(E); }
				}
				{ int32 RT = -1; if (FParse::Value(FCommandLine::Get(), TEXT("pdrank="), RT)) { bRanking = true; RankTab = RT; if (Ranking.Num() == 0) for (int32 I = 0; I < 13; ++I) { FRankEntry E; E.Wave = 40 - I * 2; E.Kills = 2000 - I * 97; E.Power = 900000.f / (I + 1); E.Time = FDateTime::Now().ToUnixTimestamp() - I * 86400; Ranking.Add(E); } LastRankPos = 2; } } // 시험용: 랭킹 창 (기록이 없으면 보기용 가짜, 저장 안 함)
				GPDDebug.bShow = !FParse::Param(FCommandLine::Get(), TEXT("pdstore")); // -pdstore: 스팀 상품 이미지 촬영 (디버그 글자 없이)
				if (FParse::Param(FCommandLine::Get(), TEXT("pdnoworld"))) Settings.bWorldFx = false; // 비교용: 나이아가라 끔
				// 시험용 QA 장면 (QA 66): -pdqa=bridge · toast · over · clear · reward, '+' 로 섞는다 (예: over+toast). 1초 · 4초에 PDQA_<장면> 스크린샷
				if (FParse::Value(FCommandLine::Get(), TEXT("pdqa="), QaScene) && !QaScene.IsEmpty())
				{
					bQaHold = true;
					GPDDebug.bShow = false;
					if (QaScene.Contains(TEXT("bridge"))) // 다리 족보 (D-537): 4♥ K♥ J♥ / Q♠ A♠ J♠, J♥ · J♠ 맞닿음 → 플러시 2 + 원 페어, 연쇄 3
					{
						for (int32 Y = 0; Y + 1 < Rows; ++Y)
						{
							int32 OX = -1;
							for (int32 X = 0; X + 2 < Cols && OX < 0; ++X)
							{
								bool bOk = true;
								for (int32 DY = 0; DY < 2; ++DY) for (int32 DX = 0; DX < 3; ++DX) bOk = bOk && Game.Buildable(X + DX, Y + DY);
								if (bOk) OX = X;
							}
							if (OX < 0) continue;
							Game.Towers.clear();
							const int32 Rk[6] = {4, 13, 11, 12, 14, 11};
							for (int32 I = 0; I < 6; ++I)
							{
								FPDTower T; T.X = OX + I % 3; T.Y = Y + I / 3; T.Card = {Rk[I], I < 3 ? EPDSuit::Heart : EPDSuit::Spade}; T.Mult = 1.f;
								Game.Towers[CellKey(T.X, T.Y)] = T;
							}
							Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
							break;
						}
					}
					if (QaScene.Contains(TEXT("toast"))) for (int32 I = 0; I < 5; ++I) AchToast.Add(I); // 도전 과제 알림 5장 (#222: 상한 없음, 셋 이상이면 한 장 2초). AchBits · 스팀은 건드리지 않는다
					if (QaScene.Contains(TEXT("over"))) { Game.Enemies.clear(); Game.Phase = EPDPhase::Over; } // 판 끝 위 알림 (#220)
					else if (QaScene.Contains(TEXT("clear"))) { Game.Enemies.clear(); Game.Phase = EPDPhase::Clear; }
					else if (QaScene.Contains(TEXT("reward"))) // 덱 칵테일 즉시 보상 (D-524): 더블 샷 · 블렌드를 앞 두 자리에
					{
						Game.Enemies.clear(); Game.Phase = EPDPhase::Reward; Game.Rewards = Game.RollRewards();
						if (Game.Rewards.size() >= 2) { Game.Rewards[0] = {true, (int32)EPDCharm::DoubleShot}; Game.Rewards[1] = {true, (int32)EPDCharm::Blend}; }
						if (Game.Rewards.size() >= 3) Game.Rewards[2] = {true, (int32)EPDCharm::Dexterity}; // 바텐더의 손: 큰 글자 줄바꿈 확인 (#261)
					}
					// 창 장면 (언어별 글자 확인, 12/7): title · modesel · upg · unlockN · codexN · tree · menu. 숫자 = 탭, 뒤에 pN = 쪽 (예: unlock2p1)
					{
						auto Num = [](const TCHAR* Key, int32& Out) { const int32 KL = FCString::Strlen(Key); int32 I = QaScene.Len() - KL; while (I >= 0 && QaScene.Mid(I, KL) != Key) --I; if (I < 0) return false; Out = FCString::Atoi(*QaScene.Mid(I + FCString::Strlen(Key))); return true; };
						int32 T = 0, Pg = 0;
						const bool bPg = Num(TEXT("p"), Pg);
						if (QaScene.Contains(TEXT("title")) || QaScene.Contains(TEXT("modesel")) || QaScene.Contains(TEXT("upg")) || QaScene.Contains(TEXT("unlock"))) { Game.Enemies.clear(); Game.Phase = EPDPhase::Title; }
						if (QaScene.Contains(TEXT("modesel"))) bModeSel = true;
						if (QaScene.Contains(TEXT("upg"))) bUpg = true;
						if (Num(TEXT("unlock"), T)) { CdxOpen(FMath::Clamp(T, 0, 2), true); if (bPg) UnlockPage = FMath::Max(0, Pg); }
						if (Num(TEXT("codex"), T)) { CdxOpen(FMath::Clamp(T, 0, 3)); if (bPg) UnlockPage = FMath::Max(0, Pg); }
						if (QaScene.Contains(TEXT("tree"))) bTree = true;
						if (QaScene.Contains(TEXT("menu"))) { bMenu = true; MenuSel = 0; }
					}
					if (QaScene.Contains(TEXT("tip"))) // 타워 툴팁 (#261): tipj = 첫 조커, 아니면 족보가 붙은 첫 일반 타워에 마우스
					{
						const bool bJ = QaScene.Contains(TEXT("tipj"));
						Settings.bHints = false; HintNow = -1; // 처음 보는 도움말 카드가 툴팁을 가리지 않게
						int32 Best = -1;
						for (const auto& KV : Game.Towers)
						{
							const bool bIsJ = KV.second.IsJoker();
							if (bIsJ != bJ) continue;
							bool bSyn = bJ;
							for (const FPDSynergy& Sy : Game.Synergies) for (int32 Ck : Sy.Cells) bSyn = bSyn || Ck == KV.first;
							if (bSyn || Best < 0) Best = KV.first;
							if (bSyn) break;
						}
						if (Best < 0 && bJ && !Game.Towers.empty()) // 판에 조커가 없으면(판이 무작위, zh 촬영) 첫 타워를 조커로 바꿔 보여 준다
						{
							FPDTower& T = Game.Towers.begin()->second;
							T.Joker = 0; T.JLevel = 5;
							Game.Synergies = ApplyEffects(Game.Towers, Game.CharmMask(), &Game.Mods);
							Best = Game.Towers.begin()->first;
						}
						if (Best >= 0) { Mouse = FVector2f(FX + (Best % Cols) * CS + CS / 2.f, FY + (Best / Cols) * CS + CS / 2.f); PointerMoved(); }
					}
					if (QaScene.Contains(TEXT("craft"))) // 조커 만들기 안내 줄 (D-540): 목록 모드. craftpick = 만들 수 있는 첫 조커를 고르고 추천 재료 칸에 마우스 (툴팁 "클릭: 재료로 고르기")
					{
						ToggleCraft();
						if (QaScene.Contains(TEXT("craftpick")))
							for (int32 E = 0; E < (int32)JokerList.size(); ++E)
								if (JokerList[E].bMake && JokerList[E].Upper < 0 && JokerList[E].Same < 0 && !JokerList[E].Best.empty() && !JokerList[E].Best[0].empty())
								{
									CraftSelect(E);
									const int32 K = JokerList[E].Best[0][0];
									Mouse = FVector2f(FX + (K % Cols) * CS + CS / 2.f, FY + (K / Cols) * CS + CS / 2.f);
									break;
								}
					}
				}
				if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"))) V->Set(0.f, ECVF_SetByCode);
				if (IConsoleVariable* V = IConsoleManager::Get().FindConsoleVariable(TEXT("r.VSync"))) V->Set(0, ECVF_SetByCode);
				StressT = 0.f;
			}
			else if (StressT >= 0.f)
			{
				StressT += InDeltaTime;
				static const bool bStore = FParse::Param(FCommandLine::Get(), TEXT("pdstore")); // 스팀 상품 이미지 촬영: 2배속, 3초마다 한 장씩 (Saved/Screenshots/PDStore_NN)
				Game.Speed = (ForceHint >= 0 || bQaHold) ? 1 : bStore ? 2 : 10; // 도움말 촬영(-pdhint) · QA 장면(-pdqa)은 웨이브를 돌리지 않는다
				static const bool bSlowTest = FParse::Param(FCommandLine::Get(), TEXT("pdslow")); // 시험용: 모든 적 둔화
				if (bSlowTest) for (FPDEnemy& E : Game.Enemies) { E.SlowT = FMath::Max(E.SlowT, 0.5f); E.SlowAmt = FMath::Max(E.SlowAmt, 0.3f); }
				if (Game.Phase == EPDPhase::Build && ForceHint < 0 && !bQaHold) Game.StartWave();
				if (Game.Phase == EPDPhase::Reward && !bQaHold) Game.TakeReward(-1);
				static int32 QaShot = 0;
				if (bQaHold && QaShot < 2 && StressT >= (QaShot == 0 ? 1.f : 4.f)) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PDQA_%s_%d"), *QaScene.Replace(TEXT("+"), TEXT("_")), QaShot), true, false); QaShot++; }
				if (bQaHold && StressT > 8.f) FPlatformMisc::RequestExit(false);
				static bool bShot = false; // 게임 안 스크린샷 (Saved/Screenshots): 부하 시험 화면 확인용
				if (!bShot && StressT > 8.f && !bStore) { bShot = true; FScreenshotRequest::RequestScreenshot(TEXT("PDStress"), true, false); }
				static int32 StoreShot = 0;
				if (bStore && StressT >= 6.f + StoreShot * 3.f && StoreShot < 13) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PDStore_%02d"), StoreShot), true, false); StoreShot++; }
				if (StressT > 45.f) FPlatformMisc::RequestExit(false);
			}
		}
	}
	// 초반 화면 촬영 (-pdearly): 30 모드 새 판을 간단한 자동 손으로 놓고 2배속으로 돌리며, 빈 판 · 웨이브 1~6 중간을 한 장씩 (Saved/Screenshots/PDEarly_NN). 도움말 · 디버그 글자 없음
	{
		static const bool bEarly = FParse::Param(FCommandLine::Get(), TEXT("pdearly"));
		static float EarlyT = -1.f;
		static int32 EarlyShot = 0, EarlyWave = -1;
		static float WaveT = 0.f;
		if (bEarly)
		{
			if (EarlyT < 0.f && Clock > 2.f)
			{
				EndSplash();
				Settings.bHints = false; HintNow = -1; GPDDebug.bShow = false;
				Game.Mode = EPDMode::W30;
				RestartRun();
				LoadT = -1.f;
				EarlyT = 0.f;
			}
			else if (EarlyT >= 0.f)
			{
				EarlyT += InDeltaTime;
				Game.Speed = 2;
				bCleanShot = true; Mouse = FVector2f(-500.f, -500.f); HoverX = HoverY = -1; // 툴팁 · 마우스 올림 없이
				if (Game.Phase == EPDPhase::Reward) Game.TakeReward(0);
				if (Game.Phase == EPDPhase::Build && EarlyT > 2.5f) // 손패를 길 옆에 붙여 놓는다: 숫자 · 무늬가 같은 타워 옆 > 아무 타워 옆 > 길 옆
				{
					for (int32 Guard = 0; Guard < 12 && !Game.Hand.empty(); ++Guard)
					{
						const FPDCard Cd = Game.Hand[0];
						int32 BestK = -1, BestS = -1;
						for (int32 Y = 0; Y < Rows; ++Y) for (int32 X = 0; X < Cols; ++X)
						{
							if (Game.Path.IsPath(X, Y) || Game.Towers.count(CellKey(X, Y))) continue;
							bool bNearPath = false; int32 Sc = 0;
							for (int32 Dy = -1; Dy <= 1; ++Dy) for (int32 Dx = -1; Dx <= 1; ++Dx)
							{
								const int32 NX = X + Dx, NY = Y + Dy;
								if ((Dx == 0 && Dy == 0) || NX < 0 || NY < 0 || NX >= Cols || NY >= Rows) continue;
								if (Game.Path.IsPath(NX, NY)) bNearPath = true;
								if (Dx != 0 && Dy != 0) continue;
								auto It = Game.Towers.find(CellKey(NX, NY));
								if (It != Game.Towers.end()) Sc += (It->second.Card.Rank == Cd.Rank || It->second.Card.Suit == Cd.Suit) ? 10 : 3;
							}
							if (!bNearPath) continue;
							Sc = Sc * 100 + ((X * 31 + Y * 17 + Game.Wave * 7) % 50);
							if (Sc > BestS) { BestS = Sc; BestK = CellKey(X, Y); }
						}
						if (BestK < 0 || !Game.Place(0, BestK % Cols, BestK / Cols)) break;
					}
					if (EarlyShot == 0) { if (EarlyT > 4.5f) { FScreenshotRequest::RequestScreenshot(TEXT("PDEarly_00"), true, false); EarlyShot = 1; } } // 첫 카드를 놓은 판 (놓는 연출이 끝난 뒤, 웨이브 시작 전)
					else if (EarlyT > 5.5f) Game.StartWave();
				}
				if (Game.Phase == EPDPhase::Wave) { if (EarlyWave != Game.Wave) { EarlyWave = Game.Wave; WaveT = 0.f; } WaveT += InDeltaTime; }
				if (Game.Phase == EPDPhase::Wave && WaveT > 5.f && EarlyShot <= Game.Wave && EarlyShot <= 6) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PDEarly_%02d"), EarlyShot), true, false); EarlyShot++; }
				static float EarlyDoneT = -1.f; // 마지막 장(06)을 요청한 프레임에 바로 끄면 그 장이 저장되지 않는다: 1.5초 기다렸다 끈다
				if (EarlyShot > 6 && EarlyDoneT < 0.f) EarlyDoneT = EarlyT;
				if ((EarlyDoneT >= 0.f && EarlyT > EarlyDoneT + 1.5f) || EarlyT > 240.f) FPlatformMisc::RequestExit(false);
			}
		}
	}
	TickShowcase(InDeltaTime); // -pdshowcase: 스팀 상점 촬영 (DOC/design/46)
	TickShort(InDeltaTime); // -pdshort=N: 홍보 쇼츠 조커 촬영 (DOC/design/67)
#endif
	const double TickT0 = FPlatformTime::Seconds();
	const float Dt = FMath::Min(InDeltaTime, 0.05f);
	Clock += Dt;
	if (PourIdx >= 0) // 칵테일 따라 주기 (D-306)
	{
		const float Pt = Clock - PourAt;
		if (Game.Phase != EPDPhase::Reward) PourIdx = -1;
		else
		{
			if (Pt >= PourShakeT && Pt - Dt < PourShakeT) UiSound(EPDSound::Shake);
			if (Pt >= PourFlowT && !bPourSnd) { bPourSnd = true; UiSound(EPDSound::Pour); }
			if (Pt >= PourEndT) { const int32 J = PourIdx; PourIdx = -1; FinishPour(J); }
		}
	}
	if (Game.Phase != EPDPhase::Reward) SuitPickIdx = -1;
	TickSplash(Dt);
	TitleT = Game.Phase == EPDPhase::Title && LoadT <= 0.f && (!bSplash || SplashT >= SplashHold) ? TitleT + Dt : 0.f; // 로고가 사라지기 시작하면 시작 화면 연출 (D-385)
	if (bPaused && Game.Phase != EPDPhase::Build && Game.Phase != EPDPhase::Wave) bPaused = false; // 게임 오버·보상·제목이면 풀린다
	if (bRecipe && Game.Phase != EPDPhase::Build && Game.Phase != EPDPhase::Wave) bRecipe = false; // 조커 레시피 창 (D-535)도
	{
		const float AutoT0 = Game.AutoStartT;
		if (Game.Phase != EPDPhase::Build && Game.Phase != EPDPhase::Wave) { Cines.Reset(); CineTails.Reset(); } // 끝 · 보상 화면으로 넘어가면 연출은 버린다 (클릭을 먹지 않게)
		UpdateCineTails(Dt); // 꽃가루 · 폭죽 꼬리는 게임이 도는 동안에도
		if (CineActive()) UpdateCine(Dt); // 완성 연출 동안은 게임이 멈춘다 (D-314)
		else if (!bTree && !bUpg && !bMenu && !bPaused && !bRecipe) { SnapShots(); Game.Tick(Dt); } // 트리·강화·메뉴 · 조커 레시피 창(D-535)을 여는 동안은 멈춘다 (SnapShots: 조커 발사체 착탄 이펙트용, D-488)
		if (HintNow >= 0 && AutoT0 >= 0.f && Game.AutoStartT >= 0.f && Game.Phase == EPDPhase::Build) Game.AutoStartT = AutoT0; // 도움말이 떠 있는 동안 자동 시작 시계는 멈춤 (D-217)
	}
	TreeBuyT = FMath::Max(0.f, TreeBuyT - Dt);
	HandleEvents();
	if (!bRuleLogOpen && Clock > 1.f) RuleLog(TEXT("game start")); // 실행하면 바로 머리말을 써 둔다 (D-372): 로그 자리 · 빌드 시각을 사건 전에도 확인
	FlushRuleLog(); // 룰 로그 (D-358)
	for (const FPDSynergy& S : Game.Synergies) GoalStats.HandsEver |= 1u << (int32)S.Kind; // 도전 과제: 판에 있는 족보 모두 (사건이 큰 족보 하나만 알려서)
	// 이펙트 상한 (D-138): 10배속에선 사건이 열 배라 쌓이기만 한다. 넘치면 오래된 것(곧 사라질 것)부터 버린다
	{
		auto Cap = [](auto& A, int32 Max) { if (A.Num() > Max) A.RemoveAt(0, A.Num() - Max, EAllowShrinking::No); };
		Cap(Rings, 70);
		Cap(Flares, 60);
		Cap(Shards, 120);
		Cap(Beams, 80);
		Cap(Particles, 700);
		Cap(Floats, 60);
	}
	UpdateFx(Dt);
	if (!Settings.bShake) { Shake = 0.f; FlashT = 0.f; } // 설정: 화면 흔들림·번쩍임 끔
	if (Game.Discovered != SavedDiscovered || Game.UpperFound != SavedUpper || FMath::Max(Game.BestWave, Game.Wave) > SavedBest || Game.BossKilled != SavedBossKilled || Game.BossSeen != SavedBossSeen
		|| GoalStats.HandsEver != SavedHands || GoalStats.MaxFuseLevel != SavedFuse || Game.bMutKill != bSavedMut) // 족보 · 합성 Lv4 · 변이 보스 도전 과제도 그 자리에서 (#221)
	{ SavedBossKilled = Game.BossKilled; SavedBossSeen = Game.BossSeen; SavedHands = GoalStats.HandsEver; SavedFuse = GoalStats.MaxFuseLevel; bSavedMut = Game.bMutKill; SaveProgress(); } // 도감·최고 기록이 바뀌면 바로 저장
	if (Sel >= (int32)Game.Hand.size()) Sel = -1;
	UpdatePreview();
	JGroups = Game.JokerGroups();
	if (SellCell >= 0 && (!Game.Towers.count(SellCell) || Sel >= 0 || HandFilter >= 0 || bSwapMode || (Game.Phase != EPDPhase::Build && Game.Phase != EPDPhase::Wave))) SellCell = -1; // 판매 버튼 끄기
	// 고르는 사이 족보가 바뀌었거나(교체·다른 합성) 보상 화면이 뜨면 고르기 취소
	if (!PickCells.empty() && (Game.Phase == EPDPhase::Reward || FindPickIndex() < 0)) PickCells.clear();
	UpdateHints(Dt);
	if (!InCraft()) { CraftPicks.clear(); CraftJoker = -1; MergeOff(); }
	else
	{
		RefreshJokerList();
		// 판이 바뀌어 사라진 재료는 빼고, 그 조커를 더는 못 만들면 목록으로 (D-211)
		if (CraftJoker >= 0)
		{
			const std::vector<FPDJokerNode> Ns = Game.JokerNodes();
			CraftPicks.erase(std::remove_if(CraftPicks.begin(), CraftPicks.end(), [&Ns](const std::vector<int>& Pk) {
				return std::none_of(Ns.begin(), Ns.end(), [&Pk](const FPDJokerNode& N) { std::vector<int> A = N.Cells, B = Pk; std::sort(A.begin(), A.end()); std::sort(B.begin(), B.end()); return A == B; }); }), CraftPicks.end());
			if (std::none_of(JokerList.begin(), JokerList.end(), [this](const FJokerEntry& E) { return E.Upper < 0 && E.J == CraftJoker && E.bMake; })) { CraftJoker = -1; CraftPicks.clear(); }
		}
		MergeTick(); // 조커 합치기 고르기 (D-514 · D-515): 사라진 재료는 빼고, 더는 못 합치면 목록으로
	}
	// 판 흔들림 + 스프라이트 아틀라스 (D-140): 처음 한 번 굽고, 렌더가 끝난 몇 프레임 뒤부터 쓴다
	{
		const float SK = Shake * 14.f;
		ShakeOff = FVector2f(FMath::FRandRange(-SK, SK), FMath::FRandRange(-SK, SK));
		// 패키지에선 시작 직후 렌더러·글꼴이 덜 준비돼 빈 그림이 구워질 수 있다: 1초에 굽고 4초에 한 번 더 (D-143)
		if (!Atlas.IsValid() && Clock > 1.f) BakeAtlas();
		else if (Atlas.IsValid() && !Atlas->bRebaked && Clock > 4.f) { Atlas->bRebaked = true; BakeAtlas(); }
		else if (Atlas.IsValid() && !Atlas->bAsset && Atlas->Ready() && FMath::Abs(ViewScale - Atlas->BakedScale) > 0.04f) BakeAtlas(); // 화면 크기가 바뀜
		else if (!bBakeAtlasDone && Clock > 5.f && FParse::Param(FCommandLine::Get(), TEXT("pdbakeatlas"))) // 배치 굽기 (D-367, tools\bake_atlas.bat): 4초 다시 굽기 뒤 F8 과 같이 굽고 저장하고 끈다
		{
			bBakeAtlasDone = true;
			const bool bOk = SaveAtlasAsset();
			UE_LOG(LogTemp, Display, TEXT("PDATLAS bake done %s"), bOk ? TEXT("ok") : TEXT("FAILED"));
			FPlatformMisc::RequestExit(false);
		}
		else if (Atlas.IsValid())
		{
			++Atlas->Frames;
			++Atlas->BgFrames;
			const uint64 BgS = BoardBgSig();
			if (Atlas->Ready() && Atlas->BgSig != BgS && !Game.Path.Points.empty()) BakeBoardBg(BgS); // 새 판: 판 배경 다시 굽기
		}
	}
	GPDDebug.TickMs = FMath::Lerp(GPDDebug.TickMs, (float)((FPlatformTime::Seconds() - TickT0) * 1000.0), 0.1f);
	if (GPDDebug.bShow && GPDDebug.Acc < Dt) // 디버그 표시가 켜져 있으면 1초마다 로그에도 (Saved/Logs, D-135)
	{
		UE_LOG(LogTemp, Log, TEXT("PDPERF fps=%.1f ms=%.1f low=%.1f paint=%.2f tick=%.2f lines=%d points=%d enemies=%d shots=%d towers=%d particles=%d rings=%d speed=%d parts=%d/%d/%d/%d/%d/%d static=%d game=%.1f render=%.1f rhi=%.1f gpu=%.1f wave=%d mode=%.2f floats=%d voicesfx=%d"),
			GPDDebug.Fps, GPDDebug.Ms, GPDDebug.WorstShown, GPDDebug.PaintMs, GPDDebug.TickMs, GPDDebug.Lines, GPDDebug.Points, (int32)Game.Enemies.size(), (int32)Game.Projectiles.size(), (int32)Game.Towers.size(), Particles.Num(), Rings.Num(), Game.Speed, GPDDebug.PartLines[0], GPDDebug.PartLines[1], GPDDebug.PartLines[2], GPDDebug.PartLines[3], GPDDebug.PartLines[4], GPDDebug.PartLines[5], GPDDebug.StaticPaints,
			FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(GRHIThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), Game.Wave, GPDDebug.ModeMs, Floats.Num(), WorldFx.Num());
		GPDDebug.StaticPaints = 0;
	}
	Invalidate(EInvalidateWidgetReason::Paint);
}

void SPDBoardWidget::DoFuse(int32 SynergyIdx, int32 Cell)
{
	if (!Game.CanFuse(SynergyIdx)) return;
	PendingFuseCells.Reset();
	for (int K : Game.Synergies[SynergyIdx].Cells) PendingFuseCells.Add(CellCenter(K));
	if (!Game.Fuse(SynergyIdx, Cell)) PendingFuseCells.Reset();
}

namespace
{
bool SameCells(std::vector<int> A, std::vector<int> B)
{
	std::sort(A.begin(), A.end());
	std::sort(B.begin(), B.end());
	return A == B;
}
}

int32 SPDBoardWidget::FindPickIndex() const
{
	if (PickCells.empty()) return -1;
	if (bPickJoker) // 조커 만들기 (D-195): 고른 재료가 아직 레시피와 맞고 칸도 같아야
	{
		const std::vector<int> Idx = CraftNodeIdx();
		if (Idx.size() != CraftPicks.size() || Game.JokerCraftResult(Idx) == EPDJoker::Count) return -1;
		std::vector<int> U;
		for (const std::vector<int>& Pk : CraftPicks) U.insert(U.end(), Pk.begin(), Pk.end());
		std::sort(U.begin(), U.end());
		U.erase(std::unique(U.begin(), U.end()), U.end());
		return SameCells(U, PickCells) ? 0 : -1;
	}
	for (int32 I = 0; I < (int32)Game.Synergies.size(); ++I)
		if (Game.CanFuse(I) && SameCells(Game.Synergies[I].Cells, PickCells)) return I;
	return -1;
}

void SPDBoardWidget::StartPick(const std::vector<int>& Cells, bool bJoker)
{
	PickCells = Cells;
	bPickJoker = bJoker;
	Sel = -1;
	UiSound(EPDSound::Move);
}

void SPDBoardWidget::FinishPick(int32 Cell)
{
	const int32 Idx = FindPickIndex();
	const bool bJoker = bPickJoker;
	PickCells.clear();
	if (Idx < 0) return;
	if (!bJoker) { DoFuse(Idx, Cell); return; }
	const std::vector<int> Nodes = CraftNodeIdx();
	PendingFuseCells.Reset();
	for (const std::vector<int>& Pk : CraftPicks) for (int K : Pk) PendingFuseCells.Add(CellCenter(K));
	if (!Game.JokerCraft(Nodes, Cell)) { PendingFuseCells.Reset(); return; }
	CraftPicks.clear();
	HandFilter = -1;
}

bool SPDBoardWidget::InCraft() const { return HandFilter == JokerFilterId; }

std::vector<int> SPDBoardWidget::CraftNodeIdx() const
{
	std::vector<int> Out;
	const std::vector<FPDJokerNode> Ns = Game.JokerNodes();
	for (const std::vector<int>& Pk : CraftPicks)
		for (int32 I = 0; I < (int32)Ns.size(); ++I)
			if (SameCells(Ns[I].Cells, Pk)) { Out.push_back(I); break; }
	return Out;
}

void SPDBoardWidget::RefreshJokerList()
{
	uint64 Sig = 1469598103934665603ull;
	auto Mix = [&](uint64 V) { Sig = (Sig ^ V) * 1099511628211ull; };
	for (const auto& KV : Game.Towers)
	{
		const FPDTower& T = KV.second;
		Mix((uint64)KV.first); Mix((uint64)T.Card.Rank << 8 | (uint64)T.Card.Suit); Mix((uint64)T.Level << 16 | (uint64)(T.Joker + 1) << 8 | (uint64)(T.FuseHand + 1));
		Mix((uint64)FMath::RoundToInt(T.Mult * 100.f)); Mix((uint64)T.JLevel);
	}
	Mix(Game.Synergies.size()); Mix(Game.CharmMask()); Mix(Game.Mods.Keys);
	if (Sig == JokerListSig) return;
	JokerListSig = Sig;
	JokerList.clear();
	const std::vector<FPDJokerNode> Ns = Game.JokerNodes();
	std::vector<FJokerEntry> Near;
	for (int32 J = 0; J < (int32)EPDJoker::Count; ++J)
	{
		FJokerEntry E;
		E.J = J;
		for (int N : Game.BestJokerPicks((EPDJoker)J)) E.Best.push_back(Ns[N].Cells);
		E.bMake = !E.Best.empty();
		if (E.bMake) { JokerList.push_back(E); continue; }
		if (Game.JokerMissing((EPDJoker)J, &E.Missing) == 1) Near.push_back(E); // 하나만 모자란 조커는 흐리게 아래에
	}
	// 상위 조커 (D-237, D-514): 지금 합칠 수 있는 것 (Best = 고를 수 있는 재료 칸, 판 어디서나). 레벨 조건이 없어 (D-516) 재료 둘이 있으면 늘 만든다
	// 같은 조커 합치기 (D-515): 같은 종류가 판에 둘 이상
	std::vector<FJokerEntry> UMake, SMake;
	{
		const std::vector<FPDJokerMerge> Ms = Game.JokerMerges();
		uint32 Made = 0;
		std::map<int32, size_t> SameAt; // 조커 종류 → SMake 자리
		auto AddCell = [](FJokerEntry& E, int K) { for (const std::vector<int>& Pk : E.Best) if (Pk[0] == K) return; E.Best.push_back({K}); };
		for (const FPDJokerMerge& M : Ms)
		{
			if (M.Upper < 0)
			{
				auto It = SameAt.find(M.Joker);
				if (It == SameAt.end()) { FJokerEntry E; E.J = -1; E.Same = M.Joker; E.bMake = true; It = SameAt.emplace(M.Joker, SMake.size()).first; SMake.push_back(E); }
				for (int K : M.Cells) AddCell(SMake[It->second], K);
				continue;
			}
			if (!((Made >> M.Upper) & 1u))
			{
				Made |= 1u << M.Upper;
				FJokerEntry E;
				E.J = -1;
				E.Upper = M.Upper;
				E.bMake = true;
				UMake.push_back(E);
			}
			for (FJokerEntry& E : UMake) if (E.Upper == M.Upper) for (int K : M.Cells) AddCell(E, K);
		}
	}
	std::vector<FJokerEntry> Make = JokerList;
	JokerList.clear();
	for (const auto* L : {&Make, &UMake, &SMake, &Near}) for (const FJokerEntry& E : *L) if (JokerList.size() < 11) JokerList.push_back(E);
}

int32 SPDBoardWidget::JokerListAt(FVector2f P) const
{
	if (!InRect(P, LX + 8.f, HandRowY0, LW - 16.f, HandRowH * HandRowsN)) return -1;
	const int32 Row = (int32)((P.Y - HandRowY0) / HandRowH);
	if (Row == 0) return -2;
	return Row - 1 < (int32)JokerList.size() ? Row - 1 : -1;
}

void SPDBoardWidget::CraftSelect(int32 Entry)
{
	if (Entry < 0 || Entry >= (int32)JokerList.size() || !JokerList[Entry].bMake) { UiSound(EPDSound::Denied); return; }
	if (JokerList[Entry].Upper >= 0 || JokerList[Entry].Same >= 0) { MergeStart(JokerList[Entry].Upper, JokerList[Entry].Same, -1); return; } // 상위 조커 · 같은 조커 합치기 (D-514 · D-515): 재료 둘을 판 어디서나 고른다
	MergeOff();
	CraftJoker = JokerList[Entry].J;
	RuleLog(FString::Printf(TEXT("craft select %s (J%d)"), JokerName(CraftJoker), CraftJoker));
	CraftPicks.clear(); // 재료는 직접 고른다 (D-211): 게임이 고른 재료는 "추천" 표시만
	UiSound(EPDSound::Move);
}

namespace
{
// 고른 재료 족보들이 그 조커의 레시피 안에 들어가나 (아직 덜 골랐어도)
bool PDCraftFits(const std::vector<FPDJokerNode>& Ns, const std::vector<int>& Idx, int32 J)
{
	std::vector<int> Have;
	for (size_t I = 0; I < Idx.size(); ++I)
	{
		for (size_t Q = 0; Q < I; ++Q) if (FPDGame::JokerNodesClash(Ns[Idx[I]], Ns[Idx[Q]])) return false; // 합성 타워와 그 족보는 같이 못 넣음 (D-220)
		Have.push_back((int)Ns[Idx[I]].Kind);
	}
	std::sort(Have.begin(), Have.end());
	auto Sub = [&Have](std::vector<int> R) {
		std::sort(R.begin(), R.end());
		return std::includes(R.begin(), R.end(), Have.begin(), Have.end());
	};
	std::vector<int> R;
	for (EPDHand H : JokerRecipe((EPDJoker)J)) R.push_back((int)H);
	return Sub(R);
}
}

void SPDBoardWidget::CraftClick(int32 Cell)
{
	if (InMerge()) { MergeClick(Cell); return; } // 조커 합치기 고르기 (D-514 · D-515)
	const std::vector<FPDJokerNode> Ns = Game.JokerNodes();
	RuleLog(FString::Printf(TEXT("craft click (%d,%d) joker=%d picks=%d"), Cell % Cols, Cell / Cols, CraftJoker, (int32)CraftPicks.size()));
	if (CraftJoker < 0) // 조커를 안 고르고 빛나는 재료 칸을 누름 = 그 칸을 쓰는 조커를 골라 바로 재료로 (사용자 2026-11-16: 활성화된 칸이 클릭이 안 된다)
	{
		auto InBest = [Cell](const FJokerEntry& E) { for (const std::vector<int>& Pk : E.Best) if (std::find(Pk.begin(), Pk.end(), Cell) != Pk.end()) return true; return false; };
		int32 Pick = -1;
		for (int32 R = 0; R < (int32)JokerList.size() && Pick < 0; ++R) if (JokerList[R].bMake && JokerList[R].Upper < 0 && JokerList[R].Same < 0 && InBest(JokerList[R])) Pick = R; // 추천 재료에 이 칸이 든 조커 먼저
		for (int32 R = 0; R < (int32)JokerList.size() && Pick < 0; ++R) // 그 밖: 이 칸이 든 재료 하나가 레시피에 들어가는 조커
		{
			if (!JokerList[R].bMake || JokerList[R].Upper >= 0 || JokerList[R].Same >= 0) continue;
			for (int32 I = 0; I < (int32)Ns.size() && Pick < 0; ++I)
				if (std::find(Ns[I].Cells.begin(), Ns[I].Cells.end(), Cell) != Ns[I].Cells.end() && PDCraftFits(Ns, {I}, JokerList[R].J)) Pick = R;
		}
		if (Pick >= 0) { CraftSelect(Pick); if (CraftJoker >= 0) CraftClick(Cell); return; }
		if (Game.Towers.count(Cell) && Game.Towers.at(Cell).IsJoker()) { MergeStart(-1, -1, Cell); return; } // 짝이 있는 조커 칸 = 그 조커를 첫 재료로 합치기 고르기 (D-514 · D-515)
		UiSound(EPDSound::Denied);
		return;
	}
	const std::vector<int> Idx = CraftNodeIdx();
	const bool bDone = Idx.size() == CraftPicks.size() && Game.JokerCraftResult(Idx) == (EPDJoker)CraftJoker;
	// 고른 재료 칸: 레시피가 다 찼으면 그 칸에 조커, 덜 찼으면 빼기
	for (size_t P = 0; P < CraftPicks.size(); ++P)
		if (std::find(CraftPicks[P].begin(), CraftPicks[P].end(), Cell) != CraftPicks[P].end())
		{
			if (!bDone && P < Idx.size())
			{
				// 같은 칸을 쓰는 다른 족보가 있으면 (예: 2♠ 가 플러시 · 원 페어 둘 다): 더하기 → 그 족보로 바꾸기 → 없을 때만 빼기 (사용자 2026-11-16: 원 페어로 못 고름)
				std::vector<int> Alt;
				for (int32 I = 0; I < (int32)Ns.size(); ++I)
					if (std::find(Ns[I].Cells.begin(), Ns[I].Cells.end(), Cell) != Ns[I].Cells.end() && std::find(Idx.begin(), Idx.end(), I) == Idx.end()) Alt.push_back(I);
				for (int C : Alt)
				{
					if (Idx.size() >= JokerRecipe((EPDJoker)CraftJoker).size()) break;
					std::vector<int> Try = Idx;
					Try.push_back(C);
					if (PDCraftFits(Ns, Try, CraftJoker)) { CraftPicks.push_back(Ns[C].Cells); UiSound(EPDSound::Move); return; }
				}
				for (int C : Alt)
				{
					if (Ns[C].Kind == Ns[Idx[P]].Kind) continue;
					std::vector<int> Try = Idx;
					Try[P] = C;
					if (PDCraftFits(Ns, Try, CraftJoker)) { CraftPicks[P] = Ns[C].Cells; UiSound(EPDSound::Move); return; }
				}
			}
			if (!bDone) { CraftPicks.erase(CraftPicks.begin() + P); UiSound(EPDSound::Move); return; }
			PendingFuseCells.Reset();
			for (const std::vector<int>& Q : CraftPicks) for (int K : Q) PendingFuseCells.Add(CellCenter(K));
			if (Game.JokerCraft(Idx, Cell)) { CraftPicks.clear(); CraftJoker = -1; HandFilter = -1; }
			else { PendingFuseCells.Reset(); RuleLogNodes(TEXT("craft FAILED")); UiSound(EPDSound::Denied); }
			return;
		}
	// 후보: 레시피에 들어가면 더하고, 같은 족보 자리가 차 있으면 바꾼다
	std::vector<int> Cands;
	for (int32 I = 0; I < (int32)Ns.size(); ++I)
		if (std::find(Ns[I].Cells.begin(), Ns[I].Cells.end(), Cell) != Ns[I].Cells.end() && std::find(Idx.begin(), Idx.end(), I) == Idx.end()) Cands.push_back(I);
	std::stable_sort(Cands.begin(), Cands.end(), [&Ns](int A, int B) { return HandBaseValue(Ns[A].Kind) > HandBaseValue(Ns[B].Kind); });
	for (int C : Cands)
	{
		if (Idx.size() < JokerRecipe((EPDJoker)CraftJoker).size())
		{
			std::vector<int> Try = Idx;
			Try.push_back(C);
			if (PDCraftFits(Ns, Try, CraftJoker)) { CraftPicks.push_back(Ns[C].Cells); UiSound(EPDSound::Move); return; }
		}
		for (size_t P = 0; P < Idx.size(); ++P)
		{
			if (Ns[Idx[P]].Kind != Ns[C].Kind) continue;
			std::vector<int> Try = Idx;
			Try[P] = C;
			if (PDCraftFits(Ns, Try, CraftJoker)) { CraftPicks[P] = Ns[C].Cells; UiSound(EPDSound::Move); return; }
		}
	}
	// 룰 로그 (D-358): 거절될 때 판의 재료 후보 · 고른 재료 · 만들 수 있는 조커를 통째로
	FString Ids = TEXT("craft click rejected: idx=");
	for (int I : Idx) Ids += FString::Printf(TEXT("%d "), I);
	Ids += TEXT("cands=");
	for (int I : Cands) Ids += FString::Printf(TEXT("%d "), I);
	RuleLogNodes(*Ids);
	UiSound(EPDSound::Denied);
}

void SPDBoardWidget::CraftRightClick(int32 Cell)
{
	// 고른 재료 위 = 빼기, 그 밖 = 목록으로 (상위 조커는 늘 목록으로)
	if (InMerge()) { MergeOff(); UiSound(EPDSound::Move); return; } // 합치기 고르기: 오른쪽 클릭 = 모드 끄기 (D-514)
	for (size_t P = 0; P < CraftPicks.size(); ++P)
		if (std::find(CraftPicks[P].begin(), CraftPicks[P].end(), Cell) != CraftPicks[P].end())
		{
			CraftPicks.erase(CraftPicks.begin() + P);
			UiSound(EPDSound::Move);
			return;
		}
	CraftJoker = -1;
	CraftPicks.clear();
	UiSound(EPDSound::Move);
}

// 도움말 (D-217): 조건이 맞는 첫 도움말 하나를 띄우고, 시킨 일을 하면(또는 [알겠어]) 본 것으로 남긴다
void SPDBoardWidget::FinishHint()
{
	if (HintNow < 0) return;
	HintSeen |= 1u << HintNow;
	HintNow = -1;
	SaveProgress();
}

void SPDBoardWidget::UpdateHints(float Dt)
{
	const uint32 Ev = HintEv;
	HintEv = 0;
#if !UE_BUILD_SHIPPING
	if (ForceHint >= 0) // 시험용 -pdhint (도움말 카드 촬영): 조건 없이 그 카드, all 이면 2초마다 다음 카드를 띄우고 1초 뒤 스크린샷 (Saved/Screenshots/PDHint_L언어_번호)
	{
		if (bForceHintAll)
		{
			static int32 Shot = 0; // 찍은 카드 수
			ForceHintT += Dt;
			ForceHint = FMath::Min((int32)(ForceHintT / 2.f), (int32)EHint::Count - 1);
			if (Shot < (int32)EHint::Count && ForceHintT >= Shot * 2.f + 1.f) { FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("PDHint_L%d_%02d"), GPDLang, Shot), true, false); Shot++; }
		}
		HintNow = ForceHint;
		HintAge = 0.f;
		return;
	}
#endif
	const bool bPlay = Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave || Game.Phase == EPDPhase::Reward;
	if (!Settings.bHints || !bPlay || LoadT > 0.f) { HintNow = -1; return; }
	auto Has = [Ev](FPDEvent::EKind K) { return ((Ev >> (int32)K) & 1u) != 0; };
	auto AnyFuse = [this]() { for (int32 I = 0; I < (int32)Game.Synergies.size(); ++I) if (Game.CanFuse(I)) return true; return false; };
	auto AnyUpper = [this]() { for (const FPDJokerMerge& M : Game.JokerMerges()) if (M.Upper >= 0) return true; return false; }; // 상위 조커를 만들 수 있다 (D-231)
	auto AnyChain = [this]() { for (const FPDSynergy& S : Game.Synergies) if (S.Chain >= 2) return true; return false; };
	auto BaseJokers = [this]() { uint32 M = 0; for (const auto& KV : Game.Towers) if (KV.second.IsJoker() && !IsUpperJoker(KV.second.Joker)) M |= 1u << (KV.second.Joker & 31); return FMath::CountBits(M); }; // 판 위 기본 조커 가짓수
	const bool bSold = ((Ev >> 31) & 1u) != 0; // 타워를 팔았다 (D-243)
	auto CanShop = [this]() {
		return Game.PointsLeft() > 0; }; // 트리 포인트가 남음 (D-228)
	const bool bBuild = Game.Phase == EPDPhase::Build, bWave = Game.Phase == EPDPhase::Wave;
	// 지금 뜬 도움말: 끝났나, 조건이 사라졌나(본 것으로 치지 않고 내림)
	if (HintNow >= 0)
	{
		HintAge += Dt;
		bool bDone = false, bGone = false;
		switch ((EHint)HintNow)
		{
		case EHint::Place: bDone = Has(FPDEvent::EKind::Place); break;
		case EHint::Synergy: bDone = !Game.Synergies.empty(); break;
		case EHint::FirstHand: case EHint::Chain: bDone = HintAge > 15.f; break;
		case EHint::StartWave: bDone = bWave; break;
		case EHint::Fuse: bDone = Has(FPDEvent::EKind::Fuse); bGone = !bDone && !AnyFuse(); break;
		case EHint::Joker: bDone = Has(FPDEvent::EKind::JokerFuse); bGone = !bDone && JGroups.empty(); break;
		case EHint::Feed: bDone = Has(FPDEvent::EKind::Feed); bGone = !bDone && Game.FeedTargets().empty(); break;
		case EHint::HandFull: bDone = Has(FPDEvent::EKind::Discard) || Has(FPDEvent::EKind::Place); bGone = !bDone && (int32)Game.Hand.size() < Game.HandMax(); break;
		case EHint::Swap: bDone = Game.Swaps < HintSwaps0; bGone = Game.Swaps <= 0 && !bDone; break;
		case EHint::Boss: bDone = bWave; break;
		case EHint::Shop: bDone = bTree; bGone = !bDone && !CanShop(); break;
		case EHint::Reward: bDone = Game.Phase != EPDPhase::Reward; break;
		case EHint::Upper: bDone = Has(FPDEvent::EKind::JokerMerge); bGone = !bDone && !AnyUpper(); break;
		case EHint::Sell: bDone = bSold || SellCell >= 0; bGone = !bDone && Game.Towers.empty(); break; // 판매 버튼을 열었거나 팔았다
		case EHint::UpperHow: bDone = Has(FPDEvent::EKind::JokerMerge) || HintAge > 15.f; break;
		case EHint::Menu: bDone = bMenu || HintAge > 12.f; break; // D-355
		case EHint::CellMenu: bDone = MenuCell >= 0; bGone = !bDone && Game.Towers.empty(); break;
		case EHint::Codex: bDone = bCodex || HintAge > 15.f; break;
		default: bGone = true; break;
		}
		if (bDone) FinishHint();
		else if (bGone) HintNow = -1;
		return;
	}
	if (bMenu || bSettings || bTree || bUpg || bCodex) return;
	for (int32 H = 0; H < (int32)EHint::Count; ++H)
	{
		if ((HintSeen >> H) & 1u) continue;
		bool bOn = false;
		switch ((EHint)H)
		{
		case EHint::Place: bOn = bBuild && Game.Towers.empty() && !Game.Hand.empty(); break;
		case EHint::Synergy: bOn = bBuild && !Game.Towers.empty() && Game.Synergies.empty() && ((HintSeen >> (int32)EHint::Place) & 1u); break;
		case EHint::FirstHand: bOn = !Game.Synergies.empty() && Game.Phase != EPDPhase::Reward; break;
		case EHint::StartWave: bOn = bBuild && !Game.Towers.empty() && Game.Wave == 0; break;
		case EHint::Fuse: bOn = (bBuild || bWave) && AnyFuse(); break;
		case EHint::Chain: bOn = (bBuild || bWave) && AnyChain(); break;
		case EHint::Joker: bOn = (bBuild || bWave) && !JGroups.empty(); break;
		case EHint::Feed: bOn = (bBuild || bWave) && !Game.FeedTargets().empty(); break;
		case EHint::HandFull: bOn = (bBuild || bWave) && !Game.Hand.empty() && (int32)Game.Hand.size() >= Game.HandMax(); break;
		case EHint::Swap: bOn = (bBuild || bWave) && Game.Swaps > 0 && BaseJokers() > 0; break; // 첫 조커를 만든 뒤 (D-489: 시작 자리바꿈 2번으로 조커를 구석에)
		case EHint::Boss: bOn = bBuild && Game.Wave > 0 && Game.NextBossWave() == Game.Wave + 1; break;
		case EHint::Shop: bOn = (bBuild || bWave) && Game.Wave > 0 && CanShop(); break;
		case EHint::Reward: bOn = Game.Phase == EPDPhase::Reward; break;
		case EHint::Upper: bOn = (bBuild || bWave) && AnyUpper() && (!PD::DemoBuild || ((HintSeen >> (int32)EHint::UpperHow) & 1u)); break; // 데모는 상위 조커 조건을 먼저 (D-507)
		case EHint::Sell: bOn = bBuild && Game.Wave >= 3 && Game.Towers.size() >= 4; break;
		case EHint::UpperHow: bOn = PD::DemoBuild ? (bBuild || bWave) && AnyUpper() : bBuild && BaseJokers() >= 2 && !AnyUpper(); break; // 데모 (D-507, #103): 재료 둘(희비극 + 웃는 가면 · 지휘봉)이 처음 판에 같이 있으면 한 번 (D-514)
		case EHint::Menu: bOn = bBuild && Game.Wave >= 2; break; // 톱니바퀴 = 메뉴, 설정 · 도감은 메뉴 안 (D-349, D-355)
		case EHint::CellMenu: bOn = bBuild && Game.Wave >= 1 && Game.Towers.size() >= 2 && ((HintSeen >> (int32)EHint::Place) & 1u); break; // 타워 클릭 = 할 일 버튼 (D-350)
		case EHint::Codex: bOn = bBuild && Game.Discovered != 0; break; // 첫 조커를 만들면 도감 책자 안내 (D-354)
		default: break;
		}
		if (!bOn) continue;
		HintNow = H;
		HintAge = 0.f;
		HintSwaps0 = Game.Swaps;
		return;
	}
}

bool SPDBoardWidget::HintTarget(int32 H, FBox2f& Out) const
{
	auto Cells = [&](const std::vector<int>& Cs) {
		if (Cs.empty()) return false;
		FVector2f Mn(1e9f, 1e9f), Mx(-1e9f, -1e9f);
		for (int K : Cs) { const FVector2f C0 = CellPx((float)(K % Cols), (float)(K / Cols)); Mn = FVector2f(FMath::Min(Mn.X, C0.X), FMath::Min(Mn.Y, C0.Y)); Mx = FVector2f(FMath::Max(Mx.X, C0.X + CS), FMath::Max(Mx.Y, C0.Y + CS)); }
		Out = FBox2f(Mn, Mx);
		return true; };
	auto Row = [&](int32 R) {
		Out = FBox2f(FVector2f(LX + 8.f, HandMenuTop(R)), FVector2f(LX + LW - 8.f, HandMenuTop(R) + HandMenuRowH)); return true; }; // 족보 메뉴판 줄 (D-263)
	switch ((EHint)H)
	{
	case EHint::Place: case EHint::HandFull: Out = FBox2f(FVector2f(FX + 92.f, HandY - 14.f), FVector2f(FX + Cols * CS, HandY + CardH + 2.f)); return true;
	case EHint::FirstHand: return !Game.Synergies.empty() && Cells(Game.Synergies[0].Cells);
	case EHint::Chain: for (const FPDSynergy& S : Game.Synergies) if (S.Chain >= 2) return Cells(S.Cells); return false;
	case EHint::StartWave: Out = FBox2f(FVector2f(RBtnX, StartBtnY), FVector2f(RBtnX + RBtnW, StartBtnY + StartBtnH)); return true;
	case EHint::Fuse: for (int32 I = 0; I < (int32)Game.Synergies.size(); ++I) if (Game.CanFuse(I)) return Row((int32)Game.Synergies[I].Kind); return false;
	case EHint::Joker: return Row(JokerFilterId);
	case EHint::Feed: return Row(FeedFilterId);
	case EHint::Swap: Out = FBox2f(FVector2f(SwapBtnX, SwapBtnY), FVector2f(SwapBtnX + SwapBtnW, SwapBtnY + SwapBtnH)); return true;
	case EHint::Boss: Out = FBox2f(FVector2f(WaveBoxX, WaveBoxY), FVector2f(WaveBoxX + WaveBoxW, WaveBoxY + WaveBoxH)); return true; // WAVE 숫자 상자 (Alice 시안 D-403)
	case EHint::Shop: Out = FBox2f(FVector2f(TreeBtnX, TreeBtnY), FVector2f(TreeBtnX + RBtnW, TreeBtnY + TreeBtnH)); return true;
	case EHint::Sell: for (const auto& KV : Game.Towers) if (!KV.second.IsJoker()) return Cells({KV.first}); return false;
	case EHint::UpperHow: // 데모 (D-507): 왕관 점이 있는 조커 칸을 가리킨다 (D-514)
		if (PD::DemoBuild) for (const FPDJokerMerge& M : Game.JokerMerges()) if (M.Upper >= 0) return Cells({M.Cells[0]});
		return Row(JokerFilterId);
	case EHint::Menu: case EHint::Codex: Out = FBox2f(FVector2f(SetOpenX, HudBtnY), FVector2f(SetOpenX + HudBtnS, HudBtnY + HudBtnS)); return true; // 톱니바퀴 (D-355)
	case EHint::CellMenu: if (!Game.Towers.empty()) return Cells({Game.Towers.begin()->first}); return false;
	case EHint::Upper: for (const FPDJokerMerge& M : Game.JokerMerges()) if (M.Upper >= 0) return Cells({M.Cells[0]}); return Row(JokerFilterId); // 왕관 점 조커 칸, 없으면 '조커' 줄 (D-514)
	default: return false;
	}
}

bool SPDBoardWidget::InFeed() const { return HandFilter == FeedFilterId; }

void SPDBoardWidget::ToggleFeed()
{
	if (InFeed()) { HandFilter = -1; UiSound(EPDSound::Move); return; }
	HandFilter = FeedFilterId;
	CraftJoker = -1;
	CraftPicks.clear();
	Sel = -1;
	bSwapMode = false;
	UiSound(EPDSound::Move);
}

void SPDBoardWidget::DoFeed(int32 Syn)
{
	if (Syn < 0 || Syn >= (int32)Game.Synergies.size()) { UiSound(EPDSound::Denied); return; }
	PendingFuseCells.Reset();
	for (int K : Game.Synergies[Syn].Cells) PendingFuseCells.Add(CellCenter(K));
	if (!Game.Feed(Syn)) { PendingFuseCells.Reset(); UiSound(EPDSound::Denied); }
}

SPDBoardWidget::FFeedPreview SPDBoardWidget::PreviewFeed(int32 Syn) const
{
	FFeedPreview P;
	if (Syn < 0 || Syn >= (int32)Game.Synergies.size()) return P;
	FPDGame Copy = Game;
	Copy.bMuted = true;
	Copy.Events.clear();
	P.Gone = (int32)Game.Synergies[Syn].Cells.size();
	P.BoardB = PowerSum;
	if (!Copy.Feed(Syn)) return P;
	P.bOk = true;
	P.BoardA = Copy.Power();
	for (const FPDEvent& E : Copy.Events)
	{
		if (E.Kind != FPDEvent::EKind::Feed) continue;
		P.Jokers++;
		P.Xp = E.R;
		if (E.B > 0) P.Ups.Add(CellKey((int32)E.X, (int32)E.Y));
	}
	return P;
}

void SPDBoardWidget::FeedClick(int32 Cell, bool bRight)
{
	if (bRight) { HandFilter = -1; UiSound(EPDSound::Move); return; } // 오른쪽 클릭: 끄기
	for (const FPDFeed& Fd : Game.FeedTargets())
	{
		const std::vector<int>& Cs = Game.Synergies[Fd.Syn].Cells;
		if (std::find(Cs.begin(), Cs.end(), Cell) == Cs.end()) continue;
		DoFeed(Fd.Syn);
		return;
	}
	UiSound(EPDSound::Denied);
}

void SPDBoardWidget::ToggleCraft()
{
	if (InCraft()) { HandFilter = -1; CraftJoker = -1; MergeOff(); UiSound(EPDSound::Move); return; }
	HandFilter = JokerFilterId;
	CraftJoker = -1;
	MergeOff();
	RefreshJokerList();
	RuleLogNodes(TEXT("craft mode on")); // 룰 로그 (D-358)
	JokerListSig = 0;
	Sel = -1;
	bSwapMode = false;
	UiSound(EPDSound::Move);
}

int32 SPDBoardWidget::TreeHoverAt(FVector2f P) const
{
	int32 Best = -1;
	float BestD = 15.f * FMath::Max(1.f, TreeZoom); // 화면에서 잰다 (D-376): 확대하면 노드가 커진 만큼 잡히는 자리도
	for (int32 Id = 0; Id < TreeNodeCount(); ++Id)
	{
		const float D = FVector2f::Distance(P, TreeToScreen(TreeNodePos(Id)));
		if (D < BestD) { BestD = D; Best = Id; }
	}
	return Best;
}

int32 SPDBoardWidget::HoveredSynergy() const
{
	if (HoverX < 0) return -1;
	const int Key = CellKey(HoverX, HoverY);
	for (int32 I = 0; I < (int32)Game.Synergies.size(); ++I)
		if (FilterPass(Game.Synergies[I].Kind))
			for (int K : Game.Synergies[I].Cells) if (K == Key) return I;
	return -1;
}

bool SPDBoardWidget::SynRevealed(int32 I) const
{
	if (I < 0 || I >= (int32)Game.Synergies.size()) return false;
	if (!PickCells.empty() && !bPickJoker && FindPickIndex() == I) return true; // 합성 칸 고르는 중인 족보
	if (Sel >= 0) return false; // 손패 카드를 고른 동안은 합성 버튼·표시를 띄우지 않는다 (놓기에 집중, D-132)
	if (!FilterPass(Game.Synergies[I].Kind)) return false; // 족보 필터 중엔 그 족보만 (D-148)
	if (HandFilter >= 0) return true; // 필터로 고른 족보는 마우스를 올린 것처럼 모두 펼친다 (합성 표시·버튼)
	const int32 Key = HoverX >= 0 ? CellKey(HoverX, HoverY) : -1;
	const std::vector<int>& Cells = Game.Synergies[I].Cells;
	if (Key >= 0 && std::find(Cells.begin(), Cells.end(), Key) != Cells.end()) return true;
	return Game.CanFuse(I) && InBox(Mouse, FuseButtonCenter(Game.Synergies, I), FuseBtnW(Game.Synergies[I]), FuseH);
}

bool SPDBoardWidget::JokerRevealed(const FPDJokerGroup& Gr) const
{
	if (!PickCells.empty() && bPickJoker && SameCells(Gr.Cells, PickCells)) return true;
	if (HandFilter == JokerFilterId && Sel < 0 && PickCells.empty()) return true; // 조커 필터 (D-152): 모두 펼친다
	const int32 Key = HoverX >= 0 ? CellKey(HoverX, HoverY) : -1;
	if (Key >= 0 && std::find(Gr.Cells.begin(), Gr.Cells.end(), Key) != Gr.Cells.end()) return true;
	return InBox(Mouse, JokerButtonCenter(Gr), JokerBtnW, JokerBtnH);
}

FVector2f SPDBoardWidget::ToDesign(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) const
{
	const auto Local = MyGeometry.AbsoluteToLocal(MouseEvent.GetScreenSpacePosition());
	return FVector2f(((float)Local.X - ViewOffset.X) / ViewScale, ((float)Local.Y - ViewOffset.Y) / ViewScale);
}

FReply SPDBoardWidget::OnMouseMove(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	// 패드로 조작하는 중엔 진짜로 움직인 마우스만 받는다 (Slate 는 창 · 위젯이 바뀔 때 제자리 마우스 이동을 합성해 보낸다, D-533)
	const FVector2D Sp = (FVector2D)MouseEvent.GetScreenSpacePosition();
	const bool bMoved = !Sp.Equals(LastMouseScreen, 0.5);
	LastMouseScreen = Sp;
	if (InputSrc != EPDInput::Mouse && !bMoved) return FReply::Handled();
	InputSrc = EPDInput::Mouse;
	Mouse = ToDesign(MyGeometry, MouseEvent);
	if (bTreeDrag) // 트리 끌기 (D-376)
	{
		if (!bTree || !MouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton)) bTreeDrag = false;
		else { TreePan = TreePanFrom + (Mouse - TreeDragFrom); ClampTreePan(); return FReply::Handled(); }
	}
	PointerMoved();
	return FReply::Handled();
}

void SPDBoardWidget::PointerMoved()
{
	if (bSettings)
	{
		for (int32 Row = 0; Row < (int32)ESetRow::Count; ++Row)
			if (InRect(Mouse, SetX, SetRowY(Row), SetW, SetRowH)) SetSel = Row;
	}
	else if (bMenu)
	{
		const int32 Item = MenuHoverAt(Mouse);
		if (Item >= 0) MenuSel = Item;
	}
	else if (Game.Phase == EPDPhase::Title && LoadT <= 0.f) // 시작 화면: 마우스가 올라간 버튼
	{
		for (int32 I = 0; I < (int32)ETitleItem::Count; ++I)
			if ((I != (int32)ETitleItem::Continue || bHasRunSave) && InRect(Mouse, TitleBtnPos(I, bHasRunSave).X, TitleBtnPos(I, bHasRunSave).Y, TitleBtnW, TitleBtnH)) TitleSel = I;
	}
	const int32 Cell = CellAt(Mouse);
	HoverX = Cell >= 0 ? Cell % Cols : -1;
	HoverY = Cell >= 0 ? Cell / Cols : -1;
}

void SPDBoardWidget::Click(FVector2f P, bool bRight)
{
	if (LoadT > 0.f) return; // 로딩 중엔 입력 없음 (D-153)
	if (bSplash) { EndSplash(); return; } // 회사 로고: 누르면 넘김 (D-385)
	if (DemoCard >= 0) { DemoCardClick(P, bRight); return; } // 데모: 정식판 안내 창 · 종료 화면 (D-507)
	if (CineActive() && !bMenu && !bSettings && (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave)) { SkipCine(); return; } // 완성 연출: 클릭하면 바로 건너뜀 (D-314 ④)
	if (bRanking) // 랭킹 (D-168): 탭 · 닫기, 창 밖·오른쪽 클릭 = 닫기
	{
		for (int32 I = 0; I < (int32)EPDMode::Count; ++I)
			if (InRect(P, RankTabX(I), RankTabY, RankTabW, RankTabH)) { RankTab = I; UiSound(EPDSound::Move); return; }
		if (bRight || !InRect(P, TutX, TutY, TutW, TutH) || InRect(P, TutNextX, TutBtnY, TutBtnW, TutBtnH)) bRanking = false;
		return;
	}
	if (bSettings) { if (bRight) bSettings = false; else SettingsClick(P); return; }
	if (bRecipe) { RecipeClick(P, bRight); return; } // 조커 레시피 창 (D-535)
	if (SellCell >= 0 && !bMenu && !bTree && !bUpg && !bCodex) // 판매 버튼 (D-221): 누르면 팔고, 다른 곳을 누르면 버튼만 끄고 그 클릭은 그대로
	{
		if (!bRight && SellBtnRect.IsInside(P)) { if (Game.SellTower(SellCell)) SellCell = -1; else UiSound(EPDSound::Denied); return; }
		SellCell = -1;
	}
	if (HintNow >= 0 && !bRight && !bMenu && !bTree && !bUpg && !bCodex) // 도움말 카드 (D-217): [알겠어] = 닫기, [도움말 끄기] = 설정 끄기, 카드 안 다른 곳은 먹는다
	{
		if (HintOkRect.IsInside(P)) { FinishHint(); UiSound(EPDSound::Move); return; }
		if (HintOffRect.IsInside(P)) { Settings.bHints = false; HintNow = -1; SaveSettings(); UiSound(EPDSound::Move); return; }
		if (HintCardRect.IsInside(P)) return;
	}
	if (bMenu)
	{
		const int32 Item = MenuHoverAt(P);
		if (Item >= 0) MenuSelect(Item);
		else if (!InRect(P, MenuX - 30.f, MenuItemY0 - 80.f, MenuW + 60.f, (int32)EMenuItem::Count * (MenuItemH + MenuGap) + 110.f)) bMenu = false; // 창 바깥 클릭 = 닫기
		return;
	}
	if (Game.Phase == EPDPhase::Title && bUnlock) // 잠금 해제 (D-239): 탭, 카드 클릭 = 사기, 닫기
	{
		CdxClick(P, bRight); // 잠금 해제도 책자 (D-356): 줄 = 고르기, 왼쪽 [열기] = 칩으로 열기
		return;
	}
	if (Game.Phase == EPDPhase::Title && bUpg) // 영구 강화 (D-230): 시작 화면에서 칩으로 산다
	{
		if (bRight || InRect(P, CdxCloseX, CdxCloseY, CdxCloseW, CdxCloseH)) { bUpg = false; return; }
		for (int32 U = 0; U < (int32)EPDUpgrade::Count; ++U)
			for (int32 K = 0; K < 4; ++K)
			{
				const FVector2f B = UpgButtonPos(U, K);
				if (InRect(P, B.X, B.Y, UpgBtnW, UpgBtnH) && !MetaBuy(U, UpgSteps[K])) UiSound(EPDSound::Denied);
			}
		return;
	}
	if (Game.Phase == EPDPhase::Title && bModeSel) // 모드 고르기 (D-229): 카드 클릭 = 시작, 창 밖·오른쪽 클릭 = 닫기
	{
		if (bRight) { bModeSel = false; return; }
		for (int32 M = 0; M < (int32)EPDMode::Count; ++M)
		{
			const FVector2f Cp = ModeCardPos(M);
			if (InRect(P, Cp.X, Cp.Y, ModeCardW, ModeCardH)) { ModeSel = M; StartMode(M); return; }
		}
		if (!InRect(P, TutX, TutY, TutW, TutH)) bModeSel = false;
		return;
	}
	if (Game.Phase == EPDPhase::Clear && PD::DemoBuild) { OpenDemoCard(1); return; } // 데모: 결과 화면 다음 종료 화면 (D-507)
	if (Game.Phase == EPDPhase::Clear) { Game.NewGame(false); TitleSel = (int32)ETitleItem::Start; UiSound(EPDSound::Move); return; } // 클리어 화면 → 시작 화면
	if (Game.Phase == EPDPhase::Title) // 시작 화면 (D-153): 버튼 클릭
	{
		if (PD::DemoBuild && !bRight && InRect(P, DemoWishPos().X, DemoWishPos().Y, DemoWishW, DemoWishH)) { PDSteam::OpenFullGameStore(); UiSound(EPDSound::Win); return; } // 데모: 정식판 위시리스트 (D-507)
		for (int32 I = 0; I < (int32)ETitleItem::Count && !bRight; ++I)
			if (InRect(P, TitleBtnPos(I, bHasRunSave).X, TitleBtnPos(I, bHasRunSave).Y, TitleBtnW, TitleBtnH)) { TitleSelect(I); break; }
		return;
	}
	if (Game.Phase == EPDPhase::Over) // 게임 오버 (D-293): [메인 메뉴로] 버튼, 그 밖은 다시 한 판
	{
		if (PD::DemoBuild) { OpenDemoCard(1); return; } // 데모: [계속] → 종료 화면 (다시 하기 · 나가기는 거기서, D-507)
		if (InRect(P, OverMenuX, OverBtnY, OverBtnW, OverBtnH)) { Game.NewGame(false); TitleSel = bHasRunSave ? (int32)ETitleItem::Continue : (int32)ETitleItem::Start; UiSound(EPDSound::Move); return; }
		RestartRun(); return;
	}
	if (Game.Phase == EPDPhase::Reward)
	{
		if (SuitPickIdx >= 0) // 덱 칵테일 문양 고르기 (D-519): 네 버튼, 오른쪽 클릭 = 다시 고르기
		{
			for (int32 S = 0; S < 4; ++S) { const FVector2f Q = SuitPickPos(S); if (InRect(P, Q.X, Q.Y, SuitPickW, SuitPickH)) { PickDeckSuit(S); return; } }
			if (bRight) { SuitPickIdx = -1; UiSound(EPDSound::Move); }
			return;
		}
		for (int32 I = 0; I < (int32)Game.Rewards.size(); ++I)
		{
			const FVector2f R = RewardPos(I);
			if (InRect(P, R.X, R.Y, RewardW, RewardH)) { StartPour(I); return; }
		}
		return;
	}
	if (bCodex) // 도감 (D-265): 잠금 해제와 같은 걸린 메뉴판. 옆 판 = 탭, ‹ › = 쪽, 닫기 버튼 · 오른쪽 클릭 = 닫기
	{
		CdxClick(P, bRight); // 도감 책자 (D-354): 옆면 탭 · ‹ › · 줄 고르기 · 닫기
		return;
	}
	if (bUpg)
	{
		if (bRight || InRect(P, CdxCloseX, CdxCloseY, CdxCloseW, CdxCloseH)) { bUpg = false; return; } // 닫기 버튼 (트리·도감과 같은 자리)
		for (int32 U = 0; U < (int32)EPDUpgrade::Count; ++U)
			for (int32 K = 0; K < 4; ++K)
			{
				const FVector2f B = UpgButtonPos(U, K);
				if (InRect(P, B.X, B.Y, UpgBtnW, UpgBtnH)) UiSound(EPDSound::Denied); // 판 안에서는 못 산다 (D-228)
			}
		return;
	}
	if (bTree)
	{
		if (bRight || InRect(P, CdxCloseX, CdxCloseY, CdxCloseW, CdxCloseH)) { bTree = false; bTreeDrag = false; return; }
		const int32 Id = TreeHoverAt(P);
		if (Id >= 0 && !Game.BuyNode(Id)) UiSound(EPDSound::Denied);
		if (Id < 0) { bTreeDrag = true; TreeDragFrom = P; TreePanFrom = TreePan; } // 빈 곳을 누르고 끌면 옮기기 (D-376)
		return;
	}
	if (!bRight && (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave) && RecipeBtnHit(P)) { if (MenuCell >= 0) CloseCellMenu(); ToggleRecipe(); return; } // 메뉴판 [레시피] 단추 (D-535)
	// 칸 메뉴 상자 (D-312): 줄 클릭 = 그 일, 상자 안 다른 곳은 먹는다. 바깥 클릭 · 오른쪽 클릭 = 닫기 (다른 타워를 왼쪽 클릭하면 그 타워 메뉴)
	if (MenuCell >= 0)
	{
		if (!bRight)
		{
			if (const int32 R = CellMenuRowAt(P); R >= 0) { DoCellAct(R); return; }
			if (CellMenuHit(P)) return;
		}
		const int32 Prev = MenuCell, Cell = CellAt(P);
		CloseCellMenu();
		if (!bRight && Cell >= 0 && Cell != Prev && Game.Towers.count(Cell)) OpenCellMenu(Cell);
		else UiSound(EPDSound::Move);
		return;
	}
	// 합성 위치 고르는 중: 재료 칸 클릭 = 그 칸으로, 같은 버튼 다시 = 계속 고르기 (기본 칸 없음, D-194), 그 밖(오른쪽 클릭 포함) = 취소
	if (!PickCells.empty())
	{
		const int32 Key = CellAt(P);
		bool bSameBtn = false;
		if (bPickJoker) bSameBtn = InRect(P, CraftBtnX, CraftBtnY, CraftBtnW, CraftBtnH);
		else if (const int32 Pi = FindPickIndex(); Pi >= 0) { const FVector2f B = FuseButtonCenter(Game.Synergies, Pi); bSameBtn = InBox(P, B, FuseBtnW(Game.Synergies[Pi]), FuseH); }
		if (!bRight && bSameBtn) return;
		else if (!bRight && Key >= 0 && std::find(PickCells.begin(), PickCells.end(), Key) != PickCells.end()) FinishPick(Key);
		else PickCells.clear();
		return;
	}
	// 자리바꿈 모드 (D-149): 타워 클릭 → 바꿀 칸 클릭 (타워면 서로 바꾸고 빈 칸이면 옮김). 같은 타워 다시 = 고르기 취소, 판 밖·오른쪽 클릭 = 끄기
	if (bSwapMode)
	{
		const int32 Cell = CellAt(P);
		if (!bRight && Cell >= 0)
		{
			if (SwapFrom < 0) { if (Game.Towers.count(Cell)) { SwapFrom = Cell; UiSound(EPDSound::Move); } else UiSound(EPDSound::Denied); }
			else if (Cell == SwapFrom) SwapFrom = -1;
			else if (Game.SwapTowers(SwapFrom, Cell)) { bSwapMode = false; SwapFrom = -1; }
			else UiSound(EPDSound::Denied);
			return;
		}
		bSwapMode = false;
		SwapFrom = -1;
		return;
	}
	if (!bRight && Game.Swaps > 0 && InRect(P, SwapBtnX, SwapBtnY, SwapBtnW, SwapBtnH))
	{
		bSwapMode = true; SwapFrom = -1; Sel = -1;
		UiSound(EPDSound::Move);
		return;
	}
	// 조커 목록 (D-210): 돌아가기 줄 = 족보 목록으로, 만들 수 있는 조커 = 고르기 (다시 누르면 목록으로)
	if (!bRight && InCraft() && InRect(P, LX + 8.f, HandRowY0, LW - 16.f, HandRowH * HandRowsN))
	{
		const int32 R = JokerListAt(P);
		if (R == -2) ToggleCraft();
		else if (R >= 0 && JokerList[R].bMake && (JokerList[R].Upper >= 0 ? JokerList[R].Upper == CraftUpper : JokerList[R].Same >= 0 ? JokerList[R].Same == CraftSame : (CraftJoker >= 0 && JokerList[R].J == CraftJoker))) { CraftJoker = -1; MergeOff(); UiSound(EPDSound::Move); }
		else if (R >= 0) CraftSelect(R);
		return;
	}
	// 족보 필터 (D-148): 왼쪽 족보 목록 한 줄 클릭 = 그 족보만 보기, 다시 클릭 = 끄기
	if (!bRight && HandMenuAt(P.X, P.Y) >= 0) // 족보 메뉴판 줄 (D-263)
	{
		const int32 Hi = HandMenuAt(P.X, P.Y);
		const bool bAny = Hi == JokerFilterId ? !JGroups.empty() : std::any_of(Game.Synergies.begin(), Game.Synergies.end(), [Hi](const FPDSynergy& S) { return (int32)S.Kind == Hi; });
		if (Hi == JokerFilterId) { ToggleCraft(); return; } // 조커 줄 = 조커 만들기 (D-195)
		if (Hi == FeedFilterId) { ToggleFeed(); return; } // 먹이기 줄 (D-213, D-494): 먹이기 모드 켜기 / 끄기
		if (HandFilter == Hi) HandFilter = -1;
		else if (bAny) { HandFilter = Hi; Sel = -1; }
		else { UiSound(EPDSound::Denied); return; }
		UiSound(EPDSound::Move);
		return;
	}
	if (!bRight && FVector2f::Distance(P, TvDialPos()) <= TvDialR + 3.f) { TvDial(); return; } // 채널 TV 다이얼 (D-316)
	for (int32 K = 0; K < 2; ++K) // TV 아래 배속 버튼 ×2 · ×4 (Alice 시안 D-403): 그 배속, 이미 그 배속이면 ×1
		if (!bRight && InRect(P, SpdBtnX + K * SpdBtnGap, SpdBtnY, SpdBtnW, SpdBtnH)) { const int32 Sp = K == 0 ? 2 : 4; Game.Speed = Game.Speed == Sp ? 1 : Sp; UiSound(EPDSound::Move); return; }
	if (!bRight && InRect(P, TreeBtnX, TreeBtnY, RBtnW, TreeBtnH)) { bTree = true; Sel = -1; return; } // 판 안 영구 강화는 뺐다 (D-240)
	if (!bRight && (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave) && InRect(P, PauseBtnX, HudBtnY, HudBtnS, HudBtnS)) { bPaused = !bPaused; UiSound(EPDSound::Move); return; } // 일시정지 버튼 (D-534, P · 스페이스와 같음)
	// 오른쪽 위 '?' = 메뉴 (Alice 시안 D-403, 예전 톱니바퀴 D-349)
	if (!bRight && InRect(P, SetOpenX, HudBtnY, HudBtnS, HudBtnS)) { bMenu = true; MenuSel = 0; Sel = -1; UiSound(EPDSound::Move); return; }
	// 먹이기 모드 (D-494): 족보 칸 클릭 = 먹이기, 오른쪽 클릭 = 끄기
	if (InFeed())
	{
		const int32 Cell = CellAt(P);
		if (Cell >= 0) { FeedClick(Cell, bRight); return; }
	}
	// 조커 만들기 모드 (D-195): 판 칸 클릭 = 재료 고르기/빼기, 판에서 오른쪽 클릭 = 끄기
	if (InCraft())
	{
		const int32 Cell = CellAt(P);
		if (Cell >= 0) { if (bRight) { if (CraftJoker >= 0 || InMerge()) CraftRightClick(Cell); else ToggleCraft(); } else CraftClick(Cell); return; }
	}
	// 판 위 조커 합치기 버튼은 없앴다 (D-514 · D-515): 짝이 있는 조커 칸의 점 → 칸 메뉴 · '조커' 목록에서 재료 둘을 고른다
	int32 HandHit = -1;
	for (int32 I = 0; I < (int32)Game.Hand.size(); ++I)
	{
		const float X = HandCardX(I, (int32)Game.Hand.size());
		if (InRect(P, X, HandY - 12.f, CardW, CardH + 12.f)) HandHit = I;
	}
	if (bRight && HandHit < 0 && HandFilter >= 0 && !InCraft() && !InFeed() && CellAt(P) >= 0) // 합성 모드 끄기 (D-199)
	{
		HandFilter = -1;
		if (RClickCancels < RClickTagUntil) { ++RClickCancels; SaveSettings(); } // 몇 번 써 보면 커서 꼬리표를 거둔다 (D-373)
		return;
	}
	if (bRight)
	{
		if (HandHit >= 0) { Game.Discard(HandHit); if (Sel == HandHit) Sel = -1; else if (Sel > HandHit) --Sel; }
		else if (const int32 Cell = CellAt(P); Sel < 0 && HandFilter < 0 && Cell >= 0 && Game.Towers.count(Cell)) OpenCellMenu(Cell); // 타워 오른쪽 클릭 = 칸 메뉴 상자 (D-312 ⑤, 예전 판매 버튼 D-221)
		else Sel = -1;
		return;
	}
	if (HandHit >= 0) { Sel = Sel == HandHit ? -1 : HandHit; UiSound(EPDSound::Move); return; }
	// 족보 필터 중 그 족보 칸 클릭 = 그 족보 합성 (D-148)
	// 합성 (D-199): 왼쪽 족보 목록에서 고른 족보의 칸을 클릭 = 그 칸으로 바로 합성 (같은 종류 족보는 카드를 나눠 쓰지 않아 칸 하나로 정해진다)
	if (const int32 Cell = CellAt(P); Cell >= 0 && Sel < 0 && HandFilter >= 0 && !InCraft() && !InFeed())
	{
		for (int32 I = 0; I < (int32)Game.Synergies.size(); ++I)
		{
			const FPDSynergy& S = Game.Synergies[I];
			if ((int32)S.Kind != HandFilter || !Game.CanFuse(I)) continue;
			const std::vector<int>& FC = Game.Synergies[I].Cells;
			if (std::find(FC.begin(), FC.end(), Cell) == FC.end()) continue;
			DoFuse(I, Cell);
			return;
		}
		UiSound(EPDSound::Denied);
		FuseMissAt = Clock; // 헛클릭: 커서 꼬리표의 오른쪽 버튼이 번쩍 (취소는 이거, D-373)
		return;
	}
	// 카드를 고르지 않고 조커를 클릭: 먹이기 모드 (D-131)
	if (const int32 Cell = CellAt(P); Cell >= 0 && Sel < 0 && Game.Towers.count(Cell)) { OpenCellMenu(Cell); return; } // 카드를 안 고르고 타워 클릭 = 칸 메뉴 상자 (D-312, D-313: 조커도. 예전 조커 클릭 = 먹이기 목록 D-213)
	if (const int32 Cell = CellAt(P); Cell >= 0 && Sel >= 0)
	{
		if (Game.Place(Sel, Cell % Cols, Cell / Cols)) Sel = -1;
		else UiSound(EPDSound::Denied);
		return;
	}
	if (Game.Phase == EPDPhase::Build && InRect(P, RBtnX, StartBtnY, RBtnW, StartBtnH)) Game.StartWave();
}

void SPDBoardWidget::StartPour(int32 I)
{
	if (Game.Phase != EPDPhase::Reward || I < 0 || I >= (int32)Game.Rewards.size() || SuitPickIdx >= 0) return;
	if (PourIdx >= 0) { const int32 J = PourIdx; PourIdx = -1; FinishPour(J); return; } // 따르는 중에 또 누르면 바로 받기
	if (!Game.Rewards[I].bCharm) { Game.TakeReward(I); return; } // 서비스(경험치 · 칩)는 따를 술이 없다
	PourIdx = I;
	PourAt = Clock;
	bPourSnd = false;
}

void SPDBoardWidget::FinishPour(int32 I)
{
	if (Game.Phase != EPDPhase::Reward || I < 0 || I >= (int32)Game.Rewards.size()) return;
	const FPDReward& R = Game.Rewards[I];
	if (R.bCharm && IsDeckCharm(R.Id)) { SuitPickIdx = I; UiSound(EPDSound::Move); return; } // 덱 칵테일 (D-519): 마신 뒤 문양을 고른다 (칸을 안 써서 칸이 가득이어도, D-524)
	Game.TakeReward(I);
}

void SPDBoardWidget::PickDeckSuit(int32 S)
{
	if (Game.Phase != EPDPhase::Reward || SuitPickIdx < 0 || S < 0 || S > 3) return;
	if (SuitPickIdx < (int32)Game.Rewards.size() && !Game.DeckSuitOk(Game.Rewards[SuitPickIdx].Id, S)) { UiSound(EPDSound::Denied); return; } // 상한에 걸린 문양 (D-524)
	const int32 J = SuitPickIdx;
	SuitPickIdx = -1;
	Game.TakeReward(J, S);
}

void SPDBoardWidget::UiSound(EPDSound S)
{
	if (S == EPDSound::Denied) RuleLog(TEXT("DENIED")); // 룰 로그 (D-358): 무엇이 막혔는지 앞뒤 줄로 본다
	if (!Game.bMuted) Game.Sounds.push_back({S, 0, 0, 1.f});
}

// 개인 랭킹 (D-168): 한 줄에 웨이브 처치 위력 시각. 웨이브 → 처치 → 위력 순으로 높은 것부터, 20개까지
void SPDBoardWidget::LoadRanking()
{
	Ranking.Reset();
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *PDRankPath())) return;
	for (const FString& L : Lines)
	{
		TArray<FString> P;
		L.ParseIntoArrayWS(P);
		if (P.Num() < 4) continue;
		FRankEntry E;
		E.Wave = FCString::Atoi(*P[0]); E.Kills = FCString::Atoi(*P[1]); E.Power = FCString::Atof(*P[2]); E.Time = FCString::Atoi64(*P[3]);
		E.Mode = P.Num() >= 5 ? FMath::Clamp(FCString::Atoi(*P[4]), 0, (int32)EPDMode::Count - 1) : (int32)EPDMode::Endless; // 예전 기록(모드 없음)은 무한
		Ranking.Add(E);
	}
	Ranking.Sort([](const FRankEntry& A, const FRankEntry& B) { return A.Wave != B.Wave ? A.Wave > B.Wave : A.Kills != B.Kills ? A.Kills > B.Kills : A.Power > B.Power; });
	for (int32 M = 0; M < (int32)EPDMode::Count; ++M) // 모드마다 상위 RankMax 개만
	{
		const TArray<int32> L = RankList(M);
		for (int32 I = L.Num() - 1; I >= RankMax; --I) Ranking.RemoveAt(L[I]);
	}
}

TArray<int32> SPDBoardWidget::RankList(int32 Mode) const
{
	TArray<int32> Out;
	for (int32 I = 0; I < Ranking.Num(); ++I) if (Ranking[I].Mode == Mode) Out.Add(I);
	return Out;
}

bool SPDBoardWidget::MetaBuy(int32 U, int32 N)
{
	if (PD::DemoBuild || Game.Phase != EPDPhase::Title || U < 0 || U >= (int32)EPDUpgrade::Count) return false; // 데모는 영구 강화 없음 (D-507)
	int32 Done = 0;
	while (Done < N && Game.Upg[U] < UpgCap() && MetaChips >= UpgradeCost(Game.Upg[U]))
	{
		MetaChips -= UpgradeCost(Game.Upg[U]);
		Game.Upg[U]++;
		Done++;
	}
	if (Done == 0) return false;
	UiSound(EPDSound::Rotate);
	SaveProgress();
	return true;
}

int32 SPDBoardWidget::UnlCount(int32 Tab) const { return Tab == 0 ? (int32)EPDCharm::Count : Tab == 1 ? (int32)EPDJoker::Count : Tab == 2 ? UpperJokerCount : Tab == CdxAchTab ? (int32)EPDAch::Count : BossKinds; } // 3 = 도감 보스 판 (D-337), 4 = 도전 과제 (D-504)
int32 SPDBoardWidget::UnlPages() const { return FMath::Max(1, (UnlCount(UnlockTab) + UnlPerPage - 1) / UnlPerPage); }

int32 SPDBoardWidget::UnlRowAt(FVector2f P) const
{
	for (int32 Slot = 0; Slot < UnlPerPage; ++Slot)
	{
		const int32 K = UnlockPage * UnlPerPage + Slot;
		if (K >= UnlCount(UnlockTab)) break;
		const FVector2f R = UnlRowPos(Slot);
		if (InRect(P, R.X, R.Y, UnlRowW, UnlRowH)) return K;
	}
	return -1;
}

FReply SPDBoardWidget::OnMouseWheel(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bCodex) { CdxGo(UnlockTab, UnlockPage + (MouseEvent.GetWheelDelta() > 0.f ? -1 : 1)); return FReply::Handled(); } // 도감 책자: 휠 = 쪽 넘기기 (D-354)
	if (Game.Phase == EPDPhase::Title && bUnlock) { CdxGo(UnlockTab, UnlockPage + (MouseEvent.GetWheelDelta() > 0.f ? -1 : 1)); return FReply::Handled(); } // 잠금 해제 책자 (D-356)
	if (bTree) // 트리 확대 · 축소 (D-376): 커서 아래 자리가 그대로 남게
	{
		const FVector2f M = ToDesign(MyGeometry, MouseEvent), W = ScreenToTree(M);
		TreeZoom = FMath::Clamp(TreeZoom * (MouseEvent.GetWheelDelta() > 0.f ? 1.15f : 1.f / 1.15f), 0.55f, 2.5f); // 0.55배 = 넓힌 트리 전체 (D-378)
		if (FMath::IsNearlyEqual(TreeZoom, 1.f, 0.03f)) TreeZoom = 1.f;
		TreePan = M - FVector2f(640.f, 392.f) - (W - FVector2f(640.f, 392.f)) * TreeZoom;
		ClampTreePan();
		return FReply::Handled();
	}
	return SCompoundWidget::OnMouseWheel(MyGeometry, MouseEvent);
}

// 트랙패드 (#195): 맥은 두 손가락 스크롤을 휠이 아니라 제스처로 보낸다. 받지 않으면 엔진이 작은 휠 이벤트 수십 개(관성 포함)로 바꿔 보내
// 한 번 쓸 때 도감이 여러 쪽 넘어가고 트리가 끝까지 확대됐다. 쪽 넘기기는 움직임을 모아 한 쪽 넘긴 뒤 관성이 끝날 때까지 쉬고, 확대는 움직인 만큼
FReply SPDBoardWidget::OnTouchGesture(const FGeometry& MyGeometry, const FPointerEvent& GestureEvent)
{
	if (GestureEvent.GetGestureType() != EGestureEvent::Scroll) return SCompoundWidget::OnTouchGesture(MyGeometry, GestureEvent);
	const float Dy = (float)GestureEvent.GetGestureDelta().Y; // 휠과 같은 방향 (위로 = +)
	const bool bBook = bCodex || (Game.Phase == EPDPhase::Title && bUnlock);
	if (bBook)
	{
		if (Clock - ScrollPageT < 0.35f) { ScrollPageT = Clock; ScrollAcc = 0.f; return FReply::Handled(); } // 넘긴 직후 · 관성 중
		ScrollAcc += Dy;
		if (FMath::Abs(ScrollAcc) >= 30.f)
		{
			CdxGo(UnlockTab, UnlockPage + (ScrollAcc > 0.f ? -1 : 1));
			ScrollAcc = 0.f;
			ScrollPageT = Clock;
		}
		return FReply::Handled();
	}
	if (bTree)
	{
		const FVector2f M = ToDesign(MyGeometry, GestureEvent), W = ScreenToTree(M);
		TreeZoom = FMath::Clamp(TreeZoom * FMath::Pow(1.15f, FMath::Clamp(Dy / 10.f, -1.f, 1.f)), 0.55f, 2.5f); // 휠 한 칸(1.15배) = 10점
		TreePan = M - FVector2f(640.f, 392.f) - (W - FVector2f(640.f, 392.f)) * TreeZoom;
		ClampTreePan();
		return FReply::Handled();
	}
	return SCompoundWidget::OnTouchGesture(MyGeometry, GestureEvent);
}

FReply SPDBoardWidget::OnMouseButtonUp(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	if (bTreeDrag && MouseEvent.GetEffectingButton() == EKeys::LeftMouseButton) { bTreeDrag = false; return FReply::Handled(); }
	return SCompoundWidget::OnMouseButtonUp(MyGeometry, MouseEvent);
}

void SPDBoardWidget::SyncGoalStats()
{
	GoalStats.ModesCleared = ModesCleared;
	GoalStats.Discovered = Game.Discovered;
	GoalStats.UpperFound = Game.UpperFound;
	GoalStats.CharmsOpen = 0;
	for (int32 J = 0; J < (int32)EPDCharm::Count; ++J) GoalStats.CharmsOpen += (Game.CharmUnlocked >> J) & 1u;
	bool bAllMax = true;
	for (int32 U = 0; U < (int32)EPDUpgrade::Count; ++U) bAllMax &= Game.Upg[U] >= UpgradeMax;
	GoalStats.bUpgradesMax = bAllMax;
	GoalStats.bSecretChannel = bTvSecret;
	GoalStats.BossKilled = Game.BossKilled;
	GoalStats.bMutKill = Game.bMutKill;
}

void SPDBoardWidget::CheckAchievements()
{
	SyncGoalStats();
	if (PD::DemoBuild) return; // 데모는 도전 과제 없음 (D-507): 게임 안 알림도, 스팀 업적도 부르지 않는다
	for (int32 I = 0; I < (int32)EPDAch::Count; ++I)
	{
		if ((AchBits >> I) & 1u || !AchMet((EPDAch)I, GoalStats)) continue;
		AchBits |= 1u << I;
		AchToast.Add(I); // 알림은 모두 줄 세운다 (예전 4개 상한, #222). 셋 이상이면 한 장 2초
		PDSteam::UnlockAchievement(AchApiName((EPDAch)I)); // 스팀 (D-530, 스팀이 없으면 아무것도 안 함)
	}
	PDSteam::SyncAchievements(AchBits); // 스팀에 이미 이룬 것 다시 알리기 (오프라인에서 이룬 것)
}

int32 SPDBoardWidget::ApplyGoals()
{
	NewGoals.Reset();
	for (int32 I = 0; I < (int32)EPDGoal::Count; ++I)
	{
		const int32 J = (int32)GoalDef(I).Reward;
		if (((Game.CharmUnlocked >> J) & 1u) || !GoalMet((EPDGoal)I, GoalStats)) continue;
		Game.CharmUnlocked |= FPDCharmBits(1) << J;
		NewGoals.Add(I);
	}
	return NewGoals.Num();
}

TArray<FString> SPDBoardWidget::AffordableNames() const
{
	TArray<FString> Out;
	if (PD::DemoBuild) return Out; // 데모는 살 수 있는 게 없다 (D-507)
	for (int32 J = 0; J < (int32)EPDCharm::Count; ++J)
		if (!((Game.CharmUnlocked >> J) & 1u) && CharmGoal(J) < 0 && CharmPrice(J) <= MetaChips) Out.Add(CharmName(J));
	for (int32 J = 0; J < (int32)EPDJoker::Count; ++J)
		if (!Game.JokerOpen(J) && JokerPrice(J) <= MetaChips) Out.Add(JokerName(J));
	for (int32 U = 0; U < UpperJokerCount; ++U)
	{
		const FPDUpperDef& D = UpperDef(U);
		if (!Game.UpperOpen(U) && Game.JokerOpen((int32)D.A) && Game.JokerOpen((int32)D.B) && UpperPrice(U) <= MetaChips) Out.Add(UpperName(U));
	}
	return Out;
}

bool SPDBoardWidget::BuyCharm(int32 J)
{
	if (PD::DemoBuild) return false; // 데모는 잠금 해제 없음 (D-507)
	if (Game.Phase != EPDPhase::Title || J < 0 || J >= (int32)EPDCharm::Count || ((Game.CharmUnlocked >> J) & 1u)) return false;
	if (CharmGoal(J) >= 0) return false; // 목표로 여는 칵테일은 칩으로 못 산다 (D-321)
	const int32 Price = CharmPrice(J);
	if (MetaChips < Price) return false;
	MetaChips -= Price;
	Game.CharmUnlocked |= FPDCharmBits(1) << J;
	UiSound(EPDSound::Win);
	SaveProgress();
	return true;
}

bool SPDBoardWidget::BuyUpper(int32 U)
{
	if (PD::DemoBuild) return false;
	if (Game.Phase != EPDPhase::Title || U < 0 || U >= UpperJokerCount || Game.UpperOpen(U)) return false;
	const FPDUpperDef& D = UpperDef(U);
	if (!Game.JokerOpen((int32)D.A) || !Game.JokerOpen((int32)D.B)) return false;
	const int32 Price = UpperPrice(U);
	if (MetaChips < Price) return false;
	MetaChips -= Price;
	Game.UpperUnlocked |= 1u << U;
	UiSound(EPDSound::Win);
	SaveProgress();
	return true;
}

bool SPDBoardWidget::BuyJoker(int32 J)
{
	if (PD::DemoBuild) return false;
	if (Game.Phase != EPDPhase::Title || J < 0 || J >= (int32)EPDJoker::Count || Game.JokerOpen(J)) return false;
	const int32 Price = JokerPrice(J);
	if (MetaChips < Price) return false;
	MetaChips -= Price;
	Game.JokerUnlocked |= 1u << J;
	UiSound(EPDSound::Win);
	SaveProgress();
	return true;
}

bool SPDBoardWidget::ModeOpen(int32 M) const
{
	if (PD::DemoBuild) return DemoModeOpen(M); // 데모는 30 모드만 (D-507)
	switch ((EPDMode)M)
	{
	case EPDMode::W30: return true;
	case EPDMode::W60: case EPDMode::Endless: return (ModesOpenMask() & (1u << (int32)EPDMode::W30)) != 0;
	case EPDMode::W100: return (ModesOpenMask() & (1u << (int32)EPDMode::W60)) != 0;
	default: return false;
	}
}

void SPDBoardWidget::StartMode(int32 M)
{
	if (!ModeOpen(M)) { if (PD::DemoBuild) OpenDemoCard(0); else UiSound(EPDSound::Denied); return; } // 데모: 잠긴 모드 = 정식판 안내 창 (D-507)
	Game.Mode = (EPDMode)M;
	bModeSel = false;
	bLoadContinue = false;
	LoadT = LoadDur;
	LoadTip = FMath::RandRange(0, 5);
	UiSound(EPDSound::Start);
}

void SPDBoardWidget::SaveRanking() const
{
	FString S;
	for (const FRankEntry& E : Ranking) S += FString::Printf(TEXT("%d %d %.0f %lld %d\n"), E.Wave, E.Kills, E.Power, E.Time, E.Mode);
	FFileHelper::SaveStringToFile(S, *PDRankPath());
}

void SPDBoardWidget::RecordRun()
{
	FRankEntry E;
	E.Wave = Game.Wave; E.Kills = Game.Kills; E.Power = FMath::Max(PeakPower, PowerSum); E.Time = FDateTime::Now().ToUnixTimestamp(); E.Mode = (int32)Game.Mode;
	auto Better = [](const FRankEntry& A, const FRankEntry& B) { return A.Wave != B.Wave ? A.Wave > B.Wave : A.Kills != B.Kills ? A.Kills > B.Kills : A.Power > B.Power; };
	const TArray<int32> L = RankList(E.Mode); // 모드마다 따로 순위 (D-229)
	int32 Pos = 0;
	while (Pos < L.Num() && !Better(E, Ranking[L[Pos]])) ++Pos;
	LastRankPos = Pos < RankMax ? Pos : -1;
	RankTab = E.Mode;
	if (LastRankPos < 0) return;
	Ranking.Insert(E, Pos < L.Num() ? L[Pos] : Ranking.Num());
	const TArray<int32> L2 = RankList(E.Mode);
	for (int32 I = L2.Num() - 1; I >= RankMax; --I) Ranking.RemoveAt(L2[I]);
	SaveRanking();
}

// 중단 저장 (D-162)
void SPDBoardWidget::WriteRunSave(const std::string& S)
{
	if (bShowcase) return; // 촬영(-pdshowcase · -pdshort)은 이어하기 저장을 덮지 않는다 (12/28: 쇼츠 녹화가 MainPC 개발판 Run.txt 를 덮었음)
	if (S.empty() || S == LastRunSave) return;
	LastRunSave = S;
	if (FFileHelper::SaveStringToFile(FString(UTF8_TO_TCHAR(S.c_str())), *PDRunSavePath())) bHasRunSave = true;
}

void SPDBoardWidget::DeleteRunSave()
{
	IFileManager::Get().Delete(*PDRunSavePath(), false, true, true);
	bHasRunSave = false;
	LastRunSave.clear();
}

bool SPDBoardWidget::ContinueRun()
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *PDRunSavePath()) || !Game.LoadRun(std::string(TCHAR_TO_UTF8(*Text)))) { DeleteRunSave(); return false; }
	LastRunSave = TCHAR_TO_UTF8(*Text);
	LastSaveSerial = Game.SaveSerial;
	Sel = -1;
	bTree = bUpg = bCodex = bMenu = bSettings = bRecipe = false;
	PowerRef = 0.f;
	PickCells.clear();
	Particles.Empty();
	Flares.Empty();
	Shards.Empty();
	UiSound(EPDSound::Start);
	return true;
}

void SPDBoardWidget::RestartRun()
{
	Game.NewGame(true);
	PeakPower = 0.f; LastRankPos = -1; bPaused = false;
	Sel = -1;
	bTree = bUpg = bCodex = bMenu = bSettings = bRecipe = false;
	PowerRef = 0.f;
	GPDDebugHpMul = 1.f; // 새 판에서는 부하 시험 배율 끔
	GPDDebugCountMul = 1;
	PickCells.clear();
	Particles.Empty();
	Flares.Empty();
	Shards.Empty();
	UiSound(EPDSound::Start);
}

int32 SPDBoardWidget::MenuHoverAt(FVector2f P) const
{
	for (int32 I = 0; I < (int32)EMenuItem::Count; ++I)
	{
		const FVector2f B = MenuItemPos(I);
		if (InRect(P, B.X, B.Y, MenuW, MenuItemH)) return I;
	}
	return -1;
}


void SPDBoardWidget::TitleSelect(int32 Item)
{
	switch ((ETitleItem)Item)
	{
	case ETitleItem::Continue: if (!bHasRunSave) return; bLoadContinue = true; LoadT = LoadDur; LoadTip = FMath::RandRange(0, 5); UiSound(EPDSound::Start); break;
	case ETitleItem::Start: bModeSel = true; ModeSel = ModeOpen((int32)Game.Mode) ? (int32)Game.Mode : 0; UiSound(EPDSound::Move); break; // 모드 고르기 창 (D-229)
	case ETitleItem::Upgrades: if (PD::DemoBuild) { OpenDemoCard(0); break; } bUpg = true; UiSound(EPDSound::Move); break; // 데모: 칩 상점은 정식판 (D-507)
	case ETitleItem::Unlock: if (PD::DemoBuild) { OpenDemoCard(0); break; } CdxOpen(0, true); UiSound(EPDSound::Move); break;
	case ETitleItem::Settings: bSettings = true; SetSel = 0; UiSound(EPDSound::Move); break;
	case ETitleItem::Quit:
		if (OnQuit) OnQuit();
		else FPlatformMisc::RequestExit(false);
		break;
	default: break;
	}
}

void SPDBoardWidget::MenuSelect(int32 Item)
{
	switch ((EMenuItem)Item)
	{
	case EMenuItem::Resume: bMenu = false; break;
	case EMenuItem::NewGame: RestartRun(); break;
	case EMenuItem::Title: // 메인 메뉴로 (D-287): 판은 저장해 두고 (준비 중이면 지금 상태, 웨이브 중이면 웨이브 직전) 시작 화면으로. 이어하기로 돌아온다
		if (Game.Phase == EPDPhase::Build) WriteRunSave(Game.SaveRun());
		Game.NewGame(false);
		bTree = bUpg = bCodex = bMenu = bSettings = bRecipe = bPaused = false;
		Sel = -1; HandFilter = -1; PickCells.clear(); CraftJoker = -1; MergeOff();
		TitleSel = bHasRunSave ? (int32)ETitleItem::Continue : (int32)ETitleItem::Start;
		UiSound(EPDSound::Move);
		break;
	case EMenuItem::Settings: bSettings = true; SetSel = 0; break;
	case EMenuItem::Codex: bMenu = false; CdxOpen(1); Sel = -1; UiSound(EPDSound::Move); break; // 도감은 조커 판부터 (D-265). 닫으면 판으로
	case EMenuItem::Quit:
		bMenu = false;
		if (OnQuit) OnQuit();
		else FPlatformMisc::RequestExit(false);
		break;
	default: break;
	}
}

FReply SPDBoardWidget::OnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	const FVector2f P = ToDesign(MyGeometry, MouseEvent);
	if (InputSrc != EPDInput::Mouse) { InputSrc = EPDInput::Mouse; LastMouseScreen = (FVector2D)MouseEvent.GetScreenSpacePosition(); Mouse = P; PointerMoved(); } // 패드 → 마우스 (D-533)
	Click(P, MouseEvent.GetEffectingButton() == EKeys::RightMouseButton);
	return FReply::Handled().SetUserFocus(SharedThis(this), EFocusCause::Mouse);
}

// Slate 는 빨리 두 번 누르면 두 번째를 OnMouseButtonDown 대신 더블클릭으로만 보낸다 (SButton 도 이렇게 받는다).
// 받지 않으면 빠른 클릭의 절반이 사라져, 숨은 채널(2.5초 안에 다이얼 7번)을 실제로는 14번 눌러야 했다.
FReply SPDBoardWidget::OnMouseButtonDoubleClick(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent)
{
	return OnMouseButtonDown(MyGeometry, MouseEvent);
}

#if !UE_BUILD_SHIPPING || PD_PERFTEST
// 부하 시험 치트 (D-134, F4, 쉬핑 빌드에는 없음, 성능 시험 빌드 BarAlicePerf 에는 있음 D-539): 길 둘레 2칸 안 빈칸을 무작위 카드로 채우고(9칸마다 조커) 웨이브 20 직전으로.
// 타워 배율 ×6 (조커 ×6·레벨 5), 적 체력·마리 수 ×3, 목숨 999 · 골드 99,999: 적이 길을 따라 오래 맞으며 타격 이펙트를 많이 낸다
static void PDDebugStress(FPDGame& G)
{
	std::mt19937 R(1234);
	G.Towers.clear();
	G.Enemies.clear();
	G.Projectiles.clear();
	int N = 0;
	for (int Y = 0; Y < Rows; ++Y)
		for (int X = 0; X < Cols; ++X)
		{
			if (!G.Buildable(X, Y)) continue;
			bool bNear = false;
			for (int DY = -2; DY <= 2 && !bNear; ++DY)
				for (int DX = -2; DX <= 2 && !bNear; ++DX)
				{
					const int NX = X + DX, NY = Y + DY;
					bNear = NX >= 0 && NY >= 0 && NX < Cols && NY < Rows && G.Path.IsPath(NX, NY);
				}
			if (!bNear) continue;
			FPDTower T;
			T.X = X;
			T.Y = Y;
			T.Card = {2 + (int)(R() % 13), (EPDSuit)(R() % 4)};
			T.Mult = 6.f;
			if (++N % 9 == 0) { T.Joker = (int)(R() % (int)EPDJoker::Count); T.JLevel = 5; T.Mult = 6.f; T.Card = {0, EPDSuit::Wild}; }
			G.Towers[CellKey(X, Y)] = T;
		}
	G.Synergies = ApplyEffects(G.Towers, G.CharmMask(), &G.Mods);
	G.Wave = 19;
	G.Lives = 999;
	G.Level = 300;
	G.Phase = EPDPhase::Build;
	G.AutoStartT = -1.f;
	GPDDebugHpMul = 3.f;  // 적 체력·마리 수 3배 (타격 이펙트 검수, D-135)
	GPDDebugCountMul = 3;
}
#endif

FReply SPDBoardWidget::OnKeyDown(const FGeometry& MyGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey K = InKeyEvent.GetKey();
	if (K.IsGamepadKey()) return PadKey(K, InKeyEvent.IsRepeat(), InKeyEvent.IsShiftDown()); // 패드 (D-533, PDBoardPad.cpp): 십자키 · 스틱 방향은 누르고 있으면 반복
	if (InKeyEvent.IsRepeat()) return FReply::Handled();
	return KeyAction(K, InKeyEvent.IsShiftDown());
}

FReply SPDBoardWidget::KeyAction(const FKey& K, bool bShift)
{
	if (bSplash) { EndSplash(); return FReply::Handled(); } // 회사 로고: 아무 키나 넘김 (D-385)
	if (K == EKeys::F3) { GPDDebug.bShow = !GPDDebug.bShow; return FReply::Handled(); } // 디버그 표시 (어느 창에서나)
	if (K == EKeys::F6) { GPDDebug.bNoAtlas = !GPDDebug.bNoAtlas; return FReply::Handled(); } // 구운 그림 ↔ 선 비교
#if !UE_BUILD_SHIPPING
	if (K == EKeys::F2) { GPDLayout.bOn = !GPDLayout.bOn; GPDLayout.NextAt = 0.0; GPDLayout.Hits.Reset(); return FReply::Handled(); } // 레이아웃 검사 (D-365): 겹치는 글자 · 선 찾기
#endif
#if WITH_EDITOR
#if WITH_EDITOR
	if (K == EKeys::F7 && Game.Phase != EPDPhase::Title) { LevelUpFrom = Game.Level; LevelUpTo = Game.Level + 1; LevelUpPts = 1; LevelUpAt = Clock; return FReply::Handled(); } // 레벨업 이펙트 미리 보기 (에디터, D-273)
	if (K == EKeys::F10 && (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave)) { Game.Enemies.clear(); Game.Phase = bShift ? EPDPhase::Clear : EPDPhase::Over; return FReply::Handled(); } // 게임 오버 / (Shift) 클리어 화면 미리 보기 (에디터, D-293)
	if (K == EKeys::F9 && (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave)) { Game.Enemies.clear(); Game.Phase = EPDPhase::Reward; Game.Rewards = Game.RollRewards(); return FReply::Handled(); } // 칵테일 보상 화면 미리 보기 (에디터, D-286)
#endif
	if (K == EKeys::F8) { SaveAtlasAsset(); return FReply::Handled(); } // 아틀라스 에셋 만들기 (에디터)
#endif
#if !UE_BUILD_SHIPPING || PD_PERFTEST
	if (K == EKeys::F4 && (Game.Phase == EPDPhase::Build || Game.Phase == EPDPhase::Wave)) { PDDebugStress(Game); Sel = -1; PickCells.clear(); GPDDebug.bShow = true; return FReply::Handled(); }
#endif
	const FKey Nums[9] = {EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven, EKeys::Eight, EKeys::Nine};
	if (LoadT > 0.f) return FReply::Handled(); // 로딩 중 (D-153)
	if (DemoCard >= 0) { DemoCardKey(K); return FReply::Handled(); } // 데모 창 (D-507)
	if (bRanking) // 랭킹 (D-168): ←→ 탭, Esc·Enter 닫기
	{
		if (K == EKeys::Right || K == EKeys::D || K == EKeys::Tab) RankTab = (RankTab + 1) % (int32)EPDMode::Count;
		else if (K == EKeys::Left || K == EKeys::A) RankTab = (RankTab + (int32)EPDMode::Count - 1) % (int32)EPDMode::Count;
		else if (K == EKeys::Escape || K == EKeys::Enter) bRanking = false;
		return FReply::Handled();
	}
	if (bSettings) { SettingsKey(K); return FReply::Handled(); }
	if (bMenu)
	{
		const int32 N = (int32)EMenuItem::Count;
		if (K == EKeys::Escape) bMenu = false;
		else if (K == EKeys::Up || K == EKeys::W) MenuSel = (MenuSel + N - 1) % N;
		else if (K == EKeys::Down || K == EKeys::S) MenuSel = (MenuSel + 1) % N;
		else if (K == EKeys::Enter || K == EKeys::SpaceBar) MenuSelect(MenuSel);
		return FReply::Handled();
	}
	// 도감·트리·강화 창이 열려 있지 않고 카드도 안 골랐으면 Esc = 메뉴
	auto OpenMenu = [this]() { bMenu = true; MenuSel = 0; Sel = -1; };
	if (Game.Phase == EPDPhase::Title && bModeSel) // 모드 고르기 (D-229): ←→ 고르기, Enter 시작, Esc 닫기
	{
		const int32 N = (int32)EPDMode::Count;
		if (K == EKeys::Left || K == EKeys::A) { ModeSel = (ModeSel + N - 1) % N; UiSound(EPDSound::Move); }
		else if (K == EKeys::Right || K == EKeys::D || K == EKeys::Tab) { ModeSel = (ModeSel + 1) % N; UiSound(EPDSound::Move); }
		else if (K == EKeys::Enter || K == EKeys::SpaceBar) StartMode(ModeSel);
		else if (K == EKeys::Escape) bModeSel = false;
		return FReply::Handled();
	}
	if (bUnlock) // 시작 화면 키보다 먼저 받는다 (D-261). 잠금 해제 (D-239, D-261): Tab = 다음 탭, 왼쪽·오른쪽 = 쪽 넘기기
	{
		if (K == EKeys::Escape) bUnlock = false;
		else if (K == EKeys::Tab) CdxGo(CdxNextTab(), 0);
		else if (K == EKeys::Left || K == EKeys::Right) CdxGo(UnlockTab, UnlockPage + (K == EKeys::Left ? -1 : 1));
		return FReply::Handled();
	}
	if (Game.Phase == EPDPhase::Title)
	{
		const int32 N = (int32)ETitleItem::Count; // 시작 화면 (D-153): 위아래 고르기, Enter 결정
		const int32 Lo = bHasRunSave ? 0 : 1, M = N - Lo; // 이어할 판이 없으면 '이어하기'는 건너뛴다 (D-162)
		if (K == EKeys::Up || K == EKeys::W) { TitleSel = Lo + (TitleSel - Lo + M - 1) % M; UiSound(EPDSound::Move); }
		else if (K == EKeys::Down || K == EKeys::S) { TitleSel = Lo + (TitleSel - Lo + 1) % M; UiSound(EPDSound::Move); }
		else if (K == EKeys::Enter || K == EKeys::SpaceBar) TitleSelect(TitleSel);
		else return FReply::Unhandled();
		return FReply::Handled();
	}
	if (Game.Phase == EPDPhase::Clear) // 클리어 화면 (D-229)
	{
		if (K == EKeys::Enter || K == EKeys::SpaceBar || K == EKeys::Escape) { if (PD::DemoBuild) OpenDemoCard(1); else { Game.NewGame(false); TitleSel = (int32)ETitleItem::Start; } }
		return FReply::Handled();
	}
	if (Game.Phase == EPDPhase::Over)
	{
		if (K == EKeys::R || K == EKeys::Enter) { if (PD::DemoBuild) OpenDemoCard(1); else RestartRun(); return FReply::Handled(); }
		if (K == EKeys::Escape) { OpenMenu(); return FReply::Handled(); }
		return FReply::Unhandled();
	}
	if (bCodex)
	{
		if (K == EKeys::J || K == EKeys::Escape) bCodex = false;
		else if (K == EKeys::Tab) CdxGo(CdxNextTab(), 0); // 다음 탭 (D-354: 장이 겹쳐 넘어감)
		else if (K == EKeys::Left || K == EKeys::A || K == EKeys::Right || K == EKeys::D) CdxGo(UnlockTab, UnlockPage + (K == EKeys::Left || K == EKeys::A ? -1 : 1));
		return FReply::Handled();
	}
	if (bRecipe) { RecipeKey(K); return FReply::Handled(); } // 조커 레시피 창 (D-535)
	if (bTree) { if (K == EKeys::K || K == EKeys::Escape) bTree = false; else if (K == EKeys::M) SetSound(!Settings.bSound); else if (K == EKeys::Zero || K == EKeys::NumPadZero) { TreeZoom = 1.f; TreePan = FVector2f(0.f, 0.f); } return FReply::Handled(); } // 0: 확대 원래대로 (D-376)
	if (bUpg) { if (K == EKeys::U || K == EKeys::Escape) bUpg = false; else if (K == EKeys::M) SetSound(!Settings.bSound); return FReply::Handled(); }
	if (!PickCells.empty())
	{
		if (K == EKeys::Escape) { PickCells.clear(); return FReply::Handled(); }
		if (K == EKeys::G || K == EKeys::Enter) // 마우스가 재료 칸 위에 있을 때만 그 칸으로 (기본 칸 없음, D-194)
		{
			const int32 HK = HoverX >= 0 ? CellKey(HoverX, HoverY) : -1;
			if (std::find(PickCells.begin(), PickCells.end(), HK) != PickCells.end()) FinishPick(HK);
			return FReply::Handled();
		}
	}
	if (Game.Phase == EPDPhase::Reward)
	{
		if (SuitPickIdx >= 0) // 덱 칵테일 문양 고르기 (D-519): 1 ~ 4 = ♠ ♥ ♦ ♣, S · Esc = 다시 고르기
		{
			for (int32 I = 0; I < 4; ++I) if (K == Nums[I]) { PickDeckSuit(I); return FReply::Handled(); }
			if (K == EKeys::S || K == EKeys::Escape) { SuitPickIdx = -1; UiSound(EPDSound::Move); return FReply::Handled(); }
			return FReply::Handled();
		}
		for (int32 I = 0; I < 3; ++I) if (K == Nums[I]) { StartPour(I); return FReply::Handled(); }
		if (K == EKeys::S) { PourIdx = -1; Game.TakeReward(-1); return FReply::Handled(); }
		if (K == EKeys::Escape) { OpenMenu(); return FReply::Handled(); }
		return FReply::Unhandled();
	}
	for (int32 I = 0; I < 9; ++I)
		if (K == Nums[I])
		{
			if (I < (int32)Game.Hand.size()) { Sel = Sel == I ? -1 : I; UiSound(EPDSound::Move); }
			return FReply::Handled();
		}
	if (K == EKeys::SpaceBar && (Game.Phase == EPDPhase::Wave || bPaused)) bPaused = !bPaused; // 스페이스: 웨이브 중엔 일시정지/계속 (D-183)
	else if ((K == EKeys::G || K == EKeys::Enter) && InCraft() && InMerge() && CraftPicks.size() == 2) MergeDo(MergePick(1)); // 합치기 고르기: 나중에 고른 칸에 (D-514)
	else if (K == EKeys::SpaceBar || K == EKeys::Enter) Game.StartWave(); // 준비 단계에선 웨이브 시작
	else if (K == EKeys::Escape) { if (MenuCell >= 0) CloseCellMenu(); else if (SellCell >= 0) SellCell = -1; else if (bSwapMode) { bSwapMode = false; SwapFrom = -1; } else if (Sel >= 0) Sel = -1; else if (InCraft() && (CraftJoker >= 0 || InMerge())) { CraftJoker = -1; MergeOff(); } else if (HandFilter >= 0) HandFilter = -1; else OpenMenu(); }
	else if (K == EKeys::X) { if (bSwapMode) { bSwapMode = false; SwapFrom = -1; } else if (Game.Swaps > 0) { bSwapMode = true; SwapFrom = -1; Sel = -1; } } // 자리바꿈 (D-149)
	else if (K == EKeys::J) { if (bCodex) bCodex = false; else CdxOpen(1); }
	else if (K == EKeys::K) { bTree = true; Sel = -1; }
	else if (K == EKeys::Tab) ToggleRecipe(); // 조커 레시피 창 (D-535)
	else if (K == EKeys::F) Game.Speed = NextSpeed(Game.Speed);
	else if (K == EKeys::P || K == EKeys::Pause) bPaused = !bPaused; // 일시정지 (D-169)
	else if (K == EKeys::M) SetSound(!Settings.bSound);
	else return FReply::Unhandled();
	return FReply::Handled();
}
