// 쇼츠 고정 프레임 촬영: 창 화면 → ffmpeg, 효과음 → wav (PDShortCapture.h)
#include "PDShortCapture.h"

#if !UE_BUILD_SHIPPING
#include "Engine/Engine.h"
#include "Engine/GameEngine.h"
#include "FrameGrabber.h"
#include "HAL/PlatformProcess.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Slate/SceneViewport.h"

namespace
{
struct FState
{
	TUniquePtr<FFrameGrabber> Grabber;
	FIntPoint Size = FIntPoint(0, 0);
	FProcHandle Proc;
	void* PipeRead = nullptr;
	void* PipeWrite = nullptr;
	FString Mp4, Wav;
	int32 Requested = 0, Written = 0, Skipped = 0;
	bool bActive = false, bStopping = false, bPipeBroken = false;
	int32 Rate = 44100;
	TArray<float> Mix; // 효과음 섞은 것 (모노, -1~1 밖으로 나가면 쓸 때 자른다)
};
FState GCap;

void WriteFrames()
{
	if (!GCap.Grabber) return;
	TArray<FCapturedFrameData> Frames = GCap.Grabber->GetCapturedFrames();
	for (FCapturedFrameData& F : Frames)
	{
		const int32 Bytes = GCap.Size.X * GCap.Size.Y * 4;
		if (F.BufferSize != GCap.Size || F.ColorBuffer.Num() * 4 != Bytes) { ++GCap.Skipped; continue; }
		if (GCap.bPipeBroken) continue;
		int32 Done = 0;
		if (!FPlatformProcess::WritePipe(GCap.PipeWrite, (const uint8*)F.ColorBuffer.GetData(), Bytes, &Done) || Done != Bytes)
		{
			GCap.bPipeBroken = true;
			UE_LOG(LogTemp, Error, TEXT("PDSHORTCAP fail pipe (frame %d)"), GCap.Written);
			continue;
		}
		++GCap.Written;
	}
}

void WriteWav()
{
	const int32 N = GCap.Mix.Num();
	TArray<uint8> Out;
	Out.SetNumUninitialized(44 + N * 2);
	uint8* P = Out.GetData();
	auto U32 = [&P](uint32 V) { FMemory::Memcpy(P, &V, 4); P += 4; };
	auto U16 = [&P](uint16 V) { FMemory::Memcpy(P, &V, 2); P += 2; };
	auto Tag = [&P](const char* T) { FMemory::Memcpy(P, T, 4); P += 4; };
	Tag("RIFF"); U32(36 + N * 2); Tag("WAVE");
	Tag("fmt "); U32(16); U16(1); U16(1); U32(GCap.Rate); U32(GCap.Rate * 2); U16(2); U16(16);
	Tag("data"); U32(N * 2);
	for (int32 I = 0; I < N; ++I) U16((uint16)(int16)FMath::Clamp(FMath::RoundToInt(GCap.Mix[I] * 32767.f), -32768, 32767));
	if (!FFileHelper::SaveArrayToFile(Out, *GCap.Wav)) UE_LOG(LogTemp, Error, TEXT("PDSHORTCAP fail wav %s"), *GCap.Wav);
}
}

