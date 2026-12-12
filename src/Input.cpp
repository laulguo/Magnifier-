#include "Input.h"
#include "Magnifier.h"
#include "Config.h"
#include <windows.h>
#include <stdio.h>
#include <wchar.h>
#include <cwchar>
#include <cwctype>
#include <initializer_list>

extern MagnifierData g_magnifierData;
extern InputData g_inputData;

// ---------------------------------------------------------------------------
// Hotkey parsing
// ---------------------------------------------------------------------------

namespace {

struct KeyName {
    const wchar_t* name;
    HotkeyKind kind;
    UINT code;
};

const KeyName kKeyNames[] = {
    // Mouse buttons
    { L"LButton",  HotkeyMouseButton, VK_LBUTTON  },
    { L"RButton",  HotkeyMouseButton, VK_RBUTTON  },
    { L"MButton",  HotkeyMouseButton, VK_MBUTTON  },
    { L"XButton1", HotkeyMouseButton, VK_XBUTTON1 },
    { L"XButton2", HotkeyMouseButton, VK_XBUTTON2 },
    // Wheel directions
    { L"WheelUp",   HotkeyWheelUp,   0 },
    { L"WheelDown", HotkeyWheelDown, 0 },
    // Modifier keys
    { L"Ctrl",  HotkeyKeyboard, VK_CONTROL },
    { L"Alt",   HotkeyKeyboard, VK_MENU    },
    { L"Shift", HotkeyKeyboard, VK_SHIFT   },
    // Named keys
    { L"Space",    HotkeyKeyboard, VK_SPACE    },
    { L"Tab",      HotkeyKeyboard, VK_TAB      },
    { L"Enter",    HotkeyKeyboard, VK_RETURN   },
    { L"Esc",      HotkeyKeyboard, VK_ESCAPE   },
    { L"CapsLock", HotkeyKeyboard, VK_CAPITAL  },
    { L"Insert",   HotkeyKeyboard, VK_INSERT   },
    { L"Delete",   HotkeyKeyboard, VK_DELETE   },
    { L"Home",     HotkeyKeyboard, VK_HOME     },
    { L"End",      HotkeyKeyboard, VK_END      },
    { L"PageUp",   HotkeyKeyboard, VK_PRIOR    },
    { L"PageDown", HotkeyKeyboard, VK_NEXT     },
    { L"Up",       HotkeyKeyboard, VK_UP       },
    { L"Down",     HotkeyKeyboard, VK_DOWN     },
    { L"Left",     HotkeyKeyboard, VK_LEFT     },
    { L"Right",    HotkeyKeyboard, VK_RIGHT    },
};

bool EqualsToken(const wchar_t* token, size_t length, const wchar_t* name) {
    size_t nameLength = wcslen(name);
    if (nameLength != length) return false;
    for (size_t i = 0; i < length; ++i) {
        wchar_t a = token[i];
        wchar_t b = name[i];
        if (a >= L'A' && a <= L'Z') a = (wchar_t)(a - L'A' + L'a');
        if (b >= L'A' && b <= L'Z') b = (wchar_t)(b - L'A' + L'a');
        if (a != b) return false;
    }
    return true;
}

// Trims leading/trailing whitespace in place and returns the start pointer.
const wchar_t* TrimToken(const wchar_t* begin, const wchar_t* end, const wchar_t*& outEnd) {
    while (begin < end && iswspace(*begin)) ++begin;
    while (end > begin && iswspace(*(end - 1))) --end;
    outEnd = end;
    return begin;
}

bool ParseToken(const wchar_t* begin, const wchar_t* end, HotkeyKind& kind, UINT& code) {
    if (begin >= end) return false;

    size_t length = (size_t)(end - begin);

    for (const KeyName& entry : kKeyNames) {
        if (EqualsToken(begin, length, entry.name)) {
            kind = entry.kind;
            code = entry.code;
            return true;
        }
    }

    // Single character A-Z
    if (length == 1 && iswalpha(begin[0])) {
        kind = HotkeyKeyboard;
        code = (UINT)towupper(begin[0]);
        return true;
    }

    // Single digit 0-9
    if (length == 1 && iswdigit(begin[0])) {
        kind = HotkeyKeyboard;
        code = (UINT)begin[0];
        return true;
    }

    // F1 - F24
    if ((begin[0] == L'F' || begin[0] == L'f') && length >= 2 && length <= 3) {
        int number = 0;
        bool digits = true;
        for (size_t i = 1; i < length; ++i) {
            if (!iswdigit(begin[i])) { digits = false; break; }
            number = number * 10 + (begin[i] - L'0');
        }
        if (digits && number >= 1 && number <= 24) {
            kind = HotkeyKeyboard;
            code = VK_F1 + (UINT)(number - 1);
            return true;
        }
    }

    return false;
}

bool IsDown(UINT vk) {
    return (GetAsyncKeyState((int)vk) & 0x8000) != 0;
}

bool IsDownAny(std::initializer_list<UINT> keys) {
    for (UINT vk : keys) {
        if (IsDown(vk)) return true;
    }
    return false;
}

bool IsKeyDown(UINT vk) {
    switch (vk) {
    case VK_CONTROL: return IsDownAny({ VK_CONTROL, VK_LCONTROL, VK_RCONTROL });
    case VK_SHIFT:   return IsDownAny({ VK_SHIFT, VK_LSHIFT, VK_RSHIFT });
    case VK_MENU:    return IsDownAny({ VK_MENU, VK_LMENU, VK_RMENU });
    default:         return IsDown(vk);
    }
}

bool IsModifierHeld(const HotkeyBinding& binding) {
    if (binding.modifierKind == HotkeyNone) return true;
    return IsKeyDown(binding.modifierCode);
}

// Like IsModifierHeld but an absent modifier counts as "not held", which is
// what the scroll-blocking check needs.
bool ModifierIsDown(const HotkeyBinding& binding) {
    if (binding.modifierKind == HotkeyNone) return false;
    return IsKeyDown(binding.modifierCode);
}

void KindToName(HotkeyKind kind, UINT code, wchar_t* buffer, int capacity) {
    if (capacity <= 0) return;
    buffer[0] = L'\0';
    if (kind == HotkeyNone) return;

    for (const KeyName& entry : kKeyNames) {
        if (entry.kind == kind && entry.code == code) {
            wcsncpy_s(buffer, (size_t)capacity, entry.name, _TRUNCATE);
            return;
        }
    }

    if (kind == HotkeyKeyboard) {
        if (((code >= L'A' && code <= L'Z') || (code >= L'0' && code <= L'9')) && capacity >= 2) {
            buffer[0] = (wchar_t)code;
            buffer[1] = L'\0';
            return;
        }
        if (code >= VK_F1 && code <= VK_F24) {
            _snwprintf_s(buffer, (size_t)capacity, _TRUNCATE, L"F%d", (int)(code - VK_F1 + 1));
            return;
        }
    }

    _snwprintf_s(buffer, (size_t)capacity, _TRUNCATE, L"0x%02X", code);
}

} // namespace

