# massPS4 1.0

**A native console-style experience for Windows, inspired by the PS4 home interface.**

[Website](https://massedsandbox.github.io/massPS4/) · [Downloads](https://github.com/massedsandbox/massPS4/releases) · [Builds](https://github.com/massedsandbox/massPS4/actions)

## Editions

| Edition | Target OS | Executable |
| --- | --- | --- |
| Standard | Windows 10/11 x64 | massPS4.exe |
| Lite | Windows 7 SP1 and newer, x86 | massPS4-Win7-x86.exe |
| XP Retro (experimental) | Windows XP x86 | massPS4-XP-x86.exe |

Download the appropriate EXE from Releases and run it. Standard's browser requires WebView2 Runtime. Lite and Retro omit the browser. XP Retro uses keyboard controls and reduced rendering; the interface has been launched successfully in an XP VM with 1 GB RAM. Performance and full compatibility remain unverified.

## Features

- Native C++17 Win32 / GDI / GDI+ interface, themes, music and sound effects.
- Local user creation, renaming and deletion, notifications and trophies.
- Library, folders, quick menu and massPS Store (50 catalog entries, two playable).
- 15 playable mini-game prototypes, including Snake, Pong, 2048, Connect Four and Lights Out.
- Keyboard and XInput navigation (keyboard only on XP).
- Experimental ELF64 loader, bounded guest memory and minimal x86-64 interpreter.

## Controls

| Key | Action |
| --- | --- |
| Arrows | Navigate |
| Enter | Select |
| Esc | Back |
| F11 | Fullscreen |
| F2 | Quick menu / rename profile on login |
| Insert / Delete | Create / delete profile on login |
| Tab | Switch library or store category |

## Build

GitHub Actions builds Standard and Lite with MSVC, and XP Retro with 32-bit MinGW. See the workflows in `.github/workflows/`. Core tests run on Linux. The main application is in `src/main.cpp`, with experimental core headers in `src/core/`.

## Limitations

This is an independent recreation of a console-style interface, not a complete PS4 emulator. Commercial PS4 games, PSN and the original console operating system are not supported. Store entries still in development cannot be played. Compatibility and game quality vary by edition.

Not affiliated with Sony Interactive Entertainment.
