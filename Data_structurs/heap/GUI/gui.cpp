// Heap Visualizer - a raylib GUI built on top of the existing heap.h functions.
//
// heap.cpp is untouched. The heap operations (create_minheap, create_maxheap,
// insert_num, find_index, Delet, Disply) are copied into heap.h and called from
// this file. The UI only draws the heap and animates node movement.

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "heap.h"

using namespace std;

// ---------------------------------------------------------------------------
// Layout and colors
// ---------------------------------------------------------------------------

static const int SCREEN_W = 1280;
static const int SCREEN_H = 820;
static const float TOP_BAR_H = 88.0f;
static const float BOTTOM_BAR_H = 64.0f;
static const int MAX_VISIBLE_NODES = 15;
static const int MAX_ARRAY_BOXES = 16;

static const Color BG           = { 15, 19, 28, 255 };
static const Color PANEL        = { 24, 30, 43, 255 };
static const Color PANEL_ALT    = { 33, 41, 58, 255 };
static const Color BORDER       = { 55, 68, 92, 255 };
static const Color TEXT         = { 231, 237, 245, 255 };
static const Color MUTED        = { 160, 173, 194, 255 };
static const Color ACCENT       = { 59, 130, 246, 255 };
static const Color ACCENT_DARK  = { 37, 99, 235, 255 };
static const Color MIN_COLOR    = { 37, 99, 235, 255 };
static const Color MAX_COLOR    = { 234, 88, 12, 255 };
static const Color ROOT_COLOR   = { 250, 204, 21, 255 };
static const Color EDGE_COLOR   = { 71, 85, 105, 255 };
static const Color SUCCESS      = { 74, 222, 128, 255 };
static const Color ERROR        = { 248, 113, 113, 255 };
static const Color INFO         = { 96, 165, 250, 255 };

// ---------------------------------------------------------------------------
// Animation and application state
// ---------------------------------------------------------------------------

enum class FocusField {
    Build,
    Value
};

struct NodeMove {
    int value = 0;
    int fromIndex = -1;
    int toIndex = -1;
    bool incoming = false;
    bool outgoing = false;
};

struct HeapAnimation {
    bool active = false;
    float t = 0.0f;
    vector<NodeMove> moves;
};

struct AppState {
    vector<int> minHeap;
    vector<int> maxHeap;
    bool showMin = true;

    string buildInput = "5 3 8 1 9";
    string valueInput;
    FocusField focus = FocusField::Value;

    string status = "Build a heap, or type a value and press Insert.";
    Color statusColor = INFO;

    HeapAnimation anim;
    float varFlash = 0.0f;
    int lastHeapSignature = -1;

    bool quit = false;
    bool smokeTest = false;
    bool demo = false;
    int frame = 0;
};

static AppState app;

static Font fontRegular;
static Font fontBold;
static bool customRegular = false;
static bool customBold = false;

// ---------------------------------------------------------------------------
// Small helpers
// ---------------------------------------------------------------------------

