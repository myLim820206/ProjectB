#include "Modules/ModuleManager.h"
#include "PDSteam.h"

// 게임 모듈: 시작할 때 스팀을 켜고 끝날 때 끈다 (D-530). 화면 위젯보다 먼저라 첫 실행 언어를 스팀 언어로 고를 수 있다
class FProjectBModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override { PDSteam::Init(); }
	virtual void ShutdownModule() override { PDSteam::Shutdown(); }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FProjectBModule, ProjectB, "ProjectB");
