#pragma once
#include <windows.h>

enum HotkeyKind {
    HotkeyNone = 0,
    HotkeyMouseButton,   // code = VK_LBUTTON / VK_RBUTTON / VK_MBUTTON / VK_XBUTTON1 / VK_XBUTTON2
    HotkeyKeyboard,      // code = virtual-key code
    HotkeyWheelUp,
    HotkeyWheelDown
};

// A hotkey is an optional mouse/keyboard modifier that must be held, plus the
// trigger that actually fires. Examples: "WheelUp", "RButton+WheelUp",
// "Ctrl+WheelUp", "RButton+F1", "MButton+XButton1".
struct HotkeyBinding {
    HotkeyKind modifierKind = HotkeyNone;
    UINT modifierCode = 0;
    HotkeyKind triggerKind = HotkeyWheelUp;
    UINT triggerCode = 0;
};

struct InputData {
    HotkeyBinding toggleHotkey;
    HotkeyBinding moveModifier;

    // Original behaviour: while the magnifier follows the mouse, wheel events
    // are swallowed so they do not scroll/zoom the page underneath. Set
    // BlockScroll=0 in the INI to let them through.
    bool blockScroll = true;

    int wheelAccumulator = 0;   // high-resolution wheels deliver partial notches

    HHOOK hMouseHook = nullptr;
    HHOOK hKeyboardHook = nullptr;
};

// Parses a spec such as "WheelUp" or "RButton+WheelUp" into a binding.
// Returns false and leaves the binding untouched when the text cannot be
// understood; callers should then fall back to a known-good default.
bool ParseHotkeyBinding(const wchar_t* spec, HotkeyBinding& out);
void FormatHotkeyBinding(const HotkeyBinding& binding, wchar_t* buffer, int capacity);

void InitializeInputHooks(InputData& inputData, HINSTANCE hInstance);
void CleanupInputHooks(InputData& inputData);
LRESULT CALLBACK KeyboardHookProc(int nCode, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK MouseHookProc(int nCode, WPARAM wParam, LPARAM lParam);