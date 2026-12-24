#include "mainwindow.h"

#include "converter.h"
#include "flags.h"
#include "language.h"
#include "messages.h"
#include "selection.h"

#include <QApplication>
#include <QButtonGroup>
#include <QCheckBox>
#include <QCloseEvent>
#include <QDir>
#include <QGridLayout>
#include <QLabel>
#include <QMenu>
#include <QSettings>
#include <QStyle>
#include <QThread>
#include <QToolButton>
#include <QVBoxLayout>

#include <windows.h>

// Номери, за якими Windows каже, яку саме гарячу клавішу натиснули.
static const int layoutHotkeyId = 1;
static const int translitHotkeyId = 2;

// Програми з цього місця реєстру Windows запускає під час входу.
static const char *autostartPath = "HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run";

static Hotkey loadHotkey(const QString &name, const Hotkey &defaultHotkey)
{
    QSettings settings;
    Hotkey hotkey;
    hotkey.modifiers = settings.value(name + "/modifiers", defaultHotkey.modifiers).toInt();
    hotkey.key = settings.value(name + "/key", defaultHotkey.key).toInt();
    return hotkey;
}

static void saveHotkey(const QString &name, const Hotkey &hotkey)
{
    QSettings settings;
    settings.setValue(name + "/modifiers", hotkey.modifiers);
    settings.setValue(name + "/key", hotkey.key);
}

static bool isAutostartOn()
{
    return QSettings(autostartPath, QSettings::NativeFormat).contains("Peremyk");
}

static void setAutostart(bool on)
{
    QSettings run(autostartPath, QSettings::NativeFormat);
    if (on) {
        const QString program = QDir::toNativeSeparators(QApplication::applicationFilePath());
        run.setValue("Peremyk", "\"" + program + "\" --hidden");
    } else {
        run.remove("Peremyk");
    }
}

// Галочка функції, а під нею приклад, вирівняний по тексту галочки.
static QLayout *createFunction(QCheckBox *checkBox, const QString &example)
{
    QFont font = checkBox->font();
    font.setBold(true);
    checkBox->setFont(font);

    const QStyle *style = checkBox->style();
    auto *label = new QLabel(example);
    label->setIndent(style->pixelMetric(QStyle::PM_IndicatorWidth)
                     + style->pixelMetric(QStyle::PM_CheckBoxLabelSpacing));

    auto *layout = new QVBoxLayout;
    layout->setSpacing(2);
    layout->addWidget(checkBox);
    layout->addWidget(label);
    return layout;
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    createWindow();
    createTray();
    updateTexts();
    setEnabledState(QSettings().value("enabled", true).toBool());
}

MainWindow::~MainWindow()
{
    unregisterHotkeys();
    if (m_worker)
        m_worker->wait(); // даємо закінчити заміну й повернути буфер обміну
}

// ---------- Вікно ----------

