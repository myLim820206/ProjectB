// 가짜 언리얼 헤더 (Tests/syntax.sh): AudioMixer 모듈의 출력 녹음 (쇼츠 촬영 -pdshort, PDGameMode.cpp)
#pragma once
#include "FakeUE.h"
class USoundSubmix : public UObject {};
enum class EAudioRecordingExportType : uint8 { SoundWave, WavFile };
class UAudioMixerBlueprintLibrary
{
public:
	static void StartRecordingOutput(const UObject* WorldContextObject, float ExpectedDuration, USoundSubmix* SubmixToRecord = nullptr)
	{ (void)WorldContextObject; (void)ExpectedDuration; (void)SubmixToRecord; }
	static USoundWave* StopRecordingOutput(const UObject* WorldContextObject, EAudioRecordingExportType ExportType, const FString& Name, FString Path, USoundSubmix* SubmixToRecord = nullptr, USoundWave* ExistingSoundWaveToOverwrite = nullptr)
	{ (void)WorldContextObject; (void)ExportType; (void)Name; (void)Path; (void)SubmixToRecord; (void)ExistingSoundWaveToOverwrite; return nullptr; }
};
