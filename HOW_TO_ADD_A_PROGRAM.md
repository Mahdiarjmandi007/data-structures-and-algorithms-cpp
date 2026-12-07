# How to Add a Program to the Project Launcher

This guide is for adding a new data structure, algorithm, CLI program, or GUI to
the **Project Launcher** without changing the launcher's C++ code.

The launcher is manifest-driven. The same file controls both what the UI shows
and what `Launcher/build_all.ps1` compiles.

```text
Launcher/programs.txt  ->  build_all.ps1  ->  status.txt  ->  launcher UI
```

The short version:

1. Add the normal `CLI/` and/or `GUI/` folder for your topic.
2. Add **one line** to `Launcher/programs.txt`.
3. Run `run_launcher.bat` (or press **F5** in the launcher).

No edits to `Launcher/launcher.cpp` are needed.

---

## 1. Folder conventions

Use the same layout as the existing topics.

### CLI

```text
<topic>/
  CLI/
    <name>.cpp
  README.md
```

The launcher compiles one `.cpp` file per CLI target with:

```text
g++ -std=c++17 -O2 -Wall -Wextra <cli_source> -o Launcher/build/cli/<id>-cli.exe
```

The executable name is generated from the manifest `id`; the `.cpp` file can
have any name.

### GUI

```text
<topic>/
  GUI/
    gui.cpp
    build_gui.bat
    <headers if needed>
```

The GUI folder **must** contain a `build_gui.bat` that builds the GUI and writes
`gui.exe` in that same folder. The launcher does not compile GUI targets itself;
it calls the existing build script.

The simplest way to create a new GUI build script is to copy an existing one,
for example:

```text
Data_structurs/stack/GUI/build_gui.bat
```

The existing scripts use `%~dp0`, so they work regardless of the current
directory.

### Preview and README

Keep the topic `README.md` and any preview file (`demo.gif` or `screenshot.png`)
inside the topic folder, as the other topics do. The launcher does not use them,
but the repository convention keeps them there.

---

## 2. Add one line to the manifest

Open [`Launcher/programs.txt`](Launcher/programs.txt). Add one line at the end.
The order of lines is the order of cards in the launcher.

### Manifest format

Seven fields separated by `|`:

```text
id|name|kind|cli_source|gui_folder|cli_note|gui_note
```

| Field | Required | Meaning |
|---|---|---|
| `id` | yes | Unique short slug. Lowercase letters, digits, and hyphens. Example: `red-black-tree`. |
| `name` | yes | Card title shown in the UI. Example: `Red-Black Tree`. |
| `kind` | no | Small subtitle. Examples: `Data structure`, `Algorithm`, `Graph`, `Tree`. |
| `cli_source` | no | Path to the CLI `.cpp` relative to the repository root. Empty means no CLI. |
| `gui_folder` | no | GUI folder relative to the repository root. Empty means no GUI. |
| `cli_note` | no | Short note for the CLI status line, e.g. `CLI pending`. |
| `gui_note` | no | Short note for the GUI status line, e.g. `partial` or `GUI not available`. |

Rules:

- `id` must be unique.
- Keep `name` reasonably short; it is drawn on one card line.
- Do not use `|` inside any field.
- Paths are relative to the repository root.
- Empty fields are allowed; keep all six `|` separators.
- Comments start with `#` and are ignored.
- Long notes are not truncated automatically, so keep them short.

---

## 3. Examples

### A. Program with both CLI and GUI

```text
red-black-tree|Red-Black Tree|Data structure|Data_structurs/red-black-tree/CLI/red_black_tree.cpp|Data_structurs/red-black-tree/GUI||
```

This creates:

```text
CLI target: red-black-tree-cli
GUI target: red-black-tree-gui
CLI exe:    Launcher/build/cli/red-black-tree-cli.exe
GUI exe:    Data_structurs/red-black-tree/GUI/gui.exe
```

Both buttons become enabled after a successful build.

### B. CLI only

```text
my-search|My Search|Algorithm|Algorithms/my-search/CLI/my_search.cpp|||GUI not available
```

The GUI button stays disabled and shows `GUI not available`.

