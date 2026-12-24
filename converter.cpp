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

std::wstring fixLayout(const std::wstring &text){
    int latinCount=0;
    int cyrillicCount=0;

    for (wchar_t c : text){
        if ((c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z'))
            latinCount++;
        else if (c >= 0x0400 && c <= 0x04FF)
            cyrillicCount++;
    }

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

std::wstring transliterate(const std::wstring &text){
    std::wstring result;

    for (wchar_t c : text){
        wchar_t lower = convertChar(c, upperLetters, lowerLetters);
        std::wstring part = transliterateChar(lower);

        if (lower != c && !part.empty())
            part[0] = std::towupper(part[0]);

        result += part;
    }

    return result;
}