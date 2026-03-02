// Stub implementation of 4J_Profile (C_4JProfile) for Windows64 with VS2015+ toolset.
// ProfileManager is declared in 4J_Profile.h but no profile lib is linked for Windows64.
#include "stdafx.h"

// --- C_4JProfile methods ---

void C_4JProfile::Initialise(DWORD, DWORD, unsigned short, UINT, UINT, DWORD*, int, unsigned int*) {}
void C_4JProfile::SetTrialTextStringTable(CXuiStringTable*, int, int) {}
void C_4JProfile::SetTrialAwardText(eAwardType, int, int) {}
int  C_4JProfile::GetLockedProfile() { return 0; }
void C_4JProfile::SetLockedProfile(int) {}
bool C_4JProfile::IsSignedIn(int) { return false; }
bool C_4JProfile::IsSignedInLive(int) { return false; }
bool C_4JProfile::IsGuest(int) { return false; }
UINT C_4JProfile::RequestSignInUI(bool, bool, bool, bool, bool, int (*)(LPVOID, const bool, const int), LPVOID, int) { return 0; }
UINT C_4JProfile::DisplayOfflineProfile(int (*)(LPVOID, const bool, const int), LPVOID, int) { return 0; }
UINT C_4JProfile::RequestConvertOfflineToGuestUI(int (*)(LPVOID, const bool, const int), LPVOID, int) { return 0; }
void C_4JProfile::SetPrimaryPlayerChanged(bool) {}
bool C_4JProfile::QuerySigninStatus() { return false; }
void C_4JProfile::GetXUID(int, PlayerUID* pXuid, bool) { if (pXuid) *pXuid = 0; }
BOOL C_4JProfile::AreXUIDSEqual(PlayerUID, PlayerUID) { return FALSE; }
BOOL C_4JProfile::XUIDIsGuest(PlayerUID) { return FALSE; }
bool C_4JProfile::AllowedToPlayMultiplayer(int) { return false; }
bool C_4JProfile::GetChatAndContentRestrictions(int, bool* pbChatRestricted, bool* pbContentRestricted, int* piAge)
{
    if (pbChatRestricted)  *pbChatRestricted  = false;
    if (pbContentRestricted) *pbContentRestricted = false;
    if (piAge) *piAge = 18;
    return false;
}
void C_4JProfile::StartTrialGame() {}
void C_4JProfile::AllowedPlayerCreatedContent(int, bool, BOOL* allAllowed, BOOL* friendsAllowed)
{
    if (allAllowed)    *allAllowed    = FALSE;
    if (friendsAllowed) *friendsAllowed = FALSE;
}
BOOL C_4JProfile::CanViewPlayerCreatedContent(int, bool, PPlayerUID, DWORD) { return FALSE; }
void C_4JProfile::ShowProfileCard(int, PlayerUID) {}
bool C_4JProfile::GetProfileAvatar(int, int (*)(LPVOID, PBYTE, DWORD), LPVOID) { return false; }
void C_4JProfile::CancelProfileAvatarRequest() {}

int  C_4JProfile::GetPrimaryPad() { return 0; }
void C_4JProfile::SetPrimaryPad(int) {}
char* C_4JProfile::GetGamertag(int) { static char s[1] = ""; return s; }
wstring C_4JProfile::GetDisplayName(int) { return wstring(); }
bool C_4JProfile::IsFullVersion() { return true; }
void C_4JProfile::SetSignInChangeCallback(void (*)(LPVOID, bool, unsigned int), LPVOID) {}
void C_4JProfile::SetNotificationsCallback(void (*)(LPVOID, DWORD, unsigned int), LPVOID) {}
bool C_4JProfile::RegionIsNorthAmerica() { return false; }
bool C_4JProfile::LocaleIsUSorCanada() { return false; }
HRESULT C_4JProfile::GetLiveConnectionStatus() { return E_FAIL; }
bool C_4JProfile::IsSystemUIDisplayed() { return false; }
void C_4JProfile::SetProfileReadErrorCallback(void (*)(LPVOID), LPVOID) {}

int C_4JProfile::SetDefaultOptionsCallback(int (*)(LPVOID, PROFILESETTINGS*, const int), LPVOID) { return 0; }
int C_4JProfile::SetOldProfileVersionCallback(int (*)(LPVOID, unsigned char*, const unsigned short, const int), LPVOID) { return 0; }
C_4JProfile::PROFILESETTINGS* C_4JProfile::GetDashboardProfileSettings(int) { return nullptr; }
void C_4JProfile::WriteToProfile(int, bool, bool) {}
void C_4JProfile::ForceQueuedProfileWrites(int) {}
void* C_4JProfile::GetGameDefinedProfileData(int) { return nullptr; }
void C_4JProfile::ResetProfileProcessState() {}
void C_4JProfile::Tick() {}

void C_4JProfile::RegisterAward(int, int, eAwardType, bool, CXuiStringTable*, int, int, int, char*, unsigned int) {}
int  C_4JProfile::GetAwardId(int) { return 0; }
eAwardType C_4JProfile::GetAwardType(int) { return eAwardType_Achievement; }
bool C_4JProfile::CanBeAwarded(int, int) { return false; }
void C_4JProfile::Award(int, int, bool) {}
bool C_4JProfile::IsAwardsFlagSet(int, int) { return false; }

void C_4JProfile::RichPresenceInit(int, int) {}
void C_4JProfile::RegisterRichPresenceContext(int) {}
void C_4JProfile::SetRichPresenceContextValue(int, int, int) {}
void C_4JProfile::SetCurrentGameActivity(int, int, bool) {}

void C_4JProfile::DisplayFullVersionPurchase(bool, int, int) {}
void C_4JProfile::SetUpsellCallback(void (*)(LPVOID, eUpsellType, eUpsellResponse, int), LPVOID) {}
void C_4JProfile::SetDebugFullOverride(bool) {}

// Global singleton
C_4JProfile ProfileManager;