### C. GUI only

```text
my-visualizer|My Visualizer|Algorithm||Algorithms/my-visualizer/GUI|CLI pending|
```

The CLI button stays disabled and shows `CLI pending`.

### D. GUI that is still partial

```text
my-graph|My Graph|Graph||Algorithms/my-graph/GUI|CLI pending|partial
```

The GUI status becomes `ready (partial)` after a successful build. The `partial`
label is only a note; the button still runs the GUI.

---

## 4. How the build works

On launcher startup, `Launcher/build_all.ps1`:

1. Reads `Launcher/programs.txt`.
2. Builds every non-empty `cli_source`.
3. Runs `build_gui.bat` for every non-empty `gui_folder`.
4. Writes one line per target to `Launcher/build/status.txt`.
5. The launcher polls that file and updates the cards and buttons.

Use **Rebuild All** or **F5** after editing the manifest.

Build logs:

```text
Launcher/build/logs/<id>-cli.log
Launcher/build/logs/<id>-gui.log
```

The launcher does not change any algorithm, CLI, or GUI source file.

---

## 5. Scrolling and many programs

The program list is a two-column, vertically scrollable list. You can add any
number of programs; the launcher calculates the scroll range from the number of
manifest lines.

Controls:

- Mouse wheel over the list
- `Page Up` / `Page Down`
- `Home` / `End`
- Drag or click the scrollbar on the right
- `F5` rebuilds everything
- `Esc` quits

If the list fits, the scrollbar is hidden automatically.

---

## 6. Checklist for a new program

- [ ] The topic folder follows the `CLI/` and/or `GUI/` convention.
- [ ] The CLI has a `.cpp` entry point with `int main()`.
- [ ] The GUI folder contains `build_gui.bat` and produces `gui.exe`.
- [ ] The manifest line has exactly seven fields and six `|` separators.
- [ ] The `id` is unique and has no spaces.
- [ ] The paths are correct relative to the repository root.
- [ ] `run_launcher.bat` builds the new target successfully.
- [ ] The new buttons run the correct executable.
- [ ] The topic README and preview are present if the repository uses them.

---

## 7. Troubleshooting

| Symptom | What to check |
|---|---|
| The card does not appear | The manifest line is missing, starts with `#`, or does not have exactly seven fields. |
| CLI status says `failed` | Check `Launcher/build/logs/<id>-cli.log`; check `cli_source`; compile the source manually with `g++`. |
| GUI status says `failed` | Check `Launcher/build/logs/<id>-gui.log`; make sure `gui_folder/build_gui.bat` exists and writes `gui.exe`. |
| The button is disabled | The target is not in `success` state. Wait for the build to finish or check the log. |
| The launcher says the manifest is invalid | Open `Launcher/programs.txt` and count the `|` separators (six per program line). |
| The program runs but the button opens nothing | Confirm the executable path conventions: CLI `Launcher/build/cli/<id>-cli.exe`, GUI `<gui_folder>/gui.exe`. |
| Scrolling does not move | Move the mouse over the card list, use the wheel, or drag the scrollbar. Page Up/Down and Home/End also work. |
| Two cards have the same behavior | The `id` is duplicated. Every program needs a unique `id`. |

---

## 8. Advanced: custom executable names

The launcher uses these conventions:

```text
CLI: Launcher/build/cli/<id>-cli.exe
GUI: <gui_folder>/gui.exe
```

If a future GUI build script produces a different executable name, either:

- rename/copy the output to `gui.exe` in the GUI folder, or
- update `Launcher/build_all.ps1` and `Launcher/launcher.cpp` together.

For normal additions that follow this repository's `build_gui.bat` convention,
no launcher code change is needed.

---

## 9. Related files

- [`Launcher/programs.txt`](Launcher/programs.txt) - manifest
- [`Launcher/build_all.ps1`](Launcher/build_all.ps1) - build runner
- [`Launcher/launcher.cpp`](Launcher/launcher.cpp) - UI
- [`Launcher/README.md`](Launcher/README.md) - launcher usage
- [`run_launcher.bat`](run_launcher.bat) - root convenience launcher
