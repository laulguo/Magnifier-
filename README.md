# 🔍 Magnifier+ 

*A lightweight, customizable screen magnifier for Windows with a single fixed-zoom overlay toggled by one hotkey.*

This fork changes the zoom model: instead of five preset steps cycled with the
wheel, the overlay has **one true magnification factor** (1.5x by default,
configurable) and a **single hotkey** turns it on and off.

## ✨ Features
- **True 1.5x magnification** (configurable, 1.0x – 20.0x)
- **One hotkey toggles zoom on/off** — scroll up by default, remappable to any mouse button or keyboard key
- **Position adjustment** with arrow keys while the overlay is visible
- **Two modes** — screen center or mouse tracking
- **Circular or square** overlay
- **System tray integration** for quick access
- **INI configurable** for everything above
- **Lightweight** (uses native Windows Magnification API)

## 🛠️ How to Use
1. **Run** `Magnifier+.exe`.
2. **Scroll the wheel up** to toggle the overlay on and off (default hotkey).
3. **Hold right-click + arrow keys** to nudge the magnified area.
4. **Right-click the system tray icon** to exit.

## ⚙️ Configuration
Edit `MagnifierPlus.ini` next to the executable:

```ini
[Window]
Width=300
Height=300
Circular=1    ;  1 for circular  |  0 for cubic

[Tracking]
Mouse=1       ;  0 for centered  |  1 for mouse-tracked

[Zoom]
Magnification=1.5   ;  true magnification of the source area (1.0 - 20.0)

[Performance]
RefreshRate=60

[Movement]
StepSize=5    ;  for manual alignment with arrow keys

[Adjustments]
Horizontal=0  ;  offsets the view by steps (left-right)
Vertical=0    ;  offsets the view by steps (up-down)

[Hotkey]
Trigger=WheelUp       ;  WheelUp / WheelDown / LButton / RButton / MButton /
                      ;  XButton1 / XButton2 / F1..F24 / A..Z / 0..9 / Space /
                      ;  Tab / Enter / Esc / Insert / Delete / Home / End /
                      ;  PageUp / PageDown / CapsLock
                      ;  a modifier may be prefixed: RButton+WheelUp, Ctrl+F1
MoveModifier=RButton  ;  held while pressing the arrow keys; empty = no key
BlockScroll=1         ;  hide wheel events from the page in tracking mode
```

### How the magnification works
`MagSetWindowSource` defines the rectangle of the desktop to capture, and
`MagSetWindowTransform` stretches that rectangle to fill the overlay window.
The source rectangle is therefore `Window Size / Magnification`, so a 300 px
window at 1.5x captures a 200x200 px patch and shows it at 300x300. This is a
real magnification factor, unlike the original preset table.

### Notes
- `BlockScroll` only has an effect when `Trigger` includes a modifier (for
  example `RButton+WheelUp`). A bare `WheelUp` hotkey never swallows the wheel,
  otherwise scrolling would stop working everywhere while the app runs.
- `[Zoom] AreaSize` from older versions is gone; `Magnification` replaces it.

## 🏗️ Building
The solution builds with Visual Studio 2022 (v143 toolset). CI builds
`Release|x64` on every push and attaches the packaged executable, INI and
tray icon as a workflow artifact.

## 🙏 Credits

**Magnifier+** was developed with the help of these resources and contributors:

### Core Development
- [@Hazael-F](https://github.com/Hazael-F) - Main developer
- [DeepSeek Chat](https://deepseek.com) - AI coding assistant

### Libraries & APIs
- [Windows Magnification API](https://learn.microsoft.com/en-us/windows/win32/api/_magapi/) - Powering the zoom functionality
- `shlwapi.lib` - For configuration file handling
- Windows GDI - Graphics and overlay rendering

### Special Thanks
- Microsoft Docs team for API documentation
- Open-source screen magnifier projects for inspiration