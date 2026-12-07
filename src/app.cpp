#include "app.h"
#include <atomic>
#include <string>
#include <windows.h>

namespace {
constexpr wchar_t kClassName[] = L"BedrockOffhandKeybindWindow";
constexpr wchar_t kWindowTitle[] = L"Offhand Keybind V2";

std::atomic<bool> g_running{true};
std::atomic<bool> g_enabled{true};
std::atomic<int> g_actionKey{'F'};
std::atomic<bool> g_menuVisible{false};
HWND g_window = nullptr;
HWND g_status = nullptr;
HWND g_keyButton = nullptr;
bool g_waitingForKey = false;
wchar_t g_configPath[MAX_PATH]{};

void BuildConfigPath() {
    wchar_t appData[MAX_PATH]{};
    DWORD n = GetEnvironmentVariableW(L"APPDATA", appData, MAX_PATH);
    if (n == 0 || n >= MAX_PATH) {
        wcscpy_s(appData, L".");
    }
    swprintf_s(g_configPath, L"%s\\BedrockOffhandKeybind\\settings.ini", appData);
}

void SaveConfig() {
    wchar_t folder[MAX_PATH]{};
    wcscpy_s(folder, g_configPath);
    wchar_t* slash = wcsrchr(folder, L'\\');
    if (slash) {
        *slash = L'\0';
        CreateDirectoryW(folder, nullptr);
    }
    wchar_t value[32]{};
    swprintf_s(value, L"%d", g_actionKey.load());
    WritePrivateProfileStringW(L"Settings", L"ActionKey", value, g_configPath);
    WritePrivateProfileStringW(L"Settings", L"Enabled",
        g_enabled.load() ? L"1" : L"0", g_configPath);
}

void LoadConfig() {
    BuildConfigPath();
    g_actionKey = GetPrivateProfileIntW(L"Settings", L"ActionKey", 'F', g_configPath);
    g_enabled = GetPrivateProfileIntW(L"Settings", L"Enabled", 1, g_configPath) != 0;
}

void UpdateLabels() {
    if (!g_window) return;
    wchar_t keyName[64] = L"Unknown";
    UINT scan = MapVirtualKeyW(static_cast<UINT>(g_actionKey.load()), MAPVK_VK_TO_VSC);
    LONG keyInfo = static_cast<LONG>(scan << 16);
    GetKeyNameTextW(keyInfo, keyName, 64);
    SetWindowTextW(g_keyButton, keyName);
    SetWindowTextW(g_status, g_enabled.load() ? L"Status: ENABLED" : L"Status: DISABLED");
}

void SendShiftLeftClick() {
    // Preserve the user's existing Shift state instead of releasing a physically-held Shift.
    const bool shiftAlreadyDown = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    INPUT inputs[3]{};
    UINT count = 0;

    if (!shiftAlreadyDown) {
        inputs[count].type = INPUT_KEYBOARD;
        inputs[count].ki.wVk = VK_SHIFT;
        ++count;
    }

    inputs[count].type = INPUT_MOUSE;
    inputs[count].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    ++count;

    inputs[count].type = INPUT_MOUSE;
    inputs[count].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    ++count;

    SendInput(count, inputs, sizeof(INPUT));

    if (!shiftAlreadyDown) {
        INPUT release{};
        release.type = INPUT_KEYBOARD;
        release.ki.wVk = VK_SHIFT;
        release.ki.dwFlags = KEYEVENTF_KEYUP;
        SendInput(1, &release, sizeof(INPUT));
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        CreateWindowW(L"STATIC", L"OFFHAND KEYBIND V2",
            WS_CHILD | WS_VISIBLE, 18, 14, 250, 24, hwnd, nullptr, nullptr, nullptr);
        g_status = CreateWindowW(L"STATIC", L"Status: ENABLED",
            WS_CHILD | WS_VISIBLE, 18, 48, 220, 22, hwnd, nullptr, nullptr, nullptr);
        CreateWindowW(L"STATIC", L"Action key:",
            WS_CHILD | WS_VISIBLE, 18, 84, 90, 24, hwnd, nullptr, nullptr, nullptr);
        g_keyButton = CreateWindowW(L"BUTTON", L"F",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 112, 80, 70, 28,
            hwnd, reinterpret_cast<HMENU>(1001), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Rebind",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 190, 80, 80, 28,
            hwnd, reinterpret_cast<HMENU>(1002), nullptr, nullptr);
        CreateWindowW(L"BUTTON", L"Enable / Disable",
            WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 18, 122, 130, 30,
            hwnd, reinterpret_cast<HMENU>(1003), nullptr, nullptr);
        CreateWindowW(L"STATIC", L"Action: Shift + Left Click (cursor position)",
            WS_CHILD | WS_VISIBLE, 18, 166, 280, 22, hwnd, nullptr, nullptr, nullptr);
        CreateWindowW(L"STATIC", L"Press K to hide/show this window",
            WS_CHILD | WS_VISIBLE, 18, 192, 260, 22, hwnd, nullptr, nullptr, nullptr);
        UpdateLabels();
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 1002:
            g_waitingForKey = true;
            SetWindowTextW(g_keyButton, L"Press key...");
            SetForegroundWindow(hwnd);
            SetFocus(hwnd); // Ensure the main window receives WM_KEYDOWN while rebinding.
            return 0;
        case 1003:
            g_enabled = !g_enabled.load();
            SaveConfig();
            UpdateLabels();
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (g_waitingForKey) {
            int key = static_cast<int>(wParam);
            if (key != VK_ESCAPE && key != VK_RETURN && key != VK_TAB && key != 'K') {
                g_actionKey = key;
                SaveConfig();
            }
            g_waitingForKey = false;
            UpdateLabels();
            return 0;
        }
        if (wParam == VK_ESCAPE) {
            ShowWindow(hwnd, SW_HIDE);
            g_menuVisible = false;
            return 0;
        }
        break;
    case WM_CLOSE:
        ShowWindow(hwnd, SW_HIDE);
        g_menuVisible = false;
        return 0;
    case WM_DESTROY:
        g_running = false;
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

void ToggleMenu() {
    if (!g_window) return;
    bool show = !g_menuVisible.load();
    g_menuVisible = show;
    ShowWindow(g_window, show ? SW_SHOW : SW_HIDE);
    if (show) {
        SetForegroundWindow(g_window);
    }
}
}

DWORD WINAPI AppThread(void* module) {
    LoadConfig();

    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = kClassName;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&wc);

    g_window = CreateWindowExW(
        WS_EX_TOOLWINDOW, kClassName, kWindowTitle,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT, 320, 270,
        nullptr, nullptr, wc.hInstance, nullptr);

    if (!g_window) return 1;
    ShowWindow(g_window, SW_HIDE);

    bool actionWasDown = false;
    bool menuWasDown = false;
    MSG msg{};

    while (g_running.load()) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                g_running = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        bool menuDown = (GetAsyncKeyState('K') & 0x8000) != 0;
        if (menuDown && !menuWasDown) ToggleMenu();
        menuWasDown = menuDown;

        int key = g_actionKey.load();
        bool actionDown = (GetAsyncKeyState(key) & 0x8000) != 0;
        if (g_enabled.load() && actionDown && !actionWasDown && !g_waitingForKey) {
            SendShiftLeftClick();
        }
        actionWasDown = actionDown;
        Sleep(2);
    }

    DestroyWindow(g_window);
    return 0;
}