void MainWindow::createWindow()
{
    setWindowTitle("Peremyk");

    m_enabled = new QCheckBox;
    m_layoutOn = new QCheckBox;
    m_switchKeyboard = new QCheckBox;
    m_translitOn = new QCheckBox;
    m_layoutEdit = new HotkeyEdit;
    m_translitEdit = new HotkeyEdit;
    m_autostart = new QCheckBox;
    m_status = new QLabel;
    m_status->setWordWrap(true);

    m_layoutEdit->setHotkey(loadHotkey("layout", {MOD_ALT, 'Q'}));
    m_translitEdit->setHotkey(loadHotkey("translit", {MOD_ALT, 'W'}));
    m_layoutOn->setChecked(QSettings().value("layout/enabled", true).toBool());
    m_translitOn->setChecked(QSettings().value("translit/enabled", true).toBool());
    m_switchKeyboard->setChecked(QSettings().value("layout/switchKeyboard", true).toBool());
    m_switchKeyboard->setEnabled(m_layoutOn->isChecked());
    m_layoutEdit->setEnabled(m_layoutOn->isChecked());
    m_translitEdit->setEnabled(m_translitOn->isChecked());
    m_autostart->setChecked(isAutostartOn());

    m_hint = new QLabel;
    m_hint->setWordWrap(true);

    auto *top = new QHBoxLayout;
    top->addWidget(m_enabled);
    top->addStretch();
    top->addLayout(createLanguageButtons());

    m_functions = new QWidget;
    auto *grid = new QGridLayout(m_functions);
    grid->setContentsMargins(0, 0, 0, 0);
    grid->setHorizontalSpacing(24);
    grid->setVerticalSpacing(12);
    grid->setColumnStretch(0, 1);
    grid->addLayout(createFunction(m_layoutOn, "ghbdsn ↔ привіт"), 0, 0);
    grid->addWidget(m_layoutEdit, 0, 1);
    grid->addWidget(m_switchKeyboard, 1, 0, 1, 2); // на обидва стовпці
    grid->addLayout(createFunction(m_translitOn, "Київ ↔ Kyiv"), 2, 0);
    grid->addWidget(m_translitEdit, 2, 1);
    m_layoutEdit->setFixedWidth(150);
    m_translitEdit->setFixedWidth(150);

    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(24, 20, 24, 20);
    layout->setSpacing(16);
    layout->addLayout(top);
    layout->addWidget(m_hint);
    layout->addWidget(m_functions);
    layout->addWidget(m_autostart);
    layout->addWidget(m_status);
    layout->addStretch();
    setCentralWidget(central);
    setFixedSize(420, 355);

    connect(m_enabled, &QCheckBox::toggled, this, &MainWindow::setEnabledState);
    connect(m_layoutOn, &QCheckBox::toggled, this, [this](bool on) {
        setFunctionState("layout", m_layoutEdit, on);
        m_switchKeyboard->setEnabled(on);
    });
    connect(m_switchKeyboard, &QCheckBox::toggled, this, [](bool on) {
        QSettings().setValue("layout/switchKeyboard", on);
    });
    connect(m_translitOn, &QCheckBox::toggled, this, [this](bool on) {
        setFunctionState("translit", m_translitEdit, on);
    });
    connect(m_autostart, &QCheckBox::toggled, this, &setAutostart);

    for (HotkeyEdit *edit : {m_layoutEdit, m_translitEdit}) {
        connect(edit, &HotkeyEdit::picked, this, [this, edit](const Hotkey &hotkey) {
            changeHotkey(edit, hotkey);
        });
        connect(edit, &HotkeyEdit::rejected, this, [this](const QString &reason) {
            showStatus(reason, true);
        });
        // Поки обирають нову клавішу, старі не мають спрацьовувати.
        connect(edit, &HotkeyEdit::recordingChanged, this, [this](bool recording) {
            if (recording) {
                unregisterHotkeys();
                showStatus(say("Натисни нову комбінацію або Esc, щоб лишити стару.",
                               "Press a new combination, or Esc to keep the old one."), false);
            } else {
                registerHotkeys();
            }
        });
    }
}

// Два прапорці, з яких вибрано може бути лише один.
QLayout *MainWindow::createLanguageButtons()
{
    auto *layout = new QHBoxLayout;
    layout->setSpacing(2);
    auto *group = new QButtonGroup(this); // група стежить, щоб вибраним був один

    auto add = [&](const QString &name, Language language) {
        auto *button = new QToolButton;
        button->setIcon(flagIcon(language));
        button->setIconSize(QSize(24, 16));
        button->setAutoRaise(true);
        button->setCheckable(true);
        button->setChecked(language == currentLanguage());
        button->setToolTip(name); // назва мови, якщо навести курсор
        button->setAccessibleName(name);
        group->addButton(button);
        layout->addWidget(button);

        connect(button, &QToolButton::clicked, this, [this, language] {
            setLanguage(language);
            updateTexts();
            registerHotkeys(); // рядок стану теж має змінити мову
        });
    };
    add("Українська", Language::Ukrainian);
    add("English", Language::English);
    return layout;
}

