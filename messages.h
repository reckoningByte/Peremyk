#ifndef MESSAGES_H
#define MESSAGES_H

#include <windows.h>

// Повідомлення, якими друга запущена копія Peremyk говорить із першою.
// Windows дає однаковий номер усім, хто питає про ту саму назву.
inline UINT showMessageId()
{
    static const UINT id = RegisterWindowMessageW(L"Peremyk.Show");
    return id;
}

inline UINT quitMessageId()
{
    static const UINT id = RegisterWindowMessageW(L"Peremyk.Quit");
    return id;
}

#endif // MESSAGES_H
