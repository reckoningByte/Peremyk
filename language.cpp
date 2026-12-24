#include "language.h"

#include <QLocale>
#include <QSettings>

// Мова Windows. Якщо це не українська, беремо англійську.
static Language systemLanguage()
{
    const QStringList languages = QLocale::system().uiLanguages(); // "uk-UA", "uk", ...
    const QString first = languages.isEmpty() ? QString() : languages.first();
    return first.startsWith("uk") ? Language::Ukrainian : Language::English;
}

static Language loadLanguage()
{
    const QString saved = QSettings().value("language").toString();
    if (saved == "uk")
        return Language::Ukrainian;
    if (saved == "en")
        return Language::English;
    return systemLanguage();
}

// static усередині функції: налаштування читаємо лише раз, під час першого виклику.
static Language &storedLanguage()
{
    static Language language = loadLanguage();
    return language;
}

Language currentLanguage()
{
    return storedLanguage();
}

void setLanguage(Language language)
{
    storedLanguage() = language;
    QSettings().setValue("language", language == Language::Ukrainian ? "uk" : "en");
}

QString say(const char *ukrainian, const char *english)
{
    return QString::fromUtf8(currentLanguage() == Language::Ukrainian ? ukrainian : english);
}
