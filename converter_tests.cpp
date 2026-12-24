#include "converter.h"
#include <iostream>

static int failed = 0;

// Назви англійською, бо консоль Windows може зіпсувати українські літери.
static void check(const char *name, const std::wstring &actual, const std::wstring &expected)
{
    if (actual == expected) {
        std::cout << "ok    " << name << "\n";
    } else {
        std::cout << "FAIL  " << name << "\n";
        failed++;
    }
}

static void testLayout()
{
    check("latin to cyrillic", fixLayout(L"ghbdsn"), L"привіт");
    check("cyrillic to latin", fixLayout(L"пшерги"), L"github");
    check("capital letters", fixLayout(L"GHBDSN Rb]d"), L"ПРИВІТ Київ");
    check("letters on symbol keys", fixLayout(L"[fnf ']d ;fhn"), L"хата єїв жарт");
    check("symbol keys with shift", fixLayout(L"{fnf \"d :fhn <er >hf"), L"Хата Єв Жарт Бук Юра");
    check("dot and comma", fixLayout(L"Ghbdsn? cdsnt/"), L"Привіт, світе.");
    check("digits and spaces stay", fixLayout(L"руддщ 2026"), L"hello 2026");
    check("line breaks stay", fixLayout(L"jlby\nldf"), L"один\nдва");
    check("empty text", fixLayout(L""), L"");
    check("no letters, no changes", fixLayout(L"12:30, 50%"), L"12:30, 50%");
    check("dots do not choose direction", fixLayout(L"ні..."), L"ys///");

    // Туди й назад має вийти той самий текст.
    const std::wstring alphabet = L"абвгдеєжзиіїйклмнопрстуфхцчшщьюяАБВГДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";
    check("alphabet there and back", fixLayout(fixLayout(alphabet)), alphabet);
}

static void testTransliteration()
{
    check("name", transliterate(L"Леся Українка"), L"Lesia Ukrainka");
    check("one letter becomes several", transliterate(L"щука, Каша"), L"shchuka, Kasha");
    check("start of a word", transliterate(L"Яна Юрій Єва Їжак Йосип"), L"Yana Yurii Yeva Yizhak Yosyp");
    check("middle of a word", transliterate(L"Марія, Київ, твоє"), L"Mariia, Kyiv, tvoie");
    check("apostrophe disappears", transliterate(L"Мар'яна, п’ять"), L"Mariana, piat");
    check("quotes stay", transliterate(L"'Яна'"), L"'Yana'");
    check("soft sign disappears", transliterate(L"Львів, сіль"), L"Lviv, sil");
    check("zgh", transliterate(L"Згорани, Розгон"), L"Zghorany, Rozghon");
    check("whole word in capitals", transliterate(L"ЩУКА ЮЛІЯ"), L"SHCHUKA YULIIA");
    check("latin word stays in ukrainian text", transliterate(L"Програма на Qt 6"), L"Prohrama na Qt 6");
    check("empty text", transliterate(L""), L"");
}

static void testBackToCyrillic()
{
    check("Kyiv", transliterate(L"Kyiv"), L"Київ");
    check("names", transliterate(L"Lesia Ukrainka, Mykhailo, Yurii, Mariia"), L"Леся Українка, Михайло, Юрій, Марія");
    check("start of a word back", transliterate(L"Yana Yeva Yizhak Yosyp"), L"Яна Єва Їжак Йосип");
    check("combinations", transliterate(L"shchuka, zhyto, khata, tsap, chas, shum"), L"щука, жито, хата, цап, час, шум");
    check("cities", transliterate(L"Mykolaiv, Kharkiv, Chernihiv"), L"Миколаїв, Харків, Чернігів");
    check("surname endings", transliterate(L"Zelenskyi, Lutskyi"), L"Зеленський, Луцький");
    check("noun endings", transliterate(L"istorii Ukrainy"), L"історії України");
    check("informal spelling", transliterate(L"garno dyakuyu novyy"), L"гарно дякую новий");
    check("capitals back", transliterate(L"SHCHUKA KYIV"), L"ЩУКА КИЇВ");
    check("zgh back", transliterate(L"Zghorany"), L"Згорани");
    check("digits and line breaks back", transliterate(L"rik 1,\nrik 2"), L"рік 1,\nрік 2");
}

int main()
{
    testLayout();
    testTransliteration();
    testBackToCyrillic();

    if (failed == 0)
        std::cout << "All tests passed\n";
    else
        std::cout << failed << " tests FAILED\n";

    return failed;
}
