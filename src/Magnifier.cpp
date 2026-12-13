#include "Magnifier.h"
#include "Config.h"
#include <windows.h>
#include <magnification.h>

namespace {

int SourceWidth(const MagnifierData& data) {
    int w = (int)(data.windowWidth / data.magnification + 0.5f);
    return w < 1 ? 1 : w;
}

int SourceHeight(const MagnifierData& data) {
    int h = (int)(data.windowHeight / data.magnification + 0.5f);
    return h < 1 ? 1 : h;
}

// Keeps the source rectangle inside the virtual desktop so the overlay never
// shows a black band when the cursor is close to a screen edge.
void ClampSourceRect(RECT& rect) {
    int vLeft = GetSystemMetrics(SM_XVIRTUALSCREEN);
    int vTop = GetSystemMetrics(SM_YVIRTUALSCREEN);
    int vRight = vLeft + GetSystemMetrics(SM_CXVIRTUALSCREEN);
    int vBottom = vTop + GetSystemMetrics(SM_CYVIRTUALSCREEN);

    int w = rect.right - rect.left;
    int h = rect.bottom - rect.top;

    if (rect.left < vLeft) { rect.left = vLeft; rect.right = rect.left + w; }
    if (rect.top < vTop) { rect.top = vTop; rect.bottom = rect.top + h; }
    if (rect.right > vRight) { rect.right = vRight; rect.left = rect.right - w; }
    if (rect.bottom > vBottom) { rect.bottom = vBottom; rect.top = rect.bottom - h; }
}

LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

void StopMagnifierSession(MagnifierData& data) {
    data.zoomActive = false;
    data.windowPosValid = false;

    if (data.hwndControl) {
        KillTimer(data.hwndControl, kRefreshTimerId);
    }

    // Strict teardown order: hide, destroy WC_MAGNIFIER child first, then the
    // host window, and only then call MagUninitialize() so DWM releases all
    // magnification resources cleanly when idle.
    if (data.hwndHost) {
        ShowWindow(data.hwndHost, SW_HIDE);
    }
    if (data.hwndMag) {
        DestroyWindow(data.hwndMag);
        data.hwndMag = nullptr;
    }
    if (data.hwndHost) {
        DestroyWindow(data.hwndHost);
        data.hwndHost = nullptr;
    }
    if (data.magInitialized) {
        MagUninitialize();
        data.magInitialized = false;
    }
}

bool StartMagnifierSession(MagnifierData& data) {
    if (!data.hInstance) return false;

    if (!data.magInitialized) {
        if (!MagInitialize()) {
            return false;
        }
        data.magInitialized = true;
    }

    int posX = 0;
    int posY = 0;
    if (data.mouseTracking) {
        GetCursorPos(&data.lastMousePos);
        posX = data.lastMousePos.x - data.windowWidth / 2;
        posY = data.lastMousePos.y - data.windowHeight / 2;
    }
    else {
        int screenLeft = GetSystemMetrics(SM_XVIRTUALSCREEN);
        int screenTop = GetSystemMetrics(SM_YVIRTUALSCREEN);
        int screenWidth = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        int screenHeight = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        posX = screenLeft + (screenWidth - data.windowWidth) / 2;
        posY = screenTop + (screenHeight - data.windowHeight) / 2;
    }

    data.hwndHost = CreateWindowEx(
        WS_EX_TOPMOST | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
        kOverlayWindowClass,
        L"Magnifier+",
        WS_POPUP,
        posX, posY,
        data.windowWidth, data.windowHeight,
        NULL, NULL, data.hInstance, NULL
    );

    if (!data.hwndHost) {
        StopMagnifierSession(data);
        return false;
    }

    // Required by the Magnification API for WS_EX_LAYERED host windows.
    SetLayeredWindowAttributes(data.hwndHost, 0, 255, LWA_ALPHA);

    data.hwndMag = CreateWindow(
        WC_MAGNIFIER, NULL,
        WS_CHILD | WS_VISIBLE,
        0, 0, data.windowWidth, data.windowHeight,
        data.hwndHost, NULL, data.hInstance, NULL
    );

    if (!data.hwndMag) {
        StopMagnifierSession(data);
        return false;
    }

    if (data.circularMode) {
        // SetWindowRgn takes ownership of the region; do not delete it later.
        HRGN hRegion = CreateEllipticRgn(0, 0, data.windowWidth, data.windowHeight);
        if (hRegion) SetWindowRgn(data.hwndHost, hRegion, TRUE);
    }

    // The transform is constant: the source rectangle (window / magnification)
    // is stretched to fill the window, giving the true magnification factor.
    MAGTRANSFORM matrix = { {
        { data.magnification, 0, 0 },
        { 0, data.magnification, 0 },
        { 0, 0, 1 }
    } };
    MagSetWindowTransform(data.hwndMag, &matrix);

    data.zoomActive = true;
    data.lastWindowPos.x = posX;
    data.lastWindowPos.y = posY;
    data.windowPosValid = true;

    ShowWindow(data.hwndHost, SW_SHOWNOACTIVATE);
    SetWindowPos(data.hwndHost, HWND_TOPMOST, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    CalculateSourceRect(data);
    MagSetWindowSource(data.hwndMag, data.sourceRect);

    UINT intervalMs = (data.refreshRate > 0) ? (UINT)(1000 / data.refreshRate) : 16;
    if (intervalMs < 1) intervalMs = 1;
    if (data.hwndControl) {
        SetTimer(data.hwndControl, kRefreshTimerId, intervalMs, NULL);
    }

    return true;
}

} // namespace

bool RegisterMagnifierOverlayClass(HINSTANCE hInstance) {
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = OverlayWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = kOverlayWindowClass;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    return RegisterClass(&wc) != 0;
}

void InitializeMagnifierController(MagnifierData& data, HINSTANCE hInstance, HWND hwndControl) {
    data.hInstance = hInstance;
    data.hwndControl = hwndControl;
    data.hwndHost = nullptr;
    data.hwndMag = nullptr;
    data.magInitialized = false;
    data.zoomActive = false;
    data.windowPosValid = false;
}

void CalculateSourceRect(MagnifierData& data) {
    int sourceWidth = SourceWidth(data);
    int sourceHeight = SourceHeight(data);

    POINT center;
    if (data.mouseTracking) {
        center = data.lastMousePos;
    }
    else {
        POINT origin = { GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN) };
        center.x = origin.x + GetSystemMetrics(SM_CXVIRTUALSCREEN) / 2;
        center.y = origin.y + GetSystemMetrics(SM_CYVIRTUALSCREEN) / 2;
    }

