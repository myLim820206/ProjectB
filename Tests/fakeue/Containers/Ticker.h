// 가짜 언리얼 헤더 (Tests/syntax.sh): FTSTicker (스팀 콜백 펌프, PDSteam.cpp)
#pragma once
#include "FakeUE.h"

struct FTickerDelegate
{
	using FFunc = bool (*)(float);
	FFunc Fn = nullptr;
	static FTickerDelegate CreateStatic(FFunc F) { FTickerDelegate D; D.Fn = F; return D; }
};
class FTSTicker
{
public:
	struct FDelegateHandle { int32 Id = 0; };
	static FTSTicker& GetCoreTicker() { static FTSTicker T; return T; }
	FDelegateHandle AddTicker(const FTickerDelegate& D, float Delay = 0.f) { (void)D; (void)Delay; return {}; }
	static void RemoveTicker(FDelegateHandle H) { (void)H; }
};
