<p align="center"><strong>English</strong> · <a href="README.fa.md">فارسی</a></p>

# Min Heap and Max Heap in C++

> Part of the [Data Structures and Algorithms in C++](../../README.md) collection.

## Overview

A **binary heap** is a complete binary tree stored in an array. It satisfies the **heap property**:

- **Min heap:** every parent is less than or equal to its children, so the smallest element is at the root.
- **Max heap:** every parent is greater than or equal to its children, so the largest element is at the root.

This folder contains the original console program in `CLI/heap.cpp` and a **raylib GUI** in `GUI/gui.cpp` that uses an exact copy of the heap operations from `GUI/heap.h`. The GUI draws the min/max tree, the array representation, and animates nodes moving when the heaps change.

## Two Versions

- **CLI version (`CLI/heap.cpp`)** — the original console program, written without AI. It is the reference implementation; use it to study heap construction, sift-up, sift-down, and the array/tree relationship in code.
- **UI version (`GUI/gui.cpp` + `GUI/heap.h`)** — a separate raylib program, generated entirely with AI as a visual copy of the CLI operations. It is the best place to see **what the heap does**: min/max property, tree shape, array layout, and node movement after insert/delete.

The two versions are independent: separate source files, separate executables (`heap.exe` vs `gui.exe`), and no runtime dependency. `CLI/heap.cpp` is unchanged.

## Preview

![Heap insert and delete animation](demo.gif)

*Insert and delete animations in the UI version, with the live Variable Watch panel and the operation complexity in the bottom-right corner.*

## Files

| File | Purpose |
| --- | --- |
| [`CLI/heap.cpp`](CLI/heap.cpp) | Original console program: heap construction, insert, delete, and display (unchanged) |
| [`GUI/heap.h`](GUI/heap.h) | Header copy of the existing heap functions, used by the GUI |
| [`GUI/gui.cpp`](GUI/gui.cpp) | raylib visualizer: min/max tree, array view, controls, and node animations |
| [`GUI/build_gui.bat`](GUI/build_gui.bat) | Windows/MinGW build script for `gui.exe` |

## Build and Run

### Console version

```bash
g++ -std=c++17 CLI/heap.cpp -o CLI/heap
./CLI/heap
```

On Windows:

```powershell
g++ -std=c++17 CLI/heap.cpp -o CLI/heap.exe
.\CLI\heap.exe
```

The console program defines a cross-platform `CLEAR` macro (`cls` on Windows, `clear` elsewhere), so it works on both Windows and Unix-like terminals.

### GUI version

