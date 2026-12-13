#include "Config.h"
#include "Magnifier.h"
#include "Input.h"
#include "UI.h"
#include <windows.h>
#include <tchar.h>
#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "Magnification.lib")

MagnifierData g_magnifierData;
InputData g_inputData;
UIData g_uiData;
HANDLE g_hMutex = NULL;

LRESULT CALLBACK ControlWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
    case WM_APP_TOGGLE_ZOOM: {
        bool active = ToggleZoom(g_magnifierData);
        NotifyInputZoomState(g_inputData, active);
        break;
    }

    case WM_APP_MOVE_VIEW:
        MoveMagnifierView(g_magnifierData, (UINT)wParam);
        break;

    case WM_TIMER:
        if (wParam == kRefreshTimerId) {
            if (g_magnifierData.mouseTracking) {
                ConsumeLatestMousePos(g_inputData, g_magnifierData.lastMousePos);
            }
            UpdateMagnifierContent(g_magnifierData);
        }
        break;

    case WM_DESTROY:
        CleanupInputHooks(g_inputData);
        CleanupTrayIcon(g_uiData);
        CleanupMagnifier(g_magnifierData);
        if (g_hMutex) {
            CloseHandle(g_hMutex);
            g_hMutex = NULL;
        }
        PostQuitMessage(0);
        break;

    case WM_USER + 1:
        if (lParam == WM_RBUTTONUP) DestroyWindow(hwnd);
        break;

    default:
        return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

int APIENTRY _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPTSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    g_hMutex = CreateMutex(NULL, TRUE, L"MagnifierPlusInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        ShowAlreadyRunningMessage();
        return 0;
    }

    LoadConfig(g_magnifierData, g_inputData);

    g_magnifierData.zoomActive = false; // Start idle (no Mag/DWM session)
    CalculateInitialAdjustment(g_magnifierData);
    CalculateSourceRect(g_magnifierData);

    // Show startup info BEFORE initializing hooks or windows
    ShowStartupInfo(g_magnifierData.windowWidth, g_magnifierData.windowHeight,
        g_magnifierData.circularMode, g_magnifierData.mouseTracking,
        g_magnifierData.magnification,
        g_magnifierData.horizontalOffset, g_magnifierData.verticalOffset,
        g_magnifierData.moveStep, g_magnifierData.refreshRate,
        g_inputData.toggleHotkey, g_inputData.moveModifier);

    WNDCLASS wcControl = { 0 };
    wcControl.lpfnWndProc = ControlWndProc;
    wcControl.hInstance = hInstance;
    wcControl.lpszClassName = L"MagnifierControlWindowClass";
    wcControl.hIcon = LoadCustomIcon();
    wcControl.hCursor = LoadCursor(NULL, IDC_ARROW);

    if (!RegisterClass(&wcControl) || !RegisterMagnifierOverlayClass(hInstance)) {
        MessageBox(NULL, L"Window registration failed!", L"Error", MB_ICONERROR);
        if (g_hMutex) {
            CloseHandle(g_hMutex);
            g_hMutex = NULL;
        }
        return -1;
    }

    // Hidden control window for the tray icon, async hotkey messages, and the
    // on-demand refresh timer. Never shown and never layered/topmost, so DWM
    // ignores it completely when zoom is off.
    HWND hwndControl = CreateWindowEx(
        0,
        L"MagnifierControlWindowClass",
        L"Magnifier+",
        WS_POPUP,
        0, 0, 0, 0,
        NULL, NULL, hInstance, NULL
    );

    if (!hwndControl) {
        MessageBox(NULL, L"Window creation failed!", L"Error", MB_ICONERROR);
        if (g_hMutex) {
            CloseHandle(g_hMutex);
            g_hMutex = NULL;
        }
        return -1;
    }

    InitializeMagnifierController(g_magnifierData, hInstance, hwndControl);
    InitializeInputHooks(g_inputData, hInstance, hwndControl, g_magnifierData.mouseTracking);
    InitializeTrayIcon(g_uiData, hwndControl);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}