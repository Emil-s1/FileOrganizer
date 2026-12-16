#define UNICODE
#define _UNICODE

#include <windows.h>
#include <shlobj.h>
#include <objbase.h>
#include <filesystem>
#include <string>
#include <vector>
#include <algorithm>
#include <cwctype>
#include <sstream>

namespace fs = std::filesystem;

constexpr int ID_PATH = 101;
constexpr int ID_BROWSE = 102;
constexpr int ID_PREVIEW = 103;
constexpr int ID_SORT = 104;
constexpr int ID_LIST = 105;
constexpr int ID_STATUS = 106;

HWND g_path = nullptr;
HWND g_list = nullptr;
HWND g_status = nullptr;
HFONT g_font = nullptr;
HFONT g_titleFont = nullptr;
HBRUSH g_background = nullptr;
HBRUSH g_panel = nullptr;
HBRUSH g_editBrush = nullptr;
std::wstring g_selectedFolder;

const COLORREF BG = RGB(15, 23, 42);
const COLORREF PANEL = RGB(25, 36, 59);
const COLORREF FIELD = RGB(18, 29, 49);
const COLORREF TEXT = RGB(232, 238, 248);
const COLORREF MUTED = RGB(154, 169, 191);
const COLORREF ACCENT = RGB(99, 102, 241);
const COLORREF GREEN = RGB(34, 197, 154);

std::wstring categoryFor(const fs::path& file) {
    std::wstring ext = file.extension().wstring();
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](wchar_t c) { return static_cast<wchar_t>(towlower(c)); });

    if (ext == L".jpg" || ext == L".jpeg" || ext == L".png" ||
        ext == L".gif" || ext == L".bmp" || ext == L".webp")
        return L"Изображения";

    if (ext == L".mp4" || ext == L".avi" || ext == L".mkv" ||
        ext == L".mov" || ext == L".wmv")
        return L"Видео";

    if (ext == L".mp3" || ext == L".wav" || ext == L".flac" ||
        ext == L".ogg" || ext == L".m4a")
        return L"Музыка";

    if (ext == L".pdf" || ext == L".doc" || ext == L".docx" ||
        ext == L".txt" || ext == L".rtf" || ext == L".odt" ||
        ext == L".xls" || ext == L".xlsx" || ext == L".ppt" ||
        ext == L".pptx" || ext == L".csv")
        return L"Документы";

    if (ext == L".zip" || ext == L".rar" || ext == L".7z" ||
        ext == L".tar" || ext == L".gz")
        return L"Архивы";

    return L"Прочее";
}

std::vector<fs::path> getFiles() {
    std::vector<fs::path> files;
    if (g_selectedFolder.empty()) return files;

    std::error_code ec;
    fs::directory_iterator it(g_selectedFolder, ec), end;
    if (ec) return files;

    for (; it != end; it.increment(ec)) {
        if (ec) { ec.clear(); continue; }
        std::error_code typeError;
        if (it->is_regular_file(typeError) && !typeError)
            files.push_back(it->path());
    }
    return files;
}

void setStatus(const std::wstring& value) {
    SetWindowTextW(g_status, value.c_str());
}

void addListLine(const std::wstring& value) {
    SendMessageW(g_list, LB_ADDSTRING, 0,
        reinterpret_cast<LPARAM>(value.c_str()));
}

void clearList() {
    SendMessageW(g_list, LB_RESETCONTENT, 0, 0);
}

void chooseFolder(HWND owner) {
    BROWSEINFOW info{};
    info.hwndOwner = owner;
    info.lpszTitle = L"Выберите папку, файлы в которой нужно упорядочить";
    info.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&info);
    if (!item) return;

    wchar_t path[MAX_PATH]{};
    if (SHGetPathFromIDListW(item, path)) {
        g_selectedFolder = path;
        SetWindowTextW(g_path, g_selectedFolder.c_str());
        setStatus(L"Папка выбрана. Нажмите «Предпросмотр».");
        clearList();
        addListLine(L"Папка готова к проверке.");
    }
    CoTaskMemFree(item);
}