// Усі сталі тексти вікна й меню. Викликається на початку і після зміни мови.
void MainWindow::updateTexts()
{
    const QString enabled = say("Увімкнено", "Enabled");
    m_enabled->setText(enabled);
    m_trayEnabled->setText(enabled);
    m_traySettings->setText(say("Налаштування", "Settings"));
    m_trayQuit->setText(say("Вийти", "Quit"));

    m_hint->setText(say("Виділи текст у будь-якій програмі й натисни клавіші. "
                        "Якщо нічого не виділено, зміниться весь текст у полі.",
                        "Select text in any program and press the keys. "
                        "If nothing is selected, the whole text field changes."));
    m_layoutOn->setText(say("Виправити розкладку", "Fix keyboard layout"));
    m_switchKeyboard->setText(say("Після виправлення перемикати мову клавіатури",
                                  "Then switch the keyboard language too"));
    m_translitOn->setText(say("Транслітерація", "Transliterate"));
    m_autostart->setText(say("Запускати разом із Windows", "Start with Windows"));
}

void MainWindow::showStatus(const QString &text, bool isError)
{
    m_status->setStyleSheet(isError ? "color: #e5484d;" : "");
    m_status->setText(text);
}

void MainWindow::showWindow()
{
    m_enabled->setFocus(); // щоб поле клавіш не почало запис само
    showNormal();
    raise();
    activateWindow();
}

// Хрестик лише ховає вікно, програма працює далі.
void MainWindow::closeEvent(QCloseEvent *event)
{
    // qApp->isSavingSession() - Windows вимикається, їй заважати не можна
    if (m_quitting || qApp->isSavingSession() || !m_tray->isVisible()) {
        event->accept();
        return;
    }
    event->ignore();
    hide();

    QSettings settings;
    if (!settings.value("closeHintShown", false).toBool()) {
        settings.setValue("closeHintShown", true);
        m_tray->showMessage(say("Peremyk працює далі", "Peremyk is still running"),
                            say("Щоб відкрити або вийти, натисни на значок біля годинника.",
                                "To open or quit it, click the icon next to the clock."));
    }
}

// ---------- Значок біля годинника ----------

void MainWindow::createTray()
{
    auto *menu = new QMenu(this);
    m_trayEnabled = menu->addAction(QString()); // тексти додасть updateTexts
    m_trayEnabled->setCheckable(true);
    m_traySettings = menu->addAction(QString(), this, &MainWindow::showWindow);
    menu->addSeparator();
    m_trayQuit = menu->addAction(QString(), this, &MainWindow::quit);
    connect(m_trayEnabled, &QAction::toggled, this, &MainWindow::setEnabledState);

    m_tray = new QSystemTrayIcon(windowIcon(), this);
    m_tray->setContextMenu(menu);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            showWindow();
    });
    m_tray->show();
}

void MainWindow::quit()
{
    m_quitting = true;
    m_tray->hide();
    qApp->quit();
}

// ---------- Гарячі клавіші ----------

void MainWindow::setEnabledState(bool enabled)
{
    QSettings().setValue("enabled", enabled);
    // Галочка у вікні й галочка в меню завжди показують одне й те саме.
    m_enabled->setChecked(enabled);
    m_trayEnabled->setChecked(enabled);
    m_functions->setEnabled(enabled); // разом із нею блідне все, що всередині

    const QIcon icon = windowIcon();
    m_tray->setIcon(enabled ? icon : QIcon(icon.pixmap(32, QIcon::Disabled)));
    registerHotkeys();
}

// Вмикає чи вимикає одну функцію. Клавіша вимкненої стає вільною для інших програм.
void MainWindow::setFunctionState(const QString &name, HotkeyEdit *edit, bool on)
{
    QSettings().setValue(name + "/enabled", on);
    edit->setEnabled(on);
    registerHotkeys();
}

