#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "hotkeyedit.h"

#include <QMainWindow>
#include <QSystemTrayIcon>

class QAction;
class QCheckBox;
class QLabel;
class QThread;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void showWindow();

protected:
    bool nativeEvent(const QByteArray &eventType, void *message, qintptr *result) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void createWindow();
    void createTray();
    QLayout *createLanguageButtons();
    void updateTexts();

    void setEnabledState(bool enabled);
    void setFunctionState(const QString &name, HotkeyEdit *edit, bool on);
    void changeHotkey(HotkeyEdit *edit, const Hotkey &hotkey);
    void registerHotkeys();
    void unregisterHotkeys();
    void showStatus(const QString &text, bool isError);

    void convert(int hotkeyId);
    void quit();

    QCheckBox *m_enabled = nullptr;
    QWidget *m_functions = nullptr;    // частина вікна з обома функціями
    QCheckBox *m_layoutOn = nullptr;   // чи ввімкнено виправлення розкладки
    QCheckBox *m_switchKeyboard = nullptr; // чи перемикати після цього мову клавіатури
    QCheckBox *m_translitOn = nullptr; // чи ввімкнено транслітерацію
    QLabel *m_hint = nullptr;
    QCheckBox *m_autostart = nullptr;
    HotkeyEdit *m_layoutEdit = nullptr;
    HotkeyEdit *m_translitEdit = nullptr;
    QLabel *m_status = nullptr;
    QSystemTrayIcon *m_tray = nullptr;
    QAction *m_trayEnabled = nullptr;
    QAction *m_traySettings = nullptr;
    QAction *m_trayQuit = nullptr;

    QThread *m_worker = nullptr; // потік, у якому зараз замінюється текст
    bool m_quitting = false;
};
#endif // MAINWINDOW_H
