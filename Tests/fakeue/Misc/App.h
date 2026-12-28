// 가짜 언리얼 헤더 (Tests/syntax.sh): FApp 고정 시간 걸음 (쇼츠 고정 프레임 촬영, PDBoardShort.cpp)
#pragma once
#include "FakeUE.h"
struct FApp
{
	static void SetUseFixedTimeStep(bool bVal) { (void)bVal; }
	static void SetFixedDeltaTime(double Seconds) { (void)Seconds; }
};
