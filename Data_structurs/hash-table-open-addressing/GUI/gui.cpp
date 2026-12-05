// Hash Table Visualizer - a raylib GUI built on top of the existing
// hash-table-open-addressing functions.
//
// hash-table-open-addressing.cpp is untouched. HashFunc, Insert_num,
// Delete_num, display, the State enum, the node struct and the global table
// are copied verbatim into hash-table-open-addressing.h and called from this
// file.
//
// The originals are void and print with cout, so the UI snapshots the slot
// states before each call and compares them afterwards to decide whether the
// operation succeeded. No algorithm logic is changed: insert still only takes
// EMPTY slots (tombstones are never reused) and delete still checks the key
// without checking the state.

#include "raylib.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "hash-table-open-addressing.h"

using namespace std;

// ---------------------------------------------------------------------------
// Layout and colors
// ---------------------------------------------------------------------------

static const int SCREEN_W = 1120;
static const int SCREEN_H = 760;
static const float TOP_BAR_H = 88.0f;
static const float BOTTOM_BAR_H = 64.0f;

static const float SLOT_Y = 196.0f;
static const float SLOT_W = 88.0f;
static const float SLOT_H = 128.0f;
static const float SLOT_GAP = 10.0f;
static const float SLOT_START_X = 75.0f;

static const Color BG           = { 15, 19, 28, 255 };
static const Color PANEL        = { 24, 30, 43, 255 };
static const Color PANEL_ALT    = { 33, 41, 58, 255 };
static const Color BORDER       = { 55, 68, 92, 255 };
static const Color TEXT         = { 231, 237, 245, 255 };
static const Color MUTED        = { 160, 173, 194, 255 };
static const Color ACCENT       = { 59, 130, 246, 255 };
static const Color ACCENT_DARK  = { 37, 99, 235, 255 };
static const Color SUCCESS      = { 74, 222, 128, 255 };
static const Color ERROR        = { 248, 113, 113, 255 };
static const Color INFO         = { 96, 165, 250, 255 };
static const Color PROBE        = { 250, 204, 21, 255 };

static const Color SLOT_EMPTY_FILL   = { 33, 41, 58, 255 };
static const Color SLOT_FILLED_FILL  = { 37, 99, 235, 255 };
static const Color SLOT_FILLED_LINE  = { 96, 165, 250, 255 };
static const Color TOMB_FILL         = { 58, 46, 34, 255 };
static const Color TOMB_LINE         = { 217, 119, 6, 255 };
static const Color TOMB_TEXT         = { 253, 230, 138, 255 };

// ---------------------------------------------------------------------------
// Application state
// ---------------------------------------------------------------------------

struct LogEntry {
    string text;
    Color color = MUTED;
};

struct AppState {
    string input;
    string status = "Enter an integer, then Insert or Delete.";
    Color statusColor = INFO;

    bool hasHash = false;
    int hashKey = 0;
    int bucketIndex = -1;
    int probePath[TABLESIZE] = { 0 };
    int probeLen = 0;
    int changedIndex = -1;
    float pulse = 0.0f;
    float varFlash = 0.0f;

    vector<LogEntry> log;

    bool quit = false;
    bool smokeTest = false;
    bool demo = false;
    int frame = 0;
};

static AppState app;
static node beforeTable[TABLESIZE];

static Font fontRegular;
static Font fontBold;
static bool customRegular = false;
static bool customBold = false;

static int smokeFailures = 0;
static int smokeChecks = 0;
static FILE* smokeLog = nullptr;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

