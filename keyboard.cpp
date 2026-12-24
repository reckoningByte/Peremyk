#include "keyboard.h"

void switchKeyboard(HWND window, const std::wstring &text)
{
    // Крок 1. Чи є в тексті українські літери?
    bool isCyrillic = false;

    for (wchar_t c: text ){
        if (c >= 0x0400 && c <= 0x04FF)
            isCyrillic = true;
    }

    HKL layouts[16];
    int count = GetKeyboardLayoutList(16, layouts);
    // Крок 3. Знайти потрібну й попросити вікно перемкнутися.
    for (int i = 0; i < count; i++) {
        bool isUkrainian = PRIMARYLANGID(LOWORD(layouts[i])) == LANG_UKRAINIAN;
        if (isUkrainian == isCyrillic) {
            PostMessageW(window, WM_INPUTLANGCHANGEREQUEST, 0, reinterpret_cast<LPARAM>(layouts[i]));
            return;
        }
    }
}
