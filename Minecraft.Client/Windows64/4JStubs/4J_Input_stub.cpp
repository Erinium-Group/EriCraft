// Real keyboard + mouse implementation of C_4JInput for Windows64.
// Replaces the VS2012 prebuilt 4J_Input_d.lib.
#include "stdafx.h"

// Resource IDs for the keyboard input dialog (defined in Windows64/Resource.h)
#ifndef IDD_SEED
#define IDD_SEED  200
#define IDC_EDIT  201
#endif

// Globals from Windows64_Minecraft.cpp
extern HWND      g_hWnd;
extern HINSTANCE hMyInst;
extern void elog(const char* msg);

// --------------------------------------------------------------------------
// Internal state
// --------------------------------------------------------------------------
static unsigned int  s_actionMaps[3][256]; // [MAP_STYLE][action] = button bitmask
static unsigned char s_padMap[4];          // active MAP_STYLE per pad
static unsigned int  s_curr;               // current frame bitmask (all pads share kbd/mouse)
static unsigned int  s_prev;               // previous frame bitmask
static float         s_lx, s_ly;           // left stick analog  (WASD → -1..1)
static float         s_rx, s_ry;           // right stick analog (mouse delta → -1..1)
static float         s_sensitivity;        // mouse look sensitivity multiplier
static bool          s_menuDisplayed;      // when true, cursor is free (no mouse capture)
static FLOAT         s_idleTimer;          // seconds since last input (always 0 for kbd/mouse)
static wchar_t       s_keyboardResult[256];

// --------------------------------------------------------------------------
// VK_* → _360_JOY_BUTTON_* mapping table
// A keyboard key can contribute multiple button bits simultaneously.
// --------------------------------------------------------------------------
struct { int vk; unsigned int bits; } static const s_vkTable[] =
{
    // Confirm / A button
    { VK_SPACE,    _360_JOY_BUTTON_A },
    { VK_RETURN,   _360_JOY_BUTTON_A },
    // Cancel / B button + Start (Escape acts as both B and Pause)
    { VK_ESCAPE,   _360_JOY_BUTTON_B | _360_JOY_BUTTON_START },
    { VK_BACK,     _360_JOY_BUTTON_B },
    // Y button (inventory / tab)
    { VK_TAB,      _360_JOY_BUTTON_Y },
    // X button (crafting / F)
    { 'F',         _360_JOY_BUTTON_X },
    // Shoulder buttons → E (right scroll / RB), Q (left scroll / LB)
    { 'E',         _360_JOY_BUTTON_RB },
    { 'Q',         _360_JOY_BUTTON_LB },
    // Scroll-wheel emulation handled separately in Tick() via WM_MOUSEWHEEL
    // Sneak → RTHUMB (right stick click)
    { VK_LSHIFT,   _360_JOY_BUTTON_RTHUMB },
    { VK_RSHIFT,   _360_JOY_BUTTON_RTHUMB },
    // Toggle 3rd person → LTHUMB (left stick click)
    { 'Z',         _360_JOY_BUTTON_LTHUMB },
    { VK_MBUTTON,  _360_JOY_BUTTON_LTHUMB },
    // WASD → left stick directions
    { 'W',         _360_JOY_BUTTON_LSTICK_UP },
    { 'S',         _360_JOY_BUTTON_LSTICK_DOWN },
    { 'A',         _360_JOY_BUTTON_LSTICK_LEFT },
    { 'D',         _360_JOY_BUTTON_LSTICK_RIGHT },
    // Arrow keys → dpad AND left stick (for menu navigation)
    { VK_UP,       _360_JOY_BUTTON_DPAD_UP    | _360_JOY_BUTTON_LSTICK_UP },
    { VK_DOWN,     _360_JOY_BUTTON_DPAD_DOWN  | _360_JOY_BUTTON_LSTICK_DOWN },
    { VK_LEFT,     _360_JOY_BUTTON_DPAD_LEFT  | _360_JOY_BUTTON_LSTICK_LEFT },
    { VK_RIGHT,    _360_JOY_BUTTON_DPAD_RIGHT | _360_JOY_BUTTON_LSTICK_RIGHT },
    // Mouse buttons: handled via Iggy mouse events in UIController (not gamepad bitmask)
    // Debug / game info → BACK
    { VK_F3,       _360_JOY_BUTTON_BACK },
};
static const int s_vkTableCount = (int)(sizeof(s_vkTable) / sizeof(s_vkTable[0]));

