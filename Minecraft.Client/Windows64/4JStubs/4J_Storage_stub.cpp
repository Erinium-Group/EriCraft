// Real file-system implementation of C4JStorage for Windows64.
// Saves go to %APPDATA%\EriCraft\Saves\
// Replaces the VS2012 prebuilt 4J_Storage_d.lib.
#include "stdafx.h"
#include <ShlObj.h>   // SHGetFolderPathW / CSIDL_APPDATA
#pragma comment(lib, "shell32.lib")

// --------------------------------------------------------------------------
// Internal state
// --------------------------------------------------------------------------
static char      s_saveDir[MAX_PATH]   = {};  // UTF-8 path to save directory
static BYTE*     s_pSaveData           = nullptr;
static UINT      s_uiSaveSize          = 0;
static wchar_t   s_wchSaveTitle[256]   = {};  // current save title (wide)
static char      s_szSaveTitle[256]    = {};  // current save title (UTF-8)
static bool      s_bSaveDisabled       = false;
static SAVE_DETAILS s_saveDetails      = {};  // result of GetSavesInfo
static SAVE_INFO*   s_pSaveInfoArray   = nullptr;

// Helper: build the full path to a save file from its filename
static void BuildSavePath(char* dst, size_t dstLen, const char* filename)
{
    snprintf(dst, dstLen, "%s\\%s", s_saveDir, filename);
}

// --------------------------------------------------------------------------
// C4JStorage methods
// --------------------------------------------------------------------------

C4JStorage::C4JStorage() : m_pStringTable(nullptr) {}

void C4JStorage::Tick() {}

// --- Messages ---

C4JStorage::EMessageResult C4JStorage::RequestMessageBox(
    UINT /*uiTitle*/, UINT /*uiText*/, UINT* /*uiOptionA*/, UINT uiOptionC,
    DWORD /*dwPad*/, int(*Func)(LPVOID, int, const EMessageResult),
    LPVOID lpParam, C4JStringTable* /*pStringTable*/,
    WCHAR* /*pwchFormatString*/, DWORD /*dwFocusButton*/)
{
    int mbFlags = (uiOptionC >= 2) ? MB_OKCANCEL : MB_OK;
    int res = MessageBoxW(nullptr, L"", L"", mbFlags | MB_ICONINFORMATION | MB_SETFOREGROUND);
    EMessageResult result = (res == IDOK) ? EMessage_ResultAccept : EMessage_ResultDecline;
    if (Func) Func(lpParam, 0, result);
    return result;
}

C4JStorage::EMessageResult C4JStorage::GetMessageBoxResult()
{
    return EMessage_ResultAccept;
}

// --- Save device ---

bool C4JStorage::SetSaveDevice(int(*Func)(LPVOID, const bool), LPVOID lpParam, bool /*bForce*/)
{
    // No device selection needed on PC — always succeed immediately
    if (Func) Func(lpParam, true);
    return true;
}

// --- Init / Save game ---

void C4JStorage::Init(unsigned int uiSaveVersion, LPCWSTR /*pwchDefaultSaveName*/,
                      char* /*pszSavePackName*/, int /*iMinimumSaveSize*/,
                      int(*Func)(LPVOID, const ESavingMessage, int),
                      LPVOID /*lpParam*/, LPCSTR /*szGroupID*/)
{
    // Build save directory: %APPDATA%/EriCraft/Saves
    wchar_t appdata[MAX_PATH] = {};
    SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, SHGFP_TYPE_CURRENT, appdata);

    wchar_t eriDir[MAX_PATH], saveDir[MAX_PATH];
    swprintf_s(eriDir,  L"%s\\EriCraft",       appdata);
    swprintf_s(saveDir, L"%s\\EriCraft\\Saves", appdata);

    CreateDirectoryW(eriDir,  nullptr);
    CreateDirectoryW(saveDir, nullptr);

    WideCharToMultiByte(CP_UTF8, 0, saveDir, -1, s_saveDir, MAX_PATH, nullptr, nullptr);
    (void)uiSaveVersion;
}

void C4JStorage::ResetSaveData()
{
    free(s_pSaveData);
    s_pSaveData = nullptr;
    s_uiSaveSize = 0;
    s_wchSaveTitle[0] = L'\0';
    s_szSaveTitle[0]  = '\0';
}

