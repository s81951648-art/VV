// target: win32 dll (x86)
// deps: Windows SDK (windows.h)
// params: toggle key VK_P (0x50)

#include <windows.h>
#include <atomic>

namespace {

std::atomic<bool> g_running{true};
std::atomic<bool> g_menu_open{false};
HMODULE g_module = nullptr;

LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    switch (msg) {
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);

            HBRUSH bg = CreateSolidBrush(RGB(18, 22, 28));
            FillRect(hdc, &rc, bg);
            DeleteObject(bg);

            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(220, 230, 240));
            const char* title = "OVERLAY MENU [KEY: P]";
            DrawTextA(hdc, title, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wparam, lparam);
    }
}

DWORD WINAPI OverlayThread(LPVOID) {
    const char* class_name = "MeridianOverlayClass32";

    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = OverlayWndProc;
    wc.hInstance = g_module;
    wc.lpszClassName = class_name;
    RegisterClassExA(&wc);

    HWND hwnd = CreateWindowExA(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        class_name,
        "Overlay",
        WS_POPUP,
        100, 100, 320, 180,
        nullptr, nullptr, g_module, nullptr
    );

    bool prev_key_down = false;
    MSG msg{};

    while (g_running.load()) {
        bool key_down = (GetAsyncKeyState('P') & 0x8000) != 0;
        if (key_down && !prev_key_down && hwnd) {
            bool next_state = !g_menu_open.load();
            g_menu_open.store(next_state);
            ShowWindow(hwnd, next_state ? SW_SHOW : SW_HIDE);
            InvalidateRect(hwnd, nullptr, TRUE);
        }
        prev_key_down = key_down;

        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                g_running.store(false);
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }

        Sleep(15);
    }

    if (hwnd) {
        DestroyWindow(hwnd);
    }
    UnregisterClassA(class_name, g_module);
    return 0;
}

} // namespace

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ul_reason_for_call, LPVOID) {
    if (ul_reason_for_call == DLL_PROCESS_ATTACH) {
        g_module = hModule;
        DisableThreadLibraryCalls(hModule);
        HANDLE thread = CreateThread(nullptr, 0, OverlayThread, nullptr, 0, nullptr);
        if (thread) {
            CloseHandle(thread);
        }
    } else if (ul_reason_for_call == DLL_PROCESS_DETACH) {
        g_running.store(false);
    }
    return TRUE;
}
