// Graph Builder - a raylib GUI for the kruskal graph functions.
//
// All graph data and graph operations live in graph.h. This file only adds
// rendering and input handling. It does not define any new graph operation:
//   - startGraph()  -> create_graph()
//   - connectEdge() -> edge_exists() + add_edge()
//   - stats/colors  -> unuse_vertex()
//   - MST result    -> is_connected() + kruskal()
//
// Build with build_gui.bat (or the VS Code task "Build Graph GUI").

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

#include "graph.h"

using namespace std;

// ---------------------------------------------------------------------------
// Layout and colors
// ---------------------------------------------------------------------------

static const int SCREEN_W = 1180;
static const int SCREEN_H = 760;
static const float TOP_BAR_H = 88.0f;
static const float BOTTOM_BAR_H = 64.0f;
static const float MARGIN = 24.0f;
static const float KRUSKAL_STEP_DELAY = 0.55f;

static const Color BG           = { 15, 19, 28, 255 };
static const Color PANEL        = { 24, 30, 43, 255 };
static const Color PANEL_ALT    = { 33, 41, 58, 255 };
static const Color BORDER       = { 55, 68, 92, 255 };
static const Color TEXT         = { 231, 237, 245, 255 };
static const Color MUTED        = { 139, 153, 175, 255 };
static const Color ACCENT       = { 59, 130, 246, 255 };
static const Color ACCENT_DARK  = { 37, 99, 235, 255 };
static const Color NODE_COLOR   = { 56, 128, 235, 255 };
static const Color NODE_HOVER   = { 96, 165, 250, 255 };
static const Color NODE_DRAG    = { 251, 146, 60, 255 };
static const Color NODE_UNUSED  = { 71, 85, 105, 255 };
static const Color SELECTED     = { 250, 204, 21, 255 };
static const Color EDGE_COLOR   = { 130, 145, 168, 255 };
static const Color SUCCESS      = { 74, 222, 128, 255 };
static const Color ERROR        = { 248, 113, 113, 255 };
static const Color INFO         = { 96, 165, 250, 255 };

// ---------------------------------------------------------------------------
// Application state
// ---------------------------------------------------------------------------

enum class Screen {
    Setup,
    Builder
};

enum class ButtonStyle {
    Default,
    Primary,
    Success
};

struct AppState {
    Screen screen = Screen::Setup;

    // The graph comes from graph.h and is never modified outside its functions.
    Graph graph = create_graph(0);
    int vertexCount = 0;
    vector<Vector2> positions;
    vector<int> unusedVertices;
    float nodeRadius = 24.0f;

    // Setup screen
    string countInput = "6";

    // Edge creation
    int selectedSource = -1;
    int pendingDest = -1;
    bool weightDialog = false;
    string weightInput = "1";
    bool weightFresh = true;

    // Dragging
    int dragCandidate = -1;
    int draggingVertex = -1;
    bool dragMoved = false;
    Vector2 dragStart = { 0.0f, 0.0f };
    int hoveredVertex = -1;

    // UI
    string status = "Choose the number of vertices and press Enter.";
    Color statusColor = INFO;
    bool quit = false;

    // Kruskal result and animation
    bool hasKruskalResult = false;
    vector<KruskalStep> kruskalSteps;
    int currentStep = -1;
    int acceptedEdgeCount = 0;
    int totalMstWeight = 0;
    bool kruskalConnected = false;
    bool kruskalAnimating = false;
    float kruskalStepTimer = 0.0f;

    // Variable watch
    float varFlash = 0.0f;
    int lastWatchStep = -2;
    int lastWatchEdgeCount = -1;
    bool lastWatchHasResult = false;