// --------------------------------------------------------------------------
// Dialog proc for RequestKeyboard (modal text entry)
// --------------------------------------------------------------------------
static UINT    s_dlgMaxChars;
static wchar_t s_dlgTitle[256];
static wchar_t s_dlgDefault[256];

static INT_PTR CALLBACK InputDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_INITDIALOG:
        SetWindowTextW(hDlg, s_dlgTitle);
        SetDlgItemTextW(hDlg, IDC_EDIT, s_dlgDefault);
        SendDlgItemMessageW(hDlg, IDC_EDIT, EM_SETLIMITTEXT, s_dlgMaxChars, 0);
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
        {
            GetDlgItemTextW(hDlg, IDC_EDIT, s_keyboardResult, 255);
            s_keyboardResult[255] = L'\0';
            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        if (LOWORD(wParam) == IDCANCEL)
        {
            s_keyboardResult[0] = L'\0';
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        break;
    }
    return FALSE;
}

// --------------------------------------------------------------------------
// C_4JInput methods
// --------------------------------------------------------------------------

void C_4JInput::Initialise(int /*iInputStateC*/, unsigned char /*ucMapC*/,
                            unsigned char /*ucActionC*/, unsigned char /*ucMenuActionC*/)
{
    memset(s_actionMaps, 0, sizeof(s_actionMaps));
    memset(s_padMap, 0, sizeof(s_padMap));
    s_curr = s_prev = 0;
    s_lx = s_ly = s_rx = s_ry = 0.0f;
    s_sensitivity = 1.0f;
    s_menuDisplayed = true;  // Start in menu mode (cursor visible)
    s_idleTimer = 0.0f;
    memset(s_keyboardResult, 0, sizeof(s_keyboardResult));

    // Show cursor by default - we start in a menu
    while (ShowCursor(TRUE) < 0) {}
}