void previewFiles() {
    wchar_t buffer[32768]{};
    GetWindowTextW(g_path, buffer, 32768);
    g_selectedFolder = buffer;

    if (g_selectedFolder.empty() || !fs::exists(g_selectedFolder) ||
        !fs::is_directory(g_selectedFolder)) {
        MessageBoxW(nullptr, L"Выберите существующую папку.", L"Не выбрана папка",
            MB_OK | MB_ICONWARNING);
        return;
    }

    clearList();
    auto files = getFiles();

    if (files.empty()) {
        addListLine(L"В этой папке нет файлов для сортировки.");
        setStatus(L"Проверка завершена: файлов не найдено.");
        return;
    }

    addListLine(L"ПРЕДПРОСМОТР — файлы пока не перемещены");
    addListLine(L"");
    for (const auto& file : files) {
        addListLine(file.filename().wstring() + L"     →     " + categoryFor(file));
    }
    addListLine(L"");
    addListLine(L"Всего файлов: " + std::to_wstring(files.size()));
    setStatus(L"Предпросмотр готов. Проверьте список перед сортировкой.");
}

void sortFiles(HWND owner) {
    wchar_t buffer[32768]{};
    GetWindowTextW(g_path, buffer, 32768);
    g_selectedFolder = buffer;

    if (g_selectedFolder.empty() || !fs::exists(g_selectedFolder) ||
        !fs::is_directory(g_selectedFolder)) {
        MessageBoxW(owner, L"Сначала выберите существующую папку.",
            L"Не выбрана папка", MB_OK | MB_ICONWARNING);
        return;
    }

    auto files = getFiles();
    if (files.empty()) {
        MessageBoxW(owner, L"В выбранной папке нет файлов для сортировки.",
            L"Нет файлов", MB_OK | MB_ICONINFORMATION);
        return;
    }

    int answer = MessageBoxW(owner,
        L"Будут перемещены файлы из выбранной папки в подпапки по категориям.\n\n"
        L"Файлы с совпадающими именами будут пропущены.\n"
        L"Продолжить?",
        L"Подтверждение сортировки",
        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);

    if (answer != IDYES) {
        setStatus(L"Сортировка отменена. Файлы не изменены.");
        return;
    }

    int moved = 0, skipped = 0, errors = 0;
    clearList();
    addListLine(L"РЕЗУЛЬТАТ СОРТИРОВКИ");
    addListLine(L"");

    for (const auto& file : files) {
        try {
            fs::path destination = fs::path(g_selectedFolder) / categoryFor(file);
            std::error_code ec;
            fs::create_directories(destination, ec);
            if (ec) { ++errors; continue; }

            fs::path target = destination / file.filename();
            if (fs::exists(target)) {
                ++skipped;
                addListLine(L"Пропущен: " + file.filename().wstring() +
                    L" (такое имя уже есть)");
                continue;
            }

            fs::rename(file, target, ec);
            if (ec) {
                ++errors;
                addListLine(L"Ошибка: " + file.filename().wstring());
            } else {
                ++moved;
                addListLine(L"Перемещён: " + file.filename().wstring() +
                    L"  →  " + categoryFor(file));
            }
        } catch (...) {
            ++errors;
        }
    }

    addListLine(L"");
    addListLine(L"Перемещено: " + std::to_wstring(moved));
    addListLine(L"Пропущено: " + std::to_wstring(skipped));
    addListLine(L"Ошибок: " + std::to_wstring(errors));

    setStatus(L"Готово. Перемещено: " + std::to_wstring(moved) +
        L" | Пропущено: " + std::to_wstring(skipped) +
        L" | Ошибок: " + std::to_wstring(errors));
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_background = CreateSolidBrush(BG);
        g_panel = CreateSolidBrush(PANEL);
        g_editBrush = CreateSolidBrush(FIELD);

        g_font = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

        g_titleFont = CreateFontW(29, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

        HWND title = CreateWindowW(L"STATIC", L"Организатор файлов",
            WS_CHILD | WS_VISIBLE, 28, 22, 700, 42, hwnd, nullptr, nullptr, nullptr);
        HWND subtitle = CreateWindowW(L"STATIC",
            L"Приведите файлы в порядок за несколько нажатий",
            WS_CHILD | WS_VISIBLE, 30, 66, 720, 27, hwnd, nullptr, nullptr, nullptr);
        HWND folderLabel = CreateWindowW(L"STATIC", L"ПАПКА ДЛЯ СОРТИРОВКИ",
            WS_CHILD | WS_VISIBLE, 30, 119, 300, 22, hwnd, nullptr, nullptr, nullptr);

        g_path = CreateWindowExW(0, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
            30, 146, 570, 38, hwnd, (HMENU)ID_PATH, nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"Обзор…",
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            612, 146, 145, 38, hwnd, (HMENU)ID_BROWSE, nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"Предпросмотр",
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            30, 205, 190, 43, hwnd, (HMENU)ID_PREVIEW, nullptr, nullptr);

        CreateWindowW(L"BUTTON", L"Начать сортировку",
            WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
            232, 205, 220, 43, hwnd, (HMENU)ID_SORT, nullptr, nullptr);

        HWND resultLabel = CreateWindowW(L"STATIC", L"РЕЗУЛЬТАТ И ХОД РАБОТЫ",
            WS_CHILD | WS_VISIBLE, 30, 275, 400, 23, hwnd, nullptr, nullptr, nullptr);

        g_list = CreateWindowExW(0, L"LISTBOX", nullptr,
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOINTEGRALHEIGHT |
            LBS_HASSTRINGS | WS_BORDER,
            30, 303, 727, 225, hwnd, (HMENU)ID_LIST, nullptr, nullptr);

        g_status = CreateWindowW(L"STATIC", L"Готов к работе",
            WS_CHILD | WS_VISIBLE, 30, 548, 727, 28, hwnd,
            (HMENU)ID_STATUS, nullptr, nullptr);

        for (HWND control : { title, subtitle, folderLabel, g_path,
                              g_list, resultLabel, g_status }) {
            SendMessageW(control, WM_SETFONT, (WPARAM)g_font, TRUE);
        }
        SendMessageW(title, WM_SETFONT, (WPARAM)g_titleFont, TRUE);
        addListLine(L"1. Выберите папку.");
        addListLine(L"2. Нажмите «Предпросмотр», чтобы проверить план.");
        addListLine(L"3. Нажмите «Начать сортировку», когда будете готовы.");
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_BROWSE: chooseFolder(hwnd); return 0;
        case ID_PREVIEW: previewFiles(); return 0;
        case ID_SORT: sortFiles(hwnd); return 0;
        }
        break;

    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wParam;
        SetTextColor(dc, TEXT);
        SetBkColor(dc, BG);
        return (LRESULT)g_background;
    }

    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX: {
        HDC dc = (HDC)wParam;
        SetTextColor(dc, TEXT);
        SetBkColor(dc, FIELD);
        return (LRESULT)g_editBrush;
    }

    case WM_DRAWITEM: {
        auto* dis = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
        if (dis->CtlType == ODT_BUTTON) {
            bool primary = dis->CtlID == ID_SORT;
            COLORREF fill = primary ? ACCENT : RGB(43, 58, 84);
            if (dis->itemState & ODS_SELECTED)
                fill = primary ? RGB(79, 82, 220) : RGB(57, 73, 101);

            HBRUSH brush = CreateSolidBrush(fill);
            HBRUSH oldBrush = (HBRUSH)SelectObject(dis->hDC, brush);
            HPEN pen = CreatePen(PS_SOLID, 1, fill);
            HPEN oldPen = (HPEN)SelectObject(dis->hDC, pen);
            RoundRect(dis->hDC, dis->rcItem.left, dis->rcItem.top,
                dis->rcItem.right, dis->rcItem.bottom, 10, 10);
            SelectObject(dis->hDC, oldBrush);
            SelectObject(dis->hDC, oldPen);
            DeleteObject(brush);
            DeleteObject(pen);

            wchar_t caption[128]{};
            GetWindowTextW(dis->hwndItem, caption, 128);
            SetBkMode(dis->hDC, TRANSPARENT);
            SetTextColor(dis->hDC, RGB(255, 255, 255));
            HFONT oldFont = (HFONT)SelectObject(dis->hDC, g_font);
            DrawTextW(dis->hDC, caption, -1, &dis->rcItem,
                DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            SelectObject(dis->hDC, oldFont);
            return TRUE;
        }
        break;
    }

    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wParam, &rc, g_background);
        return 1;
    }

    case WM_DESTROY:
        if (g_font) DeleteObject(g_font);
        if (g_titleFont) DeleteObject(g_titleFont);
        if (g_background) DeleteObject(g_background);
        if (g_panel) DeleteObject(g_panel);
        if (g_editBrush) DeleteObject(g_editBrush);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    INITCOMMONCONTROLSEX controls{ sizeof(controls), ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&controls);

    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"FileOrganizerModernWindow";
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(BG);

    if (!RegisterClassW(&wc)) return 1;

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"File Organizer",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 810, 650,
        nullptr, nullptr, instance, nullptr);

    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
