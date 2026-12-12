#pragma once
#include <windows.h>
#include <shellapi.h>
#include "Input.h"

struct UIData {
    NOTIFYICONDATA nid = { 0 };
};

HICON LoadCustomIcon();
void ShowAlreadyRunningMessage();
void ShowStartupInfo(int windowWidth, int windowHeight, bool circularMode,
    bool mouseTracking, float magnification,
    int horizontalOffset, int verticalOffset, int moveStep, int refreshRate,
    const HotkeyBinding& toggleHotkey, const HotkeyBinding& moveModifier);
void InitializeTrayIcon(UIData& uiData, HWND hwnd);
void CleanupTrayIcon(UIData& uiData);