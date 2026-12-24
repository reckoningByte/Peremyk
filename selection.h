#ifndef SELECTION_H
#define SELECTION_H

#include <string>

// Бере виділений текст із програми, в якій зараз працює користувач,
// перетворює його функцією convert і вставляє назад.
// Якщо нічого не виділено, бере весь текст у полі, ніби натиснули Ctrl+A.
// hotkey - код клавіші, якою це викликали: спершу чекаємо, поки її відпустять.
// Повертає true, якщо текст замінено. Триває близько секунди, тому запускай в окремому потоці.
bool convertSelection(std::wstring (*convert)(const std::wstring &), int hotkey);

#endif // SELECTION_H
