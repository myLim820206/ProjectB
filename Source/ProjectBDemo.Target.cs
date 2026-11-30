using UnrealBuildTool;
using System.Collections.Generic;

// 넥스트 페스트 데모 (D-507, DOC/design/44): 정식판과 같은 게임 모듈을 PD_DEMO=1 로 컴파일한 별도 실행 파일.
// 데모 콘텐츠(30 모드 · 상위 조커 2종 · 데모 저장)는 컴파일할 때 정해져, 명령줄이나 설정 파일로 정식판 콘텐츠를 열 수 없다.
// 빌드: Build.bat ProjectBDemo Win64 Shipping -Project=...ProjectB.uproject  (패키징은 #107)
public class ProjectBDemoTarget : TargetRules
{
	public ProjectBDemoTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("ProjectB");
	}
}
