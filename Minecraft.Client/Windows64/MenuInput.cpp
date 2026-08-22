#include "stdafx.h"
#include "MenuInput.h"

std::vector<MouseEvent> MenuInput::s_mouseQueue;
std::vector<KeyEvent>   MenuInput::s_keyQueue;
int MenuInput::s_mouseX = 0;
int MenuInput::s_mouseY = 0;
int MenuInput::s_clientW = 1920;
int MenuInput::s_clientH = 1080;

void MenuInput::HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_MOUSEMOVE:
        s_mouseX = (int)(short)LOWORD(lParam);
        s_mouseY = (int)(short)HIWORD(lParam);
        break;

    case WM_LBUTTONDOWN:
        s_mouseQueue.push_back({ (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), 0, true });
        break;
    case WM_LBUTTONUP:
        s_mouseQueue.push_back({ (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), 0, false });
        break;
    case WM_RBUTTONDOWN:
        s_mouseQueue.push_back({ (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), 1, true });
        break;
    case WM_RBUTTONUP:
        s_mouseQueue.push_back({ (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), 1, false });
        break;
    case WM_MBUTTONDOWN:
        s_mouseQueue.push_back({ (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), 2, true });
        break;
    case WM_MBUTTONUP:
        s_mouseQueue.push_back({ (int)(short)LOWORD(lParam), (int)(short)HIWORD(lParam), 2, false });
        break;

    case WM_SIZE:
    {
        RECT rc;
        GetClientRect(hWnd, &rc);
        s_clientW = rc.right - rc.left;
        s_clientH = rc.bottom - rc.top;
        if (s_clientW <= 0) s_clientW = 1;
        if (s_clientH <= 0) s_clientH = 1;
        break;
    }

    case WM_KEYDOWN:
        // Don't queue auto-repeat key events (bit 30 of lParam = previous key state)
        if (!(lParam & 0x40000000))
        {
            s_keyQueue.push_back({ 0, (int)wParam, true });
        }
        break;
    case WM_KEYUP:
        s_keyQueue.push_back({ 0, (int)wParam, false });
        break;
    case WM_CHAR:
        // Character input — merge with last key-down event if possible
        if (!s_keyQueue.empty() && s_keyQueue.back().down && s_keyQueue.back().character == 0)
        {
            s_keyQueue.back().character = (wchar_t)wParam;
        }
        else
        {
            s_keyQueue.push_back({ (wchar_t)wParam, 0, true });
        }
        break;
    }
}

int MenuInput::GetMouseX() { return s_mouseX; }
int MenuInput::GetMouseY() { return s_mouseY; }
int MenuInput::GetClientWidth()  { return s_clientW; }
int MenuInput::GetClientHeight() { return s_clientH; }

bool MenuInput::HasMouseEvent()
{
    return !s_mouseQueue.empty();
}

MouseEvent MenuInput::PopMouseEvent()
{
    MouseEvent evt = s_mouseQueue.front();
    s_mouseQueue.erase(s_mouseQueue.begin());
    return evt;
}

bool MenuInput::HasKeyEvent()
{
    return !s_keyQueue.empty();
}

KeyEvent MenuInput::PopKeyEvent()
{
    KeyEvent evt = s_keyQueue.front();
    s_keyQueue.erase(s_keyQueue.begin());
    return evt;
}