    // Automated startup check; used by: gui.exe --smoke-test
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

static void drawButton(Rectangle rectangle, const string& label, ButtonStyle style,
                       bool enabled = true, float fontSize = 20.0f) {
    bool hovered = enabled && buttonHovered(rectangle);

    Color fill = PANEL_ALT;
    Color hoverFill = { 45, 57, 80, 255 };
    Color border = BORDER;

    if (style == ButtonStyle::Primary) {
        fill = ACCENT;
        hoverFill = ACCENT_DARK;
        border = { 96, 165, 250, 255 };
    } else if (style == ButtonStyle::Success) {
        fill = { 34, 197, 94, 255 };
        hoverFill = { 22, 163, 74, 255 };
        border = { 74, 222, 128, 255 };
    }

    if (!enabled) {
        fill = PANEL;
    } else if (hovered) {
        fill = hoverFill;
    }

    DrawRectangleRounded(rectangle, 0.28f, 8, fill);
    DrawRectangleRoundedLinesEx(rectangle, 0.28f, 8, 1.0f, border);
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
// Screens / rectangles
// ---------------------------------------------------------------------------

static Rectangle newGraphButton() {
    return Rectangle{ SCREEN_W - 184.0f, 24.0f, 152.0f, 40.0f };
}

static Rectangle runKruskalButton() {
    return Rectangle{ SCREEN_W - 360.0f, 24.0f, 156.0f, 40.0f };
}

static Rectangle setupPanel() {
    return Rectangle{ SCREEN_W / 2.0f - 300.0f, 220.0f, 600.0f, 360.0f };
}

static Rectangle setupInputBox() {
    return Rectangle{ SCREEN_W / 2.0f - 80.0f, 328.0f, 160.0f, 68.0f };
}

static Rectangle setupMinusButton() {
    Rectangle input = setupInputBox();
    return Rectangle{ input.x - 76.0f, input.y + 8.0f, 52.0f, 52.0f };
}

static Rectangle setupPlusButton() {
    Rectangle input = setupInputBox();
    return Rectangle{ input.x + input.width + 24.0f, input.y + 8.0f, 52.0f, 52.0f };
}

static Rectangle setupCreateButton() {
    return Rectangle{ SCREEN_W / 2.0f - 120.0f, 458.0f, 240.0f, 56.0f };
}

static Rectangle dialogPanel() {
    return Rectangle{ SCREEN_W / 2.0f - 230.0f, SCREEN_H / 2.0f - 170.0f, 460.0f, 340.0f };
}

static Rectangle dialogInputBox() {
    Rectangle panel = dialogPanel();
    return Rectangle{ panel.x + 40.0f, panel.y + 130.0f, panel.width - 80.0f, 58.0f };
}

static Rectangle dialogAddButton() {
    Rectangle panel = dialogPanel();
    return Rectangle{ panel.x + 40.0f, panel.y + panel.height - 78.0f, 170.0f, 46.0f };
}

static Rectangle dialogCancelButton() {
    Rectangle panel = dialogPanel();
    return Rectangle{ panel.x + panel.width - 210.0f,
                      panel.y + panel.height - 78.0f, 170.0f, 46.0f };
}

// ---------------------------------------------------------------------------
// Graph setup / layout
// ---------------------------------------------------------------------------

static void rebuildLayout(int count) {
    app.positions.assign(count, Vector2{ 0.0f, 0.0f });

    float centerX = SCREEN_W / 2.0f;
    float centerY = TOP_BAR_H + (SCREEN_H - TOP_BAR_H - BOTTOM_BAR_H) / 2.0f + 4.0f;

    float maxRadiusX = (SCREEN_W - 240.0f) / 2.0f;
    float maxRadiusY = (SCREEN_H - TOP_BAR_H - BOTTOM_BAR_H - 150.0f) / 2.0f;
    float ringRadius = min(maxRadiusX, maxRadiusY);

    if (count <= 1) {
        ringRadius = 0.0f;
    }

    for (int i = 0; i < count; i++) {
        float angle = -PI / 2.0f + (2.0f * PI * i) / (float)count;
        app.positions[i] = Vector2{
            centerX + cosf(angle) * ringRadius,
            centerY + sinf(angle) * ringRadius
        };
    }

    float gap = (count > 1) ? (2.0f * PI * ringRadius / (float)count) : 1000.0f;
    app.nodeRadius = clampf(gap * 0.34f, 14.0f, 24.0f);
}

static void clearKruskalResult() {
    app.hasKruskalResult = false;
    app.kruskalSteps.clear();
    app.currentStep = -1;
    app.acceptedEdgeCount = 0;
    app.totalMstWeight = 0;
    app.kruskalConnected = false;
    app.kruskalAnimating = false;
    app.kruskalStepTimer = 0.0f;
}

static void startGraph(int count) {
    count = (int)clampf((float)count, 1.0f, 30.0f);

    // The graph is created only through the shared function.
    app.graph = create_graph(count);
    app.vertexCount = count;
    app.unusedVertices = unuse_vertex(app.graph);
    clearKruskalResult();

    app.selectedSource = -1;
    app.pendingDest = -1;
    app.weightDialog = false;
    app.dragCandidate = -1;
    app.draggingVertex = -1;
    app.dragMoved = false;
    app.hoveredVertex = -1;

    rebuildLayout(count);
    app.screen = Screen::Builder;

    setStatus("Graph created with " + to_string(count) + " vertices. Click a vertex to start.", INFO);
}

static void openSetup() {
    app.screen = Screen::Setup;
    app.countInput = to_string(app.vertexCount > 0 ? app.vertexCount : 6);
    clearKruskalResult();

    app.selectedSource = -1;
    app.pendingDest = -1;
    app.weightDialog = false;
    app.dragCandidate = -1;
    app.draggingVertex = -1;
    app.dragMoved = false;
    app.hoveredVertex = -1;

    setStatus("Choose the number of vertices and press Enter.", INFO);
}

static void clickNode(int vertex) {
    if (app.selectedSource == -1) {
        app.selectedSource = vertex;
        setStatus("Vertex " + to_string(vertex) + " selected. Click another vertex to connect.", SELECTED);
    } else if (app.selectedSource == vertex) {
        app.selectedSource = -1;
        setStatus("Selection cleared.", INFO);
    } else {
        app.pendingDest = vertex;
        app.weightDialog = true;
        app.weightInput = "1";
        app.weightFresh = true;
        setStatus("Enter a weight for edge " + to_string(app.selectedSource) +
                  " - " + to_string(vertex) + ".", INFO);
    }
}

static void cancelEdgeDialog() {
    app.weightDialog = false;
    app.pendingDest = -1;
    app.selectedSource = -1;
    setStatus("Edge creation cancelled.", INFO);
}

static void confirmEdge() {
    if (app.selectedSource < 0 || app.pendingDest < 0) {
        app.weightDialog = false;
        return;
    }

    int source = app.selectedSource;
    int dest = app.pendingDest;
    int weight = app.weightInput.empty() ? 1 : atoi(app.weightInput.c_str());

    if (source == dest) {
        setStatus("Self-loops are not allowed.", ERROR);
        return;
    }

    if (weight <= 0) {
        setStatus("Weight must be a positive integer.", ERROR);
        return;
    }

    if (edge_exists(app.graph, source, dest)) {
        setStatus("Edge " + to_string(source) + " - " + to_string(dest) +
                  " already exists.", ERROR);
        app.weightDialog = false;
        app.pendingDest = -1;
        app.selectedSource = -1;
        return;
    }

    // The only place where a new edge is added: the shared function.
    add_edge(app.graph, source, dest, weight);
    app.unusedVertices = unuse_vertex(app.graph);
    clearKruskalResult();

    setStatus("Edge " + to_string(source) + " - " + to_string(dest) +
              " added with weight " + to_string(weight) + ".", SUCCESS);

    app.weightDialog = false;
    app.pendingDest = -1;
    app.selectedSource = -1;
}

static void clampNodeToCanvas(Vector2& point) {
    point.x = clampf(point.x, MARGIN + app.nodeRadius, SCREEN_W - MARGIN - app.nodeRadius);
    point.y = clampf(point.y, TOP_BAR_H + MARGIN + app.nodeRadius,
                     SCREEN_H - BOTTOM_BAR_H - MARGIN - app.nodeRadius);
}

static int nodeAt(Vector2 point) {
    for (int i = app.vertexCount - 1; i >= 0; i--) {
        if (CheckCollisionPointCircle(point, app.positions[i], app.nodeRadius + 5.0f)) {
            return i;
        }
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Kruskal result
// ---------------------------------------------------------------------------

static string kruskalSummary() {
    return to_string(app.acceptedEdgeCount) + " MST edges, total weight " +
           to_string(app.totalMstWeight) + " (" +
           to_string(app.kruskalSteps.size()) + " edges checked)";
}

static void setCurrentStepStatus() {
    if (app.currentStep < 0 || app.currentStep >= (int)app.kruskalSteps.size()) {
        return;
    }

    const KruskalStep& step = app.kruskalSteps[app.currentStep];
    string message = "Kruskal: step " + to_string(app.currentStep + 1) + "/" +
                     to_string(app.kruskalSteps.size()) + " - edge " +
                     to_string(step.edge.src) + "-" + to_string(step.edge.dest) +
                     (step.status == 1 ? " accepted." : " rejected (cycle).");

    setStatus(message, step.status == 1 ? SUCCESS : ERROR);
}

static void runKruskal() {
    clearKruskalResult();
    app.selectedSource = -1;
    app.pendingDest = -1;

    // Kruskal needs a connected graph. Do not run on a disconnected graph.
    app.kruskalConnected = is_connected(app.graph);
    if (!app.kruskalConnected) {
        setStatus("Kruskal not started: the graph is not connected. "
                  "Connect all vertices first.", ERROR);
        return;
    }

    // Only the shared graph function computes the decisions.
    app.kruskalSteps = kruskal(app.graph);
    app.hasKruskalResult = true;

    app.acceptedEdgeCount = 0;
    app.totalMstWeight = 0;
    for (const KruskalStep& step : app.kruskalSteps) {
        if (step.status == 1) {
            app.acceptedEdgeCount++;
            app.totalMstWeight += step.edge.weight;
        }
    }

    app.kruskalStepTimer = 0.0f;

    if (app.kruskalSteps.empty()) {
        app.currentStep = -1;
        app.kruskalAnimating = false;
        setStatus("Kruskal: 0 edges, total weight 0.", SUCCESS);
    } else {
        // The first decision is shown immediately.
        app.currentStep = 0;
        app.kruskalAnimating = true;
        setCurrentStepStatus();
    }
}

static void advanceKruskalAnimation() {
    if (!app.hasKruskalResult || !app.kruskalAnimating) {
        return;
    }

    app.kruskalStepTimer += GetFrameTime();
    if (app.kruskalStepTimer < KRUSKAL_STEP_DELAY) {
        return;
    }

    app.kruskalStepTimer -= KRUSKAL_STEP_DELAY;

    if (app.currentStep + 1 < (int)app.kruskalSteps.size()) {
        app.currentStep++;
        setCurrentStepStatus();
    } else {
        app.currentStep = -1;
        app.kruskalAnimating = false;
        setStatus("Kruskal finished: " + kruskalSummary() + ".", SUCCESS);
    }
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

static void changeCount(int delta) {
    int value = app.countInput.empty() ? 6 : atoi(app.countInput.c_str());
    value = (int)clampf((float)(value + delta), 1.0f, 30.0f);
    app.countInput = to_string(value);
    setStatus("Choose the number of vertices and press Enter.", INFO);
}

static void updateSetup() {
    int character = 0;
    while ((character = GetCharPressed()) > 0) {
        if (character >= '0' && character <= '9' && app.countInput.size() < 2) {
            if (app.countInput == "0") {
                app.countInput.clear();
            }
            app.countInput.push_back((char)character);
            setStatus("Choose the number of vertices and press Enter.", INFO);
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE) && !app.countInput.empty()) {
        app.countInput.pop_back();
    }

    if (IsKeyPressed(KEY_UP)) {
        changeCount(1);
    }
    if (IsKeyPressed(KEY_DOWN)) {
        changeCount(-1);
    }

    if (buttonClicked(setupMinusButton())) {
        changeCount(-1);
    }
    if (buttonClicked(setupPlusButton())) {
        changeCount(1);
    }

    bool create = IsKeyPressed(KEY_ENTER) || buttonClicked(setupCreateButton());

    if (IsKeyPressed(KEY_ESCAPE)) {
        app.quit = true;
    }

    if (create) {
        int count = app.countInput.empty() ? 0 : atoi(app.countInput.c_str());
        if (count < 1 || count > 30) {
            setStatus("Enter a number between 1 and 30.", ERROR);
        } else {
            startGraph(count);
        }
    }

    bool overButton = buttonHovered(setupMinusButton()) ||
                      buttonHovered(setupPlusButton()) ||
                      buttonHovered(setupCreateButton());
    SetMouseCursor(overButton ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_IBEAM);
}

static void updateWeightDialog() {
    Vector2 mouse = GetMousePosition();

    if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        cancelEdgeDialog();
        return;
    }

    if (buttonClicked(dialogCancelButton())) {
        cancelEdgeDialog();
        return;
    }

    if (buttonClicked(dialogAddButton()) || IsKeyPressed(KEY_ENTER)) {
        confirmEdge();
        return;
    }

    int character = 0;
    while ((character = GetCharPressed()) > 0) {
        if (character >= '0' && character <= '9' && app.weightInput.size() < 6) {
            if (app.weightFresh) {
                app.weightInput.clear();
                app.weightFresh = false;
            }
            if (app.weightInput == "0") {
                app.weightInput.clear();
            }
            app.weightInput.push_back((char)character);
        }
    }

    if (IsKeyPressed(KEY_BACKSPACE)) {
        if (app.weightFresh) {
            app.weightInput.clear();
            app.weightFresh = false;
        } else if (!app.weightInput.empty()) {
            app.weightInput.pop_back();
        }
    }

    if (buttonHovered(dialogAddButton()) || buttonHovered(dialogCancelButton())) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
    } else if (pointInRectangle(mouse, dialogInputBox())) {
        SetMouseCursor(MOUSE_CURSOR_IBEAM);
    } else {
        SetMouseCursor(MOUSE_CURSOR_DEFAULT);
    }
}

static void updateBuilder() {
    Vector2 mouse = GetMousePosition();

    if (buttonClicked(newGraphButton()) || IsKeyPressed(KEY_N)) {
        openSetup();
        return;
    }

    if (app.weightDialog) {
        app.hoveredVertex = -1;
        updateWeightDialog();
        return;
    }

    if (buttonClicked(runKruskalButton()) || IsKeyPressed(KEY_K)) {
        runKruskal();
        return;
    }

    advanceKruskalAnimation();

    int watchStep = app.kruskalAnimating ? app.currentStep
                                         : (app.hasKruskalResult ? 1000000 : -1);
    int watchEdgeCount = (int)app.graph.edges.size();
    if (watchStep != app.lastWatchStep ||
        watchEdgeCount != app.lastWatchEdgeCount ||
        app.hasKruskalResult != app.lastWatchHasResult) {
        app.lastWatchStep = watchStep;
        app.lastWatchEdgeCount = watchEdgeCount;
        app.lastWatchHasResult = app.hasKruskalResult;
        app.varFlash = 1.0f;
    }
    if (app.varFlash > 0.0f) {
        app.varFlash = clampf(app.varFlash - GetFrameTime() * 2.0f, 0.0f, 1.0f);
    }

    if (IsKeyPressed(KEY_ESCAPE) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        if (app.selectedSource != -1) {
            app.selectedSource = -1;
            setStatus("Selection cleared.", INFO);
        }
        return;
    }

    int hovered = nodeAt(mouse);
    app.hoveredVertex = hovered;

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (hovered >= 0) {
            app.dragCandidate = hovered;
            app.dragStart = mouse;
            app.dragMoved = false;
        } else if (app.selectedSource != -1) {
            app.selectedSource = -1;
            setStatus("Selection cleared.", INFO);
        }
    }

    if (app.dragCandidate >= 0 && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        float dx = mouse.x - app.dragStart.x;
        float dy = mouse.y - app.dragStart.y;

        if (dx * dx + dy * dy > 16.0f) {
            app.dragMoved = true;
        }

        if (app.dragMoved) {
            Vector2 position = mouse;
            clampNodeToCanvas(position);
            app.positions[app.dragCandidate] = position;
            app.draggingVertex = app.dragCandidate;
        }
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) && app.dragCandidate >= 0) {
        int vertex = app.dragCandidate;
        bool moved = app.dragMoved;

        app.dragCandidate = -1;
        app.draggingVertex = -1;
        app.dragMoved = false;

        if (moved) {
            setStatus("Vertex " + to_string(vertex) + " moved.", INFO);
        } else {
            clickNode(vertex);
        }
    }

    if (buttonHovered(newGraphButton()) || buttonHovered(runKruskalButton()) || hovered >= 0) {
        SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);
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

static void drawSetup() {
    ClearBackground(BG);

    DrawCircleLines(SCREEN_W / 2, SCREEN_H / 2, 340, Color{ 59, 130, 246, 24 });
    DrawCircleLines(SCREEN_W / 2, SCREEN_H / 2, 430, Color{ 59, 130, 246, 14 });
    drawDotGrid(0.0f, (float)SCREEN_H);

    drawTextCentered("Graph Builder", SCREEN_W / 2.0f, 84.0f, 54.0f, TEXT, true);
    drawTextCentered("Build a weighted graph, then visualize Kruskal's algorithm",
                     SCREEN_W / 2.0f, 152.0f, 20.0f, MUTED);

    Rectangle panel = setupPanel();
    DrawRectangleRounded(panel, 0.06f, 12, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.06f, 12, 1.0f, BORDER);

    drawTextCentered("Number of vertices", SCREEN_W / 2.0f, panel.y + 34.0f, 22.0f, TEXT, true);

    Rectangle input = setupInputBox();
    DrawRectangleRounded(input, 0.18f, 10, PANEL_ALT);
    DrawRectangleRoundedLinesEx(input, 0.18f, 10, 2.0f, ACCENT);

    drawTextCentered(app.countInput, input.x + input.width / 2.0f,
                     input.y + 13.0f, 38.0f, TEXT, true);

    if (fmod(GetTime(), 1.0) < 0.5) {
        float textWidth = measureText(app.countInput, 38.0f, true);
        DrawRectangle((int)(input.x + input.width / 2.0f + textWidth / 2.0f + 4.0f),
                      (int)(input.y + 18.0f), 2, 30, ACCENT);
    }

    drawButton(setupMinusButton(), "-", ButtonStyle::Default, true, 30.0f);
    drawButton(setupPlusButton(), "+", ButtonStyle::Default, true, 30.0f);

    drawTextCentered("1 - 30 vertices", SCREEN_W / 2.0f, input.y + input.height + 14.0f,
                     16.0f, MUTED);

    drawButton(setupCreateButton(), "Create Graph", ButtonStyle::Primary, true, 22.0f);

    drawTextCentered("Press Enter to create  |  Esc to quit",
                     SCREEN_W / 2.0f, panel.y + panel.height - 32.0f, 15.0f, MUTED);

    drawTextCentered(app.status, SCREEN_W / 2.0f, panel.y + panel.height + 22.0f,
                     16.0f, app.statusColor);

    drawTextCentered("raylib 6.2  |  graph operations from graph.h",
                     SCREEN_W / 2.0f, SCREEN_H - 38.0f, 14.0f, Color{ 100, 116, 139, 255 });

    const string complexity = "Kruskal: O(E log E)";
    float complexityWidth = measureText(complexity, 14.0f, true);
    drawText(complexity, SCREEN_W - complexityWidth - 24.0f,
             SCREEN_H - 38.0f, 14.0f, ACCENT, true);
}

static void drawEdgeWeight(const Edge& edge, Vector2 from, Vector2 to,
                           bool highlighted, Color highlight, bool faded) {
    float dx = to.x - from.x;
    float dy = to.y - from.y;
    float length = sqrtf(dx * dx + dy * dy);
    if (length < 0.001f) {
        length = 1.0f;
    }

    // Offset the weight label perpendicular to the line so crossing edges
    // do not put their labels on top of each other.
    Vector2 normal = { -dy / length, dx / length };
    Vector2 middle = {
        (from.x + to.x) / 2.0f + normal.x * 17.0f,
        (from.y + to.y) / 2.0f + normal.y * 17.0f
    };

    string text = to_string(edge.weight);
    float fontSize = 17.0f;
    float textWidth = measureText(text, fontSize, true);

    Rectangle pill = {
        middle.x - textWidth / 2.0f - 8.0f,
        middle.y - 13.0f,
        textWidth + 16.0f,
        26.0f
    };

    Color pillColor = faded ? Fade(PANEL, 0.65f) : PANEL;
    Color borderColor = highlighted ? highlight : (faded ? Fade(BORDER, 0.35f) : BORDER);
    Color textColor = highlighted ? highlight : (faded ? Fade(TEXT, 0.30f) : TEXT);

    DrawRectangleRounded(pill, 0.5f, 8, pillColor);
    DrawRectangleRoundedLinesEx(pill, 0.5f, 8, 1.0f, borderColor);
    drawTextCentered(text, middle.x, middle.y - fontSize / 2.0f - 1.0f,
                     fontSize, textColor, true);
}

static void drawGraphEdge(const Edge& edge, bool highlighted, Color highlight, bool faded) {
    Vector2 from = app.positions[edge.src];
    Vector2 to = app.positions[edge.dest];

    Color lineColor = highlighted ? highlight
                                 : (faded ? Fade(EDGE_COLOR, 0.35f) : EDGE_COLOR);

    DrawLineEx(from, to, highlighted ? 7.0f : 5.0f, PANEL);
    DrawLineEx(from, to, highlighted ? 4.5f : 2.5f, lineColor);
    drawEdgeWeight(edge, from, to, highlighted, highlight, faded);
}

static int stepIndexForEdge(const Edge& edge) {
    for (int i = 0; i < (int)app.kruskalSteps.size(); i++) {
        const Edge& stepEdge = app.kruskalSteps[i].edge;
        if ((stepEdge.src == edge.src && stepEdge.dest == edge.dest) ||
            (stepEdge.src == edge.dest && stepEdge.dest == edge.src)) {
            return i;
        }
    }
    return -1;
}

static string fitText(const string& text, float size, float maxWidth) {
    if (measureText(text, size) <= maxWidth) {
        return text;
    }

    string clipped = text;
    while (!clipped.empty() && measureText(clipped + "...", size) > maxWidth) {
        clipped.pop_back();
    }
    return clipped + "...";
}

static string formatIntArray(const vector<int>& values) {
    string text = "[";
    for (int i = 0; i < (int)values.size(); i++) {
        if (i > 0) {
            text += ", ";
        }
        text += to_string(values[i]);
    }
    text += "]";
    return text;
}

struct WatchDsuState {
    DSU dsu;
    int components = 0;
    bool valid = false;
};

// Rebuild the DSU exactly as Kruskal saw it at this step by replaying the
// accepted decisions with the shared initialize/findd/unite functions.
static WatchDsuState replayKruskalDsu(int upto) {
    WatchDsuState state;
    if (app.vertexCount <= 0) {
        return state;
    }

    initialize(state.dsu, app.vertexCount);

    for (int i = 0; i <= upto && i < (int)app.kruskalSteps.size(); i++) {
        if (app.kruskalSteps[i].status == 1) {
            unite(state.dsu, app.kruskalSteps[i].edge.src,
                  app.kruskalSteps[i].edge.dest);
        }
    }

    for (int i = 0; i < app.vertexCount; i++) {
        findd(state.dsu, i);  // path compression makes parent[] easy to read
        if (state.dsu.parent[i] == i) {
            state.components++;
        }
    }

    state.valid = true;
    return state;
}

static void drawKruskalPanel() {
    Rectangle panel = { MARGIN, TOP_BAR_H + 16.0f, 320.0f, 240.0f };
    DrawRectangleRounded(panel, 0.06f, 10, Fade(PANEL, 0.96f));
    DrawRectangleRoundedLinesEx(panel, 0.06f, 10, 1.0f, BORDER);

    bool flash = app.varFlash > 0.0f;
    Color liveColor = flash ? SELECTED : MUTED;
    Color valueColor = flash ? SELECTED : TEXT;

    drawText("VARIABLE WATCH", panel.x + 14.0f, panel.y + 10.0f, 14.0f,
             MUTED, true);
    DrawCircle((int)(panel.x + panel.width - 56.0f),
               (int)(panel.y + 17.0f), 4.0f, liveColor);
    drawText("LIVE", panel.x + panel.width - 46.0f, panel.y + 10.0f, 11.0f,
             liveColor, true);

    int totalSteps = (int)app.kruskalSteps.size();
    int upto = app.hasKruskalResult
        ? (app.kruskalAnimating ? app.currentStep : totalSteps - 1)
        : -1;

    int acceptedSoFar = 0;
    int weightSoFar = 0;
    for (int i = 0; i <= upto && i < totalSteps; i++) {
        if (app.kruskalSteps[i].status == 1) {
            acceptedSoFar++;
            weightSoFar += app.kruskalSteps[i].edge.weight;
        }
    }

    const KruskalStep* current = nullptr;
    if (app.kruskalAnimating && app.currentStep >= 0 &&
        app.currentStep < totalSteps) {
        current = &app.kruskalSteps[app.currentStep];
    }

    string stepText = "not run";
    string edgeText = "-";
    string weightText = "-";
    string decisionText = "not run";
    Color decisionColor = MUTED;

    if (app.hasKruskalResult) {
        if (current) {
            stepText = to_string(app.currentStep + 1) + " / " +
                       to_string(totalSteps);
            edgeText = to_string(current->edge.src) + "-" +
                       to_string(current->edge.dest);
            weightText = to_string(current->edge.weight);
            decisionText = current->status == 1 ? "accepted" : "rejected (cycle)";
            decisionColor = current->status == 1 ? SUCCESS : ERROR;
        } else {
            stepText = to_string(totalSteps) + " / " + to_string(totalSteps);
            decisionText = "finished";
            decisionColor = SUCCESS;
        }
    }

    bool connected = app.hasKruskalResult ? app.kruskalConnected
                                          : is_connected(app.graph);
    Color connectedColor = connected ? SUCCESS : ERROR;

    WatchDsuState watchDsu = replayKruskalDsu(upto);
    string parentText = watchDsu.valid
        ? formatIntArray(watchDsu.dsu.parent) : "-";
    string rankText = watchDsu.valid
        ? formatIntArray(watchDsu.dsu.dsu_rank) : "-";

    auto field = [&](float labelX, float valueX, float y,
                     const string& label, const string& value, Color color) {
        drawText(label, labelX, y, 14.0f, MUTED);
        drawText(value, valueX, y, 14.0f, color, true);
    };

    float leftLabelX = panel.x + 14.0f;
    float leftValueX = panel.x + 116.0f;
    float rightLabelX = panel.x + 176.0f;
    float rightValueX = panel.x + 270.0f;

    field(leftLabelX, leftValueX, panel.y + 36.0f, "V",
          to_string(app.vertexCount), valueColor);
    field(rightLabelX, rightValueX, panel.y + 36.0f, "E",
          to_string(app.graph.edges.size()), valueColor);

    field(leftLabelX, leftValueX, panel.y + 59.0f, "is_connected",
          connected ? "true" : "false", connectedColor);
    field(rightLabelX, rightValueX, panel.y + 59.0f, "step",
          stepText, valueColor);

    field(leftLabelX, leftValueX, panel.y + 82.0f, "edge",
          edgeText, valueColor);
    field(rightLabelX, rightValueX, panel.y + 82.0f, "weight",
          weightText, valueColor);

    field(leftLabelX, leftValueX, panel.y + 105.0f, "MST edges",
          to_string(acceptedSoFar), valueColor);
    field(rightLabelX, rightValueX, panel.y + 105.0f, "MST weight",
          to_string(weightSoFar), valueColor);

    drawText("decision", leftLabelX, panel.y + 128.0f, 14.0f, MUTED);
    drawText(decisionText, leftValueX, panel.y + 128.0f, 14.0f,
             decisionColor, true);

    DrawLine((int)(panel.x + 14.0f), (int)(panel.y + 150.0f),
             (int)(panel.x + panel.width - 14.0f),
             (int)(panel.y + 150.0f), BORDER);

    drawText("DSU parent[]", leftLabelX, panel.y + 158.0f, 13.0f,
             MUTED, true);
    if (watchDsu.valid) {
        drawText("(" + to_string(watchDsu.components) + " components)",
                 panel.x + 118.0f, panel.y + 159.0f, 12.0f, valueColor);
    }
    drawText(fitText(parentText, 13.0f, panel.width - 28.0f),
             leftLabelX, panel.y + 176.0f, 13.0f, valueColor, true);

    drawText("DSU rank[]", leftLabelX, panel.y + 196.0f, 13.0f,
             MUTED, true);
    drawText(fitText(rankText, 13.0f, panel.width - 28.0f),
             leftLabelX, panel.y + 214.0f, 13.0f, valueColor, true);
}

static void drawBuilder() {
    ClearBackground(BG);

    drawDotGrid(TOP_BAR_H, SCREEN_H - BOTTOM_BAR_H);

    // Top bar ---------------------------------------------------------------
    DrawRectangle(0, 0, SCREEN_W, (int)TOP_BAR_H, PANEL);
    DrawLine(0, (int)TOP_BAR_H, SCREEN_W, (int)TOP_BAR_H, BORDER);

    drawText("Graph Builder", 24.0f, 16.0f, 30.0f, TEXT, true);
    drawText("Kruskal visualizer", 24.0f, 52.0f, 16.0f, MUTED);

    string stats = "Vertices: " + to_string(app.vertexCount) +
                   "     Edges: " + to_string(app.graph.edges.size()) +
                   "     Isolated: " + to_string(app.unusedVertices.size());
    drawText(stats, 330.0f, 34.0f, 17.0f, MUTED);

    drawButton(runKruskalButton(), "Run Kruskal", ButtonStyle::Success, true, 18.0f);
    drawButton(newGraphButton(), "New Graph", ButtonStyle::Default, true, 18.0f);

    // Edges -----------------------------------------------------------------
    bool hasResult = app.hasKruskalResult;

    // Draw all edges first, except the ones that will be highlighted on top.
    for (int i = 0; i < (int)app.graph.edges.size(); i++) {
        const Edge& edge = app.graph.edges[i];
        int stepIndex = hasResult ? stepIndexForEdge(edge) : -1;

        bool acceptedHighlighted = false;
        bool currentRejected = false;

        if (stepIndex >= 0) {
            const KruskalStep& step = app.kruskalSteps[stepIndex];

            if (step.status == 1) {
                if (!app.kruskalAnimating) {
                    acceptedHighlighted = true;      // finished: all accepted edges are green
                } else if (stepIndex <= app.currentStep) {
                    acceptedHighlighted = true;      // past or current accepted edge
                }
            } else if (app.kruskalAnimating && stepIndex == app.currentStep) {
                currentRejected = true;              // red only for this step
            }
        }

        if (acceptedHighlighted || currentRejected) {
            continue;
        }

        bool selected = !hasResult && app.selectedSource != -1 &&
                        (edge.src == app.selectedSource || edge.dest == app.selectedSource);
        drawGraphEdge(edge, selected, SELECTED, hasResult);
    }

    // Highlight the current decision and the accepted edges on top.
    if (hasResult) {
        if (!app.kruskalAnimating) {
            for (const KruskalStep& step : app.kruskalSteps) {
                if (step.status == 1) {
                    drawGraphEdge(step.edge, true, SUCCESS, false);
                }
            }
        } else {
            for (int i = 0; i <= app.currentStep && i < (int)app.kruskalSteps.size(); i++) {
                const KruskalStep& step = app.kruskalSteps[i];

                if (step.status == 1) {
                    bool current = (i == app.currentStep);
                    drawGraphEdge(step.edge, true, current ? SELECTED : SUCCESS, false);
                } else if (i == app.currentStep) {
                    // Rejected edge is red only while its step is current.
                    drawGraphEdge(step.edge, true, ERROR, false);
                }
            }
        }
    }

    // Pending connection ----------------------------------------------------
    if (app.selectedSource != -1 && !app.weightDialog) {
        Vector2 from = app.positions[app.selectedSource];
        Vector2 mouse = GetMousePosition();
        DrawLineEx(from, mouse, 2.0f, Fade(SELECTED, 0.55f));
    }

    // Vertices --------------------------------------------------------------
    for (int i = 0; i < app.vertexCount; i++) {
        Vector2 position = app.positions[i];
        bool unused = find(app.unusedVertices.begin(), app.unusedVertices.end(), i) !=
                      app.unusedVertices.end();

        Color fill = unused ? NODE_UNUSED : NODE_COLOR;
        if (i == app.hoveredVertex) {
            fill = NODE_HOVER;
        }
        if (i == app.draggingVertex) {
            fill = NODE_DRAG;
        }
        if (i == app.selectedSource) {
            fill = SELECTED;
        }

        if (i == app.selectedSource) {
            DrawCircleLinesV(position, app.nodeRadius + 8.0f, Fade(SELECTED, 0.45f));
        }

        DrawCircleV(position, app.nodeRadius + 4.0f, BG);
        DrawCircleV(position, app.nodeRadius, fill);

        Color border = (i == app.selectedSource) ? WHITE : Fade(WHITE, 0.18f);
        DrawCircleLinesV(position, app.nodeRadius, border);

        string label = to_string(i);
        float labelSize = app.nodeRadius * 0.95f;
        float labelWidth = measureText(label, labelSize, true);
        float maxLabelWidth = app.nodeRadius * 1.45f;

        if (labelWidth > maxLabelWidth) {
            labelSize *= maxLabelWidth / labelWidth;
        }

        Color labelColor = (i == app.selectedSource) ? Color{ 20, 24, 33, 255 } : TEXT;
        drawTextCentered(label, position.x, position.y - labelSize / 2.0f - 1.0f,
                         labelSize, labelColor, true);
    }

    // Kruskal result panel --------------------------------------------------
    drawKruskalPanel();

    // Bottom bar ------------------------------------------------------------
    int bottomY = SCREEN_H - (int)BOTTOM_BAR_H;
    DrawRectangle(0, bottomY, SCREEN_W, (int)BOTTOM_BAR_H, PANEL);
    DrawLine(0, bottomY, SCREEN_W, bottomY, BORDER);

    DrawCircle(34, bottomY + 23, 5.0f, app.statusColor);
    drawText(app.status, 48.0f, (float)bottomY + 13.0f, 19.0f, TEXT);

    drawText("Drag to move  |  Click two vertices to add an edge  |  "
             "Right-click / Esc to cancel  |  K: run Kruskal  |  N: new graph",
             24.0f, (float)bottomY + 39.0f, 14.0f, MUTED);

    drawText("Gray vertex = no edges", 24.0f, (float)bottomY - 26.0f, 14.0f, MUTED);

    const string complexity = "Kruskal: O(E log E)";
    float complexityWidth = measureText(complexity, 15.0f, true);
    drawText(complexity, SCREEN_W - complexityWidth - 24.0f,
             (float)bottomY + 22.0f, 15.0f, ACCENT, true);

    // Weight dialog ---------------------------------------------------------
    if (app.weightDialog) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.62f));

