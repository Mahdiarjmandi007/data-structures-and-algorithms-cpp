// Quick Sort Visualizer - a raylib GUI built on top of quick_sort.h.
//
// quick_sort.cpp is untouched. The existing create_primary_list, partitions,
// and quick_sort functions are copied into quick_sort.h and called here.
//
// The UI plays the algorithm step by step:
//   - choose the pivot (last element of the current range)
//   - call the existing partitions() function for that range
//   - show where the pivot lands and animate the partition result
//   - continue with the left and right ranges

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "quick_sort.h"

using namespace std;

// ---------------------------------------------------------------------------
// Layout and colors
// ---------------------------------------------------------------------------

static const int SCREEN_W = 1280;
static const int SCREEN_H = 800;
static const float TOP_BAR_H = 88.0f;
static const float BOTTOM_BAR_H = 64.0f;
static const int MAX_VALUES = 20;

static const Color BG           = { 15, 19, 28, 255 };
static const Color PANEL        = { 24, 30, 43, 255 };
static const Color PANEL_ALT    = { 33, 41, 58, 255 };
static const Color BORDER       = { 55, 68, 92, 255 };
static const Color TEXT         = { 231, 237, 245, 255 };
static const Color MUTED        = { 160, 173, 194, 255 };
static const Color ACCENT       = { 59, 130, 246, 255 };
static const Color ACCENT_DARK  = { 37, 99, 235, 255 };
static const Color BAR_COLOR    = { 37, 99, 235, 255 };
static const Color SORTED_COLOR = { 74, 222, 128, 255 };
static const Color PIVOT_COLOR  = { 250, 204, 21, 255 };
static const Color RANGE_COLOR  = { 96, 165, 250, 255 };
static const Color SUCCESS      = { 74, 222, 128, 255 };
static const Color ERROR        = { 248, 113, 113, 255 };
static const Color INFO         = { 96, 165, 250, 255 };

// ---------------------------------------------------------------------------
// Step player and application state
// ---------------------------------------------------------------------------

enum class StepType {
    Pivot,
    Partition
};

struct BarMove {
    int value = 0;
    int fromIndex = -1;
    int toIndex = -1;
};

struct SortStep {
    StepType type = StepType::Pivot;
    int low = 0;
    int high = 0;
    int pivotIndex = -1;
    int pivotValue = 0;
    vector<int> before;
    vector<int> after;
    vector<BarMove> moves;
};

struct StepPlayer {
    vector<SortStep> steps;
    int index = -1;
    bool playing = false;
    float timer = 0.0f;
};

struct AppState {
    string input = "5, 3, 8, 1, 2";
    string status = "Press Sort or Enter to start the step-by-step playback.";
    Color statusColor = INFO;

    vector<int> original;
    vector<int> sorted;
    bool hasSorted = false;