static float clampf(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static void setStatus(const string& message, Color color) {
    app.status = message;
    app.statusColor = color;
}

static float measureText(const string& text, float size, bool bold = false) {
    Font font = bold ? fontBold : fontRegular;
    return MeasureTextEx(font, text.c_str(), size, 0.0f).x;
}

static void drawText(const string& text, float x, float y, float size, Color color, bool bold = false) {
    Font font = bold ? fontBold : fontRegular;
    DrawTextEx(font, text.c_str(), Vector2{ x, y }, size, 0.0f, color);
}

static void drawTextCentered(const string& text, float centerX, float y, float size,
                             Color color, bool bold = false) {
    drawText(text, centerX - measureText(text, size, bold) / 2.0f, y, size, color, bold);
}

static bool pointInRectangle(Vector2 point, Rectangle rectangle) {
    return CheckCollisionPointRec(point, rectangle);
}

static bool buttonHovered(Rectangle rectangle) {
    return pointInRectangle(GetMousePosition(), rectangle);
}

static bool buttonClicked(Rectangle rectangle) {
    return buttonHovered(rectangle) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void drawButton(Rectangle rectangle, const string& label, bool primary,
                       bool enabled = true, float fontSize = 19.0f) {
    bool hovered = enabled && buttonHovered(rectangle);

    Color fill = primary ? ACCENT : PANEL_ALT;
    if (!enabled) {
        fill = PANEL;
    } else if (hovered) {
        fill = primary ? ACCENT_DARK : Color{ 45, 57, 80, 255 };
    }

    DrawRectangleRounded(rectangle, 0.28f, 8, fill);
    DrawRectangleRoundedLinesEx(rectangle, 0.28f, 8, 1.0f,
                                primary ? SLOT_FILLED_LINE : BORDER);
    drawTextCentered(label, rectangle.x + rectangle.width / 2.0f,
                     rectangle.y + (rectangle.height - fontSize) / 2.0f - 1.0f,
                     fontSize, enabled ? TEXT : MUTED, true);
}

static void addLog(const string& text, Color color) {
    app.log.insert(app.log.begin(), LogEntry{ text, color });
    if (app.log.size() > 4) {
        app.log.pop_back();
    }
}

static void takeSnapshot() {
    for (int i = 0; i < TABLESIZE; i++) {
        beforeTable[i] = HashTable[i];
    }
}

static int countFilled() {
    int count = 0;
    for (int i = 0; i < TABLESIZE; i++) {
        if (HashTable[i].state == FILLED) count++;
    }
    return count;
}

static int countEmpty() {
    int count = 0;
    for (int i = 0; i < TABLESIZE; i++) {
        if (HashTable[i].state == EMPTY) count++;
    }
    return count;
}

static int countTombstones() {
    int count = 0;
    for (int i = 0; i < TABLESIZE; i++) {
        if (HashTable[i].state == DELETED) count++;
    }
    return count;
}

static string stateName(State state) {
    switch (state) {
        case FILLED: return "filled";
        case DELETED: return "deleted";
        case EMPTY:
        default: return "empty";
    }
}

static void buildProbePath(int key, int stopIndex) {
    app.probeLen = 0;
    for (int i = 0; i < TABLESIZE; i++) {
        int index = HashFunc(key + i) % TABLESIZE;
        app.probePath[app.probeLen++] = index;
        if (stopIndex >= 0 && index == stopIndex) {
            break;
        }
    }
}

static int probePosition(int index) {
    for (int i = 0; i < app.probeLen; i++) {
        if (app.probePath[i] == index) {
            return i + 1;
        }
    }
    return 0;
}

static void loadFonts() {
    fontRegular = GetFontDefault();
    fontBold = GetFontDefault();

    const char* regularCandidates[] = {
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf"
    };

    for (const char* path : regularCandidates) {
        if (FileExists(path)) {
            Font font = LoadFontEx(path, 64, nullptr, 0);
            if (IsFontValid(font)) {
                fontRegular = font;
                customRegular = true;
                break;
            }
        }
    }

    const char* boldCandidates[] = {
        "C:/Windows/Fonts/segoeuib.ttf",
        "C:/Windows/Fonts/arialbd.ttf"
    };

    for (const char* path : boldCandidates) {
        if (FileExists(path)) {
            Font font = LoadFontEx(path, 64, nullptr, 0);
            if (IsFontValid(font)) {
                fontBold = font;
                customBold = true;
                break;
            }
        }
    }

    if (!customBold) {
        fontBold = fontRegular;
    }

    if (customRegular) {
        SetTextureFilter(fontRegular.texture, TEXTURE_FILTER_BILINEAR);
    }
    if (customBold) {
        SetTextureFilter(fontBold.texture, TEXTURE_FILTER_BILINEAR);
    }
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

static Rectangle tablePanel() {
    return Rectangle{ 32.0f, 100.0f, 1056.0f, 300.0f };
}

static Rectangle controlsPanel() {
    return Rectangle{ 32.0f, 416.0f, 520.0f, 256.0f };
}

static Rectangle watchPanel() {
    return Rectangle{ 576.0f, 416.0f, 512.0f, 256.0f };
}

static Rectangle slotRect(int index) {
    return Rectangle{ SLOT_START_X + index * (SLOT_W + SLOT_GAP), SLOT_Y, SLOT_W, SLOT_H };
}

static Rectangle inputBox() {
    return Rectangle{ 56.0f, 482.0f, 232.0f, 54.0f };
}

static Rectangle insertButton() {
    return Rectangle{ 300.0f, 482.0f, 116.0f, 54.0f };
}

static Rectangle deleteButton() {
    return Rectangle{ 428.0f, 482.0f, 100.0f, 54.0f };
}

// ---------------------------------------------------------------------------
// Operations (original functions + state snapshot for success/failure)
// ---------------------------------------------------------------------------

static bool parseInput(int& value) {
    if (app.input.empty()) {
        setStatus("Enter an integer first.", ERROR);
        return false;
    }
    value = atoi(app.input.c_str());
    return true;
}

static int applyInsert(int key) {
    takeSnapshot();
    Insert_num(key);

    int changed = -1;
    for (int i = 0; i < TABLESIZE; i++) {
        if (beforeTable[i].state != FILLED && HashTable[i].state == FILLED) {
            changed = i;
            break;
        }
    }

    app.hasHash = true;
    app.hashKey = key;
    app.bucketIndex = HashFunc(key);
    app.changedIndex = changed;
    app.pulse = changed >= 0 ? 1.0f : 0.0f;
    app.varFlash = 1.0f;

    if (changed >= 0) {
        buildProbePath(key, changed);
        string msg = "Inserted " + to_string(key) + " at index " + to_string(changed) +
                     " (" + to_string(app.probeLen) + " probe" +
                     (app.probeLen == 1 ? "" : "s") + ").";
        setStatus(msg, SUCCESS);
        addLog("insert " + to_string(key) + " -> index " + to_string(changed), SUCCESS);
        return changed;
    }

    buildProbePath(key, -1);
    setStatus("Table is full: no EMPTY slot left; tombstones are not reused.", ERROR);
    addLog("insert " + to_string(key) + " -> table full", ERROR);
    return -1;
}

static int applyDelete(int key) {
    takeSnapshot();
    Delete_num(key);

    int changed = -1;
    State beforeState = EMPTY;
    for (int i = 0; i < TABLESIZE; i++) {
        if (beforeTable[i].state != HashTable[i].state) {
            changed = i;
            beforeState = beforeTable[i].state;
            break;
        }
    }

    app.hasHash = true;
    app.hashKey = key;
    app.bucketIndex = HashFunc(key);
    app.changedIndex = changed;
    app.pulse = changed >= 0 ? 1.0f : 0.0f;
    app.varFlash = 1.0f;

    if (changed >= 0) {
        buildProbePath(key, changed);
        if (beforeState == FILLED) {
            setStatus("Deleted " + to_string(key) + ": index " + to_string(changed) +
                      " is now a tombstone.", INFO);
            addLog("delete " + to_string(key) + " -> tombstone at " + to_string(changed), INFO);
        } else {
            // Delete_num checks key but not state, so key 0 matches an untouched slot.
            setStatus("Deleted 0 matched an EMPTY slot (known bug: state is not checked).", ERROR);
            addLog("delete 0 -> marked EMPTY slot " + to_string(changed), ERROR);
        }
        return changed;
    }

    buildProbePath(key, -1);

    if (key == 0) {
        bool alreadyDeleted = false;
        for (int i = 0; i < app.probeLen; i++) {
            const node& slot = HashTable[app.probePath[i]];
            if (slot.state == DELETED && slot.key == 0) {
                alreadyDeleted = true;
                break;
            }
        }
        if (alreadyDeleted) {
            setStatus("Key 0 is already deleted; nothing changed.", ERROR);
            addLog("delete 0 -> already deleted", ERROR);
            return -1;
        }
    }

    setStatus("Key " + to_string(key) + " not found in the table.", ERROR);
    addLog("delete " + to_string(key) + " -> not found", ERROR);
    return -1;
}

static void doInsert() {
    int key = 0;
    if (!parseInput(key)) {
        return;
    }
    if (applyInsert(key) < 0) {
        // Keep the text so the rejected key stays visible, like stack/gui.cpp.
        return;
    }
    app.input.clear();
}

static void doDelete() {
    int key = 0;
    if (!parseInput(key)) {
        return;
    }
    if (applyDelete(key) < 0) {
        // Keep the text so the rejected key stays visible, like stack/gui.cpp.
        return;
    }
    app.input.clear();
}

// ---------------------------------------------------------------------------
// Smoke test and demo data
// ---------------------------------------------------------------------------

static void check(const char* label, bool ok) {
    smokeChecks++;
    if (!ok) {
        smokeFailures++;
    }
    if (smokeLog != nullptr) {
        fprintf(smokeLog, "[%s] %s\n", ok ? "pass" : "FAIL", label);
    }
}

static void logTable(const char* tag) {
    if (smokeLog == nullptr) {
        return;
    }
    fprintf(smokeLog, "%s:", tag);
    for (int i = 0; i < TABLESIZE; i++) {
        if (HashTable[i].state == FILLED) {
            fprintf(smokeLog, " %d=F(%d)", i, HashTable[i].key);
        } else if (HashTable[i].state == DELETED) {
            fprintf(smokeLog, " %d=D", i);
        } else {
            fprintf(smokeLog, " %d=E", i);
        }
    }
    fprintf(smokeLog, "\n");
}

static void clearTable() {
    for (int i = 0; i < TABLESIZE; i++) {
        HashTable[i].key = 0;
        HashTable[i].state = EMPTY;
    }
    app.hasHash = false;
    app.bucketIndex = -1;
    app.probeLen = 0;
    app.changedIndex = -1;
    app.pulse = 0.0f;
    app.varFlash = 1.0f;
    app.log.clear();
}

static void openSmokeLog() {
    const char* temp = getenv("TEMP");
    string path = string(temp != nullptr ? temp : ".") + "/hash-table-gui-smoke.txt";
    smokeLog = fopen(path.c_str(), "w");
    if (smokeLog != nullptr) {
        fprintf(smokeLog, "hash table GUI smoke test\n");
    }
}

static void runSmokeTest() {
    openSmokeLog();

    int i12 = applyInsert(12);
    int i22 = applyInsert(22);
    int i32 = applyInsert(32);
    logTable("after 12,22,32");
    check("insert 12 lands at index 2", i12 == 2 && HashTable[2].state == FILLED && HashTable[2].key == 12);
    check("insert 22 lands at index 3", i22 == 3 && HashTable[3].state == FILLED && HashTable[3].key == 22);
    check("insert 32 lands at index 4", i32 == 4 && HashTable[4].state == FILLED && HashTable[4].key == 32);

    int d12 = applyDelete(12);
    logTable("after delete 12");
    check("delete 12 leaves a tombstone at index 2", d12 == 2 && HashTable[2].state == DELETED);

    int i42 = applyInsert(42);
    logTable("after insert 42");
    check("insert 42 lands at index 5 (tombstone at 2 not reused)",
          i42 == 5 && HashTable[5].state == FILLED && HashTable[5].key == 42);

    clearTable();
    int d0first = applyDelete(0);
    logTable("after delete 0 on an empty table");
    check("delete 0 on an empty table marks slot 0",
          d0first == 0 && HashTable[0].state == DELETED);

    int d0second = applyDelete(0);
    logTable("after second delete 0");
    check("second delete of 0 reports already deleted",
          d0second == -1 && app.status.find("already deleted") != string::npos);

    clearTable();
    app.input = "45";
    doInsert();
    check("successful insert clears the typed text", app.input.empty());

    app.input = "77";
    doDelete();
    check("failed delete keeps the typed text", app.input == "77");
    app.input.clear();

    clearTable();
    bool filledAll = true;
    for (int key = 0; key < TABLESIZE; key++) {
        if (applyInsert(key) < 0) {
            filledAll = false;
        }
    }
    logTable("after filling 0..9");
    check("all 10 slots become FILLED", filledAll && countFilled() == TABLESIZE);

    int rejected = applyInsert(100);
    logTable("after insert 100");
    check("insert into a full table is rejected", rejected == -1 && countEmpty() == 0);

    app.input = "123";
    doInsert();
    check("failed insert keeps the typed text", app.input == "123");

    if (smokeFailures > 0) {
        setStatus("Smoke test FAILED: " + to_string(smokeFailures) + " check(s) failed.", ERROR);
    } else {
        setStatus("Smoke test passed: " + to_string(smokeChecks) + "/" +
                  to_string(smokeChecks) + " checks.", SUCCESS);
    }

    if (smokeLog != nullptr) {
        fprintf(smokeLog, "result: %s (%d failure(s))\n",
                smokeFailures == 0 ? "PASS" : "FAIL", smokeFailures);
        fclose(smokeLog);
        smokeLog = nullptr;
    }
}

static void runDemo() {
    applyInsert(12);
    applyInsert(22);
    applyInsert(32);
    applyDelete(12);
    applyInsert(42);
    setStatus("Demo: 12, 22, 32 collide at 2; 42 skips the tombstone and lands at 5.", INFO);
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

static void update() {
    float dt = GetFrameTime();

    if (app.pulse > 0.0f) {
        app.pulse = clampf(app.pulse - dt * 1.8f, 0.0f, 1.0f);
    }
    if (app.varFlash > 0.0f) {
        app.varFlash = clampf(app.varFlash - dt * 2.0f, 0.0f, 1.0f);
    }

    int character = 0;
    while ((character = GetCharPressed()) > 0) {
        bool digit = character >= '0' && character <= '9';
        if (digit) {
            if (app.input.size() < 6) {
                app.input.push_back((char)character);
            } else {
                setStatus("Input limit: 6 digits (0-999999).", ERROR);
            }
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE) && !app.input.empty()) {
        app.input.pop_back();
    }

    if (IsKeyPressed(KEY_ENTER)) {
        doInsert();
    }
    if (IsKeyPressed(KEY_D)) {
        doDelete();
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        app.quit = true;
    }

    if (buttonClicked(insertButton())) {
        doInsert();
    } else if (buttonClicked(deleteButton())) {
        doDelete();
    }

    if (buttonHovered(insertButton()) || buttonHovered(deleteButton())) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else if (buttonHovered(inputBox())) {
        SetMouseCursor(MOUSE_CURSOR_IBEAM);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

static void drawDotGrid(float top, float bottom) {
    for (int x = 40; x < SCREEN_W; x += 40) {
        for (int y = (int)top + 40; y < (int)bottom; y += 40) {
            DrawCircle(x, y, 1.2f, Color{ 255, 255, 255, 10 });
        }
    }
}

static void drawTopBar() {
    DrawRectangle(0, 0, SCREEN_W, (int)TOP_BAR_H, PANEL);
    DrawLine(0, (int)TOP_BAR_H, SCREEN_W, (int)TOP_BAR_H, BORDER);

    drawText("Hash Table Visualizer", 24.0f, 14.0f, 30.0f, TEXT, true);
    drawText("Open addressing  |  Linear probing  |  k % 10, then probe forward",
             24.0f, 50.0f, 18.0f, MUTED);

    Rectangle badge = { SCREEN_W - 250.0f, 24.0f, 214.0f, 40.0f };
    DrawRectangleRounded(badge, 0.3f, 8, PANEL_ALT);
    DrawRectangleRoundedLinesEx(badge, 0.3f, 8, 1.0f, BORDER);
    drawTextCentered("TABLESIZE 10  |  int", badge.x + badge.width / 2.0f,
                     badge.y + 10.0f, 15.0f, MUTED, true);
}

static void drawProbeBadge(Rectangle rect, int index) {
    int position = probePosition(index);
    if (position == 0) {
        return;
    }

    float x = rect.x + 13.0f;
    float y = rect.y + 16.0f;
    DrawCircle((int)x, (int)y, 8.0f, PROBE);
    drawTextCentered(to_string(position), x, y - 6.0f, 11.0f, BG, true);
}

static void drawSlot(Rectangle rect, int index) {
    float centerX = rect.x + rect.width / 2.0f;

    switch (HashTable[index].state) {
        case FILLED:
            DrawRectangleRounded(Rectangle{ rect.x + 3.0f, rect.y + 5.0f, rect.width, rect.height },
                                 0.22f, 8, Fade(BLACK, 0.22f));
            DrawRectangleRounded(rect, 0.22f, 8, SLOT_FILLED_FILL);
            DrawRectangleRoundedLinesEx(rect, 0.22f, 8, 2.0f, SLOT_FILLED_LINE);
            drawTextCentered(to_string(HashTable[index].key), centerX, rect.y + 34.0f,
                             28.0f, TEXT, true);
            drawTextCentered("filled", centerX, rect.y + rect.height - 30.0f,
                             11.0f, Fade(TEXT, 0.65f));
            break;

        case DELETED:
            DrawRectangleRounded(rect, 0.22f, 8, TOMB_FILL);
            for (float x = rect.x + 7.0f; x < rect.x + rect.width - 12.0f; x += 14.0f) {
                DrawLineEx(Vector2{ x, rect.y + rect.height - 9.0f },
                           Vector2{ x + 11.0f, rect.y + 9.0f },
                           1.0f, Fade(TOMB_LINE, 0.20f));
            }
            DrawRectangleRoundedLinesEx(rect, 0.22f, 8, 2.0f, TOMB_LINE);
            drawTextCentered("DEL", centerX, rect.y + 34.0f, 24.0f, TOMB_TEXT, true);
            drawTextCentered("tombstone", centerX, rect.y + rect.height - 30.0f,
                             10.0f, Fade(TOMB_TEXT, 0.85f));
            break;

        case EMPTY:
        default:
            DrawRectangleRounded(rect, 0.22f, 8, SLOT_EMPTY_FILL);
            DrawRectangleRoundedLinesEx(rect, 0.22f, 8, 1.0f, BORDER);
            drawTextCentered("empty", centerX, rect.y + rect.height / 2.0f - 9.0f,
                             15.0f, MUTED);
            break;
    }

    if (probePosition(index) != 0) {
        DrawRectangleRoundedLinesEx(Rectangle{ rect.x - 3.0f, rect.y - 3.0f,
                                               rect.width + 6.0f, rect.height + 6.0f },
                                    0.22f, 8, 2.0f, Fade(PROBE, 0.9f));
        drawProbeBadge(rect, index);
    }

    if (index == app.changedIndex && app.pulse > 0.0f) {
        DrawRectangleRoundedLinesEx(Rectangle{ rect.x - 5.0f, rect.y - 5.0f,
                                               rect.width + 10.0f, rect.height + 10.0f },
                                    0.22f, 8, 3.0f, Fade(SUCCESS, app.pulse * 0.8f));
    }
}

static void drawBucketMarker() {
    if (!app.hasHash || app.bucketIndex < 0) {
        return;
    }

    Rectangle rect = slotRect(app.bucketIndex);
    float centerX = rect.x + rect.width / 2.0f;
    float baseY = rect.y + rect.height;

    DrawLineEx(Vector2{ centerX, baseY + 4.0f }, Vector2{ centerX, baseY + 16.0f },
               2.0f, INFO);
    DrawCircle((int)centerX, (int)(baseY + 20.0f), 4.0f, INFO);
    drawTextCentered("k % 10 = " + to_string(app.bucketIndex), centerX,
                     baseY + 28.0f, 13.0f, INFO, true);
}

static void drawTablePanel() {
    Rectangle panel = tablePanel();
    DrawRectangleRounded(panel, 0.02f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.02f, 10, 1.0f, BORDER);

    drawText("TABLE", 56.0f, 110.0f, 24.0f, TEXT, true);
    drawText("A key k starts at index k % 10 and moves one slot forward on a collision.",
             56.0f, 142.0f, 16.0f, MUTED);

    for (int i = 0; i < TABLESIZE; i++) {
        Rectangle rect = slotRect(i);
        bool isBucket = app.hasHash && i == app.bucketIndex;
        drawTextCentered(to_string(i), rect.x + rect.width / 2.0f, rect.y - 24.0f,
                         15.0f, isBucket ? PROBE : MUTED, isBucket);
        drawSlot(rect, i);
    }

    drawBucketMarker();

    drawText("Numbers in the yellow badge show the probe order of the last operation.",
             56.0f, 368.0f, 13.0f, MUTED);
}

static void drawLegendItem(float x, float y, const string& label, Color swatch, int kind) {
    if (kind == 1) {
        DrawRectangleRounded(Rectangle{ x, y + 1.0f, 14.0f, 14.0f }, 0.3f, 6, swatch);
        DrawRectangleRoundedLinesEx(Rectangle{ x, y + 1.0f, 14.0f, 14.0f }, 0.3f, 6,
                                    1.0f, Fade(TEXT, 0.35f));
    } else if (kind == 2) {
        DrawRectangleRoundedLinesEx(Rectangle{ x, y + 1.0f, 14.0f, 14.0f }, 0.3f, 6,
                                    1.5f, swatch);
    } else {
        DrawCircle((int)(x + 7.0f), (int)(y + 8.0f), 5.0f, swatch);
    }
    drawText(label, x + 22.0f, y, 14.0f, MUTED);
}

static void drawControlsPanel() {
    Rectangle panel = controlsPanel();
    DrawRectangleRounded(panel, 0.03f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.03f, 10, 1.0f, BORDER);

    drawText("OPERATIONS", 56.0f, 430.0f, 18.0f, MUTED, true);
    drawText("VALUE", 56.0f, 460.0f, 14.0f, MUTED, true);

    string limitHint = "max 6 digits (0-999999)";
    drawText(limitHint, 536.0f - measureText(limitHint, 13.0f), 462.0f, 13.0f, MUTED);

    Rectangle input = inputBox();
    DrawRectangleRounded(input, 0.18f, 10, PANEL_ALT);
    DrawRectangleRoundedLinesEx(input, 0.18f, 10, 2.0f, ACCENT);

    string shown = app.input.empty() ? "enter an integer" : app.input;
    Color shownColor = app.input.empty() ? MUTED : TEXT;
    drawText(shown, input.x + 18.0f, input.y + 14.0f, 24.0f, shownColor, true);

    if (fmod(GetTime(), 1.0) < 0.5) {
        float textWidth = measureText(shown, 24.0f, true);
        DrawRectangle((int)(input.x + 18.0f + textWidth + 4.0f),
                      (int)(input.y + 18.0f), 2, 26, ACCENT);
    }

    drawButton(insertButton(), "Insert", true, true, 20.0f);
    drawButton(deleteButton(), "Delete", false, true, 20.0f);

    drawText("Enter: insert    D: delete    Backspace: edit", 56.0f, 552.0f, 15.0f, MUTED);

    drawLegendItem(56.0f, 586.0f, "filled slot", SLOT_FILLED_FILL, 1);
    drawLegendItem(56.0f, 612.0f, "empty slot", SLOT_EMPTY_FILL, 1);
    drawLegendItem(56.0f, 638.0f, "tombstone", TOMB_LINE, 1);

    drawLegendItem(300.0f, 586.0f, "probe path", PROBE, 2);
    drawLegendItem(300.0f, 612.0f, "hash bucket", INFO, 3);
}

static void drawWatchPanel() {
    Rectangle panel = watchPanel();
    DrawRectangleRounded(panel, 0.03f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.03f, 10, 1.0f, BORDER);

    bool flash = app.varFlash > 0.0f;
    Color liveColor = flash ? PROBE : MUTED;
    Color valueColor = flash ? PROBE : TEXT;

    drawText("VARIABLE WATCH", 600.0f, 430.0f, 16.0f, MUTED, true);
    DrawCircle(1048, 438, 4.0f, liveColor);
    drawText("LIVE", 1058.0f, 431.0f, 11.0f, liveColor, true);

    int filled = countFilled();
    int tombstones = countTombstones();
    int empty = countEmpty();
    int percent = filled * 100 / TABLESIZE;

    string lastKey = app.hasHash ? to_string(app.hashKey) : "-";
    string hashIndex = app.hasHash ? to_string(app.bucketIndex) : "-";
    string probes = app.hasHash ? to_string(app.probeLen) : "-";
    string changed = app.changedIndex >= 0 ? to_string(app.changedIndex) : "-";

    string slotState = "-";
    Color slotColor = MUTED;
    if (app.changedIndex >= 0) {
        State state = HashTable[app.changedIndex].state;
        slotState = stateName(state);
        if (state == FILLED) {
            slotColor = SLOT_FILLED_LINE;
        } else if (state == DELETED) {
            slotColor = TOMB_TEXT;
        }
    }

    auto field = [&](float labelX, float valueX, float y,
                     const string& label, const string& value, Color color) {
        drawText(label, labelX, y, 14.0f, MUTED);
        drawText(value, valueX, y, 15.0f, color, true);
    };

    float leftLabelX = 600.0f;
    float leftValueX = 736.0f;
    float rightLabelX = 852.0f;
    float rightValueX = 988.0f;

    field(leftLabelX, leftValueX, 456.0f, "TABLESIZE",
          to_string(TABLESIZE), valueColor);
    field(rightLabelX, rightValueX, 456.0f, "filled",
          to_string(filled), valueColor);

    field(leftLabelX, leftValueX, 478.0f, "deleted",
          to_string(tombstones), tombstones > 0 ? TOMB_TEXT : valueColor);
    field(rightLabelX, rightValueX, 478.0f, "empty",
          to_string(empty), valueColor);

    field(leftLabelX, leftValueX, 500.0f, "load factor",
          to_string(filled) + " / " + to_string(TABLESIZE) +
          " (" + to_string(percent) + "%)",
          valueColor);
    field(rightLabelX, rightValueX, 500.0f, "last key",
          lastKey, valueColor);

    field(leftLabelX, leftValueX, 522.0f, "hash k%10",
          hashIndex, valueColor);
    field(rightLabelX, rightValueX, 522.0f, "probes",
          probes, valueColor);

    field(leftLabelX, leftValueX, 544.0f, "changed",
          changed, valueColor);
    field(rightLabelX, rightValueX, 544.0f, "slot state",
          slotState, slotColor);

    drawText("LOAD", 600.0f, 562.0f, 12.0f, MUTED, true);
    DrawRectangleRounded(Rectangle{ 642.0f, 563.0f, 422.0f, 7.0f }, 0.5f, 8,
                         Color{ 15, 19, 28, 255 });
    if (filled > 0) {
        DrawRectangleRounded(Rectangle{ 642.0f, 563.0f,
                                        (422.0f * filled) / TABLESIZE, 7.0f },
                             0.5f, 8, ACCENT);
    }

    drawText("RECENT OPERATIONS", 600.0f, 578.0f, 14.0f, MUTED, true);

    if (app.log.empty()) {
        drawText("No operations yet.", 600.0f, 598.0f, 14.0f, MUTED);
    } else {
        for (size_t i = 0; i < app.log.size(); i++) {
            float y = 598.0f + (float)i * 19.0f;
            DrawCircle(606, (int)(y + 7.0f), 4.0f, app.log[i].color);
            drawText(app.log[i].text, 618.0f, y, 14.0f, TEXT);
        }
    }
}

static void drawBottomBar() {
    int bottomY = SCREEN_H - (int)BOTTOM_BAR_H;
    DrawRectangle(0, bottomY, SCREEN_W, (int)BOTTOM_BAR_H, PANEL);
    DrawLine(0, bottomY, SCREEN_W, bottomY, BORDER);

    DrawCircle(34, bottomY + 23, 5.0f, app.statusColor);
    drawText(app.status, 48.0f, (float)bottomY + 12.0f, 18.0f, TEXT);

    drawText("Click a button or use the keyboard  |  Esc to quit",
             24.0f, (float)bottomY + 41.0f, 15.0f, MUTED);

    int filled = countFilled();
    string load = "load " + to_string(filled) + "/" + to_string(TABLESIZE) + " = " +
                  to_string(filled * 100 / TABLESIZE) + "%";
    drawText(load, SCREEN_W - measureText(load, 15.0f, true) - 24.0f,
             (float)bottomY + 14.0f, 15.0f, PROBE, true);

    string complexity = "insert / delete: O(1) avg, O(n) worst";
    drawText(complexity, SCREEN_W - measureText(complexity, 14.0f) - 24.0f,
             (float)bottomY + 41.0f, 14.0f, ACCENT);
}

static void draw() {
    ClearBackground(BG);
    drawDotGrid(TOP_BAR_H, SCREEN_H - BOTTOM_BAR_H);

    drawTopBar();
    drawTablePanel();
    drawControlsPanel();
    drawWatchPanel();
    drawBottomBar();
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

int main(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        if (string(argv[i]) == "--smoke-test") {
            app.smokeTest = true;
        }
        if (string(argv[i]) == "--demo") {
            app.demo = true;
        }
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Hash Table Visualizer");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    loadFonts();

    if (app.smokeTest) {
        runSmokeTest();
    } else if (app.demo) {
        runDemo();
    }

    while (!WindowShouldClose() && !app.quit) {
        update();

        BeginDrawing();
        draw();
        EndDrawing();

        if (app.smokeTest && ++app.frame > 30) {
            break;
        }
    }

    if (customRegular) {
        UnloadFont(fontRegular);
    }
    if (customBold) {
        UnloadFont(fontBold);
    }

    CloseWindow();
    return (app.smokeTest && smokeFailures > 0) ? 1 : 0;
}
