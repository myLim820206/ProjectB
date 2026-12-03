using UnrealBuildTool;
using System.Collections.Generic;

// 출시용 게임 타깃 (D-527): 실행 파일 이름을 게임 이름으로 (BarAlice.exe, 맥 BarAlice.app).
// 게임 모듈 · 설정은 ProjectB 타깃과 같다. 저장 위치는 타깃이 아니라 프로젝트 이름(ProjectB.uproject)을 따르므로
// %LOCALAPPDATA%\ProjectB\Saved 그대로다 (스팀 Auto-Cloud 경로도 그대로).
// 쉬핑 패키지는 tools\package\package_win_shipping.bat (-target=BarAlice).
public class BarAliceTarget : TargetRules
{
	public BarAliceTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("ProjectB");
	}
}
