// 가짜 언리얼 헤더 (Tests/syntax.sh): MovieSceneCapture 모듈의 창 화면 받기 (쇼츠 고정 프레임 촬영, PDShortCapture.cpp)
#pragma once
#include "FakeUE.h"
class FSceneViewport;
struct IFramePayload { virtual ~IFramePayload() {} };
typedef TSharedPtr<IFramePayload> FFramePayloadPtr;
struct FCapturedFrameData
{
	FIntPoint BufferSize;
	TArray<FColor> ColorBuffer;
	FFramePayloadPtr Payload;
};
class FFrameGrabber
{
public:
	FFrameGrabber(TSharedRef<FSceneViewport> Viewport, FIntPoint DesiredBufferSize, EPixelFormat InPixelFormat = PF_B8G8R8A8, uint32 NumSurfaces = 3) { (void)Viewport; (void)DesiredBufferSize; (void)InPixelFormat; (void)NumSurfaces; }
	void StartCapturingFrames() {}
	bool IsCapturingFrames() const { return false; }
	void CaptureThisFrame(FFramePayloadPtr Payload) { (void)Payload; }
	void StopCapturingFrames() {}
	void Shutdown() {}
	bool HasOutstandingFrames() const { return false; }
	TArray<FCapturedFrameData> GetCapturedFrames() { return TArray<FCapturedFrameData>(); }
};