The GUI uses [raylib](https://www.raylib.com/) 6.2 and MinGW-w64 on Windows:

```bat
cd Data_structurs\heap\GUI
build_gui.bat
gui.exe
```

If raylib is installed elsewhere, set `RAYLIB_HOME` before building:

```bat
cd Data_structurs\heap\GUI
set RAYLIB_HOME=C:\path\to\raylib
build_gui.bat
```

The script outputs `gui.exe` in the same folder. It does not modify or rebuild the console `heap.exe`.

Optional runtime flags:

```bat
gui.exe --demo          REM start with the demo heap 5 3 8 1 9
gui.exe --smoke-test    REM draw 30 frames and exit
```

## How to Use

### Console menu

```text
**********Menu**********
1.Insert Primary number of heap
2.Insert number
3.Delete number
4.Display
5.Exit
```

| Choice | Action | Input |
| --- | --- | --- |
| `1` | Build the heaps from a list | A sequence of integers ending with `0` |
| `2` | Insert one value | An integer |
| `3` | Delete a value | An integer |
| `4` | Display a heap | `1` for min heap, `2` for max heap |
| `5` | Exit | — |

**Option 1 must be used first.** Until a primary list has been created, options `2`, `3`, and `4` print a warning and return to the menu.

The input list is terminated by `0`, so `0` cannot be stored as a heap value. Enter at least one non-zero value before `0`; the heap-building functions read `list[0]` and assume the list is not empty.

### Example session

Build from `5 3 8 1 9 0`:

- Min heap list: `[1, 3, 8, 5, 9]`
- Max heap list: `[9, 8, 5, 1, 3]`

Min heap tree view:

```text
      1
   3     8
 5   9
```

Max heap tree view:

```text
      9
   8     5
 1   3
```

Insert `2`, then display the min heap:

```text
List View:
[1, 3, 2, 5, 9, 8]

Tree View:
      1
   3     2
 5   9 8
```

Delete `3`, then display again to see the heap restored by sifting down:

```text
List View:
[1, 5, 2, 8, 9]

Tree View:
      1
   5     2
 8   9
```

### GUI

The GUI shows both representations at once:

- **Heap tree** with the root at the top and children below it.
- **Array view** with the same values in index order, so the parent/child index relationship is visible.
- **Min Heap / Max Heap** toggle for switching between the two heaps.
- **Build from list**, **Insert**, and **Delete** controls.
- A live **Variable Watch** panel shows `n`, `root = heap[0]`, the last index/value, height, heap type, and state. The values flash when the selected heap changes.
- Node movement is animated after each operation. The animation is visual only; `insert_num`, `find_index`, and `Delet` update the vectors first.

| Action | Control |
| --- | --- |
| Build both heaps | Type a whitespace/comma-separated list and click **Build Heaps** (or focus the build field and press **Enter**) |
| Insert a value | Type an integer in the value field and press **Enter** or click **Insert** |
| Delete a value | Type an integer in the value field and press **X** or click **Delete** |
| Switch view | Click **MIN HEAP** or **MAX HEAP** |
| Focus an input | Click its box |
| Quit | **Esc** or close the window |

The bottom-right corner shows `insert O(log n) | delete O(n)`; delete includes the linear `find_index` search before the O(log n) sift-down.

## How It Works

### Shared operations

The functions are defined exactly as before in `CLI/heap.cpp`. `GUI/heap.h` is a copy of those definitions created for the GUI, and `GUI/gui.cpp` includes it. The GUI calls the existing `create_minheap`, `create_maxheap`, `insert_num`, `find_index`, and `Delet` functions and reads the `vector<int>` heaps only for drawing. No heap logic was changed and no new heap functions were added.

The node animation is based on snapshots: the GUI saves the heap before an operation, calls the existing function, then compares the old and new arrays to animate values moving to their new positions.

### Array representation

A binary heap is a complete binary tree, so it can be stored in a `std::vector<int>` with no pointers. For a node at index `i`:

| Relationship | Index |
| --- | --- |
| Parent | `(i - 1) / 2` |
| Left child | `2 * i + 1` |
| Right child | `2 * i + 2` |

```text
index:        0
            /   \
          1       2
         / \     / \
        3   4   5   6

values:   1
        /   \
       3     8
      / \   /
     5   9 2
```

### Building the heaps

`create_minheap` and `create_maxheap` use the **repeated insertion** method:

1. Copy the first value into the heap vector.
2. For each remaining value, append it to the end.
3. **Sift up:** while the new value violates the heap property with its parent, swap them and move up.

For a min heap the comparison is `child < parent`; for a max heap it is `child > parent`.

This build method costs **O(n log n)**. A bottom-up heapify would build the same heap in **O(n)**, but repeated insertion is easier to follow and matches the insert operation.

### `insert_num(bool isMin, int number, vector<int>& heap)`

Appends `number` to the vector, then sifts it up:

- `isMin == true`: swap while `heap[child] < heap[parent]`.
- `isMin == false`: swap while `heap[child] > heap[parent]`.

Time: **O(log n)** because the height of a complete binary tree is `O(log n)`.

The menu calls this function twice, once for each heap, so both structures stay in sync.

### `find_index(int number, vector<int>& heap)`

Uses `std::find` to locate the first occurrence of a value. Returns the index or `-1`.

Time: **O(n)**. A heap is not ordered like a binary search tree, so locating an arbitrary value requires a scan.

### `Delet(bool isMin, int index, vector<int>& heap)`

Deletes the element at a known index:

1. Replace `heap[index]` with the last element.
2. Remove the last element with `pop_back()`.
3. **Sift down:** repeatedly compare the replacement with its children.
   - Min heap: swap with the smaller child while it is smaller than the parent.
   - Max heap: swap with the larger child while it is larger than the parent.
4. Stop when the heap property holds or the node becomes a leaf.

Time: **O(log n)** after the index is known. The menu's overall delete is **O(n)** because it first calls `find_index` on both heaps.

Deleting the root is the standard heap operation; this program supports deleting an arbitrary value by index, which is why it needs the linear search.

### `Disply(vector<int>& heap)`

Prints the heap level by level:

1. Computes the number of levels: `floor(log2(n)) + 1`.
2. For each level, prints a leading space block and then the nodes of that level with spaces between them.
3. Uses `1 << level` to count the nodes on a level (`2^level`).

It is a compact level-order visualization, not a fully connected tree drawing. The spacing is not adjusted for multi-digit numbers, and it does not print `/` and `\` connectors. The ANSI escape code `\033[1;32m` colors the values green.

Time: **O(n)** for visiting all nodes, plus the printed padding.

### Menu state

`main()` keeps a global-ish `status` flag (a local variable in `main`) to enforce the order:

- Choosing `1` sets `status = 1` and builds both heaps.
- If `status == 0`, options `2`–`4` are rejected with a warning.
- Choosing `1` again clears both the old primary list and the heaps and starts over.

### GUI (`GUI/gui.cpp`)

The raylib program has a heap-tree panel, an array panel, a controls panel, and a status bar:

- `update()` reads the focused input, the Enter/X keys, and the buttons. It calls the same heap functions used by the console menu.
- `drawTreePanel()` draws nodes at fixed positions for indices `0..14` (four levels). If the heap is larger, the remaining values are still shown in the array view.
- `drawArrayPanel()` shows up to 16 array slots with their indices and values.
- `doInsert()` and `doDelete()` save the selected heap before the operation, call the existing functions, then build a list of moves by comparing the old and new arrays. Values that changed index are animated to their new positions; inserted values rise from the bottom, and removed values fade out.
- The GUI reads the heap vectors for rendering. It does not reimplement or modify any heap operation.
- Delete is O(n) in the badge because the GUI uses the existing `find_index` linear search before `Delet` runs its O(log n) sift-down.

> The GUI code was generated with AI; the heap operations and console program are the author's original work. See the main [AI Assistance](../../README.md#ai-assistance) note.

## Complexity Summary

| Operation | Time | Extra space |
| --- | --- | --- |
| Build min heap | O(n log n) | O(n) |
| Build max heap | O(n log n) | O(n) |
| Insert into one heap | O(log n) | O(1) |
| Find an arbitrary value | O(n) | O(1) |
| Delete by value | O(n) + O(log n) = O(n) | O(1) |
| Delete at a known index | O(log n) | O(1) |
| Display | O(n) | O(1) |
| Both heaps | — | O(n) each |

## Notes and Limitations

- **GUI is a separate front end:** `GUI/gui.cpp` includes the copied operations in `GUI/heap.h`, while the original console program in `CLI/heap.cpp` remains unchanged.
- **AI-generated UI:** the raylib interface and node animations were generated with AI; the heap operations are the author's original hand-written code. No new heap functions were needed.
- **Animation is snapshot-based:** the GUI compares the heap before and after an operation and animates the resulting moves. It shows nodes changing positions, but it does not replay each individual internal swap step-by-step. A per-swap log or callback would be required for that, which would mean modifying the copied heap functions; they were intentionally left unchanged.
- **Large heaps:** the tree shows the first 15 nodes (four levels) and the array view shows the first 16 slots; larger heaps report how many extra values exist.
- **`0` is a sentinel:** it terminates the input list and cannot be a heap value.
- **The first input must not be `0`:** if the list is empty, `create_minheap` and `create_maxheap` access `list[0]` out of bounds.
- **Repeated-insertion build:** this is O(n log n), not the optimal O(n) bottom-up heapify.
- **Arbitrary deletion is expensive:** finding a value in a heap is O(n); heaps are optimized for accessing/removing the root.
- **Duplicates:** `find_index` returns the first match, so deleting a duplicated value removes one occurrence. Both heaps receive the same deletion.
- **Two independent vectors:** the min heap and max heap are separate copies; there is no shared node structure.
- **No extract-min/extract-max command:** the menu deletes by value rather than removing the root directly.
- **Display is approximate:** the console tree view uses fixed spacing and does not connect nodes with lines or align multi-digit values.
- **ANSI colors:** the console output contains ANSI escape codes, which may not render in older Windows consoles or when redirected to a file.
- **Function name typo:** `Delet` is spelled without the final `e` in the source.
- **The list view uses backspace characters** (`\b\b`) to remove the trailing comma and space. This is a terminal trick, not a portable formatting strategy.

## What This Teaches

- How the array representation of a complete binary tree works.
- Why parent and child indices have simple formulas.
- How sift-up (insert) and sift-down (delete) restore the heap property.
- Why heap insertion and deletion are O(log n).
- Why searching for an arbitrary value in a heap is O(n).
- The difference between building a heap by repeated insertion and by bottom-up heapify.
- How a min heap and a max heap differ only in their comparison direction.
