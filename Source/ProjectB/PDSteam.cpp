// 스팀 연결부 (D-530, #217): 엔진에 든 Steamworks SDK 직접. 빌드 설정은 ProjectB.Build.cs (Win64 · Mac 에서만 PD_STEAM=1).
// 스팀웍스에 PD::AchApiName 의 이름 27개를 등록해야 업적이 켜진다 (등록표 DOC/design/23-achievements.md, 할 일 DOC/dev/42 5절).
#include "PDSteam.h"
#include "PDCore.h"
#include "PDLang.h"
#include "HAL/PlatformProcess.h"

#ifndef PD_STEAM
#define PD_STEAM 0
#endif

#if PD_STEAM && !PD_DEMO
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Containers/Ticker.h"
#if PLATFORM_WINDOWS
#include "Windows/AllowWindowsPlatformTypes.h"
#endif
THIRD_PARTY_INCLUDES_START
#include "steam/steam_api.h"
THIRD_PARTY_INCLUDES_END
#if PLATFORM_WINDOWS
#include "Windows/HideWindowsPlatformTypes.h"
#endif

DEFINE_LOG_CATEGORY_STATIC(LogPDSteam, Log, All);

namespace PDSteam
{
namespace
{
// SDK 1.61 부터 통계는 초기화 때 저절로 받는다 (RequestCurrentStats 가 없어짐, 엔진 5.8 은 1.64). 옛 SDK 면 직접 요청한다
template <class T> auto RequestStats(T* S, int) -> decltype(S->RequestCurrentStats(), void()) { S->RequestCurrentStats(); }
template <class T> void RequestStats(T*, long) {}

// 통계를 받아야 SetAchievement 가 먹는다: 받기 전 해금은 비트로 들고 있다가 받은 뒤 보낸다
// (STEAM_CALLBACK 매크로는 offsetof 경고가 나서 CCallback 을 직접 둔다)
class FListener
{
public:
	FListener() : StatsCb(this, &FListener::OnStatsReceived) {}
	void OnStatsReceived(UserStatsReceived_t* P);
	bool bStatsReady = false;
	CCallback<FListener, UserStatsReceived_t> StatsCb;
};

void* DllHandle = nullptr;
bool bInit = false;
TUniquePtr<FListener> Listener;
FTSTicker::FDelegateHandle TickHandle;
uint32 WantBits = 0;   // 게임이 이룬 것 (Progress.txt 의 Ach= 와 같다)
uint32 SentBits = 0;   // 스팀에 이미 확인 · 보낸 것
bool bStoreDirty = false;
double NextStatsTry = 0.0;

void FListener::OnStatsReceived(UserStatsReceived_t* P)
{
	if (!SteamUtils() || P->m_nGameID != (uint64)SteamUtils()->GetAppID()) return;
	if (P->m_eResult != k_EResultOK) { UE_LOG(LogPDSteam, Warning, TEXT("스팀 통계 받기 실패 (%d), 다시 시도"), (int32)P->m_eResult); return; }
	bStatsReady = true;
	SentBits = 0; // 받은 뒤 처음: 이룬 것을 하나씩 확인해 안 켜진 것만 켠다 (오프라인 달성 복구)
}

// 이룬 비트 중 아직 안 보낸 것만: 스팀에서 안 켜졌으면 켠다. StoreStats 는 틱에서 한 번에
void Flush()
{
	if (!Listener || !Listener->bStatsReady || !SteamUserStats() || WantBits == SentBits) return;
	ISteamUserStats* S = SteamUserStats();
	for (int32 I = 0; I < (int32)PD::EPDAch::Count; ++I)
	{
		const uint32 Bit = 1u << I;
		if (!(WantBits & Bit) || (SentBits & Bit)) continue;
		const char* Name = PD::AchApiName((PD::EPDAch)I);
		bool bDone = false;
		// UE_LOG 는 쉬핑에서 빈 블록 + ; 이 되어 if/else 를 깨므로 중괄호로 감싼다
		if (!S->GetAchievement(Name, &bDone)) { UE_LOG(LogPDSteam, Verbose, TEXT("스팀에 없는 도전 과제 이름 %s (등록 전이거나 시험 앱 480)"), ANSI_TO_TCHAR(Name)); }
		else if (!bDone && S->SetAchievement(Name)) { bStoreDirty = true; }
		SentBits |= Bit; // 이름이 없어도 다시 묻지 않는다 (매 저장마다 27개를 되풀이하지 않게)
	}
}

bool Tick(float)
{
	if (!bInit) return true;
	SteamAPI_RunCallbacks();
	if (Listener && !Listener->bStatsReady && SteamUserStats() && FPlatformTime::Seconds() >= NextStatsTry)
	{
		RequestStats(SteamUserStats(), 0); // 옛 SDK 에서만 실제로 요청
		NextStatsTry = FPlatformTime::Seconds() + 10.0;
	}
	Flush();
	if (bStoreDirty && SteamUserStats() && SteamUserStats()->StoreStats()) bStoreDirty = false;
	return true;
}

// steam_api64.dll · libsteam_api.dylib 는 지연 로드라 함수를 부르기 전에 직접 올린다 (엔진 SteamShared 와 같은 방식).
// 실행 파일 옆(또는 시스템) → 엔진 ThirdParty 폴더(패키지에도 이 경로로 실린다) 순으로 찾는다
bool LoadSteamLibrary()
{
#if PLATFORM_WINDOWS
	const TCHAR* LibName = TEXT("steam_api64.dll");
	const TCHAR* PlatformDir = TEXT("Win64");
#elif PLATFORM_MAC
	const TCHAR* LibName = TEXT("libsteam_api.dylib");
	const TCHAR* PlatformDir = TEXT("Mac");
#else
	return false;
#endif
	DllHandle = FPlatformProcess::GetDllHandle(LibName);
	if (DllHandle) return true;
	const FString Root = FPaths::Combine(FPaths::EngineDir(), TEXT("Binaries/ThirdParty/Steamworks"));
	TArray<FString> Candidates;
#ifdef STEAM_SDK_VER_PATH
	Candidates.Add(FPaths::Combine(Root, FString(STEAM_SDK_VER_PATH), FString(PlatformDir), FString(LibName))); // 헤더와 같은 버전 먼저
#endif
	TArray<FString> Found;
	IFileManager::Get().FindFilesRecursive(Found, *Root, LibName, true, false);
	Found.Sort([](const FString& A, const FString& B) { return B < A; }); // 새 버전 폴더 먼저
	for (const FString& F : Found)
		if (F.Contains(FString(TEXT("/")) + PlatformDir + TEXT("/"))) Candidates.Add(F);
	for (const FString& C : Candidates)
	{
		if (!FPaths::FileExists(C)) continue;
		const FString Dir = FPaths::GetPath(C);
		FPlatformProcess::PushDllDirectory(*Dir);
		DllHandle = FPlatformProcess::GetDllHandle(*C);
		FPlatformProcess::PopDllDirectory(*Dir);
		if (DllHandle) { UE_LOG(LogPDSteam, Log, TEXT("스팀 라이브러리: %s"), *C); return true; }
	}
	return false;
}

// 시험용 steam_appid.txt: 실제 exe 폴더(Binaries) 또는 패키지 맨 위(BarAlice.exe 옆)에 있으면 그 번호를 쓴다
uint32 ReadAppIdFile()
{
	const FString Paths[] = { FPaths::Combine(FString(FPlatformProcess::BaseDir()), TEXT("steam_appid.txt")), FPaths::Combine(FPaths::RootDir(), TEXT("steam_appid.txt")) };
	for (const FString& P : Paths)
	{
		FString Text;
		if (FFileHelper::LoadFileToString(Text, *P))
		{
			const uint32 Id = (uint32)FCString::Atoi(*Text.TrimStartAndEnd());
			if (Id) return Id;
		}
	}
	return 0;
}

void SetAppIdEnv(uint32 Id) // SteamAPI_Init 은 환경 변수 SteamAppId 를 본다 (스팀으로 켜면 스팀이 넣어 준다)
{
	const FString S = FString::Printf(TEXT("%u"), Id);
	FPlatformMisc::SetEnvironmentVar(TEXT("SteamAppId"), *S);
	FPlatformMisc::SetEnvironmentVar(TEXT("SteamGameId"), *S);
}
}

void Init()
{
	if (bInit || GIsEditor || IsRunningCommandlet()) return; // 에디터 · 쿠킹에서는 스팀을 켜지 않는다 (에디터는 다른 프로젝트와 같이 쓴다)
	if (!LoadSteamLibrary()) { UE_LOG(LogPDSteam, Log, TEXT("스팀 라이브러리 없음, 스팀 없이 진행")); return; }

	const bool bFromSteam = !FPlatformMisc::GetEnvironmentVariable(TEXT("SteamAppId")).IsEmpty(); // 스팀이 켰다
	const uint32 FileId = ReadAppIdFile();
	if (!bFromSteam && FileId) SetAppIdEnv(FileId);
#if UE_BUILD_SHIPPING
	// 스팀 밖에서 exe 를 직접 켰으면 스팀으로 다시 켠다 (D-530). 진짜 App ID 가 생긴 뒤에만, steam_appid.txt 가 있으면 건너뛴다 (시험용)
	if (AppId && !bFromSteam && !FileId && SteamAPI_RestartAppIfNecessary(AppId))
	{
		UE_LOG(LogPDSteam, Log, TEXT("스팀으로 다시 켭니다"));
		FPlatformMisc::RequestExit(false, TEXT("PDSteam::Init"));
		return;
	}
#else
	if (!bFromSteam && !FileId) SetAppIdEnv(DevAppId); // 개발 빌드: steam_appid.txt 없이도 480(또는 진짜 ID)으로
#endif

	if (!SteamAPI_Init()) { UE_LOG(LogPDSteam, Log, TEXT("스팀 초기화 실패 (스팀이 꺼져 있거나 앱이 없음), 스팀 없이 진행")); return; }
	bInit = true;
	Listener = MakeUnique<FListener>();
	TickHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick), 0.1f);
	const FString Lang = SteamApps() ? FString(ANSI_TO_TCHAR(SteamApps()->GetCurrentGameLanguage())) : FString(TEXT("?"));
	UE_LOG(LogPDSteam, Log, TEXT("스팀 연결: App %u, 언어 %s"), SteamUtils() ? SteamUtils()->GetAppID() : 0u, *Lang);
}

