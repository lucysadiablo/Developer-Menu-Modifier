# Developer Menu Modifier 0.1.7

Adds Command Prompt entries, a **Developer Tools** submenu, and your own custom entries to the Windows (x64) right-click menu.

> **Warning:** this program changes the Windows registry for all users of the computer. Use at your own risk.

## First-level entries

| Entry | What it does |
|---|---|
| Command Prompt | Opens Command Prompt in the folder or drive |
| Command Prompt (Admin) | Same, as administrator |

## Developer Tools submenu

| Entry | What it does | Folders and drives | Files |
|---|---|:-:|:-:|
| PowerShell | Opens Windows PowerShell here, in Windows Terminal | ✓ | |
| PowerShell (Admin) | Same, as administrator | ✓ | |
| GCC compile | Runs `gcc @gcc.make` | ✓ | |
| G++ compile | Runs `g++ @gpp.make` | ✓ | |
| Zig compile | Runs `zig` with each line of `zig.make` | ✓ | |
| Copy Full Path | Copies the path to the clipboard | ✓ | ✓ |
| Open in WSL | Opens the folder in WSL | ✓ | |
| SHA256 | Shows the SHA-256 hash and copies it | | ✓ |
| Device Manager | Opens Device Manager | ✓ | |
| Make Files | Opens a submenu with `gcc.make`, `gpp.make` and `zig.make` options | ✓ | |
| Program Templates | Opens the **Templates** submenu with `main.c`, `main.cpp` and `main.zig` | ✓ | |

On Windows 11, look under **Show more options**, or enable the classic menu.


## Make Files

Choose a file in the **Make Files** submenu to copy its generic compiler options into the current folder. Existing files are left untouched, and successful copies do not show a popup.

## Program Templates

Enable **Program Templates** in the app to add a **Templates** submenu to Developer Tools. It contains separate Hello World starters for `main.c`, `main.cpp` and `main.zig`. Each action creates only its selected file and never overwrites an existing file.

## Classic right-click menu

The button above the risk warning reads **Enable Classic Menu** or **Disable Classic Menu**, depending on the current setting. Clicking it changes the setting right away, without **Apply**. It applies to your user account and takes effect after Explorer restarts or you reboot. **Uninstall All** turns it off only if this program turned it on.

## Requirements

- Windows 10 or 11, 64-bit, and administrator rights
- Windows Terminal (for the PowerShell entries)
- GCC, G++ or Zig on your `PATH` (for the compile entries)
- Windows Subsystem for Linux (WSL), installed with a distribution selected (for Open in WSL)

## Usage

1. Run `DeveloperMenuModifier.exe` and accept the administrator prompt.
2. Check the entries you want and edit their menu text if you like.
3. Click **Apply**.

**Custom Entries** adds up to 10 of your own commands. They are saved in `settings.conf`, in the folder the program is run from.

**Uninstall All** removes the menu entries and the installed program.

## Upgrading from 0.1.6

Run the new version and click **Apply**. The old top-level Terminal entries are removed. Default Terminal labels change to the PowerShell names; labels you edited are kept.

## Building

The build also needs `compile_icon.h`, `open-in-wsl-v2.h` and `sha256-icon.h`.

MSVC:

```
cl /EHsc /O2 /DUNICODE /D_UNICODE DeveloperMenuModifier.cpp
```

MinGW:

```
g++ -O2 -municode -mwindows -static DeveloperMenuModifier.cpp -o DeveloperMenuModifier.exe -lgdi32 -lshell32 -ladvapi32 -lcomdlg32
```

## Notes

- Only compile with `.make` files you trust, because their options can make the compiler run code.
- Administrator windows may not see mapped network drives.

## Credits

Written by C. Williams. Terminal entries based on code by Scott Hanselman (shanselman).