void C_4JInput::Tick()
{
    s_prev = s_curr;
    s_curr = 0;
    s_lx = s_ly = 0.0f;

    // --- Keyboard → bitmask ---
    for (int i = 0; i < s_vkTableCount; ++i)
    {
        if (GetAsyncKeyState(s_vkTable[i].vk) & 0x8000)
            s_curr |= s_vkTable[i].bits;
    }

    // --- Left stick analog from WASD ---
    if (GetAsyncKeyState('D') & 0x8000) s_lx += 1.0f;
    if (GetAsyncKeyState('A') & 0x8000) s_lx -= 1.0f;
    if (GetAsyncKeyState('W') & 0x8000) s_ly += 1.0f;
    if (GetAsyncKeyState('S') & 0x8000) s_ly -= 1.0f;

    // --- Mouse wheel → LB / RB ---
    MSG wmsg;
    while (PeekMessage(&wmsg, nullptr, WM_MOUSEWHEEL, WM_MOUSEWHEEL, PM_REMOVE))
    {
        int delta = GET_WHEEL_DELTA_WPARAM(wmsg.wParam);
        if (delta > 0) s_curr |= _360_JOY_BUTTON_LB; // scroll up   = left scroll
        if (delta < 0) s_curr |= _360_JOY_BUTTON_RB; // scroll down = right scroll
    }

    // --- Mouse look: delta from window centre ---
    s_rx = 0.0f;
    s_ry = 0.0f;
    if (g_hWnd && !s_menuDisplayed && GetForegroundWindow() == g_hWnd)
    {
        RECT rc;
        GetClientRect(g_hWnd, &rc);
        int halfW = (rc.right  - rc.left) / 2;
        int halfH = (rc.bottom - rc.top)  / 2;
        POINT screenCenter = { rc.left + halfW, rc.top + halfH };
        ClientToScreen(g_hWnd, &screenCenter);

        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(g_hWnd, &pt);

        float dx = (float)(pt.x - halfW);
        float dy = (float)(pt.y - halfH);

        if (halfW > 0) s_rx = dx / (float)halfW * s_sensitivity;
        if (halfH > 0) s_ry = dy / (float)halfH * s_sensitivity;

        // Clamp to [-1, 1]
        if (s_rx >  1.0f) s_rx =  1.0f;
        if (s_rx < -1.0f) s_rx = -1.0f;
        if (s_ry >  1.0f) s_ry =  1.0f;
        if (s_ry < -1.0f) s_ry = -1.0f;

        // Re-centre the cursor
        SetCursorPos(screenCenter.x, screenCenter.y);

        // Digital RSTICK bits from mouse movement
        const float THRESH = 0.04f;
        if (s_rx >  THRESH) s_curr |= _360_JOY_BUTTON_RSTICK_RIGHT;
        if (s_rx < -THRESH) s_curr |= _360_JOY_BUTTON_RSTICK_LEFT;
        if (s_ry >  THRESH) s_curr |= _360_JOY_BUTTON_RSTICK_DOWN;
        if (s_ry < -THRESH) s_curr |= _360_JOY_BUTTON_RSTICK_UP;
    }

    // Idle timer: always 0 for keyboard/mouse (no concept of idle)
    s_idleTimer = 0.0f;

    // Debug: log first few new button presses
    static int s_tickLogCount = 0;
    unsigned int newPress = s_curr & ~s_prev;
    if (newPress && s_tickLogCount < 10)
    {
        char buf[128];
        sprintf_s(buf, "[INPUT] Tick: s_curr=0x%08X newPress=0x%08X", s_curr, newPress);
        elog(buf);
        s_tickLogCount++;
    }
}

void C_4JInput::SetDeadzoneAndMovementRange(unsigned int, unsigned int) {}

void C_4JInput::SetGameJoypadMaps(unsigned char ucMap, unsigned char ucAction, unsigned int uiVal)
{
    if (ucMap < 3) s_actionMaps[ucMap][ucAction] = uiVal;
}

unsigned int C_4JInput::GetGameJoypadMaps(unsigned char ucMap, unsigned char ucAction)
{
    return (ucMap < 3) ? s_actionMaps[ucMap][ucAction] : 0;
}

void C_4JInput::SetJoypadMapVal(int iPad, unsigned char ucMap)
{
    if (iPad >= 0 && iPad < 4) s_padMap[iPad] = (ucMap < 3) ? ucMap : 0;
}

unsigned char C_4JInput::GetJoypadMapVal(int iPad)
{
    return (iPad >= 0 && iPad < 4) ? s_padMap[iPad] : 0;
}

void C_4JInput::SetJoypadSensitivity(int /*iPad*/, float fSensitivity)
{
    if (fSensitivity > 0.0f) s_sensitivity = fSensitivity;
}

// Returns the bitmask for a given action using the pad's current map.
// ucAction == 255 means "any / all buttons".
static unsigned int GetActionMask(int iPad, unsigned char ucAction)
{
    if (ucAction == 255) return 0xFFFFFFFFu;
    unsigned char map = (iPad >= 0 && iPad < 4) ? s_padMap[iPad] : 0;
    return s_actionMaps[map][ucAction];
}

unsigned int C_4JInput::GetValue(int iPad, unsigned char ucAction, bool /*bRepeat*/)
{
    unsigned int mask = GetActionMask(iPad, ucAction);
    return (s_curr & mask) ? 0xFFFF : 0;
}

bool C_4JInput::ButtonDown(int iPad, unsigned char ucAction)
{
    unsigned int mask = GetActionMask(iPad, ucAction);
    return (s_curr & mask) != 0;
}

bool C_4JInput::ButtonPressed(int iPad, unsigned char ucAction)
{
    if (ucAction == 255)
        return (s_curr & ~s_prev) != 0; // any NEW button this frame
    unsigned int mask = GetActionMask(iPad, ucAction);
    bool result = (!(s_prev & mask)) && ((s_curr & mask) != 0);
    return result;
}

