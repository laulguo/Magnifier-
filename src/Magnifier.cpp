#include "Magnifier.h"
#include "Config.h"
#include <windows.h>
#include <magnification.h>

static int SourceWidth(const MagnifierData& data) {
    int w = (int)(data.windowWidth / data.magnification + 0.5f);
    return w < 1 ? 1 : w;
}

static int SourceHeight(const MagnifierData& data) {
    int h = (int)(data.windowHeight / data.magnification + 0.5f);
    return h < 1 ? 1 : h;
}

// Keeps the source rectangle inside the virtual desktop so the overlay never
// shows a black band when the cursor is close to a screen edge.
static void ClampSourceRect(RECT& rect) {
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

bool InitializeMagnifier(MagnifierData& data, HWND hwndHost) {
    data.hwndHost = hwndHost;
    data.hwndMag = CreateWindow(
        WC_MAGNIFIER, NULL,
        WS_CHILD | WS_VISIBLE,
        0, 0, data.windowWidth, data.windowHeight,
        hwndHost, NULL, GetModuleHandle(NULL), NULL
    );

    if (!data.hwndMag) return false;

    if (data.circularMode) {
        // SetWindowRgn takes ownership of the region; do not delete it later.
        HRGN hRegion = CreateEllipticRgn(0, 0, data.windowWidth, data.windowHeight);
        if (hRegion) SetWindowRgn(hwndHost, hRegion, TRUE);
    }

    // The transform is constant: the source rectangle (window / magnification)
    // is stretched to fill the window, giving the true magnification factor.
    MAGTRANSFORM matrix = { {
        { data.magnification, 0, 0 },
        { 0, data.magnification, 0 },
        { 0, 0, 1 }
    } };
    MagSetWindowTransform(data.hwndMag, &matrix);

    return true;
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
    if (!data.zoomActive) return;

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
    if (!data.mouseTracking || !data.zoomActive) return;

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

void SetZoomActive(MagnifierData& data, bool active) {
    if (active == data.zoomActive) return;

    data.zoomActive = active;

    if (active) {
        // A keyboard hotkey (or a wheel toggle with no prior mouse move) leaves
        // lastMousePos stale, so refresh it from the real cursor before showing.
        if (data.mouseTracking) GetCursorPos(&data.lastMousePos);

        // Show first so SetWindowPos below can move a visible window; the content
        // call re-centres the window on the cursor as well.
        data.windowPosValid = false;   // force a reposition for the new session
        ShowWindow(data.hwndHost, SW_SHOWNOACTIVATE);
        SetWindowPos(data.hwndHost, HWND_TOPMOST, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

        CalculateSourceRect(data);
        UpdateMagnifierContent(data);   // also re-centres the window in tracking mode
    }
    else {
        ShowWindow(data.hwndHost, SW_HIDE);
    }
}

void ToggleZoom(MagnifierData& data) {
    SetZoomActive(data, !data.zoomActive);
}

void CalculateInitialAdjustment(MagnifierData& data) {
    // Manual offsets from the INI, expressed in move steps.
    data.currentAdjustment.x = data.horizontalOffset * data.moveStep;
    data.currentAdjustment.y = data.verticalOffset * data.moveStep;
}

void CleanupMagnifier(MagnifierData& data) {
    // Stop the refresh tick from touching a half-torn-down window.
    data.zoomActive = false;

    // The host window region belongs to the system after SetWindowRgn.
    data.hwndMag = nullptr;
    data.hwndHost = nullptr;
}