void C4JStorage::SetDefaultSaveNameForKeyboardDisplay(LPCWSTR /*pwchDefaultSaveName*/) {}

void C4JStorage::SetSaveTitle(LPCWSTR pwchName)
{
    if (!pwchName) return;
    wcsncpy_s(s_wchSaveTitle, pwchName, _TRUNCATE);
    WideCharToMultiByte(CP_UTF8, 0, pwchName, -1, s_szSaveTitle, sizeof(s_szSaveTitle), nullptr, nullptr);
}

bool C4JStorage::GetSaveUniqueNumber(INT* piVal)    { if (piVal) *piVal = 0; return false; }
bool C4JStorage::GetSaveUniqueFilename(char*)        { return false; }
void C4JStorage::SetSaveUniqueFilename(char*)        {}
void C4JStorage::SetState(ESaveGameControlState, int(*)(LPVOID, const bool), LPVOID) {}
void C4JStorage::SetSaveDisabled(bool b)             { s_bSaveDisabled = b; }
bool C4JStorage::GetSaveDisabled()                   { return s_bSaveDisabled; }
unsigned int C4JStorage::GetSaveSize()               { return s_uiSaveSize; }

void C4JStorage::GetSaveData(void* pvData, unsigned int* puiBytes)
{
    if (puiBytes) *puiBytes = s_uiSaveSize;
    if (pvData && s_pSaveData && s_uiSaveSize)
        memcpy(pvData, s_pSaveData, s_uiSaveSize);
}

PVOID C4JStorage::AllocateSaveData(unsigned int uiBytes)
{
    free(s_pSaveData);
    s_pSaveData = (BYTE*)malloc(uiBytes);
    s_uiSaveSize = uiBytes;
    return s_pSaveData;
}

void C4JStorage::SetSaveImages(PBYTE, DWORD, PBYTE, DWORD, PBYTE, DWORD) {}

C4JStorage::ESaveGameState C4JStorage::SaveSaveData(int(*Func)(LPVOID, const bool), LPVOID lpParam)
{
    bool ok = false;
    if (s_pSaveData && s_uiSaveSize && s_szSaveTitle[0] && s_saveDir[0])
    {
        char path[MAX_PATH];
        snprintf(path, sizeof(path), "%s\\%s.dat", s_saveDir, s_szSaveTitle);
        HANDLE h = CreateFileA(path, GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE)
        {
            DWORD written = 0;
            WriteFile(h, s_pSaveData, s_uiSaveSize, &written, nullptr);
            CloseHandle(h);
            ok = (written == s_uiSaveSize);
        }
    }
    if (Func) Func(lpParam, ok);
    return ESaveGame_Idle;
}

void C4JStorage::CopySaveDataToNewSave(PBYTE, DWORD, WCHAR*, int(*Func)(LPVOID, bool), LPVOID lpParam)
{
    if (Func) Func(lpParam, false);
}

void C4JStorage::SetSaveDeviceSelected(unsigned int, bool) {}
bool C4JStorage::GetSaveDeviceSelected(unsigned int) { return true; }

C4JStorage::ESaveGameState C4JStorage::DoesSaveExist(bool* pbExists)
{
    if (pbExists && s_szSaveTitle[0] && s_saveDir[0])
    {
        char path[MAX_PATH];
        snprintf(path, sizeof(path), "%s\\%s.dat", s_saveDir, s_szSaveTitle);
        *pbExists = (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES);
    }
    else if (pbExists)
    {
        *pbExists = false;
    }
    return ESaveGame_Idle;
}

bool C4JStorage::EnoughSpaceForAMinSaveGame() { return true; }
void C4JStorage::SetSaveMessageVPosition(float) {}

// --- Enumerate saves ---