        Rectangle panel = dialogPanel();
        DrawRectangleRounded(panel, 0.05f, 12, PANEL);
        DrawRectangleRoundedLinesEx(panel, 0.05f, 12, 1.0f, BORDER);

        drawTextCentered("Add Edge", SCREEN_W / 2.0f, panel.y + 26.0f, 30.0f, TEXT, true);
        drawTextCentered("Vertex " + to_string(app.selectedSource) +
                         "  <->  Vertex " + to_string(app.pendingDest),
                         SCREEN_W / 2.0f, panel.y + 70.0f, 18.0f, MUTED);

        drawText("Weight", panel.x + 40.0f, panel.y + 106.0f, 16.0f, MUTED, true);

        Rectangle input = dialogInputBox();
        DrawRectangleRounded(input, 0.18f, 10, PANEL_ALT);
        DrawRectangleRoundedLinesEx(input, 0.18f, 10, 2.0f, ACCENT);

        string shown = app.weightInput.empty() ? "1" : app.weightInput;
        Color shownColor = app.weightInput.empty() ? MUTED : TEXT;
        drawText(shown, input.x + 20.0f, input.y + 15.0f, 28.0f, shownColor, true);

        if (fmod(GetTime(), 1.0) < 0.5) {
            float shownWidth = measureText(shown, 28.0f, true);
            DrawRectangle((int)(input.x + 20.0f + shownWidth + 3.0f),
                          (int)(input.y + 18.0f), 2, 26, ACCENT);
        }

