<p align="center"><strong>English</strong> · <a href="README.fa.md">فارسی</a></p>

# Quick Sort in C++

> Part of the [Data Structures and Algorithms in C++](../../README.md) collection.

## Overview

**Quick sort** is a divide-and-conquer sorting algorithm. It chooses a **pivot**, partitions the array so that elements smaller than the pivot are on its left and larger elements are on its right, then recursively sorts the two partitions.

This implementation uses the **Lomuto partition scheme** with the **last element as the pivot**. This folder contains the original console menu in `CLI/quick_sort.cpp` and a separate raylib GUI in `GUI/gui.cpp` that calls an exact copy of the same functions from `GUI/quick_sort.h` and animates the elements to their sorted positions.

## Two Versions

- **CLI version (`CLI/quick_sort.cpp`)** — the original console program, written without AI. It is the reference implementation; use it to study `partitions`, the pivot choice, the recursive calls, and the menu loop.
- **UI version (`GUI/gui.cpp` + `GUI/quick_sort.h`)** — a separate raylib program, generated entirely with AI as a visual copy of the CLI operations. It is the best place to see **what the algorithm does**: the original order, the sorted result, and values moving to their final positions.

The two versions are independent: separate source files, separate executables (`quick_sort.exe` vs `gui.exe`), and no runtime dependency. The original `.cpp` file is unchanged.

## Preview

![Quick sort animation](demo.gif)

*Step-by-step preview: choosing the first pivot and animating its partition. The actual UI continues through every range.*

## Files

| File | Purpose |
| --- | --- |
| [`CLI/quick_sort.cpp`](CLI/quick_sort.cpp) | Original console program: partition, recursive quick sort, and menu (unchanged) |
| [`GUI/quick_sort.h`](GUI/quick_sort.h) | Header copy of the existing functions, used by the GUI |
| [`GUI/gui.cpp`](GUI/gui.cpp) | raylib visualizer: bar chart, original/sorted lists, controls, and animation |
| [`GUI/build_gui.bat`](GUI/build_gui.bat) | Windows/MinGW build script for `gui.exe` |

## Build and Run

### Console version

```bash
g++ -std=c++17 CLI/quick_sort.cpp -o CLI/quick_sort
./CLI/quick_sort
```

On Windows:

```powershell
g++ -std=c++17 CLI/quick_sort.cpp -o CLI/quick_sort.exe
.\CLI\quick_sort.exe
```

### GUI version

