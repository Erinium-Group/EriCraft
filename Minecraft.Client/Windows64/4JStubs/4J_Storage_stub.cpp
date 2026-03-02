// Stub implementation of 4J_Storage (C4JStorage) for Windows64 with VS2015+ toolset.
// Replaces the prebuilt 4J_Storage_d.lib compiled with VS2012 (MSC_VER 1700).
#include "stdafx.h"

// --- C4JStorage methods ---

C4JStorage::C4JStorage() : m_pStringTable(nullptr) {}

void C4JStorage::Tick() {}

C4JStorage::EMessageResult C4JStorage::RequestMessageBox(UINT, UINT, UINT*, UINT, DWORD,
    int (*)(LPVOID, int, const EMessageResult), LPVOID, C4JStringTable*, WCHAR*, DWORD)
{ return EMessage_Cancelled; }

C4JStorage::EMessageResult C4JStorage::GetMessageBoxResult() { return EMessage_Cancelled; }

bool C4JStorage::SetSaveDevice(int (*)(LPVOID, const bool), LPVOID, bool) { return false; }

void C4JStorage::Init(unsigned int, LPCWSTR, char*, int, int (*)(LPVOID, const ESavingMessage, int), LPVOID, LPCSTR) {}

void C4JStorage::ResetSaveData() {}
void C4JStorage::SetDefaultSaveNameForKeyboardDisplay(LPCWSTR) {}
void C4JStorage::SetSaveTitle(LPCWSTR) {}
bool C4JStorage::GetSaveUniqueNumber(INT* piVal) { if (piVal) *piVal = 0; return false; }
bool C4JStorage::GetSaveUniqueFilename(char*) { return false; }
void C4JStorage::SetSaveUniqueFilename(char*) {}
void C4JStorage::SetState(ESaveGameControlState, int (*)(LPVOID, const bool), LPVOID) {}
void C4JStorage::SetSaveDisabled(bool) {}
bool C4JStorage::GetSaveDisabled() { return false; }
unsigned int C4JStorage::GetSaveSize() { return 0; }
void C4JStorage::GetSaveData(void*, unsigned int*) {}
PVOID C4JStorage::AllocateSaveData(unsigned int) { return nullptr; }
void C4JStorage::SetSaveImages(PBYTE, DWORD, PBYTE, DWORD, PBYTE, DWORD) {}
C4JStorage::ESaveGameState C4JStorage::SaveSaveData(int (*)(LPVOID, const bool), LPVOID) { return ESaveGame_Idle; }
void C4JStorage::CopySaveDataToNewSave(PBYTE, DWORD, WCHAR*, int (*)(LPVOID, bool), LPVOID) {}
void C4JStorage::SetSaveDeviceSelected(unsigned int, bool) {}
bool C4JStorage::GetSaveDeviceSelected(unsigned int) { return false; }
C4JStorage::ESaveGameState C4JStorage::DoesSaveExist(bool* pbExists) { if (pbExists) *pbExists = false; return ESaveGame_Idle; }
bool C4JStorage::EnoughSpaceForAMinSaveGame() { return true; }
void C4JStorage::SetSaveMessageVPosition(float) {}

C4JStorage::ESaveGameState C4JStorage::GetSavesInfo(int, int (*)(LPVOID, SAVE_DETAILS*, const bool), LPVOID, char*) { return ESaveGame_Idle; }
PSAVE_DETAILS C4JStorage::ReturnSavesInfo() { return nullptr; }
void C4JStorage::ClearSavesInfo() {}
C4JStorage::ESaveGameState C4JStorage::LoadSaveDataThumbnail(PSAVE_INFO, int (*)(LPVOID, PBYTE, DWORD), LPVOID) { return ESaveGame_Idle; }
void C4JStorage::GetSaveCacheFileInfo(DWORD, XCONTENT_DATA&) {}
void C4JStorage::GetSaveCacheFileInfo(DWORD, PBYTE*, DWORD*) {}
C4JStorage::ESaveGameState C4JStorage::LoadSaveData(PSAVE_INFO, int (*)(LPVOID, const bool, const bool), LPVOID) { return ESaveGame_Idle; }
C4JStorage::ESaveGameState C4JStorage::DeleteSaveData(PSAVE_INFO, int (*)(LPVOID, const bool), LPVOID) { return ESaveGame_Idle; }

void C4JStorage::RegisterMarketplaceCountsCallback(int (*)(LPVOID, DLC_TMS_DETAILS*, int), LPVOID) {}
void C4JStorage::SetDLCPackageRoot(char*) {}
C4JStorage::EDLCStatus C4JStorage::GetDLCOffers(int, int (*)(LPVOID, int, DWORD, int), LPVOID, DWORD) { return EDLC_Idle; }
DWORD C4JStorage::CancelGetDLCOffers() { return 0; }
void C4JStorage::ClearDLCOffers() {}
XMARKETPLACE_CONTENTOFFER_INFO& C4JStorage::GetOffer(DWORD) { static XMARKETPLACE_CONTENTOFFER_INFO s = {}; return s; }
int C4JStorage::GetOfferCount() { return 0; }
DWORD C4JStorage::InstallOffer(int, __uint64*, int (*)(LPVOID, int, int), LPVOID, bool) { return 0; }
DWORD C4JStorage::GetAvailableDLCCount(int) { return 0; }
C4JStorage::EDLCStatus C4JStorage::GetInstalledDLC(int, int (*)(LPVOID, int, int), LPVOID) { return EDLC_Idle; }
XCONTENT_DATA& C4JStorage::GetDLC(DWORD) { static XCONTENT_DATA s = {}; return s; }
DWORD C4JStorage::MountInstalledDLC(int, DWORD, int (*)(LPVOID, int, DWORD, DWORD), LPVOID, LPCSTR) { return 0; }
DWORD C4JStorage::UnmountInstalledDLC(LPCSTR) { return 0; }
void C4JStorage::GetMountedDLCFileList(const char*, std::vector<std::string>&) {}
std::string C4JStorage::GetMountedPath(std::string) { return ""; }

C4JStorage::ETMSStatus C4JStorage::ReadTMSFile(int, eGlobalStorage, eTMS_FileType, WCHAR*, BYTE**, DWORD*,
    int (*)(LPVOID, WCHAR*, int, bool, int), LPVOID, int) { return ETMSStatus_Idle; }
bool C4JStorage::WriteTMSFile(int, eGlobalStorage, WCHAR*, BYTE*, DWORD) { return false; }
bool C4JStorage::DeleteTMSFile(int, eGlobalStorage, WCHAR*) { return false; }
void C4JStorage::StoreTMSPathName(WCHAR*) {}

C4JStorage::ETMSStatus C4JStorage::TMSPP_ReadFile(int, eGlobalStorage, eTMS_FILETYPEVAL, LPCSTR,
    int (*)(LPVOID, int, int, PTMSPP_FILEDATA, LPCSTR), LPVOID, int) { return ETMSStatus_Idle; }

unsigned int C4JStorage::CRC(unsigned char*, int) { return 0; }

// Global singleton
C4JStorage StorageManager;
