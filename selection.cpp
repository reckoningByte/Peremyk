#include "selection.h"

#include "keyboard.h"

#include <windows.h>

#include <cstring>
#include <vector>

// Одна частина вмісту буфера обміну. Той самий текст чи малюнок
// програми кладуть туди одразу в кількох форматах.
struct ClipboardPart
{
    UINT format;
    std::vector<char> data;
};

// Скільки символів щонайбільше міняємо, коли нічого не виділено.
static const size_t maxWholeText = 5000;

// Чекає вказаний час і водночас відповідає на повідомлення Windows.
// Звичайний Sleep змусив би інші програми чекати на нас.
static void pause(DWORD milliseconds)
{
    const ULONGLONG end = GetTickCount64() + milliseconds;
    for (;;) {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            DispatchMessageW(&message);

        const ULONGLONG now = GetTickCount64();
        if (now >= end)
            return;
        MsgWaitForMultipleObjects(0, nullptr, FALSE, DWORD(end - now), QS_ALLINPUT);
    }
}

// ---------- Клавіатура ----------

static INPUT keyEvent(WORD key, bool down)
{
    INPUT input = {};
    input.type = INPUT_KEYBOARD;
    input.ki.wVk = key;
    input.ki.wScan = WORD(MapVirtualKeyW(key, MAPVK_VK_TO_VSC));
    input.ki.dwFlags = down ? 0 : KEYEVENTF_KEYUP;
    return input;
}

// Натискає Ctrl разом з указаною клавішею.
static void pressCtrlWith(WORD key)
{
    INPUT events[] = {
        keyEvent(VK_CONTROL, true),
        keyEvent(key, true),
        keyEvent(key, false),
        keyEvent(VK_CONTROL, false),
    };
    SendInput(4, events, sizeof(INPUT));
}

static void pressKey(WORD key)
{
    INPUT events[] = {keyEvent(key, true), keyEvent(key, false)};
    if (key == VK_RIGHT) { // інакше це була б цифра 6 з правого блоку клавіш
        for (INPUT &event : events)
            event.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
    }
    SendInput(2, events, sizeof(INPUT));
}

static bool isDown(int key)
{
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}

// Готує клавіатуру до нашого Ctrl+C: ні сама клавіша, ні Alt не мають бути натиснуті,
// інакше вийшло б, наприклад, Ctrl+Alt+C.
static bool waitForRelease(int hotkey)
{
    // Коли Alt просто натиснули й відпустили, програми відкривають меню.
    // Код 0xE8 не належить жодній клавіші, але після нього меню не відкриється.
    pressKey(0xE8);

    // Саму клавішу (Q) чекаємо: поки її тримають, вона повторюється
    // і надрукувалася б замість виділеного тексту.
    const ULONGLONG start = GetTickCount64();
    while (isDown(hotkey)) {
        if (GetTickCount64() - start > 3000)
            return false; // тримають довше трьох секунд
        pause(5);
    }

    // Alt, Ctrl, Shift і Win не повторюються, тож не чекаємо,
    // а самі кажемо програмам, що їх уже відпустили.
    for (WORD key : {VK_LMENU, VK_RMENU, VK_LCONTROL, VK_RCONTROL,
                     VK_LSHIFT, VK_RSHIFT, VK_LWIN, VK_RWIN}) {
        if (!isDown(key))
            continue;
        INPUT release = keyEvent(key, false);
        if (key == VK_RMENU || key == VK_RCONTROL || key == VK_LWIN || key == VK_RWIN)
            release.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY; // так Windows відрізняє праві клавіші від лівих
        SendInput(1, &release, sizeof(INPUT));
    }
    return true;
}

// У вікнах командного рядка Ctrl+C зупиняє програму, тому їх не чіпаємо.
static bool isTerminal(HWND window)
{
    wchar_t name[64] = {};
    GetClassNameW(window, name, 64);
    for (const wchar_t *terminal : {L"ConsoleWindowClass", L"CASCADIA_HOSTING_WINDOW_CLASS",
                                    L"mintty", L"PuTTY"}) {
        if (std::wcscmp(name, terminal) == 0)
            return true;
    }
    return false;
}

