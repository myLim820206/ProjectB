// 가짜 Steamworks SDK 헤더 (Tests/syntax.sh 의 스팀 검사, PD_STEAM=1). 진짜는 엔진 Engine/Source/ThirdParty/Steamworks/Steamv164/sdk/public/steam/.
// 우리가 쓰는 것의 선언만 SDK 1.6x 와 같은 모양으로 흉내 낸다 (1.61 부터 RequestCurrentStats 없음)
#pragma once
#include <cstdint>
using AppId_t = uint32_t;
enum EResult { k_EResultOK = 1, k_EResultFail = 2 };
enum EOverlayToStoreFlag { k_EOverlayToStoreFlag_None = 0 };
class CSteamID { public: uint64_t V = 0; };
struct UserStatsReceived_t { enum { k_iCallback = 1101 }; uint64_t m_nGameID; EResult m_eResult; CSteamID m_steamIDUser; };
class ISteamUserStats
{
public:
	virtual bool GetAchievement(const char* pchName, bool* pbAchieved) = 0;
	virtual bool SetAchievement(const char* pchName) = 0;
	virtual bool StoreStats() = 0;
};
class ISteamUtils { public: virtual uint32_t GetAppID() = 0; virtual bool IsOverlayEnabled() = 0; virtual bool IsSteamRunningOnSteamDeck() = 0; };
class ISteamApps { public: virtual const char* GetCurrentGameLanguage() = 0; };
class ISteamFriends { public: virtual void ActivateGameOverlayToStore(AppId_t nAppID, EOverlayToStoreFlag eFlag) = 0; };
inline ISteamUserStats* SteamUserStats() { return nullptr; }
inline ISteamUtils* SteamUtils() { return nullptr; }
inline ISteamApps* SteamApps() { return nullptr; }
inline ISteamFriends* SteamFriends() { return nullptr; }
inline bool SteamAPI_Init() { return false; }
inline void SteamAPI_Shutdown() {}
inline void SteamAPI_RunCallbacks() {}
inline bool SteamAPI_RestartAppIfNecessary(uint32_t unOwnAppID) { (void)unOwnAppID; return false; }
template <class T, class P, bool bGameserver = false> class CCallback
{
public:
	typedef void (T::*func_t)(P*);
	CCallback(T* pObj, func_t func) : Obj(pObj), Func(func) {}
private:
	T* Obj; func_t Func;
};
