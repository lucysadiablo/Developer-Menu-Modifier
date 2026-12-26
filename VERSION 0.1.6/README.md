# Developer Menu Modifier 0.1.6

Developer Menu Modifier adds developer tools to the Windows right-click menu. Open a terminal, compile your code or run your own commands from any folder.

> **Warning:** This program changes the Windows registry for all users of the computer. Use it at your own risk.

## Features

- Open Windows Terminal in a folder, normally or as administrator
- Compile with GCC, G++ or Zig from the **Developer Tools** submenu
- Copy a full path, open a folder in WSL, calculate a SHA256 hash or open Device Manager
- Turn each built-in entry on or off and change its menu text
- Add up to 10 custom entries with their own icons
- Remove its menu entries with **Uninstall All**

## Requirements

- 64-bit Windows 10 or 11, with administrator rights
- Windows Terminal, for the Terminal entries
- GCC, G++ or Zig installed and on your PATH, for the compile entries
- WSL with a Linux distribution installed, for Open Folder in WSL

To check your compilers, run these in a new terminal:

```
gcc --version
g++ --version
zig version
```

## Building resources (alternate method)

Keep `resource.rc` and `compile.ico` in the same folder.

WindRes:

```
windres resource.rc -O coff -o resource.res
```

MinGW:

```
g++ -O2 -municode -mwindows -static DeveloperMenuModifier.cpp resource.res -o DeveloperMenuModifier.exe -lgdi32 -lshell32 -ladvapi32 -lcomdlg32
```

## Building

Keep `DeveloperMenuModifier.cpp`, `compile_icon.h`, `open-in-wsl-v2.h` and
`sha256-icon.h` in the same folder.

MinGW:

```
g++ -O2 -municode -mwindows -static DeveloperMenuModifier.cpp -o DeveloperMenuModifier.exe -lgdi32 -lshell32 -ladvapi32 -lcomdlg32
```

Visual Studio (Developer Command Prompt):

```
cl /EHsc /O2 /DUNICODE /D_UNICODE DeveloperMenuModifier.cpp
```

## Getting started

1. Run `DeveloperMenuModifier.exe` and allow administrator access.
2. Tick the entries you want.
3. Change the **Menu Entry Text** if you like.
4. Click **Apply**.

Right-click a folder, the empty space inside a folder, or a drive. On Windows 11, choose **Show more options**.

## Developer Tools submenu

| Right-click on | Developer Tools contains |
|---|---|
| A folder, the empty space in it, or a drive | GCC, G++, Zig, Copy Full Path, Open Folder in WSL, Open Device Manager |
| A file | Copy Full Path, Calculate SHA256 |

- **Copy Full Path** copies the path to the clipboard.
- **Calculate SHA256** shows the hash of a file and copies it to the clipboard.
- **Open Folder in WSL** opens your default Linux distribution in that folder.
- **Open Device Manager** opens the Windows Device Manager.

The Terminal entries and your custom entries stay outside the submenu.

## Compile entries

Each entry reads a file in the folder you right-click.

| Entry | File | What goes in it |
|---|---|---|
| GCC | `gcc.make` | Arguments for `gcc` |
| G++ | `gpp.make` | Arguments for `g++` |
| Zig | `zig.make` | One `zig` command per line, without the word `zig` |

Example `gpp.make`:

```
main.cpp
-o main.exe
-std=c++20 -O2 -Wall
-static
```

Example `zig.make`:

```
build-exe main.zig -O ReleaseSafe
```

**These files can run code on your computer. Only use files you trust.**

## Custom entries

Click **Custom Entries**, then **New**. This page is intended for advanced users.

| Field | Meaning |
|---|---|
| Menu Label | Text shown in the menu |
| Executable | Program or command to run |
| Arguments | Optional text passed to it |
| Working Directory | Optional starting folder |
| Run in a console window | Keeps a console open to show the output |
| Icon | Optional icon from an `.ico`, `.exe` or `.dll` file |
| Enable this entry | Shows or hides the entry |

`%V` stands for the folder you right-clicked. Click **Save** to update the menu. You don't need to click **Apply**.

## Settings

- Custom entries are saved in `settings.conf`, in the same folder as the .exe you run. Keep running it from the same folder.
- The file is scrambled so it isn't readable in a text editor. This is not encryption, so don't store passwords in it.
- Built-in entry settings are saved in the registry under `HKLM\Software\DeveloperMenuModifier`.
- A copy of the program is installed in `Program Files\DeveloperMenuModifier`.

## Uninstalling

Click **Uninstall All**, or remove **Developer Menu Modifier** from Apps & features. This removes the menu entries and registry settings. Your `settings.conf` is kept. Some program files may remain until you restart Windows.

## Credits

Written by C. Williams. Terminal entries are based on code by Scott Hanselman (shanselman).
