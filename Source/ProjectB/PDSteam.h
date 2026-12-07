// 스팀 연결부 (D-530): 엔진에 든 Steamworks SDK 를 직접 부른다 (OnlineSubsystemSteam 안 씀). 도전 과제 · 오버레이 · 첫 언어.
// 클라우드 저장은 코드 없이 Steam Auto-Cloud 설정만으로 (DOC/dev/42 5절). 스팀이 없거나 초기화에 실패하면 모든 함수가 아무것도 안 한다
// (게임은 진행 파일 Progress.txt 에 도전 과제를 따로 남기고, 다음에 스팀으로 켜면 SyncAchievements 가 한꺼번에 보낸다).
#pragma once
#include "CoreMinimal.h"

namespace PDSteam
{
// 진짜 App ID: 스팀웍스에서 받으면 이 숫자 하나만 바꾼다 (#217). 0 = 아직 없음 → 쉬핑은 스팀 없이 켜지고(다시 켜기 안 함), 개발 빌드는 480 으로 시험한다
constexpr uint32 AppId = 0;
constexpr uint32 TestAppId = 480;                    // 밸브 공개 시험 앱 Spacewar: 초기화 · 오버레이만 볼 수 있다 (우리 업적 이름은 없다)
constexpr uint32 DevAppId = AppId ? AppId : TestAppId; // 개발 빌드(Development · DebugGame)가 쓰는 App ID
constexpr uint32 FullAppId = AppId;                  // 정식판 스토어 페이지 (데모 위시리스트 버튼, D-507). 0 이면 스토어 검색 주소로

void Init();     // 게임 모듈 시작 때 한 번 (ProjectB.cpp). 쉬핑에서 스팀 밖으로 켜졌으면 스팀으로 다시 켜고 이 프로세스는 끝낸다
void Shutdown(); // 게임 모듈 끝날 때

void UnlockAchievement(const char* ApiName); // 도전 과제 하나 (Steamworks 에 같은 이름으로 등록, PD::AchApiName)
void SyncAchievements(uint32 Bits);          // 이미 이룬 것 모두 다시 알리기 (오프라인에서 이룬 것). 바뀐 비트만 보낸다
bool IsAvailable();                          // 스팀이 연결되어 있나
bool SteamSaysDeck();                        // 스팀 API 가 스팀덱이라고 하나 (OnSteamDeck 이 쓴다)
bool OnSteamDeck();                          // 스팀덱에서 돌고 있나 (패드 버튼 그림 · 덱 기본값, D-541)
int32 GameLang();                            // 스팀 언어 → EPDLang (게임 첫 실행 언어, D-530). 스팀이 없거나 우리 5개 언어가 아니면 -1
void OpenFullGameStore();                    // 정식판 스토어 페이지: 스팀이 있으면 오버레이로, 없으면 브라우저로
}
