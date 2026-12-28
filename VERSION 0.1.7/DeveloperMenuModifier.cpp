// Developer Menu Modifier: PowerShell, Command Prompt, GCC, G++, Zig and tool entries (x64)
// MSVC:  cl /EHsc /O2 /DUNICODE /D_UNICODE DeveloperMenuModifier.cpp
// MinGW: g++ -O2 -municode -mwindows -static DeveloperMenuModifier.cpp -o DeveloperMenuModifier.exe -lgdi32 -lshell32 -ladvapi32 -lcomdlg32
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <commdlg.h>
#include <tlhelp32.h>
#include <wchar.h>
#include <string>
#include <vector>
#include <map>
#include "compile_icon.h"
#include "open-in-wsl-v2.h"
#include "sha256-icon.h"
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "comdlg32.lib")

using std::wstring;

#define TITLE L"Developer Menu Modifier 0.1.7"
static const wchar_t* UNROOT = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\";
static const wchar_t* SETTINGS = L"Software\\DeveloperMenuModifier";
static const wchar_t* OLD_SETTINGS = L"Software\\RightClickHere";  // former name
static const wchar_t* ROOTS[] = { L"Directory\\Shell\\", L"Directory\\Background\\Shell\\", L"Drive\\Shell\\" };

// The Command Prompt entries are top level. The rest go in the Developer Tools submenu.
enum { TERMINAL, ADMIN, CMD, CMDADMIN, GCC, GXX, ZIG, COPYPATH, WSL, SHA, DEVMGR,
       MAKEFILES, PROGRAM_TEMPLATES, ITEMS };
static const wchar_t* SUBMENU = L"DeveloperTools";
static const wchar_t* FILE_ROOT = L"*\\Shell\\";
struct Item { const wchar_t *key, *name, *text; };
static const Item ITEM[ITEMS] = {
    { L"WindowsTerminalHere",      L"PowerShell",       L"Open PowerShell Here" },
    { L"WindowsTerminalHereAdmin", L"PowerShell (Admin)", L"Open PowerShell as Admin Here" },
    { L"CommandPromptHere",        L"Command Prompt",   L"Open Command Prompt Here" },
    { L"CommandPromptHereAdmin",   L"Cmd (Admin)",      L"Open Command Prompt as Admin Here" },
    { L"GccMakeHere",              L"GCC compile",      L"Compile with GCC (gcc.make)" },
    { L"GxxMakeHere",              L"G++ compile",      L"Compile with G++ (gpp.make)" },
    { L"ZigMakeHere",              L"Zig compile",      L"Compile with Zig (zig.make)" },
    { L"CopyFullPath",             L"Copy Full Path",   L"Copy Full Path" },
    { L"OpenInWsl",                L"Open in WSL",      L"Open Folder in WSL" },
    { L"CalculateSha256",          L"SHA256",           L"Calculate SHA256" },
    { L"OpenDeviceManager",        L"Device Manager",   L"Open Device Manager" },
    { L"MakeFilesHere",            L"Make files",       L"Make files" },
    { L"ProgramTemplates",         L"Program Templates", L"Program Templates" },
};
struct Choice { bool on; std::wstring text; };

// Top-level registry key name. Explorer lists entries in the order of these names, so
// a "00" prefix comes first. The Terminal names are only used to remove 0.1.6 entries.
static std::wstring Verb(int i) {
    return std::wstring(i <= CMDADMIN ? L"00" : L"") + ITEM[i].key;
}
#define BLUE RGB(0, 95, 184)
#define TEXT_COLOR RGB(25, 25, 25)
#define RED RGB(200, 0, 0)
#define INTRO L"WARNING: This changes the Windows registry.\n"
#define RISK L"USE AT YOUR OWN RISK.\n"
enum { ID_YES = 101, ID_NO, ID_EXIT, ID_ABOUT, ID_LINK, ID_CHECK = 200, ID_EDIT = 300,
       ID_CUSTOM = 400, ID_LIST, ID_TEXT, ID_ACTION, ID_BROWSE, ID_CONSOLE, ID_ICONPATH,
       ID_PICK, ID_CLEAR, ID_ENABLE, ID_NEW, ID_DELETE, ID_PREVIEW, ID_ARGS, ID_DIR, ID_FOLDER, ID_CLASSIC };

typedef struct { const wchar_t *body; int done, result; } Dialog;

static int dpi = 96;
static HFONT bodyFont, headFont, buttonFont;

static int S(int v) { return MulDiv(v, dpi, 96); }

static HFONT MakeFont(int pt, int weight, const wchar_t *face)
{
    return CreateFontW(-MulDiv(pt, dpi, 72), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET,
                       0, 0, CLEARTYPE_QUALITY, 0, face);
}

static int ShowDialog(HWND owner, const wchar_t *caption, const wchar_t *body,
                      const wchar_t *yes, const wchar_t *no, BOOL menu);

static void ShowAbout(HWND owner)
{
    ShowDialog(owner, L"About This Program",
        L"Written By: C. Williams\nTerminal entries based on code by Scott Hanselman (shanselman)\nVersion: 0.1.7",
        L"OK", NULL, FALSE);
}

static void ShowChanges(HWND owner)
{
    ShowDialog(owner, L"What This Changes",
        L"For all users of this computer:\n\n"
        L"Under HKLM\\Software\\Classes, in Directory\\Shell, Directory\\Background\\Shell "
        L"and Drive\\Shell: the two Command Prompt entries and a DeveloperTools submenu. A "
        L"DeveloperTools submenu for files goes under *\\Shell. Unchecked items are removed. "
        L"Custom entries are named ZzDevMenu01 to ZzDevMenu10.\n\n"
        L"The classic menu button creates or deletes a key for your user account under "
        L"HKCU\\Software\\Classes\\CLSID\\\n{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}.\n\n"
        L"Your choices under HKLM\\Software\\DeveloperMenuModifier, an Apps && features entry, "
        L"and files in Program Files\\DeveloperMenuModifier.\n\n"
        L"Apply also removes the Apps && features entries and program copies of the "
        L"older installers and Right-Click Menu Here.\n\n"
        L"Options in gcc.make, gpp.make and zig.make can make the compiler run code, so only use "
        L"files you trust.",
        L"OK", NULL, FALSE);
}

