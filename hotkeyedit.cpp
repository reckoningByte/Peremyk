#include "hotkeyedit.h"

#include "language.h"

#include <QKeyEvent>

#include <windows.h>

static bool isLetterOrDigit(int key)
{
    return (key >= 'A' && key <= 'Z') || (key >= '0' && key <= '9');
}

static bool isFunctionKey(int key)
{
    return key >= VK_F1 && key <= VK_F24;
}

// Порожня назва означає, що ця клавіша нам не підходить.
static QString keyName(int key)
{
    if (isLetterOrDigit(key))
        return QString(QChar(key)); // коди літер і цифр збігаються з самими символами
    if (isFunctionKey(key))
        return "F" + QString::number(key - VK_F1 + 1);
    if (key == VK_PAUSE)
        return "Pause";
    if (key == VK_INSERT)
        return "Insert";
    return QString();
}

QString Hotkey::text() const
{
    QString result;
    if (modifiers & MOD_WIN)
        result += "Win+";
    if (modifiers & MOD_CONTROL)
        result += "Ctrl+";
    if (modifiers & MOD_ALT)
        result += "Alt+";
    if (modifiers & MOD_SHIFT)
        result += "Shift+";
    return result + keyName(key);
}

// Пояснює, чому комбінація не підходить. Порожній рядок - усе гаразд.
static QString problemWith(const Hotkey &hotkey)
{
    if (keyName(hotkey.key).isEmpty())
        return say("Підходять літери, цифри, F1–F24, Pause та Insert.",
                       "Use a letter, a digit, F1–F24, Pause or Insert.");

    const int withoutShift = hotkey.modifiers & ~MOD_SHIFT;
    if (isLetterOrDigit(hotkey.key)) {
        if (withoutShift == 0)
            return say("Додай Alt або Win, інакше цей символ не можна буде набрати.",
                       "Add Alt or Win, otherwise you could not type this character.");
        if (hotkey.modifiers == MOD_CONTROL)
            return say("Ctrl з однією клавішею вже зайнятий у програмах, як-от Ctrl+C. Спробуй Alt.",
                       "Programs already use Ctrl with one key, like Ctrl+C. Try Alt.");
        if (withoutShift == (MOD_CONTROL | MOD_ALT))
            return say("Ctrl+Alt — це те саме, що правий Alt, яким пишуть ą, ł, ґ. Спробуй лише Alt.",
                       "Ctrl+Alt is the same as the right Alt, used to type ą, ł, ґ. Try Alt alone.");
    }
    if (hotkey.modifiers == MOD_ALT && hotkey.key == VK_F4)
        return say("Alt+F4 закриває програми.",
                       "Alt+F4 closes programs.");
    if (hotkey.key == VK_INSERT && (hotkey.modifiers == 0 || hotkey.modifiers == MOD_SHIFT
                                    || hotkey.modifiers == MOD_CONTROL))
        return say("Insert, Ctrl+Insert і Shift+Insert уже зайняті у програмах. Додай Alt.",
                       "Programs already use Insert, Ctrl+Insert and Shift+Insert. Add Alt.");
    return QString();
}

HotkeyEdit::HotkeyEdit(QWidget *parent)
    : QLineEdit(parent)
{
    setReadOnly(true);
    setAlignment(Qt::AlignCenter);
    setContextMenuPolicy(Qt::NoContextMenu);
}

void HotkeyEdit::setHotkey(const Hotkey &hotkey)
{
    m_hotkey = hotkey;
    if (!hasFocus())
        setText(hotkey.text());
}

bool HotkeyEdit::event(QEvent *event)
{
    // Qt питає, чи це не команда вікна. Кажемо, що клавіші потрібні нам.
    if (event->type() == QEvent::ShortcutOverride) {
        event->accept();
        return true;
    }
    return QLineEdit::event(event);
}

void HotkeyEdit::keyPressEvent(QKeyEvent *event)
{
    event->accept();

    switch (event->key()) {
    case Qt::Key_Escape:
        clearFocus(); // передумали
        return;
    case Qt::Key_Control:
    case Qt::Key_Shift:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
        return; // це лише початок комбінації, чекаємо на саму клавішу
    }

    Hotkey hotkey;
    // nativeVirtualKey - код клавіші, він однаковий в усіх розкладках
    hotkey.key = int(event->nativeVirtualKey());
    if (event->modifiers() & Qt::AltModifier)
        hotkey.modifiers |= MOD_ALT;
    if (event->modifiers() & Qt::ControlModifier)
        hotkey.modifiers |= MOD_CONTROL;
    if (event->modifiers() & Qt::ShiftModifier)
        hotkey.modifiers |= MOD_SHIFT;
    if (event->modifiers() & Qt::MetaModifier)
        hotkey.modifiers |= MOD_WIN;

    const QString problem = problemWith(hotkey);
    if (!problem.isEmpty()) {
        emit rejected(problem);
        return;
    }
    emit picked(hotkey);
    clearFocus();
}

void HotkeyEdit::focusInEvent(QFocusEvent *event)
{
    QLineEdit::focusInEvent(event);
    setText(say("Натисни клавіші…", "Press the keys…"));
    emit recordingChanged(true);
}

void HotkeyEdit::focusOutEvent(QFocusEvent *event)
{
    QLineEdit::focusOutEvent(event);
    setText(m_hotkey.text());
    emit recordingChanged(false);
}
