#pragma once
#include <windows.h>
#include <magnification.h>
#include "Config.h"

constexpr UINT_PTR kRefreshTimerId = 1;
constexpr wchar_t kOverlayWindowClass[] = L"MagnifierOverlayWindowClass";

struct MagnifierData {
    HINSTANCE hInstance = nullptr;
    HWND hwndControl = nullptr;    // Hidden control/tray window (owns refresh timer)
    HWND hwndHost = nullptr;       // Created on-demand while zoomActive is true
    HWND hwndMag = nullptr;        // Child WC_MAGNIFIER control, created on-demand
    bool magInitialized = false;   // Tracks MagInitialize / MagUninitialize balance

    // false = torn down (zero DWM/timer overhead), true = active overlay session
    bool zoomActive = false;

    POINT currentAdjustment = { 0, 0 };
    RECT sourceRect = { 0 };
    POINT lastMousePos = { 0, 0 };
    POINT lastWindowPos = { 0, 0 };
    bool windowPosValid = false;   // false until the overlay has been positioned once

    // Configuration
    int windowWidth = 0;
    int windowHeight = 0;
    float magnification = DEFAULT_MAGNIFICATION;
    int moveStep = 0;
    int horizontalOffset = 0;
    int verticalOffset = 0;
    int refreshRate = 60;
    bool mouseTracking = false;
    bool circularMode = false;
};

bool RegisterMagnifierOverlayClass(HINSTANCE hInstance);
void InitializeMagnifierController(MagnifierData& data, HINSTANCE hInstance, HWND hwndControl);
bool SetZoomActive(MagnifierData& data, bool active);
bool ToggleZoom(MagnifierData& data);
bool MoveMagnifierView(MagnifierData& data, UINT vk);
void UpdateMagnifierContent(MagnifierData& data);
void UpdateMagnifierPosition(MagnifierData& data);
void CalculateSourceRect(MagnifierData& data);
void CalculateInitialAdjustment(MagnifierData& data);
void CleanupMagnifier(MagnifierData& data);