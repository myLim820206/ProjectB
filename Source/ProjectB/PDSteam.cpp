// 스팀 연결부 (B8): 아직 App ID 가 없어 빈 구현. 연결할 때:
//  1) ProjectB.Build.cs 에 "OnlineSubsystem", "OnlineSubsystemSteam" (또는 Steamworks SDK 직접), DefaultEngine.ini 에 [OnlineSubsystemSteam] bEnabled=true, SteamDevAppId=App ID
//  2) 아래 함수에서 IOnlineSubsystem::Get()->GetAchievementsInterface()->WriteAchievements(...) 또는 SteamUserStats()->SetAchievement(ApiName) + StoreStats()
//  3) Steamworks 관리 페이지에 PD::AchApiName 의 이름 27개를 등록 (D-341, D-502) (등록표 DOC/design/23-achievements.md: 이름 · 설명 5개 언어, 숨김, 아이콘)
#include "PDSteam.h"
#include "HAL/PlatformProcess.h"

namespace PDSteam
{
// 데모 (D-507): PD_DEMO 빌드는 SPDBoardWidget::CheckAchievements 가 여기를 부르지 않는다. 스팀을 연결할 때도 PD_DEMO 면 도전 과제 · 통계 호출을 하지 않게 둔다 (#105)
void UnlockAchievement(const char* ApiName) { (void)ApiName; }
void SyncAchievements(uint32 Bits) { (void)Bits; }
bool IsAvailable() { return false; }
void OpenFullGameStore()
{
	// 스팀 연결 뒤 (#105): IsAvailable() 이면 SteamFriends()->ActivateGameOverlayToStore(FullAppId, k_EOverlayToStoreFlag_None) 로 바꾼다
	const FString Url = FullAppId ? FString::Printf(TEXT("https://store.steampowered.com/app/%u/"), FullAppId) : FString(TEXT("https://store.steampowered.com/search/?term=Bar%20Alice%20Late%20Night%20Poker"));
	FPlatformProcess::LaunchURL(*Url, nullptr, nullptr);
}
}