// Звичайні текстові поля Windows (Блокнот та інші) одразу кажуть, що в них виділено.
// Повертає true, лише коли точно відомо, що нічого. Інакше доведеться пробувати Ctrl+C.
static bool isSelectionEmpty(HWND window)
{
    GUITHREADINFO info = {};
    info.cbSize = sizeof(info);
    if (!GetGUIThreadInfo(GetWindowThreadProcessId(window, nullptr), &info) || !info.hwndFocus)
        return false;

    wchar_t name[64] = {};
    GetClassNameW(info.hwndFocus, name, 64);
    bool isTextField = false;
    for (const wchar_t *known : {L"Edit", L"RichEdit20W", L"RICHEDIT50W", L"RichEditD2DPT"})
        isTextField = isTextField || lstrcmpiW(name, known) == 0;
    if (!isTextField)
        return false; // чуже поле може не знати цього запитання й відповісти навмання

    DWORD_PTR selection = 0;
    if (!SendMessageTimeoutW(info.hwndFocus, EM_GETSEL, 0, 0, SMTO_ABORTIFHUNG, 200, &selection))
        return false;
    // У двох половинах числа початок і кінець виділення. 0xFFFF означає "не вмістилося".
    return LOWORD(selection) != 0xFFFF && LOWORD(selection) == HIWORD(selection);
}

// ---------- Буфер обміну ----------

// Буфер може бути на мить зайнятий іншою програмою, тому пробуємо кілька разів.
static bool openClipboard(HWND owner)
{
    for (int i = 0; i < 20; ++i) {
        if (OpenClipboard(owner))
            return true;
        pause(10);
    }
    return false;
}

// Кладе дані у відкритий буфер.
static void putData(UINT format, const void *data, size_t size)
{
    HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
    if (!memory)
        return;
    void *target = GlobalLock(memory);
    if (target)
        std::memcpy(target, data, size);
    GlobalUnlock(memory);
    // якщо вийшло, пам'ять тепер належить Windows, інакше звільняємо самі
    if (!target || !SetClipboardData(format, memory))
        GlobalFree(memory);
}

// Просить Windows не записувати наш тимчасовий текст в історію буфера (Win+V).
static void hideFromHistory()
{
    const DWORD no = 0;
    putData(RegisterClipboardFormatW(L"CanIncludeInClipboardHistory"), &no, sizeof(no));
    putData(RegisterClipboardFormatW(L"CanUploadToCloudClipboard"), &no, sizeof(no));
    putData(RegisterClipboardFormatW(L"ExcludeClipboardContentFromMonitorProcessing"), &no, sizeof(no));
}

// Чи можна скопіювати цей формат як звичайний шматок пам'яті.
static bool canSave(UINT format)
{
    switch (format) {
    case CF_BITMAP: // Windows сама відтворить його з CF_DIB
    case CF_DSPBITMAP:
    case CF_PALETTE:
    case CF_METAFILEPICT:
    case CF_DSPMETAFILEPICT:
    case CF_ENHMETAFILE:
    case CF_DSPENHMETAFILE:
    case CF_OWNERDISPLAY:
        return false;
    }
    if (format >= CF_PRIVATEFIRST && format <= CF_GDIOBJLAST)
        return false;

    // службові записи, дійсні лише для програми, яка їх створила
    wchar_t name[64] = {};
    GetClipboardFormatNameW(format, name, 64);
    return std::wcscmp(name, L"DataObject") != 0 && std::wcscmp(name, L"Ole Private Data") != 0;
}

static bool saveClipboard(HWND owner, std::vector<ClipboardPart> &saved)
{
    if (!openClipboard(owner))
        return false;
    for (UINT format = EnumClipboardFormats(0); format != 0; format = EnumClipboardFormats(format)) {
        if (!canSave(format))
            continue;
        HANDLE memory = GetClipboardData(format);
        const size_t size = memory ? GlobalSize(memory) : 0;
        const char *data = size ? static_cast<const char *>(GlobalLock(memory)) : nullptr;
        if (data) {
            saved.push_back({format, std::vector<char>(data, data + size)});
            GlobalUnlock(memory);
        }
    }
    CloseClipboard();
    return true;
}

static void restoreClipboard(HWND owner, const std::vector<ClipboardPart> &saved)
{
    if (!openClipboard(owner))
        return;
    EmptyClipboard();
    for (const ClipboardPart &part : saved)
        putData(part.format, part.data.data(), part.data.size());
    if (!saved.empty())
        hideFromHistory(); // це старий запис, він там уже є
    CloseClipboard();
}

static std::wstring readText(HWND owner)
{
    std::wstring text;
    if (!openClipboard(owner))
        return text;
    if (HANDLE memory = GetClipboardData(CF_UNICODETEXT)) {
        if (const wchar_t *data = static_cast<const wchar_t *>(GlobalLock(memory))) {
            text.assign(data, wcsnlen(data, GlobalSize(memory) / sizeof(wchar_t)));
            GlobalUnlock(memory);
        }
    }
    CloseClipboard();
    return text;
}

static bool writeText(HWND owner, const std::wstring &text)
{
    if (!openClipboard(owner))
        return false;
    EmptyClipboard();
    putData(CF_UNICODETEXT, text.c_str(), (text.size() + 1) * sizeof(wchar_t)); // +1 - нуль у кінці
    hideFromHistory();
    CloseClipboard();
    return true;
}

