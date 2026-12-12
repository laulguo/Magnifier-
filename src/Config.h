#pragma once

#include <windows.h>

// Configuration defaults
#define DEFAULT_WINDOW_WIDTH      300
#define DEFAULT_WINDOW_HEIGHT     300
#define DEFAULT_REFRESH_RATE      60
#define DEFAULT_MOVE_STEP         5
#define DEFAULT_CIRCULAR_MODE     1
#define DEFAULT_MOUSE_TRACKING    0

// Default manual adjustments (in steps)
#define DEFAULT_HORIZONTAL_OFFSET  0
#define DEFAULT_VERTICAL_OFFSET    0

// Zoom: the magnifier control scales the source rectangle by this factor.
// The source rectangle is Window Size / Magnification, so 1.5x on a 300 px
// window captures 200 px of the screen and fills the window with it.
#define DEFAULT_MAGNIFICATION     1.5f
#define MIN_MAGNIFICATION         1.0f
#define MAX_MAGNIFICATION         20.0f

// Hotkey, see ParseHotkeyBinding in Input.h
//   Trigger      - what toggles the magnifier; "WheelUp" by default
//   MoveModifier - key to hold while pressing the arrow keys to nudge the view.
//                  "RButton" keeps the original feel; leave empty for no key.
#define DEFAULT_TRIGGER           L"WheelUp"
#define DEFAULT_MOVE_MODIFIER     L"RButton"

struct MagnifierData;
struct InputData;

void LoadConfig(MagnifierData& data, InputData& inputData);