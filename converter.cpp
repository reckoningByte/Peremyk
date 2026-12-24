#include "converter.h"
#include <cwctype>

static const std::wstring latin = L"qwertyuiop[]asdfghjkl;'zxcvbnm,." L"QWERTYUIOP{}ASDFGHJKL:\"ZXCVBNM<>/?";
static const std::wstring cyrillic = L"йцукенгшщзхїфівапролджєячсмитьбю" L"ЙЦУКЕНГШЩЗХЇФІВАПРОЛДЖЄЯЧСМИТЬБЮ.,";

static const std::wstring upperLetters = L"АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯ";
static const std::wstring lowerLetters = L"абвгґдеєжзиіїйклмнопрстуфхцчшщьюя";

static wchar_t convertChar(wchar_t c, const std::wstring &from, const std::wstring &to){
    size_t pos = from.find(c);
    if(pos == std::wstring::npos)
        return c;
    return to[pos];
}

static bool isLatin(wchar_t c){
    return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z');
}

static bool isCyrillic(wchar_t c){
    return c >= 0x0400 && c <= 0x04FF;
}

// Яких літер у тексті скільки. За цим обидві функції вибирають напрям.
static void countLetters(const std::wstring &text, int &latinCount, int &cyrillicCount){
    latinCount = 0;
    cyrillicCount = 0;

    for (wchar_t c : text){
        if (isLatin(c))
            latinCount++;
        else if (isCyrillic(c))
            cyrillicCount++;
    }
}

std::wstring fixLayout(const std::wstring &text){
    int latinCount;
    int cyrillicCount;
    countLetters(text, latinCount, cyrillicCount);

    if (latinCount == 0 && cyrillicCount == 0)
        return text;

    std::wstring result = text;
    bool toCyrillic = latinCount >= cyrillicCount;

    for (wchar_t &c : result){
        if (toCyrillic)
            c = convertChar(c, latin, cyrillic);
        else
            c = convertChar(c, cyrillic, latin);
    }

    return result;
}


static std::wstring transliterateChar(wchar_t c){
    switch (c) {
    case L'а': return L"a";
    case L'б': return L"b";
    case L'в': return L"v";
    case L'г': return L"h";
    case L'ґ': return L"g";
    case L'д': return L"d";
    case L'е': return L"e";
    case L'є': return L"ie";
    case L'ж': return L"zh";
    case L'з': return L"z";
    case L'и': return L"y";
    case L'і': return L"i";
    case L'ї': return L"i";
    case L'й': return L"i";
    case L'к': return L"k";
    case L'л': return L"l";
    case L'м': return L"m";
    case L'н': return L"n";
    case L'о': return L"o";
    case L'п': return L"p";
    case L'р': return L"r";
    case L'с': return L"s";
    case L'т': return L"t";
    case L'у': return L"u";
    case L'ф': return L"f";
    case L'х': return L"kh";
    case L'ц': return L"ts";
    case L'ч': return L"ch";
    case L'ш': return L"sh";
    case L'щ': return L"shch";
    case L'ь': return L"";
    case L'ю': return L"iu";
    case L'я': return L"ia";
    default:   return std::wstring(1, c);
    }
}

// На початку слова ці п'ять літер пишуться інакше: Яна -> Yana, але Мар'яна -> Mariana.
static std::wstring transliterateFirst(wchar_t c){
    switch (c) {
    case L'є': return L"ye";
    case L'ї': return L"yi";
    case L'й': return L"y";
    case L'ю': return L"yu";
    case L'я': return L"ya";
    default:   return transliterateChar(c);
    }
}

static bool isUpper(wchar_t c){
    return upperLetters.find(c) != std::wstring::npos;
}

// Апостроф буває трьох видів: ' ’ ʼ
static bool isApostrophe(wchar_t c){
    return c == L'\'' || c == 0x2019 || c == 0x02BC;
}

// Правила офіційні, ті самі, що для закордонного паспорта.
static std::wstring toLatin(const std::wstring &text){
    std::wstring result;

    for (size_t i = 0; i < text.size(); i++){
        wchar_t c = text[i];
        wchar_t previous = i > 0 ? text[i - 1] : L' ';
        wchar_t next = i + 1 < text.size() ? text[i + 1] : L' ';

        // апостроф усередині слова зникає
        if (isApostrophe(c) && isCyrillic(previous) && isCyrillic(next))
            continue;

        // літера після апострофа - це ще те саме слово
        bool afterApostrophe = isApostrophe(previous) && i > 1 && isCyrillic(text[i - 2]);
        bool wordStart = !isCyrillic(previous) && !afterApostrophe;

        wchar_t lower = convertChar(c, upperLetters, lowerLetters);
        std::wstring part = wordStart ? transliterateFirst(lower) : transliterateChar(lower);

        // "зг" пишеться "zgh", щоб не плутати з "ж"
        if (lower == L'г' && convertChar(previous, upperLetters, lowerLetters) == L'з')
            part = L"gh";

        if (lower != c && !part.empty()){
            part[0] = std::towupper(part[0]);
            // слово великими: ЩУКА -> SHCHUKA, а не ShchUKA
            if (isUpper(previous) || isUpper(next)){
                for (wchar_t &letter : part)
                    letter = std::towupper(letter);
            }
        }

        result += part;
    }

    return result;
}