// Копіює виділене. Якщо за вказаний час буфер не змінився, значить, нічого не виділено.
// settleTime - скільки ще почекати після зміни буфера, перш ніж читати.
static std::wstring copySelection(HWND owner, DWORD milliseconds, bool &clipboardChanged,
                                  DWORD settleTime = 0)
{
    const DWORD before = GetClipboardSequenceNumber();
    pressCtrlWith('C');

    const ULONGLONG start = GetTickCount64();
    while (GetTickCount64() - start < milliseconds) {
        pause(5);
        if (GetClipboardSequenceNumber() == before)
            continue;
        clipboardChanged = true;
        pause(settleTime);
        const std::wstring text = readText(owner);
        if (!text.empty())
            return text;
    }
    return std::wstring();
}

// Редактори коду без виділення копіюють цілий рядок. Для нас це означає
// "нічого не виділено", тож шукаємо позначки, які вони при цьому лишають у буфері.
static bool isLineWithoutSelection(HWND owner)
{
    // Notepad++, Visual Studio та інші
    for (const wchar_t *name : {L"MSDEVLineSelect", L"VisualStudioEditorOperationsLineCutCopyClipboardTag"}) {
        if (IsClipboardFormatAvailable(RegisterClipboardFormatW(name)))
            return true;
    }

    // VS Code пише це всередині власних даних
    const UINT format = RegisterClipboardFormatW(L"Chromium Web Custom MIME Data Format");
    if (!IsClipboardFormatAvailable(format) || !openClipboard(owner))
        return false;
    bool found = false;
    if (HANDLE memory = GetClipboardData(format)) {
        if (const wchar_t *data = static_cast<const wchar_t *>(GlobalLock(memory))) {
            const std::wstring content(data, GlobalSize(memory) / sizeof(wchar_t));
            found = content.find(L"\"isFromEmptySelection\":true") != std::wstring::npos;
            GlobalUnlock(memory);
        }
    }
    CloseClipboard();
    return found;
}

// ---------- Усе разом ----------

static bool convertSelection(HWND owner, std::wstring (*convert)(const std::wstring &),
                             int hotkey, bool switchLanguage)
{
    const HWND target = GetForegroundWindow();
    if (!target || isTerminal(target) || !waitForRelease(hotkey))
        return false;

    std::vector<ClipboardPart> saved;
    if (!saveClipboard(owner, saved))
        return false;

    bool clipboardChanged = false;
    std::wstring text;
    if (!isSelectionEmpty(target))
        text = copySelection(owner, 300, clipboardChanged);

    // Нічого не виділено, тож беремо весь текст у полі.
    const bool nothingSelected = !clipboardChanged || isLineWithoutSelection(owner);
    const bool wholeText = nothingSelected && GetForegroundWindow() == target;
    if (wholeText) {
        pressCtrlWith('A');
        // Повільна програма могла лише зараз виконати наш перший Ctrl+C.
        // Чекаємо ще трохи, щоб прочитати весь текст, а не той шматок.
        text = copySelection(owner, 1000, clipboardChanged, 60);
    } else if (nothingSelected) {
        text.clear(); // вікно вже інше, нічого не робимо
    }

    // Цілий документ випадково не переписуємо: вставлення прибрало б у ньому шрифти й малюнки.
    const bool tooLong = wholeText && text.size() > maxWholeText;
    const std::wstring converted = tooLong ? text : convert(text);

    // Якщо за цей час перейшли в інше вікно, вставляти туди не можна.
    const bool replace = converted != text && GetForegroundWindow() == target
                         && writeText(owner, converted);
    if (replace) {
        pressCtrlWith('V');
        pause(100);
        if (switchLanguage)
            switchKeyboard(target, converted);
        pause(400); // програма має встигнути забрати текст
        if (GetClipboardOwner() != owner)
            return true; // хтось уже скопіював щось нове, не затираємо
    }
    // Ми виділили весь текст, але не замінили. Знімаємо виділення,
    // бо інакше наступна натиснута літера стерла б усе.
    if (wholeText && !replace && !text.empty() && GetForegroundWindow() == target)
        pressKey(VK_RIGHT);

    if (clipboardChanged || replace)
        restoreClipboard(owner, saved);
    return replace;
}

bool convertSelection(std::wstring (*convert)(const std::wstring &), int hotkey, bool switchLanguage)
{
    // Буфером обміну має володіти якесь вікно. Створюємо невидиме, лише для цього.
    HWND owner = CreateWindowExW(0, L"STATIC", nullptr, 0, 0, 0, 0, 0, HWND_MESSAGE,
                                 nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!owner)
        return false;
    const bool replaced = convertSelection(owner, convert, hotkey, switchLanguage);
    DestroyWindow(owner);
    return replaced;
}