static float clampf(float value, float low, float high) {
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static float easeOutCubic(float t) {
    float u = 1.0f - t;
    return 1.0f - u * u * u;
}

static float easeInCubic(float t) {
    return t * t * t;
}

static float lerpf(float a, float b, float t) {
    return a + (b - a) * t;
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

static void drawTextCentered(const string& text, float centerX, float y, float size, Color color, bool bold = false) {
    drawText(text, centerX - measureText(text, size, bold) / 2.0f, y, size, color, bold);
}

static float fitFont(const string& text, float maxSize, float maxWidth, bool bold = true) {
    float size = maxSize;
    float width = measureText(text, size, bold);
    if (width > maxWidth && width > 0.0f) {
        size *= maxWidth / width;
    }
    return size;
}

static bool pointInRectangle(Vector2 point, Rectangle rectangle) {
    return CheckCollisionPointRec(point, rectangle);
}

static bool buttonClicked(Rectangle rectangle) {
    return pointInRectangle(GetMousePosition(), rectangle) &&
           IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static bool buttonHovered(Rectangle rectangle) {
    return pointInRectangle(GetMousePosition(), rectangle);
}

static void drawButton(Rectangle rectangle, const string& label, bool primary,
                       bool enabled = true, float fontSize = 18.0f) {
    bool hovered = enabled && buttonHovered(rectangle);

    Color fill = primary ? ACCENT : PANEL_ALT;
    if (!enabled) {
        fill = PANEL;
    } else if (hovered) {
        fill = primary ? ACCENT_DARK : Color{ 45, 57, 80, 255 };
    }

    DrawRectangleRounded(rectangle, 0.28f, 8, fill);
    DrawRectangleRoundedLinesEx(rectangle, 0.28f, 8, 1.0f,
                                primary ? Color{ 96, 165, 250, 255 } : BORDER);
    drawTextCentered(label, rectangle.x + rectangle.width / 2.0f,
                     rectangle.y + (rectangle.height - fontSize) / 2.0f - 1.0f,
                     fontSize, enabled ? TEXT : MUTED, true);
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

static Rectangle treePanel() {
    return Rectangle{ 32.0f, 108.0f, 820.0f, 500.0f };
}

static Rectangle arrayPanel() {
    return Rectangle{ 32.0f, 624.0f, 820.0f, 132.0f };
}

static Rectangle controlsPanel() {
    return Rectangle{ 872.0f, 108.0f, 376.0f, 640.0f };
}

static Rectangle minButton() {
    return Rectangle{ 896.0f, 124.0f, 160.0f, 40.0f };
}

static Rectangle maxButton() {
    return Rectangle{ 1064.0f, 124.0f, 160.0f, 40.0f };
}

static Rectangle buildInputBox() {
    return Rectangle{ 896.0f, 200.0f, 328.0f, 46.0f };
}

static Rectangle buildButton() {
    return Rectangle{ 896.0f, 256.0f, 328.0f, 42.0f };
}

static Rectangle valueInputBox() {
    return Rectangle{ 896.0f, 338.0f, 328.0f, 46.0f };
}

static Rectangle insertButton() {
    return Rectangle{ 896.0f, 394.0f, 160.0f, 42.0f };
}

static Rectangle deleteButton() {
    return Rectangle{ 1064.0f, 394.0f, 160.0f, 42.0f };
}

static Rectangle statsPanel() {
    return Rectangle{ 896.0f, 456.0f, 328.0f, 220.0f };
}

static Vector2 nodePosition(int index) {
    Rectangle panel = treePanel();
    float centerX = panel.x + panel.width / 2.0f;

    if (index < 0 || index >= MAX_VISIBLE_NODES) {
        return Vector2{ centerX, panel.y + panel.height - 34.0f };
    }

    int level = 0;
    int first = 0;
    int count = 1;

    while (first + count <= index) {
        first += count;
        count *= 2;
        level++;
    }

    int position = index - first;
    float gap = 720.0f / (float)count;
    float x = centerX + (position - (count - 1) / 2.0f) * gap;
    float y = panel.y + 76.0f + level * 108.0f;

    return Vector2{ x, y };
}

static Rectangle arrayBoxRect(int index) {
    return Rectangle{ 56.0f + index * 50.0f, 666.0f, 44.0f, 44.0f };
}

// ---------------------------------------------------------------------------
// Heap helpers and operations
// ---------------------------------------------------------------------------

static vector<int>& currentHeap() {
    return app.showMin ? app.minHeap : app.maxHeap;
}

static const vector<int>& currentHeapConst() {
    return app.showMin ? app.minHeap : app.maxHeap;
}

static bool parseValue(int& value) {
    if (app.valueInput.empty() || app.valueInput == "-") {
        setStatus("Enter an integer value first.", ERROR);
        return false;
    }

    value = atoi(app.valueInput.c_str());
    return true;
}

static vector<NodeMove> buildMoves(const vector<int>& oldHeap, const vector<int>& newHeap) {
    vector<char> oldUsed(oldHeap.size(), 0);
    vector<int> match(newHeap.size(), -1);

    size_t common = min(oldHeap.size(), newHeap.size());

    for (size_t j = 0; j < common; j++) {
        if (oldHeap[j] == newHeap[j]) {
            match[j] = (int)j;
            oldUsed[j] = 1;
        }
    }

    for (size_t j = 0; j < newHeap.size(); j++) {
        if (match[j] != -1) {
            continue;
        }

        for (size_t i = 0; i < oldHeap.size(); i++) {
            if (!oldUsed[i] && oldHeap[i] == newHeap[j]) {
                match[j] = (int)i;
                oldUsed[i] = 1;
                break;
            }
        }
    }

    vector<NodeMove> moves;

    for (size_t j = 0; j < newHeap.size(); j++) {
        NodeMove move;
        move.value = newHeap[j];
        move.toIndex = (int)j;

        if (match[j] >= 0) {
            move.fromIndex = match[j];
        } else {
            move.incoming = true;
        }

        moves.push_back(move);
    }

    for (size_t i = 0; i < oldHeap.size(); i++) {
        if (!oldUsed[i]) {
            NodeMove move;
            move.value = oldHeap[i];
            move.fromIndex = (int)i;
            move.outgoing = true;
            moves.push_back(move);
        }
    }

    return moves;
}

static void startAnimation(const vector<int>& oldHeap) {
    app.anim.moves = buildMoves(oldHeap, currentHeap());
    app.anim.t = 0.0f;
    app.anim.active = !app.anim.moves.empty();
}

static void doBuild() {
    vector<int> primary;
    string text = app.buildInput;

    for (char& c : text) {
        if (c == ',') {
            c = ' ';
        }
    }

    istringstream stream(text);
    int value = 0;
    while (stream >> value) {
        create_primary_list(value, primary);
    }

    if (primary.empty()) {
        setStatus("Enter at least one non-zero integer to build a heap.", ERROR);
        return;
    }

    vector<int> oldHeap = currentHeap();
    app.minHeap = create_minheap(primary);
    app.maxHeap = create_maxheap(primary);
    startAnimation(oldHeap);

    setStatus("Built min and max heaps from " + to_string(primary.size()) +
              " values.", SUCCESS);
}

static void doInsert() {
    int value = 0;
    if (!parseValue(value)) {
        return;
    }

    vector<int> oldHeap = currentHeap();
    insert_num(true, value, app.minHeap);
    insert_num(false, value, app.maxHeap);
    startAnimation(oldHeap);

    app.valueInput.clear();
    setStatus("Inserted " + to_string(value) + " into both heaps.", SUCCESS);
}

static void doDelete() {
    int value = 0;
    if (!parseValue(value)) {
        return;
    }

    int indexMin = find_index(value, app.minHeap);
    int indexMax = find_index(value, app.maxHeap);

    if (indexMin == -1 || indexMax == -1) {
        setStatus(to_string(value) + " was not found in both heaps.", ERROR);
        return;
    }

    vector<int> oldHeap = currentHeap();
    Delet(true, indexMin, app.minHeap);
    Delet(false, indexMax, app.maxHeap);
    startAnimation(oldHeap);

    app.valueInput.clear();
    setStatus("Deleted " + to_string(value) + " from both heaps.", INFO);
}

static void showHeap(bool minHeap) {
    app.showMin = minHeap;
    app.anim.active = false;
    app.anim.moves.clear();
    app.varFlash = 1.0f;
    setStatus(minHeap ? "Showing the min heap." : "Showing the max heap.", INFO);
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

static void update() {
    float dt = GetFrameTime();

    if (app.anim.active) {
        app.anim.t += dt * 2.0f;
        if (app.anim.t >= 1.0f) {
            app.anim.active = false;
            app.anim.t = 0.0f;
        }
    }

    const vector<int>& watchedHeap = currentHeapConst();
    int signature = (int)watchedHeap.size();
    for (int value : watchedHeap) {
        signature = signature * 31 + value;
    }
    if (signature != app.lastHeapSignature) {
        app.lastHeapSignature = signature;
        app.varFlash = 1.0f;
    }
    if (app.varFlash > 0.0f) {
        app.varFlash = clampf(app.varFlash - dt * 2.0f, 0.0f, 1.0f);
    }

    int character = 0;
    while ((character = GetCharPressed()) > 0) {
        bool digit = character >= '0' && character <= '9';
        bool minus = character == '-' && (app.focus == FocusField::Value
                                          ? app.valueInput.empty()
                                          : app.buildInput.empty());

        if (app.focus == FocusField::Build) {
            bool separator = character == ' ' || character == ',';
            if ((digit || minus || separator) && app.buildInput.size() < 48) {
                app.buildInput.push_back((char)character);
            }
        } else {
            bool minusValue = character == '-';
            bool leadingMinus = minusValue && app.valueInput.empty();
            if ((digit || leadingMinus) && app.valueInput.size() < 7) {
                app.valueInput.push_back((char)character);
            }
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE)) {
        if (app.focus == FocusField::Build && !app.buildInput.empty()) {
            app.buildInput.pop_back();
        } else if (app.focus == FocusField::Value && !app.valueInput.empty()) {
            app.valueInput.pop_back();
        }
    }

    if (IsKeyPressed(KEY_ENTER)) {
        if (app.focus == FocusField::Build) {
            doBuild();
        } else {
            doInsert();
        }
    }

    if (IsKeyPressed(KEY_DELETE) || IsKeyPressed(KEY_X)) {
        doDelete();
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        app.quit = true;
    }

    if (buttonClicked(minButton())) {
        showHeap(true);
    } else if (buttonClicked(maxButton())) {
        showHeap(false);
    } else if (buttonClicked(buildInputBox())) {
        app.focus = FocusField::Build;
    } else if (buttonClicked(valueInputBox())) {
        app.focus = FocusField::Value;
    } else if (buttonClicked(buildButton())) {
        app.focus = FocusField::Build;
        doBuild();
    } else if (buttonClicked(insertButton())) {
        app.focus = FocusField::Value;
        doInsert();
    } else if (buttonClicked(deleteButton())) {
        app.focus = FocusField::Value;
        doDelete();
    }

    bool overButton = buttonHovered(minButton()) ||
                      buttonHovered(maxButton()) ||
                      buttonHovered(buildButton()) ||
                      buttonHovered(insertButton()) ||
                      buttonHovered(deleteButton());

    if (overButton) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else if (pointInRectangle(GetMousePosition(), buildInputBox()) ||
               pointInRectangle(GetMousePosition(), valueInputBox())) {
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

static void drawHeapNode(Vector2 position, int value, bool isRoot,
                         bool isMin, float alpha) {
    if (alpha <= 0.0f) {
        return;
    }

    const float radius = 24.0f;
    Color fill = isMin ? MIN_COLOR : MAX_COLOR;
    Color border = isRoot ? ROOT_COLOR : Color{ 147, 197, 253, 255 };

    DrawCircleV(Vector2{ position.x + 2.0f, position.y + 4.0f },
                radius, Fade(BLACK, 0.28f * alpha));
    DrawCircleV(position, radius, Fade(fill, alpha));
    DrawCircleLinesV(position, radius, Fade(border, alpha));

    if (isRoot) {
        DrawCircleLinesV(position, radius + 5.0f,
                         Fade(ROOT_COLOR, 0.45f * alpha));
    }

    string text = to_string(value);
    float fontSize = fitFont(text, 18.0f, radius * 1.45f);
    drawTextCentered(text, position.x, position.y - fontSize / 2.0f - 1.0f,
                     fontSize, Fade(TEXT, alpha), true);
}

static void drawTreePanel() {
    Rectangle panel = treePanel();
    DrawRectangleRounded(panel, 0.03f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.03f, 10, 1.0f, BORDER);

    drawText("HEAP TREE", 56.0f, 120.0f, 22.0f, TEXT, true);
    drawText(app.showMin ? "Min heap" : "Max heap",
             56.0f, 148.0f, 15.0f, app.showMin ? MIN_COLOR : MAX_COLOR, true);

    int size = (int)currentHeapConst().size();
    string countText = to_string(size) + " node" + (size == 1 ? "" : "s");
    float countWidth = measureText(countText, 14.0f, true);
    drawText(countText, panel.x + panel.width - countWidth - 24.0f,
             124.0f, 14.0f, MUTED, true);

    if (size == 0) {
        drawTextCentered("Heap is empty", panel.x + panel.width / 2.0f,
                         panel.y + panel.height / 2.0f - 10.0f,
                         19.0f, MUTED);
        return;
    }

    int visible = min(size, MAX_VISIBLE_NODES);

    for (int i = 1; i < visible; i++) {
        int parent = (i - 1) / 2;
        if (parent >= visible) {
            continue;
        }

        Vector2 from = nodePosition(parent);
        Vector2 to = nodePosition(i);
        DrawLineEx(from, to, 2.0f, EDGE_COLOR);
    }

    const vector<int>& heap = currentHeapConst();

    if (app.anim.active) {
        for (const NodeMove& move : app.anim.moves) {
            Vector2 from;
            Vector2 to;
            float alpha = 1.0f;

            if (move.outgoing) {
                from = nodePosition(move.fromIndex);
                to = Vector2{ panel.x + panel.width / 2.0f,
                              panel.y + panel.height - 34.0f };
                float t = easeInCubic(app.anim.t);
                Vector2 position = { lerpf(from.x, to.x, t),
                                     lerpf(from.y, to.y, t) };
                drawHeapNode(position, move.value, false, app.showMin,
                             1.0f - app.anim.t);
                continue;
            }

            if (move.incoming) {
                from = Vector2{ panel.x + panel.width / 2.0f,
                                panel.y + panel.height - 34.0f };
                to = nodePosition(move.toIndex);
                float t = easeOutCubic(app.anim.t);
                Vector2 position = { lerpf(from.x, to.x, t),
                                     lerpf(from.y, to.y, t) };
                drawHeapNode(position, move.value, move.toIndex == 0,
                             app.showMin, clampf(app.anim.t * 2.0f, 0.0f, 1.0f));
                continue;
            }

            from = nodePosition(move.fromIndex);
            to = nodePosition(move.toIndex);
            float t = easeOutCubic(app.anim.t);
            Vector2 position = { lerpf(from.x, to.x, t),
                                 lerpf(from.y, to.y, t) };
            drawHeapNode(position, move.value, move.toIndex == 0,
                         app.showMin, alpha);
        }
    } else {
        for (int i = 0; i < visible; i++) {
            drawHeapNode(nodePosition(i), heap[i], i == 0, app.showMin, 1.0f);
        }
    }

    if (size > MAX_VISIBLE_NODES) {
        drawText("+ " + to_string(size - MAX_VISIBLE_NODES) +
                 " more nodes in the array view",
                 56.0f, panel.y + panel.height - 26.0f, 13.0f, MUTED);
    }
}

static void drawArrayPanel() {
    Rectangle panel = arrayPanel();
    DrawRectangleRounded(panel, 0.03f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.03f, 10, 1.0f, BORDER);

    drawText("ARRAY VIEW", 56.0f, 636.0f, 18.0f, TEXT, true);

    const vector<int>& heap = currentHeapConst();
    int size = (int)heap.size();
    string countText = "n = " + to_string(size);
    float countWidth = measureText(countText, 14.0f, true);
    drawText(countText, panel.x + panel.width - countWidth - 24.0f,
             640.0f, 14.0f, MUTED, true);

    for (int i = 0; i < MAX_ARRAY_BOXES; i++) {
        Rectangle box = arrayBoxRect(i);
        bool filled = i < size;
        bool isRoot = i == 0;

        Color fill = filled
                         ? (app.showMin ? Color{ 30, 64, 175, 255 }
                                        : Color{ 124, 45, 18, 255 })
                         : PANEL_ALT;
        Color border = isRoot && filled ? ROOT_COLOR : BORDER;

        DrawRectangleRounded(box, 0.2f, 8, fill);
        DrawRectangleRoundedLinesEx(box, 0.2f, 8,
                                    isRoot && filled ? 2.0f : 1.0f, border);

        drawText(to_string(i), box.x + 3.0f, box.y + 1.0f, 10.0f,
                 Fade(TEXT, filled ? 0.8f : 0.5f));

        if (filled) {
            string value = to_string(heap[i]);
            float fontSize = fitFont(value, 15.0f, box.width - 8.0f);
            drawTextCentered(value, box.x + box.width / 2.0f,
                             box.y + 16.0f, fontSize, TEXT, true);
        }
    }

    if (size > MAX_ARRAY_BOXES) {
        drawText("+ " + to_string(size - MAX_ARRAY_BOXES) + " more",
                 700.0f, 640.0f, 13.0f, MUTED);
    }
}

static void drawInputBox(Rectangle box, const string& text,
                         const string& placeholder, bool focused) {
    DrawRectangleRounded(box, 0.16f, 10, PANEL_ALT);
    DrawRectangleRoundedLinesEx(box, 0.16f, 10, 2.0f,
                                focused ? ACCENT : BORDER);

    string shown = text.empty() ? placeholder : text;
    Color color = text.empty() ? MUTED : TEXT;

    BeginScissorMode((int)box.x + 4, (int)box.y + 4,
                     (int)box.width - 8, (int)box.height - 8);
    drawText(shown, box.x + 14.0f, box.y + 12.0f, 20.0f, color, true);

    if (focused && fmod(GetTime(), 1.0) < 0.5) {
        float textWidth = measureText(shown, 20.0f, true);
        DrawRectangle((int)(box.x + 14.0f + textWidth + 4.0f),
                      (int)(box.y + 14.0f), 2, 22, ACCENT);
    }
    EndScissorMode();
}

static void drawControlsPanel() {
    Rectangle panel = controlsPanel();
    DrawRectangleRounded(panel, 0.03f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.03f, 10, 1.0f, BORDER);

    drawButton(minButton(), "MIN HEAP", app.showMin, true, 17.0f);
    drawButton(maxButton(), "MAX HEAP", !app.showMin, true, 17.0f);

    drawText("BUILD FROM LIST", 896.0f, 178.0f, 15.0f, MUTED, true);
    drawInputBox(buildInputBox(), app.buildInput, "5 3 8 1 9",
                 app.focus == FocusField::Build);
    drawButton(buildButton(), "Build Heaps", false, true, 18.0f);

    drawText("VALUE", 896.0f, 316.0f, 15.0f, MUTED, true);
    drawInputBox(valueInputBox(), app.valueInput, "42",
                 app.focus == FocusField::Value);
    drawButton(insertButton(), "Insert", true, true, 18.0f);
    drawButton(deleteButton(), "Delete", false, true, 18.0f);

    Rectangle stats = statsPanel();
    DrawRectangleRounded(stats, 0.05f, 10, PANEL_ALT);
    DrawRectangleRoundedLinesEx(stats, 0.05f, 10, 1.0f, BORDER);

    Color liveColor = app.varFlash > 0.0f ? ROOT_COLOR : MUTED;
    drawText("VARIABLE WATCH", stats.x + 16.0f, stats.y + 12.0f, 15.0f,
             MUTED, true);
    DrawCircle(stats.x + stats.width - 54.0f, stats.y + 20.0f, 4.0f, liveColor);
    drawText("LIVE", stats.x + stats.width - 44.0f, stats.y + 13.0f, 11.0f,
             liveColor, true);

    const vector<int>& heap = currentHeapConst();
    int size = (int)heap.size();
    string root = size > 0 ? to_string(heap[0]) : "-";
    string type = app.showMin ? "Min Heap" : "Max Heap";
    string state = size == 0 ? "Empty" : "Ready";
    Color stateColor = size == 0 ? MUTED : SUCCESS;
    Color valueColor = app.varFlash > 0.0f ? ROOT_COLOR : TEXT;

    int height = 0;
    for (int value = size; value > 0; value /= 2) {
        height++;
    }

    auto row = [&](const string& label, const string& value, float y,
                   Color color) {
        drawText(label, stats.x + 16.0f, y, 15.0f, MUTED);
        drawText(value, stats.x + 150.0f, y, 15.0f, color, true);
    };

    row("n", to_string(size), stats.y + 42.0f, valueColor);
    row("root = heap[0]", root, stats.y + 66.0f, valueColor);
    row("last index", size > 0 ? to_string(size - 1) : "-1",
        stats.y + 90.0f, valueColor);
    row("last value", size > 0 ? to_string(heap.back()) : "-",
        stats.y + 114.0f, valueColor);
    row("height", to_string(height), stats.y + 138.0f, valueColor);
    row("type", type, stats.y + 162.0f,
        app.showMin ? MIN_COLOR : MAX_COLOR);
    row("state", state, stats.y + 186.0f, stateColor);

    drawText("Insert: sift-up. Delete: sift-down.", 896.0f, 692.0f, 14.0f, MUTED);
    drawText("Both heaps update together. X: delete.", 896.0f, 712.0f, 14.0f, MUTED);
}

static void drawTopBar() {
    DrawRectangle(0, 0, SCREEN_W, (int)TOP_BAR_H, PANEL);
    DrawLine(0, (int)TOP_BAR_H, SCREEN_W, (int)TOP_BAR_H, BORDER);

    drawText("Heap Visualizer", 24.0f, 14.0f, 30.0f, TEXT, true);
    drawText("Min / Max heap  |  array-backed complete tree",
             24.0f, 50.0f, 18.0f, MUTED);

    Rectangle badge = { SCREEN_W - 264.0f, 24.0f, 228.0f, 40.0f };
    DrawRectangleRounded(badge, 0.3f, 8, PANEL_ALT);
    DrawRectangleRoundedLinesEx(badge, 0.3f, 8, 1.0f, BORDER);
    drawTextCentered("VECTOR-BACKED HEAP", badge.x + badge.width / 2.0f,
                     badge.y + 10.0f, 14.0f, MUTED, true);
}

static void drawBottomBar() {
    int bottomY = SCREEN_H - (int)BOTTOM_BAR_H;
    DrawRectangle(0, bottomY, SCREEN_W, (int)BOTTOM_BAR_H, PANEL);
    DrawLine(0, bottomY, SCREEN_W, bottomY, BORDER);

    DrawCircle(34, bottomY + 23, 5.0f, app.statusColor);
    drawText(app.status, 48.0f, (float)bottomY + 13.0f, 18.0f, TEXT);

    drawText("Click a field to focus it  |  Esc to quit",
             24.0f, (float)bottomY + 37.0f, 16.0f, MUTED);

    const string complexity = "insert O(log n)  |  delete O(n)";
    float complexityWidth = measureText(complexity, 15.0f, true);
    drawText(complexity, SCREEN_W - complexityWidth - 24.0f,
             (float)bottomY + 21.0f, 15.0f, ACCENT, true);
}

static void draw() {
    ClearBackground(BG);
    drawDotGrid(TOP_BAR_H, SCREEN_H - BOTTOM_BAR_H);

    drawTopBar();
    drawTreePanel();
    drawArrayPanel();
    drawControlsPanel();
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
    InitWindow(SCREEN_W, SCREEN_H, "Heap Visualizer");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    loadFonts();

    if (app.smokeTest || app.demo) {
        vector<int> primary;
        create_primary_list(5, primary);
        create_primary_list(3, primary);
        create_primary_list(8, primary);
        create_primary_list(1, primary);
        create_primary_list(9, primary);
        app.minHeap = create_minheap(primary);
        app.maxHeap = create_maxheap(primary);
        app.focus = FocusField::Value;
        setStatus(app.smokeTest
                      ? "Smoke test mode: heap drawn with 5 values."
                      : "Demo heap: 5, 3, 8, 1, 9.",
                  INFO);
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
    return 0;
}