bool ParseHotkeyBinding(const wchar_t* spec, HotkeyBinding& out) {
    if (!spec) return false;

    const wchar_t* cursor = spec;
    const wchar_t* end = spec + wcslen(spec);

    // Split on '+' into at most two tokens.
    const wchar_t* tokenBegins[2];
    const wchar_t* tokenEnds[2];
    int tokenCount = 0;

    while (cursor < end) {
        const wchar_t* plus = cursor;
        while (plus < end && *plus != L'+') ++plus;

        const wchar_t* tokenEnd;
        const wchar_t* tokenBegin = TrimToken(cursor, plus, tokenEnd);
        if (tokenBegin < tokenEnd) {
            if (tokenCount >= 2) return false;
            tokenBegins[tokenCount] = tokenBegin;
            tokenEnds[tokenCount] = tokenEnd;
            ++tokenCount;
        }

        cursor = (plus < end) ? plus + 1 : end;
    }

    if (tokenCount == 0) return false;

    HotkeyKind triggerKind;
    UINT triggerCode;
    if (!ParseToken(tokenBegins[tokenCount - 1], tokenEnds[tokenCount - 1], triggerKind, triggerCode)) {
        return false;
    }
    if (triggerKind == HotkeyNone) return false;

    HotkeyKind modifierKind = HotkeyNone;
    UINT modifierCode = 0;
    if (tokenCount == 2) {
        if (!ParseToken(tokenBegins[0], tokenEnds[0], modifierKind, modifierCode)) return false;
        if (modifierKind == HotkeyWheelUp || modifierKind == HotkeyWheelDown) return false;
    }

    out.modifierKind = modifierKind;
    out.modifierCode = modifierCode;
    out.triggerKind = triggerKind;
    out.triggerCode = triggerCode;
    return true;
}

