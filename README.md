# Explorer2

A dual-pane file manager for Windows 7 SP1 and Windows 10 (64-bit), using native Windows Explorer views.

![Explorer2 main window](docs/screenshot.jpg)

## Features

- Dual-pane navigation with multiple tabs and favorites.
- Native Windows search, context menus and drag-and-drop.
- Eight view modes with saved folder-specific settings.
- Integrated ZIP and editable 7z archive support.
- English and German interface.
- Portable application with no additional runtime required.

## Installation

Run `bin/Explorer2.exe` directly (or `Explorer2.exe` after installation). To create an installer, install NSIS 3.08 and run:

```cmd
build-installer.cmd
```

This creates `bin/Explorer2-Setup-x64.exe`. No administrator rights are required for installation.

## Build from source

Requirements: Windows-compatible LLVM (Clang and LLD), Python 3.8 and NSIS 3.08 (for the installer).

```cmd
build-windows.cmd
```

To rebuild the application and create the installer in one step:

```cmd
build-all.cmd
```

Native Windows build and installer execution have not yet been verified.

## Project layout

- `src/` — application source and implementation includes
- `include/` — C headers
- `scripts/` — build and resource tools
- `tests/` — regression tests
- `resources/`, `docs/` — artwork and documentation
- `installer/` — NSIS script
- `bin/` — executables and installer output
- `third_party/` — bundled dependencies

## License

See [LICENSE](LICENSE) and [7-Zip notices](third_party/7zip-26.06/NOTICE.txt).
