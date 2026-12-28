// 가짜 언리얼 헤더 (Tests/syntax.sh): 게임 엔진의 화면 뷰포트 (쇼츠 고정 프레임 촬영, PDShortCapture.cpp)
#pragma once
#include "FakeUE.h"
class FSceneViewport;
class UGameEngine : public UEngine
{
public:
	TSharedPtr<FSceneViewport> SceneViewport;
};