void FormatHotkeyBinding(const HotkeyBinding& binding, wchar_t* buffer, int capacity) {
    if (capacity <= 0) return;
    buffer[0] = L'\0';

    // Modifier-only binding (the MoveModifier field names a key to hold).
    if (binding.triggerKind == HotkeyNone && binding.modifierKind != HotkeyNone) {
        KindToName(binding.modifierKind, binding.modifierCode, buffer, capacity);
        return;
    }

    wchar_t trigger[64];
    KindToName(binding.triggerKind, binding.triggerCode, trigger, 64);

    if (binding.modifierKind == HotkeyNone) {
        wcsncpy_s(buffer, (size_t)capacity, trigger, _TRUNCATE);
        return;
    }

    wchar_t modifier[64];
    KindToName(binding.modifierKind, binding.modifierCode, modifier, 64);
    _snwprintf_s(buffer, (size_t)capacity, _TRUNCATE, L"%s+%s", modifier, trigger);
}

// ---------------------------------------------------------------------------
// Hook helpers
// ---------------------------------------------------------------------------

namespace {

bool WheelIsTrigger(const HotkeyBinding& binding) {
    return binding.triggerKind == HotkeyWheelUp || binding.triggerKind == HotkeyWheelDown;
}

// Returns true when the given mouse button press matches the trigger.
bool MouseButtonMatchesTrigger(const HotkeyBinding& binding, UINT buttonVk) {
    if (binding.triggerKind == HotkeyWheelUp || binding.triggerKind == HotkeyWheelDown) return false;
    if (binding.triggerKind == HotkeyKeyboard) return false;
    return binding.triggerCode == buttonVk;
}

// Returns true when the given keyboard key press matches the trigger.
bool KeyMatchesTrigger(const HotkeyBinding& binding, UINT vk) {
    if (binding.triggerKind != HotkeyKeyboard) return false;
    if (binding.triggerCode == VK_CONTROL) {
        return vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL;
    }
    if (binding.triggerCode == VK_SHIFT) {
        return vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT;
    }
    if (binding.triggerCode == VK_MENU) {
        return vk == VK_MENU || vk == VK_LMENU || vk == VK_RMENU;
    }
    return binding.triggerCode == vk;
}

bool IsTrackedMoveKey(UINT vk) {
    return vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN;
}

// Applies the arrow-key nudge. Only runs while the magnifier is visible.
bool MoveView(UINT vk) {
    if (!g_magnifierData.zoomActive) return false;

    bool changed = false;
    switch (vk) {
    case VK_LEFT:  g_magnifierData.currentAdjustment.x -= g_magnifierData.moveStep; changed = true; break;
    case VK_RIGHT: g_magnifierData.currentAdjustment.x += g_magnifierData.moveStep; changed = true; break;
    case VK_UP:    g_magnifierData.currentAdjustment.y -= g_magnifierData.moveStep; changed = true; break;
    case VK_DOWN:  g_magnifierData.currentAdjustment.y += g_magnifierData.moveStep; changed = true; break;
    }

    if (changed) {
        CalculateSourceRect(g_magnifierData);
        UpdateMagnifierContent(g_magnifierData);
    }
    return changed;
}

bool triggerHeld = false;

} // namespace

// ---------------------------------------------------------------------------
// Hooks
// ---------------------------------------------------------------------------

LRESULT CALLBACK KeyboardHookProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0) {
        KBDLLHOOKSTRUCT* pKey = (KBDLLHOOKSTRUCT*)lParam;
        const HotkeyBinding& toggle = g_inputData.toggleHotkey;
        bool isDownMessage = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);

        if (toggle.triggerKind == HotkeyKeyboard && KeyMatchesTrigger(toggle, pKey->vkCode)) {
            if (isDownMessage) {
                // Auto-repeat must not toggle: latch until the key is released.
                if (!triggerHeld && IsModifierHeld(toggle)) {
                    triggerHeld = true;
                    ToggleZoom(g_magnifierData);
                }
            }
            else {
                triggerHeld = false;
            }
        }

        if (isDownMessage && IsTrackedMoveKey(pKey->vkCode) &&
            IsModifierHeld(g_inputData.moveModifier)) {
            MoveView(pKey->vkCode);
        }
    }
    return CallNextHookEx(g_inputData.hKeyboardHook, nCode, wParam, lParam);
}