C4JStorage::ESaveGameState C4JStorage::GetSavesInfo(int /*iPad*/,
    int(*Func)(LPVOID, SAVE_DETAILS*, const bool), LPVOID lpParam, char* /*pszSavePackName*/)
{
    // Free previous results
    free(s_pSaveInfoArray);
    s_pSaveInfoArray = nullptr;
    s_saveDetails.iSaveC    = 0;
    s_saveDetails.SaveInfoA = nullptr;

    if (!s_saveDir[0])
    {
        if (Func) Func(lpParam, &s_saveDetails, false);
        return ESaveGame_Idle;
    }

    char pattern[MAX_PATH];
    snprintf(pattern, sizeof(pattern), "%s\\*.dat", s_saveDir);

    // Count matching files
    int count = 0;
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA(pattern, &fd);
    if (hFind != INVALID_HANDLE_VALUE)
    {
        do { ++count; } while (FindNextFileA(hFind, &fd));
        FindClose(hFind);
    }

    if (count > 0)
    {
        s_pSaveInfoArray = (SAVE_INFO*)calloc(count, sizeof(SAVE_INFO));
        int i = 0;
        hFind = FindFirstFileA(pattern, &fd);
        if (hFind != INVALID_HANDLE_VALUE)
        {
            do
            {
                SAVE_INFO& si = s_pSaveInfoArray[i++];
                strncpy_s(si.UTF8SaveFilename, fd.cFileName, _TRUNCATE);
                strncpy_s(si.UTF8SaveTitle,    fd.cFileName, _TRUNCATE);
                // Strip the .dat extension from the displayed title
                char* dot = strrchr(si.UTF8SaveTitle, '.');
                if (dot) *dot = '\0';
                si.metaData.dataSize      = fd.nFileSizeLow;
                si.metaData.modifiedTime  = 0;
                si.metaData.thumbnailSize = 0;
                si.thumbnailData = nullptr;
            }
            while (FindNextFileA(hFind, &fd) && i < count);
            FindClose(hFind);
        }
        s_saveDetails.iSaveC    = i;
        s_saveDetails.SaveInfoA = s_pSaveInfoArray;
    }

    if (Func) Func(lpParam, &s_saveDetails, false);
    return ESaveGame_Idle;
}

PSAVE_DETAILS C4JStorage::ReturnSavesInfo() { return &s_saveDetails; }

void C4JStorage::ClearSavesInfo()
{
    free(s_pSaveInfoArray);
    s_pSaveInfoArray = nullptr;
    s_saveDetails.iSaveC    = 0;
    s_saveDetails.SaveInfoA = nullptr;
}

C4JStorage::ESaveGameState C4JStorage::LoadSaveDataThumbnail(PSAVE_INFO /*pSaveInfo*/,
    int(*Func)(LPVOID, PBYTE, DWORD), LPVOID lpParam)
{
    // No thumbnail support — call back with null data
    if (Func) Func(lpParam, nullptr, 0);
    return ESaveGame_GetSaveThumbnail;
}

void C4JStorage::GetSaveCacheFileInfo(DWORD, XCONTENT_DATA& xcd)      { memset(&xcd, 0, sizeof(xcd)); }
void C4JStorage::GetSaveCacheFileInfo(DWORD, PBYTE* pp, DWORD* pdw)
{
    if (pp)  *pp  = nullptr;
    if (pdw) *pdw = 0;
}

C4JStorage::ESaveGameState C4JStorage::LoadSaveData(PSAVE_INFO pSaveInfo,
    int(*Func)(LPVOID, const bool, const bool), LPVOID lpParam)
{
    bool ok = false;
    if (pSaveInfo && s_saveDir[0])
    {
        char path[MAX_PATH];
        BuildSavePath(path, sizeof(path), pSaveInfo->UTF8SaveFilename);

        HANDLE h = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE)
        {
            LARGE_INTEGER sz = {};
            GetFileSizeEx(h, &sz);
            DWORD fileSize = (DWORD)sz.QuadPart;

            free(s_pSaveData);
            s_pSaveData  = (BYTE*)malloc(fileSize);
            s_uiSaveSize = fileSize;

            DWORD read = 0;
            ReadFile(h, s_pSaveData, fileSize, &read, nullptr);
            CloseHandle(h);
            ok = (read == fileSize);

            // Restore title from the loaded save info
            strncpy_s(s_szSaveTitle, pSaveInfo->UTF8SaveTitle, _TRUNCATE);
            MultiByteToWideChar(CP_UTF8, 0, s_szSaveTitle, -1, s_wchSaveTitle, 256);
        }
    }
    if (Func) Func(lpParam, ok, false);
    return ESaveGame_Idle;
}

