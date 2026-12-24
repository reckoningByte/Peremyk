#ifndef HOTKEYEDIT_H
#define HOTKEYEDIT_H

#include <QLineEdit>

// Гаряча клавіша у тому вигляді, в якому її розуміє Windows.
struct Hotkey
{
    int modifiers = 0; // Alt, Ctrl, Shift, Win: MOD_ALT | MOD_CONTROL ...
    int key = 0;       // код самої клавіші, наприклад 'Q'

    QString text() const; // "Alt+Q"
    bool operator==(const Hotkey &other) const
    {
        return modifiers == other.modifiers && key == other.key;
    }
};

// Поле, в якому клавіші не набирають текстом, а натискають.
class HotkeyEdit : public QLineEdit
{
    Q_OBJECT

public:
    explicit HotkeyEdit(QWidget *parent = nullptr);

    void setHotkey(const Hotkey &hotkey);
    Hotkey hotkey() const { return m_hotkey; }

signals:
    void picked(const Hotkey &hotkey);     // користувач натиснув нову комбінацію
    void rejected(const QString &reason);  // така комбінація не підходить
    void recordingChanged(bool recording); // поле чекає на клавіші чи вже ні

protected:
    bool event(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    Hotkey m_hotkey;
};

#endif // HOTKEYEDIT_H
