using UnrealBuildTool;
using System.Collections.Generic;

// 성능 시험 빌드 (D-539): 출시용 BarAlice 와 같은 게임을 쉬핑 성능 그대로, F4 부하 치트만 더해 (PD_PERFTEST=1, ProjectB.Build.cs) 따로 만든 실행 파일.
// F3 프레임 표시는 출시판에도 있다. 타깃이 따로라 중간 파일도 따로 → 출시용 빌드에 치트가 섞이지 않는다.
// 패키지: tools\build\build_all.bat perf → Build\PerfTest\Windows\BarAlicePerf.exe (출시용 Build\Shipping 은 건드리지 않음). 스팀에 올리지 않는다.
public class BarAlicePerfTarget : TargetRules
{
	public BarAlicePerfTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("ProjectB");
	}
}
