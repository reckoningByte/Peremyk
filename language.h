#ifndef LANGUAGE_H
#define LANGUAGE_H

#include <QString>

enum class Language { Ukrainian, English };

// Мова, яку обрав користувач. Якщо він ще не обирав, то мова Windows.
Language currentLanguage();
void setLanguage(Language language);

// Повертає той із двох текстів, який відповідає поточній мові.
QString say(const char *ukrainian, const char *english);

#endif // LANGUAGE_H