// ---------- Назад: Kyiv -> Київ ----------

// Кілька латинських літер, які разом означають одну українську.
// Довші стоять першими, щоб "shch" не прочиталося як "sh" + "ch".
struct Combination
{
    const wchar_t *latin;
    wchar_t cyrillic;
};

static const Combination combinations[] = {
    {L"shch", L'щ'},
    {L"zh", L'ж'}, {L"kh", L'х'}, {L"ts", L'ц'}, {L"ch", L'ч'}, {L"sh", L'ш'}, {L"gh", L'г'},
    {L"ya", L'я'}, {L"ia", L'я'}, {L"ja", L'я'},
    {L"yu", L'ю'}, {L"iu", L'ю'}, {L"ju", L'ю'},
    {L"ye", L'є'}, {L"ie", L'є'}, {L"je", L'є'},
};

static const std::wstring latinLetters    = L"abcdefghijklmnopqrstuvwxz";
static const std::wstring cyrillicLetters = L"абцдефггійклмнопкрстуввхз"; // y залежить від сусідів

static bool isLatinVowel(wchar_t c){
    return std::wstring(L"aeiouy").find(c) != std::wstring::npos;
}

// Чи стоїть part у тексті саме на місці position.
static bool isAt(const std::wstring &text, size_t position, const std::wstring &part){
    return text.compare(position, part.size(), part) == 0;
}

// Латинка губить частину інформації: "i" це і "і", і "ї", і "й", а "ь" зникає зовсім.
// Тому тут правила для найчастіших випадків, і деякі слова доведеться виправити руками.
static std::wstring toCyrillic(const std::wstring &text){
    std::wstring small = text;
    for (wchar_t &c : small){
        if (isLatin(c))
            c = std::towlower(c);
    }

    std::wstring result;
    bool capitalWord = false; // чи почалося це слово з великої літери
    size_t i = 0;
    while (i < text.size()){
        wchar_t c = small[i];
        if (!isLatin(c)){
            result += text[i];
            i++;
            continue;
        }

        wchar_t previous = i > 0 ? small[i - 1] : L' ';
        bool wordStart = !isLatin(previous);
        if (wordStart)
            capitalWord = text[i] != c;
        size_t length = 1; // скільки латинських літер ми прочитали
        std::wstring part;

        for (const Combination &combination : combinations){
            if (isAt(small, i, combination.latin)){
                part = combination.cyrillic;
                length = std::wstring(combination.latin).size();
                break;
            }
        }

        if (part.empty()){
            wchar_t next = i + 1 < small.size() ? small[i + 1] : L' ';
            if (wordStart && c == L'y' && next == L'i'){
                part = L"ї"; // Yizhak -> Їжак
                length = 2;
            } else if (c == L'y'){
                // Yosyp -> Йосип, moy -> мой, але syn -> син
                part = wordStart || isLatinVowel(previous) ? L"й" : L"и";
            } else if (c == L'i' && isLatinVowel(previous)){
                bool insideKyiv = previous == L'y' && isLatin(next);              // Kyiv -> Київ
                bool beforeV = next == L'v';                                      // Mykolaiv -> Миколаїв
                bool insideUkraine = i >= 4 && isAt(small, i - 4, L"ukrain");     // Ukraina -> Україна
                // istorii -> історії, але Serhii -> Сергій: на "-ій" закінчуються здебільшого імена
                bool nounEnding = previous == L'i' && !isLatin(next) && !capitalWord;
                part = insideKyiv || beforeV || insideUkraine || nounEnding ? L"ї" : L"й";
            } else {
                part = convertChar(c, latinLetters, cyrillicLetters);
                // Zelenskyi -> Зеленський: перед "-кий" після с, ц, з буває м'який знак
                bool isKyiEnding = isAt(small, i, L"kyi") && (i + 3 >= small.size() || !isLatin(small[i + 3]));
                if (isKyiEnding && !result.empty()){
                    wchar_t last = convertChar(result.back(), upperLetters, lowerLetters);
                    if (last == L'с' || last == L'ц' || last == L'з')
                        result += isUpper(result.back()) && text[i] != c ? L"Ь" : L"ь";
                }
            }
        }

        if (text[i] != c) // перша літера була великою
            part[0] = convertChar(part[0], lowerLetters, upperLetters);

        result += part;
        i += length;
    }

    return result;
}

// ---------- Обидва напрями ----------

std::wstring transliterate(const std::wstring &text){
    int latinCount;
    int cyrillicCount;
    countLetters(text, latinCount, cyrillicCount);

    if (latinCount > cyrillicCount)
        return toCyrillic(text);
    return toLatin(text);
}