    StepPlayer player;
    float varFlash = 0.0f;
    int lastStepIndex = -2;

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

static float easeInOut(float t) {
    return t < 0.5f ? 2.0f * t * t : 1.0f - powf(-2.0f * t + 2.0f, 2.0f) / 2.0f;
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

static Rectangle chartPanel() {
    return Rectangle{ 32.0f, 108.0f, 820.0f, 540.0f };
}

static Rectangle infoPanel() {
    return Rectangle{ 32.0f, 660.0f, 820.0f, 68.0f };
}

static Rectangle controlsPanel() {
    return Rectangle{ 872.0f, 108.0f, 376.0f, 620.0f };
}

static Rectangle inputBox() {
    return Rectangle{ 896.0f, 170.0f, 328.0f, 52.0f };
}

static Rectangle sortButton() {
    return Rectangle{ 896.0f, 238.0f, 200.0f, 44.0f };
}

static Rectangle pauseButton() {
    return Rectangle{ 1108.0f, 238.0f, 116.0f, 44.0f };
}

static Rectangle statsPanel() {
    return Rectangle{ 896.0f, 304.0f, 328.0f, 224.0f };
}

struct ChartLayout {
    float startX = 0.0f;
    float barW = 0.0f;
    float gap = 0.0f;
};

static ChartLayout chartLayout(int count) {
    ChartLayout layout;
    if (count <= 0) {
        return layout;
    }

    float available = 760.0f;
    layout.gap = count > 15 ? 6.0f : 8.0f;
    float maxBarW = count > 15 ? 30.0f : 54.0f;
    float total = min(available, count * maxBarW + (count - 1) * layout.gap);
    layout.barW = (total - (count - 1) * layout.gap) / (float)count;
    layout.startX = 64.0f + (available - total) / 2.0f;
    return layout;
}

static float barX(int index, const ChartLayout& layout) {
    return layout.startX + index * (layout.barW + layout.gap);
}

// ---------------------------------------------------------------------------
// Step building and playback
// ---------------------------------------------------------------------------

static vector<BarMove> buildMoves(const vector<int>& oldList,
                                  const vector<int>& newList) {
    vector<char> oldUsed(oldList.size(), 0);
    vector<int> match(newList.size(), -1);

    size_t common = min(oldList.size(), newList.size());

    for (size_t j = 0; j < common; j++) {
        if (oldList[j] == newList[j]) {
            match[j] = (int)j;
            oldUsed[j] = 1;
        }
    }

    for (size_t j = 0; j < newList.size(); j++) {
        if (match[j] != -1) {
            continue;
        }

        for (size_t i = 0; i < oldList.size(); i++) {
            if (!oldUsed[i] && oldList[i] == newList[j]) {
                match[j] = (int)i;
                oldUsed[i] = 1;
                break;
            }
        }
    }

    vector<BarMove> moves;

    for (size_t j = 0; j < newList.size(); j++) {
        if (match[j] >= 0) {
            BarMove move;
            move.value = newList[j];
            move.fromIndex = match[j];
            move.toIndex = (int)j;
            moves.push_back(move);
        }
    }

    return moves;
}

static void buildSteps(vector<int>& list, int low, int high,
                       vector<SortStep>& steps) {
    if (low >= high) {
        return;
    }

    SortStep pivotStep;
    pivotStep.type = StepType::Pivot;
    pivotStep.low = low;
    pivotStep.high = high;
    pivotStep.pivotIndex = high;
    pivotStep.pivotValue = list[high];
    pivotStep.before = list;
    pivotStep.after = list;
    steps.push_back(pivotStep);

    vector<int> before = list;
    int pivotIndex = partitions(list, low, high);

    SortStep partitionStep;
    partitionStep.type = StepType::Partition;
    partitionStep.low = low;
    partitionStep.high = high;
    partitionStep.pivotIndex = pivotIndex;
    partitionStep.pivotValue = before[high];
    partitionStep.before = before;
    partitionStep.after = list;
    partitionStep.moves = buildMoves(before, list);
    steps.push_back(partitionStep);

    buildSteps(list, low, pivotIndex - 1, steps);
    buildSteps(list, pivotIndex + 1, high, steps);
}

static float stepDuration(const SortStep& step) {
    return step.type == StepType::Pivot ? 1.0f : 1.7f;
}

static float partitionAnimationTime(const SortStep& step) {
    return step.type == StepType::Partition ? 1.05f : 0.0f;
}

static void setStepStatus(int index) {
    int total = (int)app.player.steps.size();

    if (index < 0 || index >= total) {
        if (!app.player.steps.empty()) {
            app.hasSorted = true;
            setStatus("Sorted " + to_string(app.sorted.size()) +
                      " values with quick_sort.", SUCCESS);
        }
        return;
    }

    const SortStep& step = app.player.steps[index];
    string prefix = "Step " + to_string(index + 1) + "/" + to_string(total) + ": ";

    if (step.type == StepType::Pivot) {
        app.status = prefix + "choose pivot " + to_string(step.pivotValue) +
                     " at index " + to_string(step.pivotIndex) +
                     " (last element of [" + to_string(step.low) + ".." +
                     to_string(step.high) + "]).";
        app.statusColor = PIVOT_COLOR;
    } else {
        app.status = prefix + "partition [" + to_string(step.low) + ".." +
                     to_string(step.high) + "] around pivot " +
                     to_string(step.pivotValue) + "; pivot lands at index " +
                     to_string(step.pivotIndex) + ".";
        app.statusColor = INFO;
    }
}

static bool canControlPlayer() {
    return !app.player.steps.empty() &&
           app.player.index >= 0 &&
           app.player.index < (int)app.player.steps.size();
}

static void advanceStep() {
    if (app.player.steps.empty()) {
        return;
    }

    if (app.player.index < (int)app.player.steps.size() - 1) {
        app.player.index++;
        app.player.timer = 0.0f;
        setStepStatus(app.player.index);
    } else {
        app.player.index = (int)app.player.steps.size();
        app.player.playing = false;
        app.player.timer = 0.0f;
        setStepStatus(app.player.index);
    }
}

static bool parseList(vector<int>& values) {
    string text = app.input;
    for (char& c : text) {
        if (c == ',') {
            c = ' ';
        }
    }

    istringstream stream(text);
    int value = 0;
    values.clear();

    while (stream >> value) {
        create_primary_list(value, values);
    }

    if (values.empty()) {
        setStatus("Enter at least one non-zero integer.", ERROR);
        return false;
    }

    if ((int)values.size() > MAX_VALUES) {
        setStatus("The UI shows up to 20 values; use the CLI for larger lists.", ERROR);
        return false;
    }

    return true;
}

static void doSort() {
    vector<int> values;
    if (!parseList(values)) {
        return;
    }

    app.original = values;
    app.sorted = values;
    if ((int)app.sorted.size() > 1) {
        quick_sort(app.sorted, 0, (int)app.sorted.size() - 1);
    }

    app.player.steps.clear();
    vector<int> working = values;
    buildSteps(working, 0, (int)working.size() - 1, app.player.steps);

    app.hasSorted = app.player.steps.empty();
    app.player.index = app.player.steps.empty() ? -1 : 0;
    app.player.playing = !app.player.steps.empty();
    app.player.timer = 0.0f;

    if (app.player.steps.empty()) {
        setStatus("The list is already sorted (or has fewer than two values).", SUCCESS);
    } else {
        setStepStatus(0);
    }
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

static void update() {
    float dt = GetFrameTime();

    if (app.player.playing && canControlPlayer()) {
        app.player.timer += dt;
        const SortStep& step = app.player.steps[app.player.index];
        if (app.player.timer >= stepDuration(step)) {
            advanceStep();
        }
    }

    if (app.player.index != app.lastStepIndex) {
        app.lastStepIndex = app.player.index;
        app.varFlash = 1.0f;
    }
    if (app.varFlash > 0.0f) {
        app.varFlash = clampf(app.varFlash - dt * 2.0f, 0.0f, 1.0f);
    }

    int character = 0;
    while ((character = GetCharPressed()) > 0) {
        bool digit = character >= '0' && character <= '9';
        bool minus = character == '-' && app.input.empty();
        bool separator = character == ' ' || character == ',';

        if ((digit || minus || separator) && app.input.size() < 64) {
            app.input.push_back((char)character);
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE) && !app.input.empty()) {
        app.input.pop_back();
    }

    if (IsKeyPressed(KEY_ENTER)) {
        doSort();
    }

    if (IsKeyPressed(KEY_SPACE) && canControlPlayer()) {
        app.player.playing = !app.player.playing;
        app.status = app.player.playing ? "Playing steps..." : "Paused. Press Space to resume or Right arrow for the next step.";
        app.statusColor = app.player.playing ? INFO : MUTED;
    }

    if (IsKeyPressed(KEY_RIGHT) && canControlPlayer()) {
        app.player.playing = false;
        if (app.player.index < (int)app.player.steps.size() - 1) {
            app.player.index++;
            app.player.timer = 0.0f;
            setStepStatus(app.player.index);
        } else {
            app.player.index = (int)app.player.steps.size();
            app.player.playing = false;
            app.player.timer = 0.0f;
            setStepStatus(app.player.index);
        }
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        app.quit = true;
    }

    if (buttonClicked(sortButton())) {
        doSort();
    } else if (buttonClicked(pauseButton()) && canControlPlayer()) {
        app.player.playing = !app.player.playing;
        app.status = app.player.playing ? "Playing steps..." : "Paused. Press Space to resume or Right arrow for the next step.";
        app.statusColor = app.player.playing ? INFO : MUTED;
    }

    bool overButton = buttonHovered(sortButton()) ||
                      (canControlPlayer() && buttonHovered(pauseButton()));

    if (overButton) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else if (pointInRectangle(GetMousePosition(), inputBox())) {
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

static void drawBar(float x, float width, int value, float minValue,
                    float maxValue, Color color, float alpha, bool pivot) {
    float chartTop = 180.0f;
    float chartBottom = 600.0f;
    float chartHeight = chartBottom - chartTop;

    float range = maxValue - minValue;
    if (range < 0.001f) {
        range = 1.0f;
    }

    float zeroY = chartBottom - (0.0f - minValue) / range * chartHeight;
    float valueY = chartBottom - ((float)value - minValue) / range * chartHeight;

    float top = min(zeroY, valueY);
    float bottom = max(zeroY, valueY);
    if (bottom - top < 2.0f) {
        bottom = top + 2.0f;
    }

    Rectangle bar = { x, top, width, bottom - top };
    DrawRectangleRounded(bar, 0.14f, 8, Fade(color, alpha));

    if (pivot) {
        DrawRectangleRoundedLinesEx(
            Rectangle{ bar.x - 3.0f, bar.y - 3.0f,
                       bar.width + 6.0f, bar.height + 6.0f },
            0.14f, 8, 3.0f, Fade(PIVOT_COLOR, alpha));
    }

    string text = to_string(value);
    float fontSize = fitFont(text, 13.0f, width + 6.0f);
    float labelY = value >= 0 ? top - fontSize - 4.0f : bottom + 4.0f;
    drawTextCentered(text, x + width / 2.0f, labelY, fontSize,
                     Fade(TEXT, alpha), true);
}

static const SortStep* currentStep() {
    if (app.player.index < 0 ||
        app.player.index >= (int)app.player.steps.size()) {
        return nullptr;
    }
    return &app.player.steps[app.player.index];
}

static void drawChart() {
    Rectangle panel = chartPanel();
    DrawRectangleRounded(panel, 0.03f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.03f, 10, 1.0f, BORDER);

    drawText("QUICK SORT", 56.0f, 120.0f, 22.0f, TEXT, true);
    drawText("Lomuto partition  |  pivot = last element  |  step-by-step",
             56.0f, 148.0f, 15.0f, MUTED);

    const SortStep* step = currentStep();

    if (app.player.steps.empty() && !app.hasSorted) {
        int count = (int)app.original.size();
        if (count == 0) {
            drawTextCentered("Enter a list and press Sort.", panel.x + panel.width / 2.0f,
                             panel.y + panel.height / 2.0f - 10.0f,
                             18.0f, MUTED);
            return;
        }
    }

    vector<int> display;
    if (app.hasSorted) {
        display = app.sorted;
    } else if (step) {
        display = step->before;
    } else {
        display = app.original;
    }

    int count = (int)display.size();
    if (count == 0) {
        return;
    }

    int minValue = *min_element(display.begin(), display.end());
    int maxValue = *max_element(display.begin(), display.end());
    minValue = min(minValue, 0);
    maxValue = max(maxValue, 0);

    float chartTop = 180.0f;
    float chartBottom = 600.0f;
    float chartHeight = chartBottom - chartTop;
    float range = (float)maxValue - (float)minValue;
    if (range < 0.001f) {
        range = 1.0f;
    }
    float zeroY = chartBottom - (0.0f - (float)minValue) / range * chartHeight;

    DrawLine((int)panel.x + 16, (int)zeroY,
             (int)(panel.x + panel.width - 16), (int)zeroY,
             Color{ 71, 85, 105, 180 });

    ChartLayout layout = chartLayout(count);

    if (step) {
        float x1 = barX(step->low, layout);
        float x2 = barX(step->high, layout) + layout.barW;
        DrawLineEx(Vector2{ x1 - 4.0f, 172.0f }, Vector2{ x2 + 4.0f, 172.0f },
                   2.0f, RANGE_COLOR);
        DrawLineEx(Vector2{ x1 - 4.0f, 606.0f }, Vector2{ x2 + 4.0f, 606.0f },
                   2.0f, RANGE_COLOR);
    }

    bool partitionAnimating = step && step->type == StepType::Partition &&
                              app.player.timer < partitionAnimationTime(*step);

    if (partitionAnimating) {
        float t = easeInOut(clampf(app.player.timer / partitionAnimationTime(*step),
                                   0.0f, 1.0f));
        for (const BarMove& move : step->moves) {
            float fromX = barX(move.fromIndex, layout);
            float toX = barX(move.toIndex, layout);
            float x = lerpf(fromX, toX, t);
            bool pivot = false;
            drawBar(x, layout.barW, move.value, (float)minValue,
                    (float)maxValue, BAR_COLOR, 0.92f, pivot);
        }
    } else {
        const vector<int>& shown = (step && step->type == StepType::Partition)
                                       ? step->after
                                       : display;
        for (int i = 0; i < count; i++) {
            bool pivot = false;

            if (step) {
                if (step->type == StepType::Pivot && i == step->pivotIndex) {
                    pivot = true;
                } else if (step->type == StepType::Partition &&
                           i == step->pivotIndex &&
                           app.player.timer >= partitionAnimationTime(*step)) {
                    pivot = true;
                }
            }

            float alpha = 1.0f;
            if (step && (i < step->low || i > step->high)) {
                alpha = 0.45f;
            }

            drawBar(barX(i, layout), layout.barW, shown[i],
                    (float)minValue, (float)maxValue,
                    app.hasSorted ? SORTED_COLOR : BAR_COLOR, alpha, pivot);
        }
    }

    for (int i = 0; i < count; i++) {
        float x = barX(i, layout);
        drawTextCentered(to_string(i), x + layout.barW / 2.0f, 608.0f,
                         12.0f, MUTED);
    }

    if (step) {
        string label = step->type == StepType::Pivot ? "CHOOSE PIVOT" : "PARTITION";
        Color color = step->type == StepType::Pivot ? PIVOT_COLOR : RANGE_COLOR;
        float width = measureText(label, 13.0f, true);
        Rectangle badge = { panel.x + panel.width - width - 40.0f, 120.0f,
                            width + 24.0f, 28.0f };
        DrawRectangleRounded(badge, 0.4f, 8, PANEL_ALT);
        DrawRectangleRoundedLinesEx(badge, 0.4f, 8, 1.0f, color);
        drawTextCentered(label, badge.x + badge.width / 2.0f,
                         badge.y + 6.0f, 13.0f, color, true);

        string progress = "step " + to_string(app.player.index + 1) + "/" +
                          to_string(app.player.steps.size());
        drawText(progress, panel.x + panel.width - measureText(progress, 13.0f) - 24.0f,
                 152.0f, 13.0f, MUTED);
    }

    if (app.hasSorted) {
        const string label = "sorted";
        float width = measureText(label, 13.0f, true);
        Rectangle badge = { panel.x + panel.width - width - 40.0f, 120.0f,
                            width + 24.0f, 28.0f };
        DrawRectangleRounded(badge, 0.4f, 8, Color{ 22, 101, 52, 255 });
        DrawRectangleRoundedLinesEx(badge, 0.4f, 8, 1.0f, SORTED_COLOR);
        drawTextCentered(label, badge.x + badge.width / 2.0f,
                         badge.y + 6.0f, 13.0f, SORTED_COLOR, true);
    }
}

static string joinValues(const vector<int>& values) {
    string result;
    for (size_t i = 0; i < values.size(); i++) {
        if (i > 0) {
            result += " ";
        }
        result += to_string(values[i]);
    }
    return result;
}

static void drawInfoPanel() {
    Rectangle panel = infoPanel();
    DrawRectangleRounded(panel, 0.08f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.08f, 10, 1.0f, BORDER);

    drawText("Original", 56.0f, 672.0f, 14.0f, MUTED, true);
    drawText("Sorted", 56.0f, 696.0f, 14.0f, MUTED, true);

    BeginScissorMode((int)panel.x + 120, (int)panel.y + 8,
                     (int)panel.width - 140, (int)panel.height - 16);
    drawText(joinValues(app.original), 160.0f, 672.0f, 14.0f, TEXT);
    drawText(app.hasSorted ? joinValues(app.sorted) : "-",
             160.0f, 696.0f, 14.0f,
             app.hasSorted ? SORTED_COLOR : MUTED);
    EndScissorMode();
}

static void drawControlsPanel() {
    Rectangle panel = controlsPanel();
    DrawRectangleRounded(panel, 0.03f, 10, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.03f, 10, 1.0f, BORDER);

    drawText("OPERATIONS", 896.0f, 120.0f, 18.0f, MUTED, true);
    drawText("VALUES", 896.0f, 148.0f, 15.0f, MUTED, true);

    Rectangle input = inputBox();
    DrawRectangleRounded(input, 0.16f, 10, PANEL_ALT);
    DrawRectangleRoundedLinesEx(input, 0.16f, 10, 2.0f, ACCENT);

    string shown = app.input.empty() ? "5, 3, 8, 1, 2" : app.input;
    Color shownColor = app.input.empty() ? MUTED : TEXT;

    BeginScissorMode((int)input.x + 4, (int)input.y + 4,
                     (int)input.width - 8, (int)input.height - 8);
    drawText(shown, input.x + 14.0f, input.y + 13.0f, 21.0f, shownColor, true);

    if (fmod(GetTime(), 1.0) < 0.5) {
        float textWidth = measureText(shown, 21.0f, true);
        DrawRectangle((int)(input.x + 14.0f + textWidth + 4.0f),
                      (int)(input.y + 15.0f), 2, 22, ACCENT);
    }
    EndScissorMode();

    drawButton(sortButton(), "Sort", true, true, 19.0f);
    drawButton(pauseButton(), app.player.playing ? "Pause" : "Resume",
               false, canControlPlayer(), 17.0f);

    Rectangle stats = statsPanel();
    DrawRectangleRounded(stats, 0.05f, 10, PANEL_ALT);
    DrawRectangleRoundedLinesEx(stats, 0.05f, 10, 1.0f, BORDER);

    const SortStep* step = currentStep();
    string phase = "Ready";
    string stepText = "-";
    string lowText = "-";
    string highText = "-";
    string pivotValue = "-";
    string pivotIndexText = "-";
    string pivotFinalText = "-";
    Color phaseColor = MUTED;

    int total = (int)app.player.steps.size();

    if (app.hasSorted) {
        phase = "Sorted";
        phaseColor = SORTED_COLOR;
        stepText = to_string(total) + " / " + to_string(total);
    } else if (step) {
        phase = step->type == StepType::Pivot ? "Choose Pivot" : "Partition";
        phaseColor = step->type == StepType::Pivot ? PIVOT_COLOR : RANGE_COLOR;
        stepText = to_string(app.player.index + 1) + " / " + to_string(total);
        lowText = to_string(step->low);
        highText = to_string(step->high);
        pivotValue = to_string(step->pivotValue);
        pivotIndexText = to_string(step->pivotIndex);
        if (step->type == StepType::Partition) {
            pivotFinalText = to_string(step->pivotIndex);
        }
    }

    Color liveColor = app.varFlash > 0.0f ? PIVOT_COLOR : MUTED;
    Color valueColor = app.varFlash > 0.0f ? PIVOT_COLOR : TEXT;

    drawText("VARIABLE WATCH", stats.x + 16.0f, stats.y + 12.0f, 15.0f,
             MUTED, true);
    DrawCircle(stats.x + stats.width - 54.0f, stats.y + 20.0f, 4.0f, liveColor);
    drawText("LIVE", stats.x + stats.width - 44.0f, stats.y + 13.0f, 11.0f,
             liveColor, true);

    auto row = [&](const string& label, const string& value, float y,
                   Color color) {
        drawText(label, stats.x + 16.0f, y, 14.0f, MUTED);
        drawText(value, stats.x + 160.0f, y, 14.0f, color, true);
    };

    row("step", stepText, stats.y + 38.0f, valueColor);
    row("phase", phase, stats.y + 62.0f, phaseColor);
    row("low", lowText, stats.y + 86.0f, valueColor);
    row("high", highText, stats.y + 110.0f, valueColor);
    row("pivot value", pivotValue, stats.y + 134.0f, valueColor);
    row("pivot index", pivotIndexText, stats.y + 158.0f, valueColor);
    row("pivot final", pivotFinalText, stats.y + 182.0f, valueColor);
    row("n", to_string(app.original.size()), stats.y + 206.0f, valueColor);

    drawText("STEP PLAYER", 896.0f, 540.0f, 16.0f, TEXT, true);
    drawText("Enter: sort again", 896.0f, 564.0f, 14.0f, MUTED);
    drawText("Space: pause / resume", 896.0f, 586.0f, 14.0f, MUTED);
    drawText("Right arrow: next step", 896.0f, 608.0f, 14.0f, MUTED);
    drawText("Lomuto partition; pivot = last element.", 896.0f, 642.0f, 13.0f, MUTED);
    drawText("i/j are internal to partitions(); not exposed.", 896.0f, 660.0f, 13.0f, MUTED);
}

static void drawTopBar() {
    DrawRectangle(0, 0, SCREEN_W, (int)TOP_BAR_H, PANEL);
    DrawLine(0, (int)TOP_BAR_H, SCREEN_W, (int)TOP_BAR_H, BORDER);

    drawText("Quick Sort Visualizer", 24.0f, 14.0f, 30.0f, TEXT, true);
    drawText("Divide and conquer  |  Lomuto partition  |  last pivot",
             24.0f, 50.0f, 18.0f, MUTED);

    Rectangle badge = { SCREEN_W - 264.0f, 24.0f, 228.0f, 40.0f };
    DrawRectangleRounded(badge, 0.3f, 8, PANEL_ALT);
    DrawRectangleRoundedLinesEx(badge, 0.3f, 8, 1.0f, BORDER);
    drawTextCentered("IN-PLACE  |  NOT STABLE", badge.x + badge.width / 2.0f,
                     badge.y + 10.0f, 14.0f, MUTED, true);
}

static void drawBottomBar() {
    int bottomY = SCREEN_H - (int)BOTTOM_BAR_H;
    DrawRectangle(0, bottomY, SCREEN_W, (int)BOTTOM_BAR_H, PANEL);
    DrawLine(0, bottomY, SCREEN_W, bottomY, BORDER);

    DrawCircle(34, bottomY + 23, 5.0f, app.statusColor);
    drawText(app.status, 48.0f, (float)bottomY + 13.0f, 18.0f, TEXT);

    drawText("Enter: sort  |  Space: pause  |  Right: next step  |  Esc: quit",
             24.0f, (float)bottomY + 37.0f, 15.0f, MUTED);

    const string complexity = "average O(n log n)  |  worst O(n^2)";
    float complexityWidth = measureText(complexity, 15.0f, true);
    drawText(complexity, SCREEN_W - complexityWidth - 24.0f,
             (float)bottomY + 21.0f, 15.0f, ACCENT, true);
}

static void draw() {
    ClearBackground(BG);
    drawDotGrid(TOP_BAR_H, SCREEN_H - BOTTOM_BAR_H);

    drawTopBar();
    drawChart();
    drawInfoPanel();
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
    InitWindow(SCREEN_W, SCREEN_H, "Quick Sort Visualizer");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    loadFonts();

    if (app.smokeTest || app.demo) {
        vector<int> values;
        create_primary_list(5, values);
        create_primary_list(3, values);
        create_primary_list(8, values);
        create_primary_list(1, values);
        create_primary_list(2, values);
        app.original = values;
        setStatus(app.smokeTest
                      ? "Smoke test mode: unsorted bars drawn."
                      : "Demo list: 5, 3, 8, 1, 2.",
                  INFO);
    } else {
        vector<int> values;
        create_primary_list(5, values);
        create_primary_list(3, values);
        create_primary_list(8, values);
        create_primary_list(1, values);
        create_primary_list(2, values);
        app.original = values;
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
