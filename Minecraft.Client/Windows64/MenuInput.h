#pragma once
#include <vector>
#include <windows.h>

struct MouseEvent {
    int x, y;       // client coordinates
    int button;      // 0=left, 1=right, 2=middle
    bool down;       // true=press, false=release
};

struct KeyEvent {
    wchar_t character;  // Unicode character (from WM_CHAR), 0 if none
    int vkCode;         // Virtual key code (from WM_KEYDOWN/UP)
    bool down;          // true=press, false=release
};

class MenuInput {
public:
    // Call from WndProc to capture events
    static void HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

    // Current mouse position (client coords, updated every message)
    static int GetMouseX();
    static int GetMouseY();

    // Actual window client area dimensions (updated from WM_SIZE / GetClientRect)
    static int GetClientWidth();
    static int GetClientHeight();

    // Event queues (consumed by Screen::updateEvents)
    static bool HasMouseEvent();
    static MouseEvent PopMouseEvent();
    static bool HasKeyEvent();
    static KeyEvent PopKeyEvent();

private:
    static std::vector<MouseEvent> s_mouseQueue;
    static std::vector<KeyEvent>   s_keyQueue;
    static int s_mouseX, s_mouseY;
    static int s_clientW, s_clientH;
};
