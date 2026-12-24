#ifndef CONVERTER_H
#define CONVERTER_H
#include <string>

// Виправляє розкладку: "ghbdsn" -> "привіт", "пшерги" -> "github"
std::wstring fixLayout(const std::wstring &text);

// Транслітерація в обидва боки: "Київ" -> "Kyiv", "Kyiv" -> "Київ"
std::wstring transliterate(const std::wstring &text);

#endif // CONVERTER_H