bool C_4JInput::ButtonReleased(int iPad, unsigned char ucAction)
{
    if (ucAction == 255)
        return (s_prev & ~s_curr) != 0; // any button released this frame
    unsigned int mask = GetActionMask(iPad, ucAction);
    return ((s_prev & mask) != 0) && (!(s_curr & mask));
}

void C_4JInput::SetJoypadStickAxisMap(int, unsigned int, unsigned int) {}
void C_4JInput::SetJoypadStickTriggerMap(int, unsigned int, unsigned int) {}
void C_4JInput::SetKeyRepeatRate(float, float) {}
void C_4JInput::SetDebugSequence(const char*, int(*)(LPVOID), LPVOID) {}

FLOAT C_4JInput::GetIdleSeconds(int) { return s_idleTimer; }

bool C_4JInput::IsPadConnected(int iPad) { return iPad == 0; }

float C_4JInput::GetJoypadStick_LX(int, bool) { return s_lx; }
float C_4JInput::GetJoypadStick_LY(int, bool) { return s_ly; }
float C_4JInput::GetJoypadStick_RX(int, bool) { return s_rx; }
float C_4JInput::GetJoypadStick_RY(int, bool) { return s_ry; }

unsigned char C_4JInput::GetJoypadLTrigger(int, bool)
{
    return 0; // Mouse buttons handled via Iggy mouse events
}

unsigned char C_4JInput::GetJoypadRTrigger(int, bool)
{
    return 0; // Mouse buttons handled via Iggy mouse events
}

void C_4JInput::SetMenuDisplayed(int /*iPad*/, bool bVal)
{
    s_menuDisplayed = bVal;
    if (bVal)
    {
        // Show cursor in menus
        while (ShowCursor(TRUE) < 0) {}
    }
    else
    {
        // Hide cursor during gameplay
        while (ShowCursor(FALSE) >= 0) {}
    }
}

EKeyboardResult C_4JInput::RequestKeyboard(LPCWSTR Title, LPCWSTR Text, DWORD /*dwPad*/,
    UINT uiMaxChars, int(*Func)(LPVOID, const bool), LPVOID lpParam, C_4JInput::EKeyboardMode /*eMode*/)
{
    wcsncpy_s(s_dlgTitle,   256, Title ? Title : L"Enter text", _TRUNCATE);
    wcsncpy_s(s_dlgDefault, 256, Text  ? Text  : L"",           _TRUNCATE);
    s_dlgMaxChars = (uiMaxChars > 0 && uiMaxChars < 255) ? uiMaxChars : 255;

    // Show cursor while the dialog is up
    while (ShowCursor(TRUE) < 0) {}

    INT_PTR res = DialogBoxW(hMyInst, MAKEINTRESOURCEW(IDD_SEED), g_hWnd,
                             reinterpret_cast<DLGPROC>(InputDlgProc));

    // Restore cursor visibility
    if (!s_menuDisplayed)
        while (ShowCursor(FALSE) >= 0) {}

    bool bAccepted = (res == IDOK);
    if (Func) Func(lpParam, bAccepted);
    return bAccepted ? EKeyboard_ResultAccept : EKeyboard_Cancelled;
}

void C_4JInput::GetText(uint16_t* UTF16String)
{
    if (!UTF16String) return;
    const wchar_t* src = s_keyboardResult;
    while (*src)
        *UTF16String++ = (uint16_t)*src++;
    *UTF16String = 0;
}

bool C_4JInput::VerifyStrings(WCHAR**, int, int(*)(LPVOID, STRING_VERIFY_RESPONSE*), LPVOID) { return true; }
void C_4JInput::CancelQueuedVerifyStrings(int(*)(LPVOID, STRING_VERIFY_RESPONSE*), LPVOID) {}
void C_4JInput::CancelAllVerifyInProgress() {}

// Global singleton
C_4JInput InputManager;
