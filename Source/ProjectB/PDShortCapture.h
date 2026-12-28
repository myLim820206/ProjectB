// 쇼츠 고정 프레임 촬영 (-pdshort=N -pdshortframes, 개발 빌드만, DOC/design/67 · 이슈 #275).
// 실시간 화면 녹화는 PC 가 4K 60프레임을 못 따라가는 순간이 그대로 끊김으로 찍힌다 (12/28 시안).
// 그래서 게임이 1/60초씩 한 장씩 그리고(PDBoardShort.cpp), 그린 창 화면을 프레임마다 받아 ffmpeg 에 그대로 넘긴다.
// 효과음은 게임 시각(ShortT)에 맞춰 직접 섞어 wav 로 쓴다 (PDSynth 소리라 같은 PCM). 스피커로는 소리를 내지 않는다.
//   -pdshortout=<mp4 경로>     (기본 Saved/Shorts/PDShort_NN.mp4, wav 는 같은 이름 .wav)
//   -pdshortffmpeg=<ffmpeg 경로> (기본 PATH 의 ffmpeg)
#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
namespace PDShortCap
{
// 판이 선 프레임에 한 번: 프레임 받기와 ffmpeg 을 연다. 실패하면 false (로그에 PDSHORTCAP fail)
bool Start(int32 Id);
// 녹화 중 매 프레임 (그리기 전, 게임 모드 Tick): 이 프레임을 받도록 걸고, 다 받은 프레임은 ffmpeg 으로
void Frame();
// 녹화가 끝난 뒤 매 프레임: 남은 프레임을 마저 쓰고, 다 쓰면 ffmpeg 을 닫고 wav 를 쓴 뒤 true
bool Finish();
bool Active();
// 소리 하나: 16비트 모노 PCM 을 게임 시각 T 초 자리에 섞는다
void AddSound(const TArray<uint8>& Pcm16, int32 SampleRate, float Volume, double T);
}
#endif