static void DrawLink(const DRAWITEMSTRUCT *d)
{
    HFONT font = CreateFontW(-MulDiv(12, dpi, 72), 0, 0, 0, FW_SEMIBOLD, 0, TRUE, 0,
                             DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    HFONT old = (HFONT)SelectObject(d->hDC, font);
    RECT r = d->rcItem;

    FillRect(d->hDC, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, BLUE);
    DrawTextW(d->hDC, L"See exactly what this changes", -1, &r, DT_VCENTER | DT_SINGLELINE);
    if (d->itemState & ODS_FOCUS) {
        SetTextColor(d->hDC, TEXT_COLOR);
        DrawFocusRect(d->hDC, &r);
    }
    SelectObject(d->hDC, old);
    DeleteObject(font);
}

/* Word-wraps text; \001 starts red and \002 ends it. Returns the height. */
static int DrawRich(HDC dc, const wchar_t *p, const RECT *r, BOOL paint)
{
    int x = r->left, y = r->top;
    TEXTMETRICW tm;
    SIZE size;

    GetTextMetricsW(dc, &tm);
    while (*p) {
        if (*p == L'\n') { x = r->left; y += tm.tmHeight; p++; }
        else if (*p == 1) { SetTextColor(dc, RED); p++; }
        else if (*p == 2) { SetTextColor(dc, TEXT_COLOR); p++; }
        else if (*p == L' ') {
            GetTextExtentPoint32W(dc, p, 1, &size);
            x += size.cx;
            p++;
        } else {
            int n = (int)wcscspn(p, L" \n\001\002");
            GetTextExtentPoint32W(dc, p, n, &size);
            if (x > r->left && x + size.cx > r->right) { x = r->left; y += tm.tmHeight; }
            if (paint) TextOutW(dc, x, y, p, n);
            x += size.cx;
            p += n;
        }
    }
    return y + tm.tmHeight - r->top;
}

static void DrawButton(const DRAWITEMSTRUCT *d)
{
    BOOL solid = d->CtlID == ID_YES;
    HBRUSH fill = CreateSolidBrush(solid ? BLUE : RGB(255, 255, 255));
    HBRUSH edge = CreateSolidBrush(BLUE);
    RECT r = d->rcItem;
    wchar_t text[32];

    FillRect(d->hDC, &r, fill);
    FrameRect(d->hDC, &r, edge);
    InflateRect(&r, -1, -1);
    FrameRect(d->hDC, &r, edge);

    GetWindowTextW(d->hwndItem, text, 32);
    SelectObject(d->hDC, buttonFont);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, solid ? RGB(255, 255, 255) : BLUE);
    DrawTextW(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    if (d->itemState & ODS_FOCUS) {
        InflateRect(&r, -4, -4);
        SetTextColor(d->hDC, TEXT_COLOR);
        DrawFocusRect(d->hDC, &r);
    }
    DeleteObject(fill);
    DeleteObject(edge);
}

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    Dialog *d = (Dialog *)GetWindowLongPtrW(w, GWLP_USERDATA);

    switch (msg) {
    case WM_NCCREATE:
        SetWindowLongPtrW(w, GWLP_USERDATA,
                          (LONG_PTR)((CREATESTRUCTW *)lp)->lpCreateParams);
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        RECT r;
        GetClientRect(w, &r);
        r.left = r.top = S(28);
        r.right -= S(28);
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, headFont);
        SetTextColor(dc, BLUE);
        DrawTextW(dc, TITLE, -1, &r, DT_SINGLELINE);
        r.top += S(52);
        SelectObject(dc, bodyFont);
        SetTextColor(dc, TEXT_COLOR);
        if (wcsstr(d->body, INTRO RISK) == d->body) {
            r.top += DrawTextW(dc, INTRO, lstrlenW(INTRO) - 1, &r, DT_WORDBREAK);
            SetTextColor(dc, RED);
            r.top += DrawTextW(dc, RISK, lstrlenW(RISK) - 1, &r, DT_CENTER | DT_WORDBREAK);
            SetTextColor(dc, TEXT_COLOR);
            DrawTextW(dc, d->body + lstrlenW(INTRO RISK), -1, &r, DT_WORDBREAK);
        } else if (wcschr(d->body, 1)) {
            DrawRich(dc, d->body, &r, TRUE);
        } else {
            DrawTextW(dc, d->body, -1, &r, DT_WORDBREAK | DT_EDITCONTROL);
        }
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DRAWITEM:
        if (((const DRAWITEMSTRUCT *)lp)->CtlID == ID_LINK)
            DrawLink((const DRAWITEMSTRUCT *)lp);
        else
            DrawButton((const DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_SETCURSOR:
        if (GetDlgCtrlID((HWND)wp) == ID_LINK) {
            SetCursor(LoadCursor(NULL, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK && GetDlgCtrlID(GetFocus()) == ID_LINK)
            wp = ID_LINK;
        switch (LOWORD(wp)) {
        case ID_EXIT:  ExitProcess(0);
        case ID_LINK:  ShowChanges(w); return 0;
        case ID_ABOUT: ShowAbout(w); return 0;
        case IDOK:     d->result = GetDlgCtrlID(GetFocus()) == ID_YES ? 1 : GetDlgCtrlID(GetFocus()) == ID_NO ? 2 : 0; break;
        case ID_YES:   d->result = 1; break;
        case ID_NO:    d->result = 2; break;
        case IDCANCEL: d->result = 0; break;
        default:       return 0;
        }
        d->done = 1;
        return 0;
    case WM_CLOSE:
        d->done = 1;
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HWND MakeButton(HWND parent, const wchar_t *text, int id, int x, int y)
{
    return CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                         x, y, S(120), S(46), parent, (HMENU)(INT_PTR)id, NULL, NULL);
}

static int ShowDialog(HWND owner, const wchar_t *caption, const wchar_t *body,
                      const wchar_t *yes, const wchar_t *no, BOOL menu)
{
    Dialog d = { body, 0, 0 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    int width = S(520), bodyHeight, height, x;
    RECT r = { 0, 0, width, 0 };
    HDC dc = GetDC(NULL);
    HMENU bar = NULL;
    HWND w, first, last;
    MSG msg;

    SelectObject(dc, bodyFont);
    if (wcschr(body, 1))
        r.bottom = DrawRich(dc, body, &r, FALSE);
    else
        // DT_EDITCONTROL breaks over-long words, so this height matches what is drawn.
        DrawTextW(dc, body, -1, &r, DT_WORDBREAK | DT_EDITCONTROL | DT_CALCRECT);
    ReleaseDC(NULL, dc);
    bodyHeight = r.bottom;
    height = S(28 + 52) + bodyHeight + S(28 + 46 + 28);

    if (menu) {
        HMENU file = CreatePopupMenu(), about = CreatePopupMenu();
        bar = CreateMenu();
        AppendMenuW(file, MF_STRING, ID_EXIT, L"E&xit");
        AppendMenuW(about, MF_STRING, ID_ABOUT, L"About This Program");
        AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, L"&File");
        AppendMenuW(bar, MF_POPUP, (UINT_PTR)about, L"&About");
    }

    SetRect(&r, 0, 0, width + S(56), height);
    AdjustWindowRect(&r, style, menu);
    w = CreateWindowW(L"ClassicMenuWindow", caption, style,
                      (GetSystemMetrics(SM_CXSCREEN) - (r.right - r.left)) / 2,
                      (GetSystemMetrics(SM_CYSCREEN) - (r.bottom - r.top)) / 2,
                      r.right - r.left, r.bottom - r.top, owner, bar, NULL, &d);
    if (!w) return 0;

    x = width + S(28) - S(120);
    if (no) {
        first = MakeButton(w, yes, ID_YES, x - S(132), height - S(74));
        last = MakeButton(w, no, ID_NO, x, height - S(74));
    } else {
        first = last = MakeButton(w, yes, ID_YES, x, height - S(74));
    }
    (void)first;

    if (wcsstr(body, INTRO) == body) {
        HWND link = MakeButton(w, L"", ID_LINK, S(28), height - S(74));
        SetWindowPos(link, NULL, 0, 0, S(256), S(46), SWP_NOMOVE | SWP_NOZORDER);
        if (menu) last = link;  /* Enter must not change anything by accident */
    }

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(w, SW_SHOW);
    SetForegroundWindow(w);
    SetFocus(last);

    while (!d.done && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(w, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (owner) EnableWindow(owner, TRUE);
    DestroyWindow(w);
    return d.result;
}

static wstring Env(const wchar_t* s) {
    wchar_t b[MAX_PATH] = L"";
    ExpandEnvironmentStringsW(s, b, MAX_PATH);
    return b;
}
static wstring SelfPath() {
    wchar_t b[MAX_PATH] = L"";
    GetModuleFileNameW(nullptr, b, MAX_PATH);
    return b;
}
static wstring InstallDir() { return Env(L"%ProgramW6432%\\DeveloperMenuModifier"); }

static bool SetValue(const wstring& key, const wchar_t* name, const wstring& data, DWORD type = REG_SZ) {
    HKEY h;
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, nullptr, 0,
                        KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &h, nullptr) != ERROR_SUCCESS)
        return false;
    LONG r = RegSetValueExW(h, name, 0, type, reinterpret_cast<const BYTE*>(data.c_str()),
                            static_cast<DWORD>((data.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
    return r == ERROR_SUCCESS;
}

// A key that is already missing counts as removed.
static bool DeleteKey(HKEY root, const wstring& path) {
    size_t cut = path.rfind(L'\\');
    HKEY h;
    LONG r = RegOpenKeyExW(root, path.substr(0, cut).c_str(), 0,
                           KEY_READ | KEY_WRITE | DELETE | KEY_WOW64_64KEY, &h);
    if (r == ERROR_FILE_NOT_FOUND) return true;
    if (r != ERROR_SUCCESS) return false;
    r = RegDeleteTreeW(h, path.substr(cut + 1).c_str());
    RegCloseKey(h);
    return r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND;
}

static bool GetValue(const wchar_t* key, const wstring& name, wstring& out) {
    HKEY h;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, key, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &h) != ERROR_SUCCESS)
        return false;
    wchar_t b[1024] = L"";
    DWORD size = sizeof(b);
    LONG r = RegGetValueW(h, nullptr, name.empty() ? nullptr : name.c_str(), RRF_RT_REG_SZ, nullptr, b, &size);
    RegCloseKey(h);
    if (r == ERROR_SUCCESS) out = b;
    return r == ERROR_SUCCESS;
}

// Saved choices first, then whatever the older installers left, then defaults.
static void Load(Choice (&c)[ITEMS]) {
    bool found = false;
    for (int i = 0; i < ITEMS; ++i) {
        c[i] = { false, ITEM[i].text };
        wstring on;
        bool saved = false;
        for (const wchar_t* from : { SETTINGS, OLD_SETTINGS }) {
            if (!GetValue(from, wstring(ITEM[i].key) + L".On", on)) continue;
            c[i].on = on == L"1";
            GetValue(from, wstring(ITEM[i].key) + L".Text", c[i].text);
            saved = found = true;
            break;
        }
        if (saved) continue;
        if (i == CMD || i == CMDADMIN || i >= COPYPATH) { c[i].on = true; continue; }  // new tools start enabled
        for (const wchar_t* root : ROOTS) {
            wstring key = wstring(L"Software\\Classes\\") + root + ITEM[i].key;
            wstring now = wstring(L"Software\\Classes\\") + root + Verb(i);
            if (GetValue(now.c_str(), L"", c[i].text) || GetValue(key.c_str(), L"", c[i].text)) {
                c[i].on = found = true;
                break;
            }
        }
    }
    if (c[GCC].text == L"Compile with &GCC (gcc.make)")  // earlier default
        c[GCC].text = ITEM[GCC].text;
    // Saved Terminal defaults take the new names, with or without an & shortcut
    // mark. Text you changed is kept.
    for (int i : { TERMINAL, ADMIN }) {
        wstring plain = c[i].text;
        for (size_t at; (at = plain.find(L'&')) != wstring::npos;) plain.erase(at, 1);
        if (plain == (i == TERMINAL ? L"Open Windows Terminal Here" : L"Open Terminal as Admin Here"))
            c[i].text = ITEM[i].text;
    }
    if (!found)
        for (Choice& x : c) x.on = true;
}

static bool RemoveEntry(int i) {
    bool ok = true;
    for (const wchar_t* root : ROOTS) {
        ok &= DeleteKey(HKEY_CLASSES_ROOT, wstring(root) + ITEM[i].key);
        ok &= DeleteKey(HKEY_CLASSES_ROOT, wstring(root) + Verb(i));  // current name
    }
    return ok;
}

// Deletes our copy of a program and its folder. A running program cannot
// delete itself, so in that case the work waits for a restart.
static void RemoveFiles(const wchar_t* name) {
    wstring dir = Env(L"%ProgramW6432%\\") + name;
    wstring exe = dir + L"\\" + name + L".exe";
    DeleteFileW((dir + L"\\build.cmd").c_str());
    for (const wchar_t* file : { L"\\gcc.make", L"\\gpp.make", L"\\zig.make" })
        DeleteFileW((dir + file).c_str());
    DeleteFileW((dir + L"\\compile.ico").c_str());
    DeleteFileW((dir + L"\\open-in-wsl.ico").c_str());
    DeleteFileW((dir + L"\\sha256.ico").c_str());
    if (lstrcmpiW(SelfPath().c_str(), exe.c_str()) == 0) {
        MoveFileExW(exe.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
        MoveFileExW(dir.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    } else {
        DeleteFileW(exe.c_str());
        RemoveDirectoryW(dir.c_str());
    }
}

static bool RemoveOldInstallers() {
    bool ok = true;
    for (const wchar_t* name : { L"WindowsTerminalHere", L"GccMakeHere", L"ZigMakeHere", L"RightClickHere" }) {
        ok &= DeleteKey(HKEY_LOCAL_MACHINE, wstring(UNROOT) + name);
        RemoveFiles(name);
    }
    ok &= DeleteKey(HKEY_LOCAL_MACHINE, OLD_SETTINGS);
    return ok;
}

static bool WriteData(const wstring& path, const void* data, DWORD size) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL saved = WriteFile(file, data, size, &written, nullptr);
    CloseHandle(file);
    return saved && written == size;
}

static bool WriteNewData(const wstring& path, const void* data, DWORD size) {
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL saved = WriteFile(file, data, size, &written, nullptr);
    DWORD error = saved && written == size ? ERROR_SUCCESS
                  : saved ? ERROR_WRITE_FAULT : GetLastError();
    if (!CloseHandle(file) && error == ERROR_SUCCESS) error = GetLastError();
    if (error != ERROR_SUCCESS) {
        DeleteFileW(path.c_str());
        SetLastError(error);
        return false;
    }
    return true;
}

static bool CreateHelloWorldFile(const wstring& dir, const wchar_t* name) {
    DWORD attributes = GetFileAttributesW(dir.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        SetLastError(attributes == INVALID_FILE_ATTRIBUTES ? GetLastError() : ERROR_DIRECTORY);
        return false;
    }

    static const char c[] =
        "#include <stdio.h>\n\n"
        "int main(void) {\n"
        "    printf(\"Hello, world!\\n\");\n"
        "    return 0;\n"
        "}\n";
    static const char cpp[] =
        "#include <iostream>\n\n"
        "int main() {\n"
        "    std::cout << \"Hello, world!\\n\";\n"
        "    return 0;\n"
        "}\n";
    static const char zig[] =
        "const std = @import(\"std\");\n\n"
        "pub fn main() void {\n"
        "    std.debug.print(\"Hello, world!\\n\", .{});\n"
        "}\n";
    const char* text = nullptr;
    size_t size = 0;
    if (lstrcmpW(name, L"main.c") == 0) {
        text = c;
        size = sizeof(c) - 1;
    } else if (lstrcmpW(name, L"main.cpp") == 0) {
        text = cpp;
        size = sizeof(cpp) - 1;
    } else if (lstrcmpW(name, L"main.zig") == 0) {
        text = zig;
        size = sizeof(zig) - 1;
    } else {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }
    return WriteNewData(dir + L"\\" + name, text, static_cast<DWORD>(size));
}

// Starter files for the compile entries. gcc and g++ read theirs as arguments
// (@file), and build.cmd runs each line of zig.make as a zig command.
struct Template { const wchar_t* file; const char* body; };
static const Template TEMPLATES[] = {
    { L"gcc.make", "-Wall\r\n-Wextra\r\nmain.c\r\n-o main.exe\r\n" },
    { L"gpp.make", "-std=c++17\r\n-Wall\r\n-Wextra\r\nmain.cpp\r\n-o main.exe\r\n" },
    { L"zig.make", "build-exe main.zig\r\n" },
};

static bool CopyMakeTemplate(const wstring& dir, const wchar_t* name) {
    DWORD attributes = GetFileAttributesW(dir.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY)) {
        SetLastError(attributes == INVALID_FILE_ATTRIBUTES ? GetLastError() : ERROR_DIRECTORY);
        return false;
    }

    bool known = false;
    for (const Template& t : TEMPLATES)
        if (lstrcmpW(name, t.file) == 0) { known = true; break; }
    if (!known) {
        SetLastError(ERROR_INVALID_PARAMETER);
        return false;
    }

    const wstring source = InstallDir() + L"\\" + name;
    const wstring target = dir + L"\\" + name;
    if (CopyFileW(source.c_str(), target.c_str(), TRUE)) return true;
    const DWORD error = GetLastError();
    if (error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS) return true;
    SetLastError(error);
    return false;
}

static bool WriteTemplates() {
    bool ok = true;
    for (const Template& t : TEMPLATES)
        ok &= WriteData(InstallDir() + L"\\" + t.file, t.body, (DWORD)strlen(t.body));
    return ok;
}

// The Make files entry has its own submenu. An existing file is never overwritten.
static bool AddMakeFiles(const wstring& key, const wstring& text, const wstring& icon) {
    bool ok = SetValue(key, L"MUIVerb", text);
    ok &= SetValue(key, L"SubCommands", L"");
    ok &= SetValue(key, L"Icon", icon, REG_EXPAND_SZ);
    for (const Template& t : TEMPLATES) {
        const wstring item = key + L"\\shell\\" + t.file;
        const wstring command = L"\"" + InstallDir() +
            L"\\DeveloperMenuModifier.exe\" /copy-make-template \"%V.\" \"" + t.file + L"\"";
        ok &= SetValue(item, nullptr, t.file);
        ok &= SetValue(item, L"Icon", icon, REG_EXPAND_SZ);
        ok &= SetValue(item + L"\\command", nullptr, command);
    }
    return ok;
}

static bool AddProgramTemplates(const wstring& key, const wstring& icon) {
    bool ok = SetValue(key, L"MUIVerb", L"Templates");
    ok &= SetValue(key, L"SubCommands", L"");
    ok &= SetValue(key, L"Icon", icon, REG_EXPAND_SZ);
    for (const wchar_t* file : { L"main.c", L"main.cpp", L"main.zig" }) {
        const wstring item = key + L"\\shell\\" + file;
        const wstring command = L"\"" + InstallDir() +
            L"\\DeveloperMenuModifier.exe\" /create-hello-world \"%V.\" \"" + file + L"\"";
        ok &= SetValue(item, nullptr, file);
        ok &= SetValue(item, L"Icon", icon, REG_EXPAND_SZ);
        ok &= SetValue(item + L"\\command", nullptr, command);
    }
    return ok;
}

static bool WriteBuildScript(const wstring& path) {
    const char script[] =
        "@echo off\r\n"
        "pushd \"%~1\"\r\n"
        "for /f \"usebackq delims=\" %%a in (\"zig.make\") do call zig %%a\r\n"
        "echo.\r\n"
        "pause\r\n";
    return WriteData(path, script, sizeof(script) - 1);
}

// Keeps a copy of this program and lists it in Apps & features.
static bool InstallSelf() {
    CreateDirectoryW(InstallDir().c_str(), nullptr);
    wstring target = InstallDir() + L"\\DeveloperMenuModifier.exe";
    wstring self = SelfPath();
    if (lstrcmpiW(self.c_str(), target.c_str()) != 0 && !CopyFileW(self.c_str(), target.c_str(), FALSE))
        return false;
    const wstring un = wstring(UNROOT) + L"DeveloperMenuModifier";
    bool ok = SetValue(un, L"DisplayName", L"Developer Menu Modifier");
    ok &= SetValue(un, L"UninstallString", L"\"" + target + L"\" /uninstall");
    return ok;
}

// ---- Classic right-click menu (Windows 11), for the current user ----

#define CLASSIC_ROOT L"Software\\Classes\\CLSID\\{86ca1aa0-34aa-4e8b-a509-50c905bae2a2}"
#define CLASSIC_KEY CLASSIC_ROOT L"\\InprocServer32"

static bool ClassicEnabled() {
    wchar_t value[8];
    DWORD size = sizeof(value);
    return RegGetValueW(HKEY_CURRENT_USER, CLASSIC_KEY, nullptr, RRF_RT_REG_SZ, nullptr,
                        value, &size) == ERROR_SUCCESS && value[0] == 0;
}

// Also records the change, so Uninstall All only undoes what this program turned on.
static bool SetClassic(bool on) {
    bool ok = false;
    if (on) {
        HKEY key;
        if (RegCreateKeyExW(HKEY_CURRENT_USER, CLASSIC_KEY, 0, nullptr, 0, KEY_SET_VALUE,
                            nullptr, &key, nullptr) == ERROR_SUCCESS) {
            ok = RegSetValueExW(key, nullptr, 0, REG_SZ, reinterpret_cast<const BYTE*>(L""),
                                sizeof(wchar_t)) == ERROR_SUCCESS;
            RegCloseKey(key);
        }
    } else {
        ok = DeleteKey(HKEY_CURRENT_USER, CLASSIC_ROOT);
    }
    if (ok) ok = SetValue(SETTINGS, L"ClassicMenu", on ? L"1" : L"0");
    return ok;
}

// Counts Explorer processes in this session, optionally ending them.
static int Explorers(bool end) {
    DWORD mine = 0, theirs;
    int count = 0;
    PROCESSENTRY32W p = { sizeof(p) };
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    ProcessIdToSessionId(GetCurrentProcessId(), &mine);
    if (Process32FirstW(snap, &p)) do {
        if (lstrcmpiW(p.szExeFile, L"explorer.exe")) continue;
        if (!ProcessIdToSessionId(p.th32ProcessID, &theirs) || theirs != mine) continue;
        count++;
        if (end) {
            HANDLE h = OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, p.th32ProcessID);
            if (h) {
                TerminateProcess(h, 1);
                WaitForSingleObject(h, 5000);
                CloseHandle(h);
            }
        }
    } while (Process32NextW(snap, &p));
    CloseHandle(snap);
    return count;
}

// This program runs as administrator. If Windows does not restart Explorer by itself,
// it is started with the old shell's token so that it is not elevated.
static bool RestartExplorer() {
    HANDLE token = nullptr, copy = nullptr;
    DWORD pid = 0;
    GetWindowThreadProcessId(GetShellWindow(), &pid);
    HANDLE shell = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (shell) {
        if (OpenProcessToken(shell, TOKEN_DUPLICATE, &token)) {
            DuplicateTokenEx(token, MAXIMUM_ALLOWED, nullptr, SecurityImpersonation,
                             TokenPrimary, &copy);
            CloseHandle(token);
        }
        CloseHandle(shell);
    }

    Explorers(true);
    Sleep(3000);
    bool ok = Explorers(false) > 0;
    if (!ok && copy) {
        STARTUPINFOW si = { sizeof(si) };
        PROCESS_INFORMATION pi = {};
        const wstring path = Env(L"%SystemRoot%\\explorer.exe");
        ok = CreateProcessWithTokenW(copy, 0, path.c_str(), nullptr, 0, nullptr, nullptr, &si, &pi);
        if (ok) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
    }
    if (copy) CloseHandle(copy);
    return ok;
}

static void OfferRestart(HWND owner) {
    if (ShowDialog(owner, TITLE,
            L"Done. Restart Windows Explorer now to apply the classic menu change?\n\n"
            L"\001FINISH\002 ALL file copies first.\n"
            L"Your taskbar WILL \001DISAPPEAR\002 briefly and ALL open folder windows will close."
            L"\n\nChoose NO to apply it at your next reboot.",
            L"Yes", L"No", FALSE) == 1 && !RestartExplorer())
        ShowDialog(owner, TITLE, L"Explorer did not start again. Press Ctrl+Shift+Esc, choose "
                   L"Run new task and enter explorer.exe.", L"OK", NULL, FALSE);
}

static void Report(HWND owner, bool ok, const wchar_t* good)
{
    ShowDialog(owner, TITLE, ok ? good : L"\001Some items could not be changed.\002", L"OK", NULL, FALSE);
}

// ---- Custom entries ----

#define MAX_CUSTOM 10
struct Custom {
    std::wstring text, exe, args, dir, icon;
    bool console = true, on = true;
};

static std::wstring Number(int id) { return std::wstring(1, L'0' + id / 10) + wchar_t(L'0' + id % 10); }
static std::wstring CustomKey(int id) { return std::wstring(SETTINGS) + L"\\Custom\\" + Number(id); }
static std::wstring CustomVerb(int id) { return L"ZzDevMenu" + Number(id); }  // sorts after DeveloperTools

// Earlier versions stored one command line. Splits it into program and arguments.
static void SplitAction(const wstring& action, Custom& c) {
    size_t start = action.find_first_not_of(L' ');
    if (start == wstring::npos) return;
    const bool quoted = action[start] == L'"';
    if (quoted) ++start;
    const size_t end = action.find(quoted ? L'"' : L' ', start);
    c.exe = action.substr(start, end == wstring::npos ? wstring::npos : end - start);
    if (end == wstring::npos) return;
    const size_t rest = action.find_first_not_of(L' ', end + 1);
    if (rest != wstring::npos) c.args = action.substr(rest);
}

// Custom entries are kept in settings.conf, in the folder the program is run from.
typedef std::map<int, Custom> CustomList;

static wstring ConfigPath() {
    wstring self = SelfPath();
    return self.substr(0, self.rfind(L'\\') + 1) + L"settings.conf";
}

// Versions before settings.conf kept custom entries in the registry.
static CustomList ReadOldCustom() {
    CustomList list;
    for (int id = 1; id <= MAX_CUSTOM; ++id) {
        const wstring key = CustomKey(id);
        Custom c;
        wstring console, on, action;
        if (!GetValue(key.c_str(), L"Text", c.text)) continue;
        if (GetValue(key.c_str(), L"Action", action)) SplitAction(action, c);
        GetValue(key.c_str(), L"Icon", c.icon);
        if (GetValue(key.c_str(), L"Console", console)) c.console = console == L"1";
        if (GetValue(key.c_str(), L"On", on)) c.on = on == L"1";
        list[id] = c;
    }
    return list;
}

// The file starts with MAGIC and the rest is scrambled, so it cannot be read in a
// text editor. This is not encryption. Running it twice restores the original.
static const char MAGIC[4] = { 'D', 'M', 'M', 1 };

static void Scramble(char* data, size_t size) {
    unsigned int key = 0x5A17C0DE;
    for (size_t i = 0; i < size; ++i) {
        key = key * 1664525u + 1013904223u;
        data[i] ^= (char)(key >> 24);
    }
}

// Returns false if the file exists but cannot be read, so it is not overwritten.
static bool ReadCustom(CustomList& list) {
    list.clear();
    HANDLE file = CreateFileW(ConfigPath().c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        if (GetLastError() != ERROR_FILE_NOT_FOUND) return false;
        list = ReadOldCustom();
        return true;
    }
    DWORD size = GetFileSize(file, nullptr), got = 0;
    if (size > 65536) { CloseHandle(file); return false; }
    std::vector<char> bytes(size + 1, 0);
    BOOL read = ReadFile(file, bytes.data(), size, &got, nullptr);
    CloseHandle(file);
    if (!read) return false;

    char* text = bytes.data();
    if (got >= sizeof(MAGIC) && memcmp(text, MAGIC, sizeof(MAGIC)) == 0) {
        text += sizeof(MAGIC);
        got -= sizeof(MAGIC);
        Scramble(text, got);
    }  // otherwise a plain text file from the earlier version

    std::vector<wchar_t> wide(got + 1, 0);
    MultiByteToWideChar(CP_UTF8, 0, text, (int)got, wide.data(), (int)got);
    wstring all = wide.data();
    if (!all.empty() && all[0] == 0xFEFF) all.erase(0, 1);  // byte order mark

    int id = 0;
    for (size_t start = 0; start < all.size();) {
        size_t end = all.find(L'\n', start);
        if (end == wstring::npos) end = all.size();
        wstring line = all.substr(start, end - start);
        start = end + 1;
        if (!line.empty() && line.back() == L'\r') line.pop_back();

        if (line.compare(0, 6, L"[Entry") == 0) {
            id = _wtoi(line.c_str() + 6);
            if (id < 1 || id > MAX_CUSTOM) id = 0;
            else list[id] = Custom{};
            continue;
        }
        size_t eq = line.find(L'=');
        if (!id || eq == wstring::npos) continue;
        const wstring name = line.substr(0, eq), value = line.substr(eq + 1);
        Custom& c = list[id];
        if (name == L"Text") c.text = value;
        else if (name == L"Action") SplitAction(value, c);  // earlier format
        else if (name == L"Executable") c.exe = value;
        else if (name == L"Arguments") c.args = value;
        else if (name == L"WorkingDirectory") c.dir = value;
        else if (name == L"Icon") c.icon = value;
        else if (name == L"Console") c.console = value == L"1";
        else if (name == L"Enabled") c.on = value == L"1";
    }
    return true;
}

// Writes a temporary file first, so a failed save leaves the old file intact.
static bool WriteCustom(const CustomList& list) {
    wstring all = L"# Developer Menu Modifier custom entries\r\n";
    for (const auto& entry : list) {
        const Custom& c = entry.second;
        all += L"\r\n[Entry" + std::to_wstring(entry.first) + L"]\r\n";
        all += L"Text=" + c.text + L"\r\n";
        all += L"Executable=" + c.exe + L"\r\n";
        all += L"Arguments=" + c.args + L"\r\n";
        all += L"WorkingDirectory=" + c.dir + L"\r\n";
        all += L"Icon=" + c.icon + L"\r\n";
        all += wstring(L"Console=") + (c.console ? L"1" : L"0") + L"\r\n";
        all += wstring(L"Enabled=") + (c.on ? L"1" : L"0") + L"\r\n";
    }
    int n = WideCharToMultiByte(CP_UTF8, 0, all.c_str(), (int)all.size(), nullptr, 0, nullptr, nullptr);
    std::vector<char> bytes(n);
    WideCharToMultiByte(CP_UTF8, 0, all.c_str(), (int)all.size(), bytes.data(), n, nullptr, nullptr);

    Scramble(bytes.data(), bytes.size());
    bytes.insert(bytes.begin(), MAGIC, MAGIC + sizeof(MAGIC));

    const wstring path = ConfigPath(), temp = path + L".tmp";
    if (!WriteData(temp, bytes.data(), (DWORD)bytes.size()) ||
        !MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING))
        return false;
    DeleteKey(HKEY_LOCAL_MACHINE, std::wstring(SETTINGS) + L"\\Custom");  // old storage
    return true;
}

static bool LoadCustom(int id, Custom& c) {
    CustomList list;
    c = Custom{};
    if (!ReadCustom(list) || !list.count(id)) return false;
    c = list[id];
    return true;
}

static bool RemoveCustomVerb(int id) {
    bool ok = true;
    for (const wchar_t* root : ROOTS)
        ok &= DeleteKey(HKEY_CLASSES_ROOT, wstring(root) + CustomVerb(id));
    return ok;
}

static wstring CommandLine(const Custom& c) {
    // "%V." keeps a drive root such as C:\ from breaking the quotes.
    const wstring dir = c.dir == L"%V" || (c.dir.empty() && c.console) ? L"%V." : c.dir;
    const bool quote = !c.console || c.exe.find_first_of(L" &()^") != wstring::npos;
    wstring run = quote ? L"\"" + c.exe + L"\"" : c.exe;  // cmd built-ins must stay unquoted
    if (!c.args.empty()) run += L" " + c.args;

    if (c.console) return L"cmd.exe /s /k \"pushd \"" + dir + L"\" && " + run + L"\"";
    if (dir.empty()) return run;
    return L"cmd.exe /d /s /c \"start \"\" /d \"" + dir + L"\" " + run + L"\"";
}

static bool SaveCustom(int id, const Custom& c) {
    if (!InstallSelf()) return false;
    CustomList list;
    if (!ReadCustom(list)) return false;
    list[id] = c;
    if (!WriteCustom(list)) return false;
    bool ok = true;
    ok &= RemoveCustomVerb(id);
    if (!c.on) return ok;

    const wstring command = CommandLine(c);
    for (const wchar_t* root : ROOTS) {
        wstring key = wstring(L"Software\\Classes\\") + root + CustomVerb(id);
        ok &= SetValue(key, nullptr, c.text);
        if (!c.icon.empty()) ok &= SetValue(key, L"Icon", c.icon, REG_EXPAND_SZ);
        ok &= SetValue(key + L"\\command", nullptr, command, REG_EXPAND_SZ);
    }
    return ok;
}

struct Editor { int id; bool dirty, done; };  // id 0 = a new, unsaved entry

static wstring Field(HWND w, int id) {
    wchar_t b[1024] = L"";
    GetDlgItemTextW(w, id, b, 1024);
    return b;
}

static void ShowPreview(HWND w) {
    wstring path = Field(w, ID_ICONPATH);
    int index = 0;
    size_t comma = path.rfind(L',');
    if (comma != wstring::npos) {
        index = _wtoi(path.c_str() + comma + 1);
        path.resize(comma);
    }
    HICON icon = nullptr;
    if (!path.empty()) ExtractIconExW(Env(path.c_str()).c_str(), index, &icon, nullptr, 1);
    HICON old = (HICON)SendDlgItemMessageW(w, ID_PREVIEW, STM_SETICON, (WPARAM)icon, 0);
    if (old) DestroyIcon(old);
}

static void ShowEntry(HWND w, Editor* e, int id) {
    Custom c;
    if (id) LoadCustom(id, c);
    SetDlgItemTextW(w, ID_TEXT, c.text.c_str());
    SetDlgItemTextW(w, ID_ACTION, c.exe.c_str());
    SetDlgItemTextW(w, ID_ARGS, c.args.c_str());
    SetDlgItemTextW(w, ID_DIR, c.dir.c_str());
    SetDlgItemTextW(w, ID_ICONPATH, c.icon.c_str());
    CheckDlgButton(w, ID_CONSOLE, c.console ? BST_CHECKED : BST_UNCHECKED);
    CheckDlgButton(w, ID_ENABLE, c.on ? BST_CHECKED : BST_UNCHECKED);
    ShowPreview(w);
    e->id = id;
    e->dirty = false;
    EnableWindow(GetDlgItem(w, ID_DELETE), id != 0);
}

static void FillList(HWND w, int selected) {
    HWND list = GetDlgItem(w, ID_LIST);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    for (int id = 1; id <= MAX_CUSTOM; ++id) {
        Custom c;
        if (!LoadCustom(id, c)) continue;
        wstring label = c.on ? c.text : c.text + L" (off)";
        int row = (int)SendMessageW(list, LB_ADDSTRING, 0, (LPARAM)label.c_str());
        SendMessageW(list, LB_SETITEMDATA, row, id);
        if (id == selected) SendMessageW(list, LB_SETCURSEL, row, 0);
    }
}

static bool MayDiscard(HWND w, const Editor* e) {
    return !e->dirty || ShowDialog(w, TITLE, L"Discard the changes you have not saved?",
                                   L"Yes", L"No", FALSE) == 1;
}

// Removes the quotes and outer spaces that come with a pasted path.
static wstring Path(HWND w, int id) {
    wstring v = Field(w, id);
    const size_t a = v.find_first_not_of(L" \""), b = v.find_last_not_of(L" \"");
    return a == wstring::npos ? L"" : v.substr(a, b - a + 1);
}

static void Save(HWND w, Editor* e) {
    Custom c;
    c.text = Field(w, ID_TEXT);
    c.exe = Path(w, ID_ACTION);
    c.args = Field(w, ID_ARGS);
    c.dir = Path(w, ID_DIR);
    c.icon = Field(w, ID_ICONPATH);
    c.console = IsDlgButtonChecked(w, ID_CONSOLE) == BST_CHECKED;
    c.on = IsDlgButtonChecked(w, ID_ENABLE) == BST_CHECKED;
    if (c.text.find_first_not_of(L' ') == wstring::npos || c.exe.empty()) {
        ShowDialog(w, TITLE, L"Enter both the menu label and the executable.", L"OK", NULL, FALSE);
        return;
    }
    int id = e->id;
    if (!id) {
        Custom other;
        for (int i = 1; i <= MAX_CUSTOM && !id; ++i)
            if (!LoadCustom(i, other)) id = i;
        if (!id) {
            ShowDialog(w, TITLE, L"You already have 10 custom entries. Delete one first.", L"OK", NULL, FALSE);
            return;
        }
    }
    bool ok = SaveCustom(id, c);
    FillList(w, id);
    if (ok) ShowEntry(w, e, id);
    Report(w, ok, c.on ? L"Saved. The entry is in the right-click menu."
                       : L"Saved. The entry is turned off.");
}

static LRESULT CALLBACK EditorProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    Editor* e = (Editor*)GetWindowLongPtrW(w, GWLP_USERDATA);

    switch (msg) {
    case WM_NCCREATE:
        SetWindowLongPtrW(w, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW*)lp)->lpCreateParams);
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        SetBkMode(dc, TRANSPARENT);
        auto text = [&](const wchar_t* t, int x, int y, COLORREF color) {
            RECT r = { S(x), S(y), S(732), S(y + 26) };
            SetTextColor(dc, color);
            DrawTextW(dc, t, -1, &r, DT_SINGLELINE | DT_NOPREFIX);
        };
        SelectObject(dc, headFont);
        text(L"Custom Menu Entries", 28, 20, BLUE);
        SelectObject(dc, bodyFont);
        RECT warning = { S(28), S(54), S(732), S(106) };
        SetTextColor(dc, RED);
        DrawTextW(dc, L"Please note: This page is intended for advanced users. "
                      L"If you are unsure, kindly proceed with care.", -1, &warning, DT_WORDBREAK);
        text(L"Menu Label", 270, 120, BLUE);
        text(L"Executable", 270, 182, BLUE);
        text(L"Arguments (optional)", 270, 244, BLUE);
        text(L"Working Directory (optional)", 270, 306, BLUE);
        text(L"%V is the folder you right-click.", 270, 400, TEXT_COLOR);
        text(L"Icon", 270, 430, BLUE);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wp, RGB(255, 255, 255));
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_DRAWITEM:
        DrawButton((const DRAWITEMSTRUCT*)lp);
        return TRUE;
    case WM_COMMAND: {
        int id = LOWORD(wp), code = HIWORD(wp);
        if (id == IDOK) {  /* Enter presses only the focused button */
            id = GetDlgCtrlID(GetFocus());
            if (id != ID_YES && id != ID_NEW && id != ID_DELETE && id != ID_EXIT &&
                id != ID_BROWSE && id != ID_FOLDER && id != ID_PICK && id != ID_CLEAR) return 0;
            code = BN_CLICKED;
        }
        if (id == ID_TEXT || id == ID_ACTION || id == ID_ARGS || id == ID_DIR || id == ID_ICONPATH) {
            if (code == EN_CHANGE) e->dirty = true;
        } else if (id == ID_CONSOLE || id == ID_ENABLE) {
            e->dirty = true;
        } else if (id == ID_LIST && code == LBN_SELCHANGE) {
            HWND list = (HWND)lp;
            int row = (int)SendMessageW(list, LB_GETCURSEL, 0, 0);
            int picked = (int)SendMessageW(list, LB_GETITEMDATA, row, 0);
            if (MayDiscard(w, e)) ShowEntry(w, e, picked);
            else FillList(w, e->id);
        } else if (id == ID_NEW) {
            if (MayDiscard(w, e)) {
                ShowEntry(w, e, 0);
                FillList(w, 0);
                SetFocus(GetDlgItem(w, ID_TEXT));
            }
        } else if (id == ID_BROWSE) {
            wchar_t file[MAX_PATH] = L"";
            OPENFILENAMEW of = { sizeof(of) };
            of.hwndOwner = w;
            of.lpstrFilter = L"Programs\0*.exe;*.cmd;*.bat\0All files\0*.*\0";
            of.lpstrFile = file;
            of.nMaxFile = MAX_PATH;
            of.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
            if (GetOpenFileNameW(&of))
                SetDlgItemTextW(w, ID_ACTION, file);
        } else if (id == ID_FOLDER) {
            BROWSEINFOW bi = { 0 };
            bi.hwndOwner = w;
            bi.lpszTitle = L"Choose the working directory";
            bi.ulFlags = BIF_RETURNONLYFSDIRS;
            PIDLIST_ABSOLUTE picked = SHBrowseForFolderW(&bi);
            if (picked) {
                wchar_t dir[MAX_PATH] = L"";
                if (SHGetPathFromIDListW(picked, dir)) SetDlgItemTextW(w, ID_DIR, dir);
                ILFree(picked);
            }
        } else if (id == ID_PICK) {
            wchar_t file[MAX_PATH] = L"";
            ExpandEnvironmentStringsW(L"%SystemRoot%\\System32\\shell32.dll", file, MAX_PATH);
            int index = 0;
            if (PickIconDlg(w, file, MAX_PATH, &index)) {
                SetDlgItemTextW(w, ID_ICONPATH, (wstring(file) + L"," + std::to_wstring(index)).c_str());
                ShowPreview(w);
            }
        } else if (id == ID_CLEAR) {
            SetDlgItemTextW(w, ID_ICONPATH, L"");
            ShowPreview(w);
        } else if (id == ID_YES) {
            Save(w, e);
        } else if (id == ID_DELETE && e->id) {
            if (ShowDialog(w, TITLE, L"Delete this custom entry?", L"Yes", L"No", FALSE) == 1) {
                CustomList list;
                bool ok = ReadCustom(list);
                if (ok) {
                    list.erase(e->id);
                    ok = WriteCustom(list);
                }
                if (ok) ok = RemoveCustomVerb(e->id);
                ShowEntry(w, e, ok ? 0 : e->id);
                FillList(w, 0);
                if (!ok) Report(w, false, L"");
            }
        } else if (id == ID_EXIT || id == IDCANCEL) {
            if (MayDiscard(w, e)) e->done = true;
        }
        return 0;
    }
    case WM_CLOSE:
        if (MayDiscard(w, e)) e->done = true;
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HWND Control(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style,
                    int id, int x, int y, int width, int height, DWORD extra = 0);

static void ShowEditor(HWND owner)
{
    HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW wc = { 0 };
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    wc.lpfnWndProc = EditorProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = L"DeveloperMenuEditor";
    RegisterClassW(&wc);  // fails harmlessly if already registered

    Editor e = { 0, false, false };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    RECT r = { 0, 0, S(760), S(616) };
    AdjustWindowRect(&r, style, FALSE);
    HWND w = CreateWindowW(wc.lpszClassName, L"Custom Entries", style,
                           (GetSystemMetrics(SM_CXSCREEN) - (r.right - r.left)) / 2,
                           (GetSystemMetrics(SM_CYSCREEN) - (r.bottom - r.top)) / 2,
                           r.right - r.left, r.bottom - r.top, owner, NULL, instance, &e);
    if (!w) return;

    Control(w, L"LISTBOX", L"", LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL,
            ID_LIST, 28, 122, 220, 404, WS_EX_CLIENTEDGE);
    auto edit = [&](int id, int y, int width, int limit) {
        HWND h = Control(w, L"EDIT", L"", ES_AUTOHSCROLL, id, 270, y, width, 30, WS_EX_CLIENTEDGE);
        SendMessageW(h, EM_SETLIMITTEXT, limit, 0);
        return h;
    };
    HWND text = edit(ID_TEXT, 146, 462, 80);
    edit(ID_ACTION, 208, 352, 260);
    Control(w, L"BUTTON", L"Browse", BS_OWNERDRAW, ID_BROWSE, 632, 207, 100, 32);
    edit(ID_ARGS, 270, 462, 600);
    edit(ID_DIR, 332, 352, 260);
    Control(w, L"BUTTON", L"Browse", BS_OWNERDRAW, ID_FOLDER, 632, 331, 100, 32);
    Control(w, L"BUTTON", L"Run in a console window", BS_AUTOCHECKBOX, ID_CONSOLE, 270, 368, 462, 30);
    Control(w, L"STATIC", L"", SS_ICON | SS_CENTERIMAGE, ID_PREVIEW, 270, 456, 36, 36);
    Control(w, L"EDIT", L"", ES_AUTOHSCROLL | ES_READONLY, ID_ICONPATH, 314, 459, 204, 30, WS_EX_CLIENTEDGE);
    Control(w, L"BUTTON", L"Choose", BS_OWNERDRAW, ID_PICK, 528, 458, 100, 32);
    Control(w, L"BUTTON", L"Clear", BS_OWNERDRAW, ID_CLEAR, 638, 458, 94, 32);
    Control(w, L"BUTTON", L"Enable this entry", BS_AUTOCHECKBOX, ID_ENABLE, 270, 498, 300, 30);
    Control(w, L"BUTTON", L"New", BS_OWNERDRAW, ID_NEW, 28, 546, 105, 46);
    Control(w, L"BUTTON", L"Delete", BS_OWNERDRAW, ID_DELETE, 143, 546, 105, 46);
    Control(w, L"BUTTON", L"Close", BS_OWNERDRAW, ID_EXIT, 480, 546, 120, 46);
    Control(w, L"BUTTON", L"Save", BS_OWNERDRAW, ID_YES, 612, 546, 120, 46);
    FillList(w, 0);
    ShowEntry(w, &e, 0);

    EnableWindow(owner, FALSE);
    ShowWindow(w, SW_SHOW);
    SetFocus(text);

    MSG msg;
    while (!e.done && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(w, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    EnableWindow(owner, TRUE);
    DestroyWindow(w);
}

static bool RemoveSubmenu() {
    bool ok = true;
    for (const wchar_t* root : ROOTS)
        ok &= DeleteKey(HKEY_CLASSES_ROOT, wstring(root) + SUBMENU);
    ok &= DeleteKey(HKEY_CLASSES_ROOT, wstring(FILE_ROOT) + SUBMENU);
    return ok;
}

// Files get Copy Full Path and SHA256. Folders and drives get everything but SHA256.
static bool AddSubmenu(const wchar_t* root, bool file, const Choice (&c)[ITEMS],
                       const wstring (&commands)[ITEMS], const wstring (&icons)[ITEMS],
                       const wstring& icon) {
    const wstring parent = wstring(L"Software\\Classes\\") + root + SUBMENU;
    bool ok = true, started = false;
    for (int i = 0; i < ITEMS; ++i) {
        const bool fits = file ? (i == COPYPATH || i == SHA) : i != SHA;
        if (!c[i].on || !fits || i == CMD || i == CMDADMIN) continue;
        if (!started) {
            // An empty SubCommands value tells Explorer to read the shell subkey.
            ok &= SetValue(parent, L"MUIVerb", L"Developer Tools");
            ok &= SetValue(parent, L"SubCommands", L"");
            ok &= SetValue(parent, L"Icon", icon);
            started = true;
        }
        // The number keeps the entries in this order.
        const wstring key = parent + L"\\shell\\" + std::to_wstring(10 + i) + ITEM[i].key;
        if (i == MAKEFILES) { ok &= AddMakeFiles(key, c[i].text, icons[i]); continue; }
        if (i == PROGRAM_TEMPLATES) { ok &= AddProgramTemplates(key, icons[i]); continue; }
        ok &= SetValue(key, nullptr, c[i].text);
        ok &= SetValue(key, L"Icon", icons[i], REG_EXPAND_SZ);
        wstring command = commands[i];
        if (file && i == COPYPATH) command.replace(command.find(L"%V"), 2, L"%1");
        // The PowerShell and Command Prompt commands need variables expanded.
        ok &= SetValue(key + L"\\command", nullptr, command, i < GCC ? REG_EXPAND_SZ : REG_SZ);
    }
    return ok;
}

static bool Apply(const Choice (&c)[ITEMS]) {
    if (!InstallSelf()) return false;

    const wstring batch = InstallDir() + L"\\build.cmd";
    bool ok = true;
    if (c[ZIG].on) ok &= WriteBuildScript(batch);
    else DeleteFileW(batch.c_str());

    const wstring compileIcon = InstallDir() + L"\\compile.ico";
    ok &= WriteData(compileIcon, COMPILER_ICO_DATA, sizeof(COMPILER_ICO_DATA));

    const wstring commands[ITEMS] = {
        L"\"%LOCALAPPDATA%\\Microsoft\\WindowsApps\\wt.exe\" -d \"%V.\" powershell.exe -NoExit",
        LR"cmd(cmd.exe /d /c set "WTDIR=%V." && powershell.exe -NoProfile -WindowStyle Hidden -Command "Start-Process wt.exe -Verb RunAs -ArgumentList ('-d \"' + $env:WTDIR.Replace(';','\;') + '\" powershell.exe -NoExit')")cmd",
        LR"cmd(cmd.exe /s /k "pushd "%V."")cmd",
        LR"cmd(cmd.exe /d /c set "CMDDIR=%V." && powershell.exe -NoProfile -WindowStyle Hidden -Command "Start-Process cmd.exe -Verb RunAs -ArgumentList ('/s /k \"pushd \"' + $env:CMDDIR + '\"\"')")cmd",
        LR"cmd(cmd.exe /s /k "pushd "%V." && gcc @gcc.make")cmd",
        LR"cmd(cmd.exe /s /k "pushd "%V." && g++ @gpp.make")cmd",
        L"cmd.exe /d /s /c \"\"" + batch + L"\" \"%V.\"\"",
        LR"cmd(cmd.exe /d /c set "P=%V" && powershell.exe -NoProfile -WindowStyle Hidden -Command "Set-Clipboard -Value $env:P")cmd",
        LR"cmd(cmd.exe /d /c wsl.exe --cd "%V." || pause)cmd",
        LR"cmd(cmd.exe /d /c set "F=%1" && powershell.exe -NoProfile -NoExit -Command "$h = (Get-FileHash -LiteralPath $env:F -Algorithm SHA256).Hash; Set-Clipboard -Value $h; $env:F; $h; 'Copied to the clipboard.'")cmd",
        L"control.exe /name Microsoft.DeviceManager",
        L"",  // Make files has a submenu instead of a command
        L"",  // Program Templates has a submenu instead of a command
    };
    const wstring psIcon = L"%SystemRoot%\\System32\\WindowsPowerShell\\v1.0\\powershell.exe,0";
    const wstring cmdIcon = L"%SystemRoot%\\System32\\cmd.exe,0";

    // Icons for the submenu entries. Folder and computer come with Windows.
    const wstring wslIcon = InstallDir() + L"\\open-in-wsl.ico";
    const wstring shaIcon = InstallDir() + L"\\sha256.ico";
    ok &= WriteData(wslIcon, OPEN_IN_WSL_ICO_DATA, static_cast<DWORD>(OPEN_IN_WSL_ICO_SIZE));
    ok &= WriteData(shaIcon, SHA256_ICO_DATA, static_cast<DWORD>(SHA256_ICO_SIZE));
    const wstring icons[ITEMS] = {
        psIcon, psIcon, cmdIcon, cmdIcon, compileIcon, compileIcon, compileIcon,
        L"%SystemRoot%\\System32\\shell32.dll,4",   // open folder
        wslIcon,
        shaIcon,
        L"%SystemRoot%\\System32\\shell32.dll,15",  // computer
        compileIcon,                                  // Make files
        compileIcon,
    };
    ok &= WriteTemplates();
    ok &= RemoveSubmenu();

    for (int i = 0; i < ITEMS; ++i) {
        ok &= RemoveEntry(i);
        ok &= SetValue(SETTINGS, (wstring(ITEM[i].key) + L".On").c_str(), c[i].on ? L"1" : L"0");
        ok &= SetValue(SETTINGS, (wstring(ITEM[i].key) + L".Text").c_str(), c[i].text);
        if (!c[i].on || (i != CMD && i != CMDADMIN)) continue;  // top level
        for (const wchar_t* root : ROOTS) {
            wstring key = wstring(L"Software\\Classes\\") + root + Verb(i);
            ok &= SetValue(key, nullptr, c[i].text);
            ok &= SetValue(key, L"Icon", icons[i], REG_EXPAND_SZ);
            ok &= SetValue(key + L"\\command", nullptr, commands[i], REG_EXPAND_SZ);
        }
    }
    for (const wchar_t* root : ROOTS)
        ok &= AddSubmenu(root, false, c, commands, icons, compileIcon);
    ok &= AddSubmenu(FILE_ROOT, true, c, commands, icons, compileIcon);
    ok &= RemoveOldInstallers();
    return ok;
}

static bool Uninstall() {
    bool ok = true;
    wstring classic;  // read before the settings are deleted
    if (GetValue(SETTINGS, L"ClassicMenu", classic) && classic == L"1")
        ok &= DeleteKey(HKEY_CURRENT_USER, CLASSIC_ROOT);
    for (int i = 0; i < ITEMS; ++i)
        ok &= RemoveEntry(i);
    ok &= RemoveSubmenu();
    for (int id = 1; id <= MAX_CUSTOM; ++id)
        ok &= RemoveCustomVerb(id);
    ok &= DeleteKey(HKEY_LOCAL_MACHINE, SETTINGS);
    ok &= DeleteKey(HKEY_LOCAL_MACHINE, wstring(UNROOT) + L"DeveloperMenuModifier");
    ok &= RemoveOldInstallers();

    // Left behind by the old .inf installer.
    wstring inf = Env(L"%SystemRoot%\\INF\\WindowsTerminalHere.inf");
    if (!DeleteFileW(inf.c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND) ok = false;

    RemoveFiles(L"DeveloperMenuModifier");
    return ok;
}

static void RemoveAll(HWND owner)
{
    const bool classic = ClassicEnabled();
    const bool ok = Uninstall();
    if (ok && classic && !ClassicEnabled()) OfferRestart(owner);
    else Report(owner, ok, L"Done. The right-click menu entries were removed.");
}

static bool ConfirmUninstall(HWND owner)
{
    return ShowDialog(owner, TITLE, INTRO RISK L"\nRemove all the menu entries and this program?",
                      L"Yes", L"No", FALSE) == 1;
}

// Reads the window into c. Returns false if a checked item has no text.
static bool ReadWindow(HWND w, Choice (&c)[ITEMS])
{
    for (int i = 0; i < ITEMS; ++i) {
        wchar_t b[128] = L"";
        GetDlgItemTextW(w, ID_EDIT + i, b, 128);
        c[i].on = IsDlgButtonChecked(w, ID_CHECK + i) == BST_CHECKED;
        c[i].text = b;
        if (c[i].text.find_first_not_of(L' ') == wstring::npos) {
            if (c[i].on) { SetFocus(GetDlgItem(w, ID_EDIT + i)); return false; }
            c[i].text = ITEM[i].text;
			
        }
    }
    return true;
}

// Main window: two columns of entries, so the rows keep a readable height.
enum { ROWS = (ITEMS + 1) / 2, COLUMN = 644, MAIN_W = 1320, MAIN_H = 550 };

// Labels the button with what a click will do, going by the registry.
static void ShowClassicState(HWND w) {
    SetDlgItemTextW(w, ID_CLASSIC, ClassicEnabled() ? L"Disable Classic Menu"
                                                    : L"Enable Classic Menu");
    InvalidateRect(GetDlgItem(w, ID_CLASSIC), NULL, TRUE);
}

static LRESULT CALLBACK MainProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_PAINT: {
		
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        RECT r = { S(28), S(24), S(MAIN_W - 28), S(64) };
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, headFont);
        SetTextColor(dc, BLUE);
        DrawTextW(dc, TITLE, -1, &r, DT_SINGLELINE);
        SelectObject(dc, bodyFont);
        SetRect(&r, S(28), S(70), S(MAIN_W - 28), S(96));
        SetTextColor(dc, TEXT_COLOR);
        DrawTextW(dc, INTRO, lstrlenW(INTRO) - 1, &r, DT_SINGLELINE);
        OffsetRect(&r, 0, S(60));  // leaves room for the classic menu button
        SetTextColor(dc, RED);
        DrawTextW(dc, RISK, lstrlenW(RISK) - 1, &r, DT_SINGLELINE | DT_CENTER);
        SetTextColor(dc, BLUE);
        for (int col = 0; col < 2; ++col) {
            const int left = 28 + col * COLUMN;
            SetRect(&r, S(left), S(158), S(left + 250), S(184));
            DrawTextW(dc, L"Enable/Disable", -1, &r, DT_SINGLELINE);
            SetRect(&r, S(left + 256), S(158), S(left + 626), S(184));
            DrawTextW(dc, L"Menu Entry Text", -1, &r, DT_SINGLELINE);
        }
        SetTextColor(dc, RED);
        SetRect(&r, S(28), S(438), S(MAIN_W - 28), S(478));
        DrawTextW(dc, L"WARNING: Compile entries only work if their compilers (GCC, G++, Zig) "
                      L"are installed and on your PATH.\n"
                      L"WARNING: Open in WSL only works if Windows Subsystem for Linux (WSL) is "
                      L"installed and a distribution is selected.", -1, &r, DT_WORDBREAK);
        EndPaint(w, &ps);
        return 0;
    }
    case WM_ACTIVATE:
        ShowClassicState(w);  // the setting may have been changed elsewhere
        break;
    case WM_CTLCOLORSTATIC:
        SetBkColor((HDC)wp, RGB(255, 255, 255));
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    case WM_DRAWITEM:
        if (((const DRAWITEMSTRUCT *)lp)->CtlID == ID_LINK)
            DrawLink((const DRAWITEMSTRUCT *)lp);
        else
            DrawButton((const DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_SETCURSOR:
        if (GetDlgCtrlID((HWND)wp) == ID_LINK) {
            SetCursor(LoadCursor(NULL, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_COMMAND: {
        int id = LOWORD(wp);
        if (id == IDOK) {  /* Enter presses only the focused button */
            id = GetDlgCtrlID(GetFocus());
            if (id != ID_YES && id != ID_NO && id != ID_LINK && id != ID_CUSTOM &&
                id != ID_CLASSIC) return 0;
        }
        if (id >= ID_CHECK && id < ID_CHECK + static_cast<int>(ITEMS)) {
            EnableWindow(GetDlgItem(w, id - ID_CHECK + ID_EDIT),
                         IsDlgButtonChecked(w, id) == BST_CHECKED);
        } else if (id == ID_YES) {
            Choice c[ITEMS];
            if (!ReadWindow(w, c))
                ShowDialog(w, TITLE, L"Enter menu entry text for every enabled item.", L"OK", NULL, FALSE);
            else
                Report(w, Apply(c), L"Done. The right-click menu was updated.");
        } else if (id == ID_NO) {
            if (ConfirmUninstall(w)) {
                RemoveAll(w);
                DestroyWindow(w);
            }
        } else if (id == ID_CLASSIC) {
            const bool ok = SetClassic(!ClassicEnabled());  // takes effect without Apply
            ShowClassicState(w);
            if (ok) OfferRestart(w);
            else Report(w, false, L"");
        } else if (id == ID_CUSTOM) {
            ShowEditor(w);
        } else if (id == ID_LINK) {
            ShowChanges(w);
        } else if (id == ID_ABOUT) {
            ShowAbout(w);
        } else if (id == ID_EXIT || id == IDCANCEL) {
            DestroyWindow(w);
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HWND Control(HWND parent, const wchar_t* cls, const wchar_t* text, DWORD style,
                    int id, int x, int y, int width, int height, DWORD extra)
{
    HWND h = CreateWindowExW(extra, cls, text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | style,
                             S(x), S(y), S(width), S(height), parent, (HMENU)(INT_PTR)id, NULL, NULL);
    SendMessageW(h, WM_SETFONT, (WPARAM)bodyFont, TRUE);
    return h;
}

static void RunMainWindow(HINSTANCE instance)
{
    WNDCLASSW wc = { 0 };
	wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    wc.lpfnWndProc = MainProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = L"DeveloperMenuModifierWindow";
    RegisterClassW(&wc);

    HMENU bar = CreateMenu(), file = CreatePopupMenu(), about = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, ID_EXIT, L"E&xit");
    AppendMenuW(about, MF_STRING, ID_ABOUT, L"About This Program");
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, L"&File");
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)about, L"&About");

    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = { 0, 0, S(MAIN_W), S(MAIN_H) };
    AdjustWindowRect(&r, style, TRUE);
    HWND w = CreateWindowW(wc.lpszClassName, TITLE, style,
                           (GetSystemMetrics(SM_CXSCREEN) - (r.right - r.left)) / 2,
                           (GetSystemMetrics(SM_CYSCREEN) - (r.bottom - r.top)) / 2,
                           r.right - r.left, r.bottom - r.top, NULL, bar, instance, NULL);
    if (!w) return;

    Choice c[ITEMS];
    Load(c);
    Control(w, L"BUTTON", L"", BS_OWNERDRAW, ID_CLASSIC, (MAIN_W - 240) / 2, 97, 240, 32);
    ShowClassicState(w);
    for (int i = 0; i < ITEMS; ++i) {
        const int x = 28 + (i / ROWS) * COLUMN, y = 186 + (i % ROWS) * 36;
        Control(w, L"BUTTON", ITEM[i].name, BS_AUTOCHECKBOX, ID_CHECK + i, x, y, 250, 30);
        HWND edit = Control(w, L"EDIT", c[i].text.c_str(), ES_AUTOHSCROLL, ID_EDIT + i,
                            x + 256, y, 370, 30, WS_EX_CLIENTEDGE);
        SendMessageW(edit, EM_SETLIMITTEXT, 80, 0);
        CheckDlgButton(w, ID_CHECK + i, c[i].on ? BST_CHECKED : BST_UNCHECKED);
        EnableWindow(edit, c[i].on);
    }
    Control(w, L"BUTTON", L"Custom Entries", BS_OWNERDRAW, ID_CUSTOM, 28, 484, 200, 46);
    HWND link = Control(w, L"BUTTON", L"", BS_OWNERDRAW, ID_LINK, 250, 484, 256, 46);
    Control(w, L"BUTTON", L"Uninstall All", BS_OWNERDRAW, ID_NO, 1020, 484, 140, 46);
    Control(w, L"BUTTON", L"Apply", BS_OWNERDRAW, ID_YES, 1172, 484, 120, 46);

    ShowWindow(w, SW_SHOW);
    SetForegroundWindow(w);
    SetFocus(link);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(w, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int show)
{
    WNDCLASSW wc = { 0 };
    HDC dc;
	wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv && argc > 1 && lstrcmpiW(argv[1], L"/create-hello-world") == 0) {
        bool ok = false;
        DWORD error = ERROR_INVALID_PARAMETER;
        if (argc == 4) {
            ok = CreateHelloWorldFile(argv[2], argv[3]);
            error = ok ? ERROR_SUCCESS : GetLastError();
        }
        if (ok) {
            LocalFree(argv);
            return 0;
        }
        const wchar_t* message = error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS
            ? L"That source file already exists. The existing file was not overwritten."
            : L"Could not create the Hello World source file. No existing file was overwritten.";
        LocalFree(argv);
        MessageBoxW(nullptr, message, TITLE, MB_OK | MB_ICONERROR);
        return 0;
    }
    if (argv && argc > 1 && lstrcmpiW(argv[1], L"/copy-make-template") == 0) {
        bool ok = argc == 4 && CopyMakeTemplate(argv[2], argv[3]);
        if (ok) {
            LocalFree(argv);
            return 0;
        }
        LocalFree(argv);
        MessageBoxW(nullptr, L"Could not copy the Make file. Existing files were not overwritten.",
                    TITLE, MB_OK | MB_ICONERROR);
        return 0;
    }
    if (argv) LocalFree(argv);
    // Administrator rights are needed; ask for them if missing.
    HANDLE token;
    TOKEN_ELEVATION elevation = {};
    DWORD size = 0;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size);
        CloseHandle(token);
    }
    if (!elevation.TokenIsElevated) {
        ShellExecuteW(nullptr, L"runas", SelfPath().c_str(), args, nullptr, show);
        return 0;
    }

    SetProcessDPIAware();
    dc = GetDC(NULL);
    dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(NULL, dc);
    bodyFont = MakeFont(13, FW_SEMIBOLD, L"Segoe UI");
    headFont = MakeFont(18, FW_BOLD, L"Segoe UI");
    buttonFont = MakeFont(12, FW_BOLD, L"Segoe UI");

    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = L"ClassicMenuWindow";
    RegisterClassW(&wc);

    if (wstring(args) == L"/uninstall") {
        if (ConfirmUninstall(NULL))
            RemoveAll(NULL);
        return 0;
    }

    RunMainWindow(instance);
    return 0;
}
