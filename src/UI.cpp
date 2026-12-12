#include "UI.h"
#include <windows.h>
#include <shlwapi.h>
#include <stdio.h>
#include <wchar.h>
#include <cwchar>

#pragma comment(lib, "shlwapi.lib")

HICON LoadCustomIcon() {
    WCHAR iconPath[MAX_PATH];
    GetModuleFileName(NULL, iconPath, MAX_PATH);
    PathRemoveFileSpec(iconPath);
    PathAppend(iconPath, L"reticle.ico");

    HICON hIcon = (HICON)LoadImage(
        NULL, iconPath, IMAGE_ICON,
        0, 0, LR_LOADFROMFILE | LR_DEFAULTSIZE | LR_SHARED
    );

    if (!hIcon) {
        hIcon = LoadIcon(NULL, IDI_APPLICATION);
    }

    return hIcon;
}

void ShowAlreadyRunningMessage() {
    MessageBox(NULL,
        L"Magnifier+ is already running.\n\n"
        L"Only one instance of the application can run at a time.\n"
        L"Check your system tray for the running instance.",
        L"Magnifier+ Already Running",
        MB_OK | MB_ICONINFORMATION);
}

void ShowStartupInfo(int windowWidth, int windowHeight, bool circularMode,
    bool mouseTracking, float magnification,
    int horizontalOffset, int verticalOffset, int moveStep, int refreshRate,
    const HotkeyBinding& toggleHotkey, const HotkeyBinding& moveModifier) {

    WCHAR path[MAX_PATH];
    GetModuleFileName(NULL, path, MAX_PATH);
    PathRemoveFileSpec(path);
    PathAppend(path, L"MagnifierPlus.ini");

    WCHAR triggerText[96];
    FormatHotkeyBinding(toggleHotkey, triggerText, 96);

    WCHAR moveText[96];
    if (moveModifier.modifierKind == HotkeyNone) {
        wcscpy_s(moveText, L"(none)");
    }
    else {
        FormatHotkeyBinding(moveModifier, moveText, 96);
    }

    WCHAR zoomText[32];
    _snwprintf_s(zoomText, 32, _TRUNCATE, L"%.2fx", magnification);

    WCHAR message[1400];
    _snwprintf_s(message, 1400, _TRUNCATE,
        L"Magnifier+ Initialized\n\n"
        L"Configuration File:\n%s\n\n"
        L"Current Settings:\n"
        L"- Window Size: %dx%d pixels\n"
        L"- Window Shape: %s\n"
        L"- Tracking Mode: %s\n"
        L"- Magnification: %s\n"
        L"- Manual Offsets: %dH, %dV steps\n"
        L"- Move Step Size: %d pixels\n"
        L"- Refresh Rate: %d FPS\n\n"
        L"Controls:\n"
        L"1. %s: Toggle zoom on/off\n"
        L"2. %s + Arrows: Move view\n"
        L"3. Right-click tray icon: Exit",
        path, windowWidth, windowHeight,
        circularMode ? L"Circle" : L"Square",
        mouseTracking ? L"Mouse" : L"Screen Center",
        zoomText,
        horizontalOffset, verticalOffset,
        moveStep, refreshRate,
        triggerText,
        moveText);

    MessageBox(NULL, message, L"Magnifier+ Ready", MB_OK | MB_ICONINFORMATION);
}

void InitializeTrayIcon(UIData& uiData, HWND hwnd) {
    uiData.nid.cbSize = sizeof(uiData.nid);
    uiData.nid.hWnd = hwnd;
    uiData.nid.uID = 1;
    uiData.nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    uiData.nid.uCallbackMessage = WM_USER + 1;
    uiData.nid.hIcon = LoadCustomIcon();
    wcscpy_s(uiData.nid.szTip, L"Magnifier+ (Right-click to exit)");
    Shell_NotifyIcon(NIM_ADD, &uiData.nid);
}

void CleanupTrayIcon(UIData& uiData) {
    Shell_NotifyIcon(NIM_DELETE, &uiData.nid);
}