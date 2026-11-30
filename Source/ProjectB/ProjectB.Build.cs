using UnrealBuildTool;

public class ProjectB : ModuleRules
{
	public ProjectB(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "Niagara", "UMG", "RenderCore", "RHI" });
		// 넥스트 페스트 데모 (D-507): 데모 Target(ProjectBDemo.Target.cs) 으로 빌드할 때만 PD_DEMO=1. 모듈 정의라 Target 마다 따로 컴파일된다 (설치판 엔진에서도 됨)
		PublicDefinitions.Add(Target.Name == "ProjectBDemo" ? "PD_DEMO=1" : "PD_DEMO=0");
	}
}