LRESULT CALLBACK MouseHookProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode < 0) return CallNextHookEx(g_inputData.hMouseHook, nCode, wParam, lParam);

    MSLLHOOKSTRUCT* pMouse = (MSLLHOOKSTRUCT*)lParam;
    const HotkeyBinding& toggle = g_inputData.toggleHotkey;

    switch (wParam) {
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
    case WM_XBUTTONDOWN:
    case WM_LBUTTONDOWN: {
        UINT buttonVk = VK_LBUTTON;
        if (wParam == WM_RBUTTONDOWN) buttonVk = VK_RBUTTON;
        else if (wParam == WM_MBUTTONDOWN) buttonVk = VK_MBUTTON;
        else if (wParam == WM_XBUTTONDOWN) {
            buttonVk = (HIWORD(pMouse->mouseData) == XBUTTON1) ? VK_XBUTTON1 : VK_XBUTTON2;
        }

        if (MouseButtonMatchesTrigger(toggle, buttonVk)) {
            if (!triggerHeld && IsModifierHeld(toggle)) {
                triggerHeld = true;
                ToggleZoom(g_magnifierData);
            }
        }
        break;
    }

    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
    case WM_XBUTTONUP:
    case WM_LBUTTONUP: {
        UINT buttonVk = VK_LBUTTON;
        if (wParam == WM_RBUTTONUP) buttonVk = VK_RBUTTON;
        else if (wParam == WM_MBUTTONUP) buttonVk = VK_MBUTTON;
        else if (wParam == WM_XBUTTONUP) {
            buttonVk = (HIWORD(pMouse->mouseData) == XBUTTON1) ? VK_XBUTTON1 : VK_XBUTTON2;
        }

        if (MouseButtonMatchesTrigger(toggle, buttonVk)) {
            triggerHeld = false;
        }
        break;
    }

    case WM_MOUSEWHEEL: {
        // Original behaviour: in tracking mode, hide the wheel from whatever is
        // underneath while the move key (RButton by default) is held. Evaluated
        // before the trigger check so it also applies when the hotkey is not the
        // wheel itself.
        bool blockWheel = g_magnifierData.mouseTracking && g_inputData.blockScroll &&
            (ModifierIsDown(toggle) || ModifierIsDown(g_inputData.moveModifier));

        if (WheelIsTrigger(toggle) && IsModifierHeld(toggle)) {
            int delta = GET_WHEEL_DELTA_WPARAM(pMouse->mouseData);

            // High-resolution wheels emit fractions of WHEEL_DELTA. Accumulate
            // until a whole notch is reached, then reset so scrolling the other
            // way never has to "pay back" a debt before the hotkey responds.
            g_inputData.wheelAccumulator += delta;

            if (g_inputData.wheelAccumulator >= WHEEL_DELTA ||
                g_inputData.wheelAccumulator <= -WHEEL_DELTA) {
                bool scrollUp = g_inputData.wheelAccumulator > 0;
                g_inputData.wheelAccumulator = 0;

                if ((toggle.triggerKind == HotkeyWheelUp && scrollUp) ||
                    (toggle.triggerKind == HotkeyWheelDown && !scrollUp)) {
                    ToggleZoom(g_magnifierData);
                }
            }
        }

        if (blockWheel) return 1;
        break;
    }

    case WM_MOUSEMOVE:
        if (g_magnifierData.mouseTracking && g_magnifierData.zoomActive) {
            g_magnifierData.lastMousePos = pMouse->pt;
            UpdateMagnifierContent(g_magnifierData);   // re-centres the window too
        }
        break;
    }

    return CallNextHookEx(g_inputData.hMouseHook, nCode, wParam, lParam);
}

void InitializeInputHooks(InputData& inputData, HINSTANCE hInstance) {
    inputData.hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, MouseHookProc, hInstance, 0);
    inputData.hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, KeyboardHookProc, hInstance, 0);
}

void CleanupInputHooks(InputData& inputData) {
    if (inputData.hMouseHook) UnhookWindowsHookEx(inputData.hMouseHook);
    if (inputData.hKeyboardHook) UnhookWindowsHookEx(inputData.hKeyboardHook);
    inputData.hMouseHook = nullptr;
    inputData.hKeyboardHook = nullptr;
}