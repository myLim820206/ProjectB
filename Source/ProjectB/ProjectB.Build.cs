using UnrealBuildTool;

public class ProjectB : ModuleRules
{
	public ProjectB(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "Niagara", "UMG", "RenderCore", "RHI" });
		// 쇼츠 촬영 (-pdshort, 개발 빌드만 쓴다): 게임 소리 녹음 UAudioMixerBlueprintLibrary
		PrivateDependencyModuleNames.Add("AudioMixer");
		// 쇼츠 고정 프레임 촬영 (-pdshortframes, PDShortCapture.cpp): 창 화면을 프레임마다 받는 FFrameGrabber
		PrivateDependencyModuleNames.Add("MovieSceneCapture");
		// 넥스트 페스트 데모 (D-507): 데모 Target(ProjectBDemo.Target.cs) 으로 빌드할 때만 PD_DEMO=1. 모듈 정의라 Target 마다 따로 컴파일된다 (설치판 엔진에서도 됨)
		PublicDefinitions.Add(Target.Name == "ProjectBDemo" ? "PD_DEMO=1" : "PD_DEMO=0");
		// 성능 시험 빌드 (D-539): BarAlicePerf 타깃(쉬핑)만 PD_PERFTEST=1 → F4 부하 치트가 들어간다. 출시용 BarAlice 에는 없다
		PublicDefinitions.Add(Target.Name == "BarAlicePerf" ? "PD_PERFTEST=1" : "PD_PERFTEST=0");
		// 스팀 (D-530): 엔진에 든 Steamworks SDK 를 직접 쓴다 (OnlineSubsystemSteam 플러그인 안 씀). Win64 · Mac 게임 빌드만, 데모는 빼고.
		// Steamworks 모듈이 steam_api64.dll / libsteam_api.dylib 를 RuntimeDependencies 로 패키지에 싣는다 (Engine/Binaries/ThirdParty/Steamworks/Steamv1xx/)
		bool bSteam = (Target.Platform == UnrealTargetPlatform.Win64 || Target.Platform == UnrealTargetPlatform.Mac) && Target.Name != "ProjectBDemo";
		if (bSteam)
		{
			AddEngineThirdPartyPrivateStaticDependencies(Target, "Steamworks");
		}
		PublicDefinitions.Add(bSteam ? "PD_STEAM=1" : "PD_STEAM=0");
	}
}