void Shutdown()
{
	if (!bInit) return;
	FTSTicker::GetCoreTicker().RemoveTicker(TickHandle);
	if (bStoreDirty && SteamUserStats()) SteamUserStats()->StoreStats();
	Listener.Reset(); // 콜백 등록을 먼저 푼다
	SteamAPI_Shutdown();
	bInit = false;
}

void UnlockAchievement(const char* ApiName)
{
	if (!bInit || !ApiName) return;
	for (int32 I = 0; I < (int32)PD::EPDAch::Count; ++I)
		if (FCStringAnsi::Strcmp(PD::AchApiName((PD::EPDAch)I), ApiName) == 0) WantBits |= 1u << I;
	Flush();
}

void SyncAchievements(uint32 Bits)
{
	if (!bInit) return;
	WantBits |= Bits;
	Flush();
}

bool IsAvailable() { return bInit; }
bool SteamSaysDeck() { return bInit && SteamUtils() && SteamUtils()->IsSteamRunningOnSteamDeck(); }

int32 GameLang()
{
	if (!bInit || !SteamApps()) return -1;
	const char* L = SteamApps()->GetCurrentGameLanguage();
	if (!L) return -1;
	struct FMap { const char* Steam; EPDLang Lang; };
	static const FMap Map[] = { { "koreana", EPDLang::Ko }, { "english", EPDLang::En }, { "japanese", EPDLang::Ja }, { "schinese", EPDLang::ZhHans }, { "tchinese", EPDLang::ZhHant } };
	for (const FMap& M : Map)
		if (FCStringAnsi::Strcmp(L, M.Steam) == 0) return (int32)M.Lang;
	return -1;
}

