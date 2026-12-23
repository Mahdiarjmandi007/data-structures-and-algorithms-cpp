
<p align="center"><strong>English</strong> · <a href="README.fa.md">فارسی</a></p>

![C++](https://img.shields.io/badge/C%2B%2B-17-blue)
![License](https://img.shields.io/badge/license-MIT-green)

# Data Structures and Algorithms in C++

<p align="center">
  <img src="assets/project-banner.png" width="100%" alt="Data Structures and Algorithms in C++">
</p>

A collection of fundamental data structures and algorithms implemented from scratch in C++ for learning and practice. It covers linked lists, stacks, queues, hash tables, trees, heaps, searching, sorting, and graph algorithms.

> **Project status:** active learning repository. Some parts are complete. Kruskal's algorithm and its visualizer are implemented; Prim is still in progress.
>
> **Contributions and teaching use are welcome.** See [Contributing, Contact, and Teaching Use](#contributing-contact-and-teaching-use).

## AI Assistance

The graphical interfaces were generated with AI assistance. The underlying data structure and algorithm implementations are written and maintained by the repository author.

AI assistance is intentionally limited to visualization, UI code, documentation, and supporting boilerplate. The core algorithm implementations remain the author's own work.

### AI usage policy for future contributions

- AI may be used for **UI, documentation, build scripts, and repetitive boilerplate**.
- AI must **not** be used to generate the algorithm implementations that this repository is meant to teach.
- Any contribution that includes AI-generated code must **say so in the pull request**.
- Algorithm contributions should be explainable, tested, and consistent with the educational purpose of the repository.

## Two Versions: CLI and Visual UI

Some data structures and algorithms provide two separate interfaces: a Command-Line Interface (CLI) and a Graphical User Interface (GUI).

Both interfaces serve different educational purposes:

### CLI — Understanding the Implementation

The CLI version focuses on the actual C++ implementation. It is the primary reference for studying:

- Data representation and memory organization
- Core operations and their logic
- Index management and control flow
- Edge cases and boundary conditions

### GUI — Understanding the Behavior

The GUI version provides an interactive visual representation of the data structure or algorithm.

It helps learners observe:

- How elements change during operations
- How internal states and indices are updated
- How different operations affect the structure
- How algorithms make decisions step by step

Animations and visual indicators are designed to make abstract concepts easier to understand.

### How to Use Both Versions

For the best learning experience, start with the GUI to understand the behavior visually, then explore the CLI source code to understand how that behavior is implemented in C++.

**Important:** The GUI is an educational visualization tool, not a replacement for studying or understanding the underlying implementation.


### Availability of CLI and GUI Versions

The repository provides both Command-Line (CLI) and Graphical User Interface (GUI) versions for selected data structures and algorithms.

| Component | CLI | GUI |
|---|:---:|:---:|
| Stack | Yes | Yes |
| Queue | Yes | Yes |
| Heap | Yes | Yes |
| Circular Linked List | Yes | Yes |
| Hash Table | Yes | Yes |
| Quick Sort | Yes | Yes |
| Kruskal | Pending | Yes |
| Prim | Pending | Partial |
| Other components | Yes | Not available |

**About the GUI implementations:**

- The Stack, Queue, Heap, Circular Linked List, Hash Table, and Quick Sort GUIs are AI-generated visual implementations designed to demonstrate the behavior of their corresponding data structures and algorithms.
- Kruskal's GUI was generated with AI assistance. Its graph model and algorithm implementation were written by the repository author. The visualizer executes the actual Kruskal algorithm and displays accepted and rejected edge decisions.
- Prim's GUI was generated with AI assistance and currently provides graph-building functionality. Its algorithm implementation is still pending.
- The Project Launcher is AI-generated supporting UI and build automation. It only compiles and opens the existing programs; it contains no algorithm implementations.

**AI was not used to generate the core algorithm implementations.** All underlying data structure and algorithm implementations are written and maintained by the repository author.

## Contents

**To use any algorithm or data structure, read the `README.md` inside its folder.** This main README is only an index. Each folder README contains the build/run instructions, usage guide, code walkthrough, complexity, and limitations.

### Launcher

- [Project Launcher](Launcher/README.md) — a raylib hub that compiles all available CLI/GUI targets on startup and opens them with per-program buttons. Run `run_launcher.bat` from the repository root.
- [How to add a program to the launcher](HOW_TO_ADD_A_PROGRAM.md) — edit `Launcher/programs.txt`; no launcher C++ changes needed.

### Data Structures

- [Circular Linked List](Data_structurs/circular-linked-list/README.md) — CLI + UI
- [Complete Binary Tree](Data_structurs/complete-binary-tree/README.md) — CLI
- [Hash Table (Open Addressing)](Data_structurs/hash-table-open-addressing/README.md) - CLI + UI
- [Heap (Min and Max)](Data_structurs/heap/README.md) — CLI + UI
- [Queue (Circular Array)](Data_structurs/queue/README.md) — CLI + UI
- [Stack (Array)](Data_structurs/stack/README.md) — CLI + UI

### Algorithms

- [Binary Search](Algorithms/binary-search/README.md) — CLI
- [Quick Sort](Algorithms/quick_sort/README.md) - CLI + UI
- [Kruskal's MST](Algorithms/kruskal/README.md) — UI visualizer (console entry pending)
- [Prim's MST](Algorithms/prim/README.md) — UI graph builder (CLI pending)

## Project Structure

```text
data-structures-and-algorithms-cpp
│
├── Algorithms
│   ├── binary-search
│   │   ├── CLI
│   │   └── README.md
│   ├── quick_sort
│   │   ├── CLI
│   │   ├── GUI
│   │   └── README.md
│   ├── kruskal
│   │   ├── CLI
│   │   ├── GUI
│   │   └── README.md
│   └── prim
│       ├── CLI
│       ├── GUI
│       └── README.md
│
├── Data_structurs
│   ├── circular-linked-list
│   │   ├── CLI
│   │   ├── GUI
│   │   └── README.md
│   ├── complete-binary-tree
│   │   ├── CLI
│   │   └── README.md
│   ├── hash-table-open-addressing
│   │   ├── CLI
│   │   ├── GUI
│   │   └── README.md
│   ├── heap
│   │   ├── CLI
│   │   ├── GUI
│   │   └── README.md
│   ├── queue
│   │   ├── CLI
│   │   ├── GUI
│   │   └── README.md
│   └── stack
│       ├── CLI
│       ├── GUI
│       └── README.md
│
├── Launcher
│   ├── launcher.cpp
│   ├── platform_win.cpp
│   ├── build_all.ps1
│   ├── programs.txt
│   ├── build_launcher.bat
│   ├── screenshot.png
│   └── README.md
│
├── run_launcher.bat
├── HOW_TO_ADD_A_PROGRAM.md
├── LICENSE
└── README.md
```

Every topic folder contains its own `README.md`. Each `CLI/` or `GUI/` folder contains the source, header, and build files for that version; preview GIF/PNG files stay next to the topic README.

## Contributing, Contact, and Teaching Use

### Found a bug? Want to contribute?

Bug reports, suggestions, and pull requests are welcome.

- **Open an issue:** [GitHub Issues](https://github.com/Mahdiarjmandi007/data-structures-and-algorithms-cpp/issues)
- **Submit a pull request:** [GitHub Pull Requests](https://github.com/Mahdiarjmandi007/data-structures-and-algorithms-cpp/pulls)
- For small fixes such as a typo, a documentation improvement, or a clear bug fix, feel free to open a pull request directly.
- For larger changes such as a new data structure, a new algorithm, or a major GUI feature, please open an issue first so we can agree on the approach.

If your contribution includes AI-generated code, please mention it in the pull request description and follow the [AI usage policy](#ai-usage-policy-for-future-contributions).

When reporting a bug, please include:

- what you expected to happen and what actually happened;
- the steps needed to reproduce the problem;
- your operating system and compiler;
- the file and line number, if you can identify them;
- a screenshot for GUI issues.

### Contact

- **Telegram:** [@daedaluus](https://t.me/daedaluus)
- **Email:** [mahdiarjmandi007@gmail.com](mailto:mahdiarjmandi007@gmail.com)
- **GitHub:** [@Mahdiarjmandi007](https://github.com/Mahdiarjmandi007)

You can use any of these to report a bug, ask a question, suggest an improvement, or share feedback about the repository.

### Using this repository for teaching

You are welcome to use, fork, and share this repository for self-study, classroom examples, workshops, and teaching data structures and algorithms.

The project is released under the **MIT License**. You may reuse it, including for teaching, as long as the copyright and license notice are preserved in copies or substantial portions of the code. A link back to this repository is appreciated but not required.

If you use it in a course or workshop, I would be happy to hear about it. This is educational code, not production software; review it before using it in critical systems.

## Note on AI-generated UI

Currently, **Kruskal**, **Prim**, **Stack**, **Queue**, **Heap**, **Circular Linked List**, **Hash Table**, and **Quick Sort** have a graphical UI. The UI code in those folders was generated with AI. The other folders are currently console-based.

Kruskal's UI now executes and visualizes the algorithm, including accepted and rejected edge decisions, with a live Variable Watch that tracks the DSU `parent[]`/`rank[]` state. Prim's UI is still a graph builder; its algorithm core is not implemented yet.

## License

This project is licensed under the MIT License. See [LICENSE](LICENSE) for details.

Author: **Mahdi Arjmandi**
