<img src="icons/peremyk.png" width="96" alt="Peremyk logo">

# Peremyk

A small Windows app that fixes text typed in the wrong keyboard layout.

Select the text in any program, press a hotkey, and it is replaced in place. If nothing is selected, the whole text field is converted.

| Hotkey | What it does | Example |
|---|---|---|
| **Alt+Q** | Fixes the layout between English and Ukrainian, in both directions | `ghbdsn` → `привіт`, `пшерги` → `github` |
| **Alt+W** | Transliterates Ukrainian into Latin letters by the official rules, as in passports, and back | `Київ` → `Kyiv`, `Kyiv` → `Київ` |

## Features

- **Does not watch what you type.** Windows wakes the app only when you press one of its two hotkeys. It works offline and sends nothing anywhere.
- **Switches the keyboard language.** After fixing the layout, you can go on typing in the right language. This can be turned off.
- **Keeps your clipboard.** Whatever you copied before is put back after the replacement.
- **Stays out of the way.** It lives next to the clock and can start together with Windows.
- **Your own hotkeys.** Both can be changed in the window, and each function can be turned off separately.

The interface is in Ukrainian and English. It follows the Windows language until you choose another one.

## Built with

- C++17
- Qt 6 Widgets
- Windows API for hotkeys, the clipboard and simulated key presses
- CMake

## Build

You need Windows, Qt 6.5 or newer, CMake 3.19 or newer and Visual Studio with the C++ tools.

Open `CMakeLists.txt` in Qt Creator, choose an MSVC kit and run `Peremyk`. The `converter_tests` target checks the text conversion.

To make an installer, build the project in Release mode, install [NSIS](https://nsis.sourceforge.io) and run `installer/make_installer.bat`. The result appears in the `build` folder. The installer is not signed, so Windows SmartScreen may show a warning.

## Project structure

| File | Purpose |
|---|---|
| `converter.h`, `converter.cpp` | Converts text. Plain C++, knows nothing about Windows or Qt. |
| `converter_tests.cpp` | Tests for the converter. |
| `selection.h`, `selection.cpp` | Copies the selected text, pastes the result and restores the clipboard. |
| `keyboard.h`, `keyboard.cpp` | Switches the keyboard language. |
| `mainwindow.h`, `mainwindow.cpp` | The settings window, the tray icon and the hotkeys. |
| `hotkeyedit.h`, `hotkeyedit.cpp` | The field where a new hotkey is pressed. |
| `language.h`, `language.cpp` | The interface language and the choice between the two texts. |
| `flags.h`, `flags.cpp` | Draws the small flags for the language buttons. |
| `messages.h` | Messages between two running copies of the app. |
| `installer` | The script that packs the app into one setup file. |

## Good to know

- Windows does not let the app work in programs that run as administrator.
- Terminal windows are skipped, because Ctrl+C stops the running command there.
- Many code editors copy the whole line when nothing is selected. Notepad++, Visual Studio and VS Code are recognized; in others, select the text first.
- With nothing selected, texts longer than 5000 characters are left alone, so that a whole document is not rewritten by accident.
- Latin letters do not keep everything: `ь` is lost and `i` can stand for `і`, `ї` or `й`. Going back to Cyrillic uses rules for the most common cases, so check the result.
- Clipboard managers other than the built-in Win+V may still record the temporary text.

## Third-party software

Peremyk uses [Qt](https://www.qt.io) under the LGPL v3. License texts are in `installer/licenses`.
