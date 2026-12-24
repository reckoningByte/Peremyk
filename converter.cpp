#include "converter.h"

static const std::wstring latin = L"qwertyuiop[]asdfghjkl;'zxcvbnm,." L"QWERTYUIOP{}ASDFGHJKL:\"ZXCVBNM<>/?";
static const std::wstring cyrillic = L"йцукенгшщзхїфівапролджєячсмитьбю" L"ЙЦУКЕНГШЩЗХЇФІВАПРОЛДЖЄЯЧСМИТЬБЮ.,";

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
        if (latin.find(c)!=std::wstring::npos)
            latinCount++;
        else if (cyrillic.find(c)!=std::wstring::npos)
            cyrillicCount++;
    }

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