C4JStorage::ESaveGameState C4JStorage::DeleteSaveData(PSAVE_INFO pSaveInfo,
    int(*Func)(LPVOID, const bool), LPVOID lpParam)
{
    bool ok = false;
    if (pSaveInfo && s_saveDir[0])
    {
        char path[MAX_PATH];
        BuildSavePath(path, sizeof(path), pSaveInfo->UTF8SaveFilename);
        ok = (DeleteFileA(path) != FALSE);
    }
    if (Func) Func(lpParam, ok);
    return ESaveGame_Idle;
}

// --- DLC (none available on PC) ---

void C4JStorage::RegisterMarketplaceCountsCallback(int(*)(LPVOID, DLC_TMS_DETAILS*, int), LPVOID) {}
void C4JStorage::SetDLCPackageRoot(char*) {}

C4JStorage::EDLCStatus C4JStorage::GetDLCOffers(int iPad,
    int(*Func)(LPVOID, int, DWORD, int), LPVOID lpParam, DWORD)
{
    if (Func) Func(lpParam, 0, 0, iPad);
    return EDLC_Idle;
}

DWORD C4JStorage::CancelGetDLCOffers()  { return 0; }
void  C4JStorage::ClearDLCOffers()      {}

XMARKETPLACE_CONTENTOFFER_INFO& C4JStorage::GetOffer(DWORD)
{
    static XMARKETPLACE_CONTENTOFFER_INFO s = {};
    return s;
}

int   C4JStorage::GetOfferCount()                                              { return 0; }
DWORD C4JStorage::InstallOffer(int, __uint64*, int(*)(LPVOID, int, int), LPVOID, bool) { return 0; }
DWORD C4JStorage::GetAvailableDLCCount(int)                                    { return 0; }

C4JStorage::EDLCStatus C4JStorage::GetInstalledDLC(int iPad,
    int(*Func)(LPVOID, int, int), LPVOID lpParam)
{
    if (Func) Func(lpParam, 0, iPad);
    return EDLC_Idle;
}

XCONTENT_DATA& C4JStorage::GetDLC(DWORD)
{
    static XCONTENT_DATA s = {};
    return s;
}

DWORD C4JStorage::MountInstalledDLC(int, DWORD, int(*)(LPVOID, int, DWORD, DWORD), LPVOID, LPCSTR) { return 0; }
DWORD C4JStorage::UnmountInstalledDLC(LPCSTR)                                             { return 0; }
void  C4JStorage::GetMountedDLCFileList(const char*, std::vector<std::string>&)            {}
std::string C4JStorage::GetMountedPath(std::string)                                        { return ""; }

// --- TMS / TMS++ (not used on PC) ---

C4JStorage::ETMSStatus C4JStorage::ReadTMSFile(int, eGlobalStorage, eTMS_FileType,
    WCHAR*, BYTE**, DWORD*, int(*)(LPVOID, WCHAR*, int, bool, int), LPVOID, int)
{ return ETMSStatus_Idle; }

bool C4JStorage::WriteTMSFile(int, eGlobalStorage, WCHAR*, BYTE*, DWORD) { return false; }
bool C4JStorage::DeleteTMSFile(int, eGlobalStorage, WCHAR*)               { return false; }
void C4JStorage::StoreTMSPathName(WCHAR*)                                  {}

C4JStorage::ETMSStatus C4JStorage::TMSPP_ReadFile(int, eGlobalStorage, eTMS_FILETYPEVAL,
    LPCSTR, int(*)(LPVOID, int, int, PTMSPP_FILEDATA, LPCSTR), LPVOID, int)
{ return ETMSStatus_Idle; }

// --- CRC32 ---

unsigned int C4JStorage::CRC(unsigned char* buf, int len)
{
    // Standard CRC-32 (IEEE 802.3 polynomial, reflected)
    static unsigned int table[256];
    static bool inited = false;
    if (!inited)
    {
        for (unsigned int i = 0; i < 256; ++i)
        {
            unsigned int c = i;
            for (int j = 0; j < 8; ++j)
                c = (c & 1) ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            table[i] = c;
        }
        inited = true;
    }
    unsigned int crc = 0xFFFFFFFFu;
    for (int i = 0; i < len; ++i)
        crc = table[(crc ^ buf[i]) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

// Global singleton
C4JStorage StorageManager;
