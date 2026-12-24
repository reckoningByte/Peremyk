#ifndef KEYBOARD_H
#define KEYBOARD_H

#include <string>

#include <windows.h>

// Перемикає мову клавіатури у вікні window на ту, якою написано text:
// "привіт" -> українська, "github" -> англійська чи інша з латинськими літерами.
void switchKeyboard(HWND window, const std::wstring &text);

#endif // KEYBOARD_H
