# Developer Menu Modifier

A Windows utility that adds developer shortcuts to the right-click menu, written in C++ with the Win32 API.

## Features

- Open Windows Terminal (PowerShell) or Command Prompt in the current folder, normally or as administrator
- Compile with GCC, G++ or Zig from the menu
- Copy generic compiler option files with **Make Files**, without overwriting existing files
- Enable **Program Templates** to add a **Templates** submenu with `main.c`, `main.cpp` and `main.zig` Hello World starters
- Copy a path, open a folder in WSL, get a file’s SHA-256 hash or open Device Manager
- Rename or turn off individual entries, and add up to 10 custom ones
- Switch the Windows 11 classic right-click menu on or off
- Remove everything with **Uninstall All**

## Build requirements

- Windows 10 or 11 (x64)
- Visual Studio 2026 (the Community edition works)
- The **Desktop development with C++** workload, including:
  - MSVC v145 build tools
  - A Windows 10 or Windows 11 SDK

The project uses the C++20 language standard. It needs no third-party libraries.

## How to build

1. Download or clone the repository. If you downloaded a ZIP, extract it first.
2. Open `DeveloperMenuModifier.slnx` in Visual Studio.
3. Select **Release** and **x64**.
4. Choose **Build → Build Solution**.

The program is created at `x64\Release\DEV.exe`.

You can also build from a **Developer PowerShell for VS**:

```powershell
msbuild DeveloperMenuModifier.slnx /p:Configuration=Release /p:Platform=x64
```

## Running the program

- Administrator rights are required, and the program asks for them when it starts.
- A Release build with the current settings needs the [Microsoft Visual C++ Redistributable (x64)](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) on the target PC.

These are only needed for the menu entries that use them, not for building:

| Menu entry | Requires |
| --- | --- |
| PowerShell (Terminal) | Windows Terminal |
| GCC / G++ | `gcc` / `g++` on `PATH`, and a `gcc.make` / `gpp.make` options file in the folder |
| Zig | `zig` on `PATH`, and a `zig.make` options file in the folder |
| Open in WSL | WSL with a default Linux distribution |

## Warning

This program changes the Windows registry and can restart Windows Explorer. Finish any file copies before restarting Explorer, and use it at your own risk.
