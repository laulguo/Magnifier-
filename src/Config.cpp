#include "Config.h"
#include "Magnifier.h"
#include "Input.h"
#include <windows.h>
#include <shlwapi.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <cwchar>

#pragma comment(lib, "shlwapi.lib")

namespace {

void ConfigPath(wchar_t* path, size_t capacity) {
    GetModuleFileName(NULL, path, (DWORD)capacity);
    PathRemoveFileSpec(path);
    PathAppend(path, L"MagnifierPlus.ini");
}

float ReadMagnification(const wchar_t* path) {
    wchar_t buffer[64] = L"";
    GetPrivateProfileString(L"Zoom", L"Magnification", L"", buffer, 64, path);

    if (buffer[0] == L'\0') return DEFAULT_MAGNIFICATION;

    wchar_t* parseEnd = nullptr;
    float value = wcstof(buffer, &parseEnd);

    if (parseEnd == buffer) return DEFAULT_MAGNIFICATION;
    if (value < MIN_MAGNIFICATION) return MIN_MAGNIFICATION;
    if (value > MAX_MAGNIFICATION) return MAX_MAGNIFICATION;
    return value;
}

// GetPrivateProfileString does not treat ';' as a comment, so an inline comment
// such as "Trigger=RButton+WheelUp ; chord" would end up inside the value and
// break parsing. Strip everything from the first ';' and trim the result.
void StripInlineComment(wchar_t* text) {
    for (wchar_t* cursor = text; *cursor; ++cursor) {
        if (*cursor == L';') { *cursor = L'\0'; break; }
    }

    wchar_t* begin = text;
    while (*begin == L' ' || *begin == L'\t') ++begin;

    wchar_t* end = begin + wcslen(begin);
    while (end > begin && (*(end - 1) == L' ' || *(end - 1) == L'\t')) --end;
    *end = L'\0';

    if (begin != text) {
        size_t length = (size_t)(end - begin);
        memmove(text, begin, (length + 1) * sizeof(wchar_t));
    }
}

void ReadHotkey(const wchar_t* path, const wchar_t* key, const wchar_t* fallback,
    HotkeyBinding& binding) {
    wchar_t buffer[128] = L"";
    GetPrivateProfileString(L"Hotkey", key, fallback, buffer, 128, path);
    StripInlineComment(buffer);

    if (!ParseHotkeyBinding(buffer, binding)) {
        binding = HotkeyBinding();
        binding.triggerKind = HotkeyNone;
        ParseHotkeyBinding(fallback, binding);
    }
}

// MoveModifier may legitimately be blank, which means "no key required".
void ReadMoveModifier(const wchar_t* path, const wchar_t* fallback, HotkeyBinding& binding) {
    wchar_t buffer[128] = L"";
    GetPrivateProfileString(L"Hotkey", L"MoveModifier", fallback, buffer, 128, path);
    StripInlineComment(buffer);

    binding = HotkeyBinding();
    if (buffer[0] == L'\0') {
        // No modifier: the arrow keys nudge the view whenever the overlay is up.
        binding.modifierKind = HotkeyNone;
        return;
    }

    HotkeyBinding parsed;
    if (!ParseHotkeyBinding(buffer, parsed)) {
        parsed = HotkeyBinding();
        parsed.triggerKind = HotkeyNone;
        ParseHotkeyBinding(fallback, parsed);
    }

    // A bare token ("RButton", "Ctrl", "F1") names the key to hold, so promote
    // it from trigger position into modifier position. A chord such as
    // "Ctrl+F1" keeps its own modifier.
    if (parsed.modifierKind == HotkeyNone) {
        binding.modifierKind = parsed.triggerKind;
        binding.modifierCode = parsed.triggerCode;
        binding.triggerKind = HotkeyNone;
        binding.triggerCode = 0;
    }
    else {
        binding = parsed;
    }
}

} // namespace

void LoadConfig(MagnifierData& data, InputData& inputData) {
    wchar_t path[MAX_PATH];
    ConfigPath(path, MAX_PATH);

    data.windowWidth = GetPrivateProfileInt(L"Window", L"Width", DEFAULT_WINDOW_WIDTH, path);
    data.windowHeight = GetPrivateProfileInt(L"Window", L"Height", DEFAULT_WINDOW_HEIGHT, path);
    data.refreshRate = GetPrivateProfileInt(L"Performance", L"RefreshRate", DEFAULT_REFRESH_RATE, path);
    data.moveStep = GetPrivateProfileInt(L"Movement", L"StepSize", DEFAULT_MOVE_STEP, path);
    data.horizontalOffset = GetPrivateProfileInt(L"Adjustments", L"Horizontal", DEFAULT_HORIZONTAL_OFFSET, path);
    data.verticalOffset = GetPrivateProfileInt(L"Adjustments", L"Vertical", DEFAULT_VERTICAL_OFFSET, path);
    data.circularMode = GetPrivateProfileInt(L"Window", L"Circular", DEFAULT_CIRCULAR_MODE, path) != 0;
    data.mouseTracking = GetPrivateProfileInt(L"Tracking", L"Mouse", DEFAULT_MOUSE_TRACKING, path) != 0;
    data.magnification = ReadMagnification(path);

    // Guard against nonsense that would make the window degenerate.
    if (data.windowWidth < 16) data.windowWidth = DEFAULT_WINDOW_WIDTH;
    if (data.windowHeight < 16) data.windowHeight = DEFAULT_WINDOW_HEIGHT;
    if (data.refreshRate < 1) data.refreshRate = DEFAULT_REFRESH_RATE;
    if (data.refreshRate > 240) data.refreshRate = 240;
    if (data.moveStep < 1) data.moveStep = DEFAULT_MOVE_STEP;

    ReadHotkey(path, L"Trigger", DEFAULT_TRIGGER, inputData.toggleHotkey);
    ReadMoveModifier(path, DEFAULT_MOVE_MODIFIER, inputData.moveModifier);
    inputData.blockScroll = GetPrivateProfileInt(L"Hotkey", L"BlockScroll", 1, path) != 0;
}