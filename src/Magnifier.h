#pragma once
#include <windows.h>
#include <magnification.h>
#include "Config.h"

struct MagnifierData {
    HWND hwndMag = nullptr;
    HWND hwndHost = nullptr;

    // false = hidden (zoom off), true = showing the magnified overlay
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

bool InitializeMagnifier(MagnifierData& data, HWND hwndHost);
void UpdateMagnifierContent(MagnifierData& data);
void SetZoomActive(MagnifierData& data, bool active);
void ToggleZoom(MagnifierData& data);
void UpdateMagnifierPosition(MagnifierData& data);
void CalculateSourceRect(MagnifierData& data);
void CalculateInitialAdjustment(MagnifierData& data);
void CleanupMagnifier(MagnifierData& data);