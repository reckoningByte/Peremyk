#include "mainwindow.h"
#include "messages.h"

#include <QApplication>
#include <QIcon>

#include <windows.h>

static const wchar_t *mutexName = L"Peremyk.Running";

// --quit: просить запущену копію закритися і чекає на це. Потрібно інсталятору.
static int closeRunningCopy()
{
    PostMessageW(HWND_BROADCAST, quitMessageId(), 0, 0);
    for (int i = 0; i < 50; ++i) {
        HANDLE mutex = OpenMutexW(SYNCHRONIZE, FALSE, mutexName);
        if (!mutex)
            return 0; // вже ніхто не працює
        CloseHandle(mutex);
        Sleep(100);
    }
    return 1;
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName("Peremyk");
    QApplication::setOrganizationName("Peremyk");
    QApplication::setWindowIcon(QIcon(":/icons/peremyk.ico"));
    QApplication::setQuitOnLastWindowClosed(false); // без вікна живемо біля годинника

    const QStringList arguments = QApplication::arguments();
    const bool hidden = arguments.contains("--hidden"); // так нас запускає Windows під час входу
    if (arguments.contains("--quit"))
        return closeRunningCopy();

    // Мітка, яку бачать усі програми. Якщо вона вже є, Peremyk запущено.
    HANDLE mutex = CreateMutexW(nullptr, FALSE, mutexName);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (!hidden) {
            AllowSetForegroundWindow(ASFW_ANY); // дозволяємо першій копії вийти наперед
            PostMessageW(HWND_BROADCAST, showMessageId(), 0, 0);
        }
        CloseHandle(mutex);
        return 0;
    }

    MainWindow w;
    if (!hidden)
        w.showWindow();
    const int code = QApplication::exec();
    CloseHandle(mutex);
    return code;
}
