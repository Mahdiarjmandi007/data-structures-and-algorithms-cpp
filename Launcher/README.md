<p align="center"><strong>English</strong> · <a href="README.fa.md">فارسی</a></p>

# Project Launcher

A small raylib hub that compiles the repository and launches any available CLI
or GUI from one window.

## Preview

![Project Launcher](screenshot.png)

*After the automatic build: all current CLI/GUI targets are ready and each available program can be opened with its button.*

## What it does

- On startup, reads `Launcher/programs.txt` and runs `build_all.ps1` in the background.
- Compiles every CLI source listed in the manifest into `Launcher/build/cli/`.
- Runs the existing `build_gui.bat` for every GUI folder listed in the manifest.
- Shows a live status for each target (`queued`, `building...`, `ready`, `failed`).
- Enables **Run CLI** / **Run GUI** only after that target builds successfully.
- Keeps a log for every target in `Launcher/build/logs/`.
- Uses a two-column list with automatic vertical scrolling, so more programs can be added without changing the layout.

Kruskal and Prim CLI entry points are placeholders in this repository, so the
launcher does not present CLI buttons for them. Prim's GUI is still a partial
graph builder, but it is available for testing.

## Adding a new program

The launcher is manifest-driven. To add a program:

1. Add its normal `CLI/` and/or `GUI/` folder.
2. Add one line to [`programs.txt`](programs.txt).
3. Run the launcher again, or press **F5** in the launcher.

No launcher C++ code changes are required. The complete field reference,
examples, and troubleshooting are in
[`HOW_TO_ADD_A_PROGRAM.md`](../HOW_TO_ADD_A_PROGRAM.md).

## Build and run

From the repository root:

```bat
run_launcher.bat
```

Or build and start it manually:

```bat
cd Launcher
build_launcher.bat
launcher.exe
```

`build_launcher.bat` uses `RAYLIB_HOME` and `D:\toll\mingw64\bin\g++.exe` by
default, matching the other GUI build scripts. Set `RAYLIB_HOME` if raylib is
installed elsewhere.

## Controls

| Action | Control |
| --- | --- |
| Rebuild all targets | **Rebuild All** or **F5** |
| Run a program | **Run CLI** / **Run GUI** |
| Scroll the program list | Mouse wheel, **Page Up**, **Page Down**, **Home**, **End**, or the scrollbar |
| Quit | **Esc** |

Useful switches:

```bat
launcher.exe --no-build    REM show the last build status without rebuilding
launcher.exe --smoke-test  REM draw a few frames and exit
```

## Notes

- The launcher only builds and starts programs. It does not change any
  algorithm or data-structure source file.
- CLI executables are written to `Launcher/build/cli/`; GUI executables stay
  in their own `GUI/` folders.
- A failed target keeps a `failed` badge. Open the matching `.log` file in
  `Launcher/build/logs/` for the compiler output.
- The manifest is the only place that decides which programs appear. Keep
  `Launcher/programs.txt` in sync with the folders you add.