void OpenFullGameStore()
{
	if (bInit && FullAppId && SteamFriends() && SteamUtils() && SteamUtils()->IsOverlayEnabled())
	{
		SteamFriends()->ActivateGameOverlayToStore(FullAppId, k_EOverlayToStoreFlag_None);
		return;
	}
	const FString Url = FullAppId ? FString::Printf(TEXT("https://store.steampowered.com/app/%u/"), FullAppId) : FString(TEXT("https://store.steampowered.com/search/?term=Bar%20Alice%20Late%20Night%20Poker"));
	FPlatformProcess::LaunchURL(*Url, nullptr, nullptr);
}
}

#else // 스팀 없는 빌드 (데모 · Win64/Mac 밖 · 문법 검사): 아무것도 안 한다

namespace PDSteam
{
void Init() {}
void Shutdown() {}
void UnlockAchievement(const char* ApiName) { (void)ApiName; }
void SyncAchievements(uint32 Bits) { (void)Bits; }
bool IsAvailable() { return false; }
bool SteamSaysDeck() { return false; }
int32 GameLang() { return -1; }
void OpenFullGameStore()
{
	const FString Url = FullAppId ? FString::Printf(TEXT("https://store.steampowered.com/app/%u/"), FullAppId) : FString(TEXT("https://store.steampowered.com/search/?term=Bar%20Alice%20Late%20Night%20Poker"));
	FPlatformProcess::LaunchURL(*Url, nullptr, nullptr);
}
}

#endif

namespace PDSteam
{
// 스팀덱인가 (D-541 버튼 그림): 스팀이 덱에서 게임을 켜면 환경 변수 SteamDeck=1 을 넣어 준다 (App ID 가 아직 없어 스팀 API 가 꺼진 쉬핑에서도 보인다).
// 스팀 API 가 켜져 있으면 ISteamUtils::IsSteamRunningOnSteamDeck 도 본다
bool OnSteamDeck()
{
	return FPlatformMisc::GetEnvironmentVariable(TEXT("SteamDeck")) == TEXT("1") || SteamSaysDeck();
}
}