void MainWindow::changeHotkey(HotkeyEdit *edit, const Hotkey &hotkey)
{
    HotkeyEdit *other = edit == m_layoutEdit ? m_translitEdit : m_layoutEdit;
    if (other->hotkey() == hotkey)
        other->setHotkey(edit->hotkey()); // така вже є в іншому полі, тож міняємо їх місцями

    edit->setHotkey(hotkey);
    saveHotkey("layout", m_layoutEdit->hotkey());
    saveHotkey("translit", m_translitEdit->hotkey());
    // Самі клавіші запрацюють, коли поле втратить фокус: див. recordingChanged.
}

// Просить Windows повідомляти нас, коли натиснуть наші клавіші, навіть в іншій програмі.
void MainWindow::registerHotkeys()
{
    unregisterHotkeys();
    m_tray->setToolTip(m_enabled->isChecked()
                           ? QString("Peremyk")
                           : say("Peremyk вимкнено", "Peremyk is off"));
    if (!m_enabled->isChecked()) {
        showStatus(say("Вимкнено, клавіші не діють.", "Off, the hotkeys do nothing."), false);
        return;
    }

    if (!m_layoutOn->isChecked() && !m_translitOn->isChecked()) {
        showStatus(say("Обидві функції вимкнено.", "Both functions are off."), false);
        return;
    }

    const HWND window = reinterpret_cast<HWND>(winId());
    QStringList taken;
    auto add = [&](int id, const Hotkey &hotkey) {
        // MOD_NOREPEAT: якщо тримати клавішу, спрацює лише один раз
        if (!RegisterHotKey(window, id, UINT(hotkey.modifiers) | MOD_NOREPEAT, UINT(hotkey.key)))
            taken << hotkey.text();
    };
    if (m_layoutOn->isChecked())
        add(layoutHotkeyId, m_layoutEdit->hotkey());
    if (m_translitOn->isChecked())
        add(translitHotkeyId, m_translitEdit->hotkey());

    if (taken.isEmpty())
        showStatus(say("Працює.", "Running."), false);
    else
        showStatus(say("Уже зайнято іншою програмою: %1. Обери інші клавіші.",
                       "Already used by another program: %1. Choose other keys.")
                       .arg(taken.join(", ")), true);
}

void MainWindow::unregisterHotkeys()
{
    const HWND window = reinterpret_cast<HWND>(winId());
    UnregisterHotKey(window, layoutHotkeyId);
    UnregisterHotKey(window, translitHotkeyId);
}

// Сюди Qt передає повідомлення, які Windows надсилає нашому вікну.
bool MainWindow::nativeEvent(const QByteArray &eventType, void *message, qintptr *result)
{
    const MSG *msg = static_cast<const MSG *>(message);
    if (msg->message == WM_HOTKEY) {
        convert(int(msg->wParam));
        return true;
    }
    if (msg->message == showMessageId()) { // програму запустили вдруге
        showWindow();
        return true;
    }
    if (msg->message == quitMessageId()) { // інсталятор просить закритися
        // не одразу, а щойно Qt закінчить із цим повідомленням
        QMetaObject::invokeMethod(this, &MainWindow::quit, Qt::QueuedConnection);
        return true;
    }
    return QMainWindow::nativeEvent(eventType, message, result);
}

void MainWindow::convert(int hotkeyId)
{
    if (m_worker)
        return; // попередня заміна ще триває

    const bool isLayout = hotkeyId == layoutHotkeyId;
    const int key = (isLayout ? m_layoutEdit : m_translitEdit)->hotkey().key;

    // Копіювання і вставлення мають паузи, тому працюють в окремому потоці.
    const bool switchLanguage = isLayout && m_switchKeyboard->isChecked();
    m_worker = QThread::create([isLayout, key, switchLanguage] {
        convertSelection(isLayout ? fixLayout : transliterate, key, switchLanguage);
    });
    connect(m_worker, &QThread::finished, this, [this] {
        m_worker->deleteLater();
        m_worker = nullptr;
    });
    m_worker->start();
}