namespace PDShortCap
{
bool Active() { return GCap.bActive; }

bool Start(int32 Id)
{
	UGameEngine* GE = Cast<UGameEngine>(GEngine);
	if (!GE || !GE->SceneViewport.IsValid()) { UE_LOG(LogTemp, Error, TEXT("PDSHORTCAP fail viewport")); return false; }
	GCap.Size = GE->SceneViewport->GetSizeXY();
	GCap.Size.X &= ~1; GCap.Size.Y &= ~1; // h264 는 짝수 크기
	if (GCap.Size.X < 64 || GCap.Size.Y < 64) { UE_LOG(LogTemp, Error, TEXT("PDSHORTCAP fail size %dx%d"), GCap.Size.X, GCap.Size.Y); return false; }

	FString Ffmpeg = TEXT("ffmpeg");
	FParse::Value(FCommandLine::Get(), TEXT("pdshortffmpeg="), Ffmpeg);
	GCap.Mp4 = FPaths::ProjectSavedDir() / TEXT("Shorts") / FString::Printf(TEXT("PDShort_%02d.mp4"), Id);
	FParse::Value(FCommandLine::Get(), TEXT("pdshortout="), GCap.Mp4);
	GCap.Mp4 = FPaths::ConvertRelativePathToFull(GCap.Mp4);
	GCap.Wav = FPaths::ChangeExtension(GCap.Mp4, TEXT("wav"));

	if (!FPlatformProcess::CreatePipe(GCap.PipeRead, GCap.PipeWrite, true)) { UE_LOG(LogTemp, Error, TEXT("PDSHORTCAP fail pipe")); return false; }
	// 창 화면 그대로 (BGRA) → h264. 프레임 사이 시각은 ffmpeg 이 1/60초로 매긴다
	const FString Args = FString::Printf(TEXT("-hide_banner -loglevel error -y -f rawvideo -pix_fmt bgra -s %dx%d -framerate 60 -i - ")
		TEXT("-c:v h264_nvenc -preset p5 -rc vbr -cq 16 -b:v 0 -pix_fmt yuv420p -movflags +faststart \"%s\""), GCap.Size.X, GCap.Size.Y, *GCap.Mp4);
	GCap.Proc = FPlatformProcess::CreateProc(*Ffmpeg, *Args, false, true, true, nullptr, 0, nullptr, nullptr, GCap.PipeRead);
	if (!GCap.Proc.IsValid())
	{
		UE_LOG(LogTemp, Error, TEXT("PDSHORTCAP fail ffmpeg %s"), *Ffmpeg);
		FPlatformProcess::ClosePipe(GCap.PipeRead, GCap.PipeWrite);
		GCap.PipeRead = GCap.PipeWrite = nullptr;
		return false;
	}
	GCap.Grabber = MakeUnique<FFrameGrabber>(GE->SceneViewport.ToSharedRef(), GCap.Size);
	GCap.Grabber->StartCapturingFrames();
	GCap.bActive = true;
	UE_LOG(LogTemp, Display, TEXT("PDSHORTCAP start %dx%d %s"), GCap.Size.X, GCap.Size.Y, *GCap.Mp4);
	return true;
}

void Frame()
{
	if (!GCap.bActive || GCap.bStopping) return;
	GCap.Grabber->CaptureThisFrame(FFramePayloadPtr());
	++GCap.Requested;
	WriteFrames();
}

bool Finish()
{
	if (!GCap.bActive) return true;
	if (!GCap.bStopping) { GCap.bStopping = true; GCap.Grabber->StopCapturingFrames(); }
	WriteFrames();
	if (GCap.Grabber->HasOutstandingFrames()) return false;
	GCap.Grabber->Shutdown();
	GCap.Grabber.Reset();
	FPlatformProcess::ClosePipe(GCap.PipeRead, GCap.PipeWrite); // 입력 끝 → ffmpeg 이 mp4 를 마무리한다
	GCap.PipeRead = GCap.PipeWrite = nullptr;
	FPlatformProcess::WaitForProc(GCap.Proc);
	int32 Code = -1;
	FPlatformProcess::GetProcReturnCode(GCap.Proc, &Code);
	FPlatformProcess::CloseProc(GCap.Proc);
	GCap.Mix.SetNumZeroed(FMath::Max(GCap.Mix.Num(), (int32)((int64)GCap.Requested * GCap.Rate / 60))); // 영상 길이만큼
	WriteWav();
	GCap.bActive = false;
	// 받은 프레임 수 = 요청한 수여야 영상 시각이 게임 시각과 맞는다 (모자라면 창이 그려지지 않은 프레임이 있었다)
	UE_LOG(LogTemp, Display, TEXT("PDSHORTCAP done frames %d/%d skipped %d ffmpeg %d"), GCap.Written, GCap.Requested, GCap.Skipped, Code);
	if (GCap.Written != GCap.Requested || Code != 0) UE_LOG(LogTemp, Error, TEXT("PDSHORTCAP fail mismatch"));
	return true;
}

void AddSound(const TArray<uint8>& Pcm16, int32 SampleRate, float Volume, double T)
{
	if (!GCap.bActive || T < 0.0) return;
	GCap.Rate = SampleRate;
	const int32 N = Pcm16.Num() / 2;
	const int32 At = (int32)(T * SampleRate + 0.5);
	if (GCap.Mix.Num() < At + N) GCap.Mix.SetNumZeroed(At + N);
	const int16* S = (const int16*)Pcm16.GetData();
	float* D = GCap.Mix.GetData() + At;
	const float K = Volume / 32768.f;
	for (int32 I = 0; I < N; ++I) D[I] += S[I] * K;
}
}
#endif