        drawText("Enter a positive integer", input.x, input.y + 66.0f, 14.0f, MUTED);

        drawButton(dialogAddButton(), "Add Edge", ButtonStyle::Primary, true, 20.0f);
        drawButton(dialogCancelButton(), "Cancel", ButtonStyle::Default, true, 20.0f);

        drawTextCentered("Enter: add  |  Esc: cancel",
                         SCREEN_W / 2.0f, panel.y + panel.height - 22.0f, 14.0f, MUTED);
    }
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
    InitWindow(SCREEN_W, SCREEN_H, "Graph Builder - Kruskal");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    loadFonts();

    if (app.smokeTest || app.demo) {
        startGraph(6);

        // Exercise the shared functions in a real run, not only at compile time.
        add_edge(app.graph, 0, 1, 4);
        add_edge(app.graph, 1, 2, 8);
        add_edge(app.graph, 2, 3, 7);
        add_edge(app.graph, 3, 4, 9);
        add_edge(app.graph, 4, 5, 10);
        add_edge(app.graph, 5, 0, 6);
        add_edge(app.graph, 0, 2, 5);   // diagonal: 1-2 (8) becomes a cycle
        app.unusedVertices = unuse_vertex(app.graph);

        if (app.smokeTest) {
            // Exercise the shared Kruskal function and the result rendering.
            runKruskal();
        } else {
            setStatus("Demo graph: 6 vertices, 7 edges. Running Kruskal...", INFO);
            runKruskal();
        }
    }

    while (!WindowShouldClose() && !app.quit) {
        if (app.screen == Screen::Setup) {
            updateSetup();
            BeginDrawing();
            drawSetup();
            EndDrawing();
        } else {
            updateBuilder();
            BeginDrawing();
            drawBuilder();
            EndDrawing();
        }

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
