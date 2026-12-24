#include "converter.h"
#include <iostream>

static int failed = 0;

// Назви англійською, бо консоль Windows може зіпсувати українські літери.
static void check(const char *name, const std::wstring &input, const std::wstring &expected)
{
    if (fixLayout(input) == expected) {
        std::cout << "ok    " << name << "\n";
    } else {
        std::cout << "FAIL  " << name << "\n";
        failed++;
    }
}

int main()
{



    check("latin to cyrillic", L"ghbdsn", L"привіт");
    check("cyrillic to latin", L"пшерги", L"github");
    check("capital letters", L"GHBDSN Dflbv", L"ПРИВІТ Вадим");
    check("letters on symbol keys", L"[fnf ']d ;fhn", L"хата єїв жарт");
    check("symbol keys with shift", L"{fnf \"d :fhn <er >hf", L"Хата Єв Жарт Бук Юра");
    check("dot and comma", L"Ghbdsn? Dflbvt/", L"Привіт, Вадиме.");
    check("digits and spaces stay", L"руддщ 2026", L"hello 2026");
    check("line breaks stay", L"jlby\nldf", L"один\nдва");
    check("empty text", L"", L"");
    check("no letters, no changes", L"12:30, 50%", L"12:30, 50%");
    check("dots do not choose direction", L"ні...", L"ys///");

    // Туди й назад має вийти той самий текст.
    const std::wstring alphabet = L"абвгдеєжзиіїйклмнопрстуфхцчшщьюяАБВГДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";
    check("alphabet there and back", fixLayout(alphabet), alphabet);

    if (failed == 0)
        std::cout << "All tests passed\n";
    else
        std::cout << failed << " tests FAILED\n";

    return failed;
}