    center.x += data.currentAdjustment.x;
    center.y += data.currentAdjustment.y;

    data.sourceRect.left = center.x - sourceWidth / 2;
    data.sourceRect.top = center.y - sourceHeight / 2;
    data.sourceRect.right = data.sourceRect.left + sourceWidth;
    data.sourceRect.bottom = data.sourceRect.top + sourceHeight;

    // Only clamp in centred mode. In mouse-tracking mode clamping would push the
    // rounded pixel away from the middle of the overlay, which is exactly what a
    // crosshair overlay must not do.
    if (!data.mouseTracking) ClampSourceRect(data.sourceRect);
}

void UpdateMagnifierContent(MagnifierData& data) {
    if (!data.zoomActive || !data.hwndMag) return;

    // Re-centre on the cursor every frame, including when the cursor is still but
    // the arrow keys have shifted currentAdjustment, so the overlay window and the
    // captured patch never drift apart.
    if (data.mouseTracking) {
        CalculateSourceRect(data);
        UpdateMagnifierPosition(data);
    }

    MagSetWindowSource(data.hwndMag, data.sourceRect);
}

void UpdateMagnifierPosition(MagnifierData& data) {
    if (!data.mouseTracking || !data.zoomActive || !data.hwndHost) return;

    POINT target;
    target.x = data.lastMousePos.x - data.windowWidth / 2;
    target.y = data.lastMousePos.y - data.windowHeight / 2;

    // Called once per refresh tick, so skip the SetWindowPos when nothing moved.
    if (data.windowPosValid && target.x == data.lastWindowPos.x && target.y == data.lastWindowPos.y) {
        return;
    }

    // SWP_NOZORDER would leave the overlay behind other windows, so keep the
    // HWND_TOPMOST insert-after value here.
    SetWindowPos(
        data.hwndHost,
        HWND_TOPMOST,
        target.x, target.y,
        0, 0,
        SWP_NOSIZE | SWP_NOACTIVATE
    );

    data.lastWindowPos = target;
    data.windowPosValid = true;
}

bool SetZoomActive(MagnifierData& data, bool active) {
    if (active == data.zoomActive) return data.zoomActive;

    if (active) {
        StartMagnifierSession(data);
    }
    else {
        StopMagnifierSession(data);
    }
    return data.zoomActive;
}

bool ToggleZoom(MagnifierData& data) {
    return SetZoomActive(data, !data.zoomActive);
}

bool MoveMagnifierView(MagnifierData& data, UINT vk) {
    if (!data.zoomActive) return false;

    bool changed = false;
    switch (vk) {
    case VK_LEFT:  data.currentAdjustment.x -= data.moveStep; changed = true; break;
    case VK_RIGHT: data.currentAdjustment.x += data.moveStep; changed = true; break;
    case VK_UP:    data.currentAdjustment.y -= data.moveStep; changed = true; break;
    case VK_DOWN:  data.currentAdjustment.y += data.moveStep; changed = true; break;
    }

    if (changed) {
        CalculateSourceRect(data);
        UpdateMagnifierContent(data);
    }
    return changed;
}

void CalculateInitialAdjustment(MagnifierData& data) {
    // Manual offsets from the INI, expressed in move steps.
    data.currentAdjustment.x = data.horizontalOffset * data.moveStep;
    data.currentAdjustment.y = data.verticalOffset * data.moveStep;
}

void CleanupMagnifier(MagnifierData& data) {
    StopMagnifierSession(data);
    data.hwndControl = nullptr;
    data.hInstance = nullptr;
}