The GUI uses [raylib](https://www.raylib.com/) 6.2 and MinGW-w64 on Windows:

```bat
cd Algorithms\quick_sort\GUI
build_gui.bat
gui.exe
```

If raylib is installed elsewhere, set `RAYLIB_HOME` before building:

```bat
cd Algorithms\quick_sort\GUI
set RAYLIB_HOME=C:\path\to\raylib
build_gui.bat
```

The script outputs `gui.exe` in the same folder. It does not modify or rebuild the console `quick_sort.exe`.

Optional runtime flags:

```bat
gui.exe --demo          REM start with 5, 3, 8, 1, 2
gui.exe --smoke-test    REM draw 30 frames and exit
```

## How to Use

### Console menu

```text
**********Menu**********
1.Insert Primary number for list
2.Display
3.Exit
```

| Choice | Action | Input |
| --- | --- | --- |
| `1` | Enter a new list and sort it | Integers ending with `0` |
| `2` | Display the original and sorted lists | — |
| `3` | Exit | — |

- `0` terminates the input list and is not stored.
- Choosing `1` again clears the previous lists and starts fresh.
- Sorting happens immediately after the input is finished.
- The original list is preserved; quick sort runs on a copy.

### Example session

Input:

```text
1
5 3 8 1 2 0
2
3
```

Output:

```text
**********Menu**********
1.Insert Primary number for list
2.Display
3.Exit
Insert your list (Enter 0 to finish):
**********Menu**********
1.Insert Primary number for list
2.Display
3.Exit
Primary List: 5 3 8 1 2 
Sorted List: 1 2 3 5 8 
**********Menu**********
1.Insert Primary number for list
2.Display
3.Exit
```

### GUI

The GUI shows a bar chart, an original/sorted summary, and a controls panel:

- Type a whitespace/comma-separated list and press **Enter** or click **Sort**.
- The list is parsed with the existing `create_primary_list`, then `quick_sort` sorts a copy.
- The UI plays the algorithm **step by step**:
  1. **Choose pivot** — highlights the last element of the current range.
  2. **Partition** — calls the existing `partitions()` function and animates the values into their partitioned order.
  3. The pivot's final index is highlighted, then the left and right ranges continue.
- Use **Space** to pause/resume and the **Right arrow** to advance one step manually.
- When all steps finish, the chart turns green and a `sorted` badge appears.
- A live **Variable Watch** shows `step`, `phase`, `low`, `high`, `pivot value`, `pivot index`, `pivot final`, and `n`; the values flash whenever the step changes.
- The info panel below the chart shows the original list and the sorted result.
- The UI displays up to **20 values**; the CLI has no such display limit.
- The bottom-right corner shows `average O(n log n) | worst O(n^2)`.

The step player calls the existing `partitions()` function for each range. The animation shows the partition result (values moving into place), not each individual swap inside `partitions()`. The internal `i`/`j` loop variables are not exposed by `partitions()`. For per-swap animation or an `i`/`j` watch, a swap log or callback would be needed.

## How It Works

### Shared operations

The functions are defined exactly as before in `CLI/quick_sort.cpp`. `GUI/quick_sort.h` is a copy of those definitions created for the GUI, and `GUI/gui.cpp` includes it. The GUI calls the existing `create_primary_list` and `quick_sort` functions; it does not reimplement the partition or recursion. No new quick-sort functions were needed.

### `create_primary_list(int number, vector<int>& list)`

Appends `number` to the input vector if it is not `0`. The main loop already stops at `0`, so the check is redundant in the current flow but keeps the helper safe on its own.

### `display_list(const vector<int>& list)`

Prints every element separated by a space, then a newline. An empty list simply prints a blank line.

### `partitions(vector<int>& list, int low, int high)`

This is the Lomuto partition:

```cpp
int pivot = list[high];
int i = low - 1;

for (int j = low; j < high; j++) {
    if (list[j] < pivot) {
        i++;
        swap(list[i], list[j]);
    }
}

swap(list[i + 1], list[high]);
return i + 1;
```

- `pivot` is the last element of the current range.
- `i` marks the end of the "smaller than pivot" region.
- `j` scans the range.
- When `list[j] < pivot`, the element is swapped into the smaller region.
- After the scan, the pivot is swapped into `i + 1`, which is its final sorted position.
- The function returns that position.

Time: **O(n)** for a range of `n` elements (one pass).

### Trace of one partition

Starting range: `[5, 3, 8, 1, 2]`, pivot `2`, `i = -1`.

| `j` | `list[j]` | `list[j] < 2`? | Action | Array |
| --- | --- | --- | --- | --- |
| 0 | 5 | no | — | `[5, 3, 8, 1, 2]` |
| 1 | 3 | no | — | `[5, 3, 8, 1, 2]` |
| 2 | 8 | no | — | `[5, 3, 8, 1, 2]` |
| 3 | 1 | yes | `i = 0`, swap `list[0]` and `list[3]` | `[1, 3, 8, 5, 2]` |
| 4 | 5 | no | — | `[1, 3, 8, 5, 2]` |

Final swap: `list[1]` and `list[4]` → `[1, 2, 8, 5, 3]`, return `1`. The pivot `2` is now at its final position.

### `quick_sort(vector<int>& list, int low, int high)`

```cpp
if (low < high) {
    int p = partitions(list, low, high);
    quick_sort(list, low, p - 1);
    quick_sort(list, p + 1, high);
}
```

The base case is a range with zero or one element (`low >= high`), which is already sorted. The partition returns the pivot's final index, so the pivot is excluded from both recursive calls.

Recursion tree for the example:

```text
[5, 3, 8, 1, 2]
        pivot 2 at index 1
       /                  \
    [1]                 [8, 5, 3]
                          pivot 3 at index 2
                         /                  \
                      []                  [5, 8]
                                            pivot 8 at index 4
                                           /
                                        [5]
```

The final array is `[1, 2, 3, 5, 8]`.

### `main()`

The menu loop reads a choice:

- `1` clears both vectors, reads values until `0`, copies the primary list into `sorted_list`, and calls `quick_sort` if there is more than one element.
- `2` prints both lists.
- `3` exits.
- Any other choice prints a red warning message.

### GUI (`GUI/gui.cpp`)

The raylib program has a bar-chart panel, an original/sorted panel, a controls panel, and a status bar:

- `update()` reads the list input, Enter, and the Sort button. It calls the existing `create_primary_list` and `quick_sort` functions.
- `drawChart()` scales the bars from the smallest to largest value (including a zero baseline for negative values) and labels each bar.
- `doSort()` parses the list, sorts a copy, then uses `buildMoves()` to match values in the original and sorted arrays. Each bar is drawn at an interpolated x-position, so the values move to their sorted order.
- The UI does not call `partitions()` directly or reimplement the recursion; the animation is based on the before/after arrays.
- The UI displays up to 20 values; larger inputs should use the CLI.

> The GUI code was generated with AI; the quick-sort functions and console program are the author's original work. See the main [AI Assistance](../../README.md#ai-assistance) note.

## Complexity Summary

| Case | Time | Recursion space |
| --- | --- | --- |
| Best | O(n log n) — balanced partitions | O(log n) |
| Average | O(n log n) | O(log n) |
| Worst | O(n²) — maximally unbalanced partitions | O(n) |

The algorithm sorts **in place** inside `sorted_list` and uses only the recursion stack and a few indices. It is **not stable**: equal elements can change their relative order because of the swaps.

### Why the worst case happens

With the last element as pivot:

- An already sorted array produces a partition with `n - 1` elements on one side and `0` on the other at every level.
- A reverse-sorted array does the same.
- The recurrence becomes `T(n) = T(n - 1) + O(n)`, which is `O(n²)`.

Randomized or median-of-three pivot selection reduces the chance of this behavior. A three-way partition handles many duplicate values better.

## Notes and Limitations

- **GUI is a separate front end:** `GUI/gui.cpp` includes the copied functions in `GUI/quick_sort.h`, while the original console program in `CLI/quick_sort.cpp` remains unchanged.
- **AI-generated UI:** the raylib interface and bar animation were generated with AI; the quick-sort functions and console program are the author's original work. No new quick-sort functions were needed.
- **Animation is partition-based:** the step player calls the existing `partitions()` for each range and animates the before/after partition result. Individual swaps inside `partitions()` are not exposed as events. A per-swap animation would need a swap log or callback in those functions.
- **Display limit:** the UI shows up to 20 values; the CLI has no such display limit.
- **`0` is a sentinel:** it terminates CLI input and is ignored by `create_primary_list` in the UI, so `0` cannot be sorted as a value.
- **Pivot choice:** always the last element, so sorted and reverse-sorted inputs hit the worst case.
- **Recursion depth:** worst-case depth is `O(n)`, which could overflow the stack for very large inputs.
- **Not stable:** equal elements may be reordered.
- **Only integers:** the implementation is hard-coded for `vector<int>`.
- **Sorting happens on a copy:** `sorted_list = primary_list` preserves the original order for comparison, at the cost of O(n) extra memory.
- **No sorting on demand:** the list is sorted immediately after entry; option `2` only displays the stored result.
- **Empty input:** if the first value is `0`, both lists are empty. `display_list` prints blank lines, and sorting is skipped because `n > 1` is false.
- **Menu input errors:** non-numeric input can leave `cin` in a failed state; the `default` branch only handles out-of-range numeric choices.
- **Cosmetic warning typo:** the message says `"Warninng!!!"`.
- **No step-by-step visualization in the CLI:** the console program only prints the final result; the UI provides the step player.

## What This Teaches

- The divide-and-conquer structure of quick sort.
- How Lomuto partitioning places the pivot in its final position.
- Why the average case is O(n log n) and the worst case is O(n²).
- Why pivot selection matters.
- The difference between in-place sorting and stability.
- How recursion depth depends on how balanced the partitions are.
