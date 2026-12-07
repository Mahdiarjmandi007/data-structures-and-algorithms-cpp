// Project Launcher - a raylib hub for the repository.
//
// On startup it runs Launcher/build_all.ps1 in the background. The script
// compiles every available CLI and GUI target and writes one status line per
// target to Launcher/build/status.txt. This UI only reads that file and opens
// the matching executable when its button is pressed. It never edits or
// reimplements any algorithm.

#include "raylib.h"
#include "platform_win.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using namespace std;
namespace fs = std::filesystem;

// ---------------------------------------------------------------------------
// Layout and colors
// ---------------------------------------------------------------------------

static const int SCREEN_W = 1180;
static const int SCREEN_H = 780;
static const float TOP_BAR_H = 100.0f;
static const float BOTTOM_BAR_H = 64.0f;
static const float CARD_W = 551.0f;
static const float CARD_H = 88.0f;
static const float CARD_GAP = 12.0f;
static const float CARD_X = 24.0f;
static const float CARD_Y = 120.0f;
static const float COL_GAP = 18.0f;
static const float BUTTON_W = 84.0f;
static const float BUTTON_H = 36.0f;
static const float VIEWPORT_X = 24.0f;
static const float VIEWPORT_Y = 120.0f;
static const float VIEWPORT_W = 1120.0f;
static const float VIEWPORT_H = 488.0f;
static const float SCROLLBAR_X = 1152.0f;
static const float SCROLLBAR_W = 6.0f;
static const float FOOTER_Y = 620.0f;
static const float FOOTER_H = 84.0f;

static const Color BG           = { 15, 19, 28, 255 };
static const Color PANEL        = { 24, 30, 43, 255 };
static const Color PANEL_ALT    = { 33, 41, 58, 255 };
static const Color BORDER       = { 55, 68, 92, 255 };
static const Color TEXT         = { 231, 237, 245, 255 };
static const Color TEXT_SOFT    = { 205, 216, 232, 255 };
static const Color MUTED        = { 139, 153, 175, 255 };
static const Color ACCENT       = { 59, 130, 246, 255 };
static const Color ACCENT_DARK  = { 37, 99, 235, 255 };
static const Color SUCCESS      = { 74, 222, 128, 255 };
static const Color ERROR        = { 248, 113, 113, 255 };
static const Color INFO         = { 96, 165, 250, 255 };
static const Color PROBE        = { 250, 204, 21, 255 };

// ---------------------------------------------------------------------------
// Application state
// ---------------------------------------------------------------------------

enum class TargetState {
    Waiting,
    Building,
    Success,
    Failed
};

struct BuildTarget {
    string key;
    fs::path exe;
    fs::path workDir;
    TargetState state = TargetState::Waiting;
    string message;
};

struct Program {
    string name;
    string subtitle;
    int cliTarget = -1;
    int guiTarget = -1;
    string cliNote;
    string guiNote;
};

struct AppState {
    fs::path root;
    fs::path launcherDir;
    fs::path scriptPath;
    fs::path manifestPath;
    fs::path statusPath;
    fs::path logDir;

    vector<BuildTarget> targets;
    vector<Program> programs;

    bool building = false;
    void* buildProcess = nullptr;
    long long lastStatusRead = 0;

    float scrollY = 0.0f;
    float scrollTarget = 0.0f;
    bool scrollbarDragging = false;
    float scrollbarDragOffset = 0.0f;

    string status = "Starting...";
    Color statusColor = INFO;

    bool quit = false;
    bool smokeTest = false;
    bool autoBuild = true;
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

static float measureText(const string& text, float size, bool bold = false) {
    Font font = bold ? fontBold : fontRegular;
    return MeasureTextEx(font, text.c_str(), size, 0.0f).x;
}

static void drawText(const string& text, float x, float y, float size,
                     Color color, bool bold = false) {
    Font font = bold ? fontBold : fontRegular;
    DrawTextEx(font, text.c_str(), Vector2{ x, y }, size, 0.0f, color);
}

static void drawTextCentered(const string& text, float centerX, float y,
                             float size, Color color, bool bold = false) {
    drawText(text, centerX - measureText(text, size, bold) / 2.0f, y,
             size, color, bold);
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

static void setStatus(const string& message, Color color) {
    app.status = message;
    app.statusColor = color;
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

static void drawButton(Rectangle rectangle, const string& label, bool enabled,
                       bool primary, bool large = false) {
    bool hovered = enabled && buttonHovered(rectangle);
    Color fill = primary ? ACCENT : PANEL_ALT;
    if (!enabled) {
        fill = PANEL;
    } else if (hovered) {
        fill = primary ? ACCENT_DARK : Color{ 45, 57, 80, 255 };
    }

    DrawRectangleRounded(rectangle, 0.24f, 8, fill);
    DrawRectangleRoundedLinesEx(rectangle, 0.24f, 8, 1.0f,
                                enabled ? (primary ? Color{ 96, 165, 250, 255 } : BORDER)
                                        : BORDER);
    drawTextCentered(label, rectangle.x + rectangle.width / 2.0f,
                     rectangle.y + (rectangle.height - (large ? 18.0f : 14.0f)) / 2.0f - 1.0f,
                     large ? 18.0f : 14.0f,
                     enabled ? TEXT : MUTED, true);
}

// ---------------------------------------------------------------------------
// Targets and programs
// ---------------------------------------------------------------------------

static string trimText(const string& text) {
    size_t first = 0;
    while (first < text.size() && isspace((unsigned char)text[first])) {
        first++;
    }
    size_t last = text.size();
    while (last > first && isspace((unsigned char)text[last - 1])) {
        last--;
    }
    return text.substr(first, last - first);
}

static vector<string> splitPipe(const string& line) {
    vector<string> fields;
    size_t start = 0;
    while (true) {
        size_t separator = line.find('|', start);
        if (separator == string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, separator - start));
        start = separator + 1;
    }
    return fields;
}

static int addTarget(const string& key, const fs::path& exePath,
                     const fs::path& workDir) {
    BuildTarget target;
    target.key = key;
    target.exe = app.root / exePath;
    target.workDir = app.root / workDir;
    app.targets.push_back(target);
    return (int)app.targets.size() - 1;
}

static void addProgram(const string& name, const string& subtitle,
                       int cliTarget, int guiTarget,
                       const string& cliNote = "",
                       const string& guiNote = "") {
    Program program;
    program.name = name;
    program.subtitle = subtitle;
    program.cliTarget = cliTarget;
    program.guiTarget = guiTarget;
    program.cliNote = cliNote;
    program.guiNote = guiNote;
    app.programs.push_back(program);
}

// Launcher/programs.txt is the single source of truth for the UI and the
// build script. Adding a program means adding one manifest line, not editing
// this file.
static void loadManifest() {
    app.targets.clear();
    app.programs.clear();

    ifstream input(app.manifestPath);
    if (!input) {
        setStatus("Manifest not found: Launcher\\programs.txt", ERROR);
        return;
    }

    int badLines = 0;
    string line;
    while (getline(input, line)) {
        line = trimText(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }

        vector<string> fields = splitPipe(line);
        if (fields.size() != 7) {
            badLines++;
            continue;
        }
        for (string& field : fields) {
            field = trimText(field);
        }

        const string& id = fields[0];
        if (id.empty()) {
            badLines++;
            continue;
        }

        int cliTarget = -1;
        int guiTarget = -1;

        if (!fields[3].empty()) {
            fs::path source(fields[3]);
            cliTarget = addTarget(
                id + "-cli",
                fs::path("Launcher/build/cli") / (id + "-cli.exe"),
                source.parent_path());
        }

        if (!fields[4].empty()) {
            fs::path folder(fields[4]);
            guiTarget = addTarget(
                id + "-gui",
                folder / "gui.exe",
                folder);
        }

        addProgram(fields[1].empty() ? id : fields[1], fields[2],
                   cliTarget, guiTarget, fields[5], fields[6]);
    }

    if (app.programs.empty()) {
        setStatus("No programs found in Launcher\\programs.txt.", ERROR);
    } else if (badLines > 0) {
        setStatus("Manifest loaded; " + to_string(badLines) +
                  " invalid line(s) were skipped.", PROBE);
    }
}

static int targetIndexByKey(const string& key) {
    for (int i = 0; i < (int)app.targets.size(); i++) {
        if (app.targets[i].key == key) {
            return i;
        }
    }
    return -1;
}

// ---------------------------------------------------------------------------
// Build automation
// ---------------------------------------------------------------------------

static void readStatusFile() {
    ifstream input(app.statusPath);
    if (!input) {
        return;
    }

    string line;
    while (getline(input, line)) {
        if (line.empty()) {
            continue;
        }

        size_t first = line.find('|');
        if (first == string::npos) {
            continue;
        }
        size_t second = line.find('|', first + 1);
        string key = line.substr(0, first);
        string state = line.substr(first + 1,
            (second == string::npos) ? string::npos : second - first - 1);
        string message = (second == string::npos) ? "" : line.substr(second + 1);

        int index = targetIndexByKey(key);
        if (index < 0) {
            continue;
        }

        BuildTarget& target = app.targets[index];
        target.message = message;
        if (state == "building") {
            target.state = TargetState::Building;
        } else if (state == "success") {
            target.state = TargetState::Success;
        } else if (state == "failed") {
            target.state = TargetState::Failed;
        } else if (state == "waiting") {
            target.state = TargetState::Waiting;
        }
    }
}

static int countTargets(TargetState state) {
    int count = 0;
    for (const BuildTarget& target : app.targets) {
        if (target.state == state) {
            count++;
        }
    }
    return count;
}

static void finishBuild() {
    readStatusFile();

    for (BuildTarget& target : app.targets) {
        if (target.state == TargetState::Waiting ||
            target.state == TargetState::Building) {
            target.state = TargetState::Failed;
            if (target.message.empty()) {
                target.message = "no result";
            }
        }
    }

    int ready = countTargets(TargetState::Success);
    int failed = countTargets(TargetState::Failed);
    int total = (int)app.targets.size();

    if (failed == 0) {
        setStatus("Build finished: all " + to_string(total) +
                  " targets are ready.", SUCCESS);
    } else {
        setStatus("Build finished: " + to_string(ready) + " ready, " +
                  to_string(failed) + " failed. See Launcher\\build\\logs.",
                  ERROR);
    }

    if (app.buildProcess) {
        platform::closeHandle(app.buildProcess);
        app.buildProcess = nullptr;
    }
    app.building = false;
}

static void startBuild() {
    if (app.building) {
        return;
    }

    // Re-read the manifest so a new program is picked up by F5 / Rebuild All
    // without restarting the launcher.
    loadManifest();
    if (app.targets.empty()) {
        setStatus("Nothing to build. Check Launcher\\programs.txt.", ERROR);
        return;
    }

    for (BuildTarget& target : app.targets) {
        target.state = TargetState::Waiting;
        target.message.clear();
    }

    error_code error;
    fs::create_directories(app.statusPath.parent_path(), error);
    fs::create_directories(app.logDir, error);
    fs::remove(app.statusPath, error);

    fs::path powershell = L"C:/Windows/System32/WindowsPowerShell/v1.0/powershell.exe";
    if (!fs::exists(powershell)) {
        powershell = L"powershell.exe";
    }

    wstring command = L"\"" + powershell.wstring() + L"\""
        L" -NoProfile -ExecutionPolicy Bypass -File \"" + app.scriptPath.wstring() + L"\"" +
        L" -Root \"" + app.root.wstring() + L"\"" +
        L" -StatusFile \"" + app.statusPath.wstring() + L"\"" +
        L" -LogDir \"" + app.logDir.wstring() + L"\"";

    unsigned long errorCode = 0;
    if (!platform::startHiddenProcess(command, app.root.wstring(),
                                      &app.buildProcess, &errorCode)) {
        setStatus("Could not start the build script (error " +
                  to_string(errorCode) + ").", ERROR);
        return;
    }

    app.building = true;
    app.lastStatusRead = 0;
    setStatus("Building all CLI and GUI targets...", INFO);
}

static void pollBuild() {
    if (!app.building || !app.buildProcess) {
        return;
    }

    long long now = chrono::duration_cast<chrono::milliseconds>(
        chrono::steady_clock::now().time_since_epoch()).count();
    if (now - app.lastStatusRead > 150) {
        app.lastStatusRead = now;
        readStatusFile();
    }

    unsigned long exitCode = 0;
    if (platform::processFinished(app.buildProcess, &exitCode)) {
        finishBuild();
    }
}

// ---------------------------------------------------------------------------
// Running programs
// ---------------------------------------------------------------------------

static string stateText(int targetIndex, const string& note) {
    if (targetIndex < 0) {
        return note.empty() ? "not available" : note;
    }

    const BuildTarget& target = app.targets[targetIndex];
    switch (target.state) {
        case TargetState::Waiting: return "queued";
        case TargetState::Building: return "building...";
        case TargetState::Success:
            return note.empty() ? "ready" : "ready (" + note + ")";
        case TargetState::Failed: return "failed";
    }
    return "unknown";
}

static Color stateColor(int targetIndex) {
    if (targetIndex < 0) {
        return MUTED;
    }

    switch (app.targets[targetIndex].state) {
        case TargetState::Waiting: return MUTED;
        case TargetState::Building: return PROBE;
        case TargetState::Success: return SUCCESS;
        case TargetState::Failed: return ERROR;
    }
    return MUTED;
}

static void launchTarget(int targetIndex, const string& label) {
    if (targetIndex < 0) {
        setStatus(label + " is not available yet.", MUTED);
        return;
    }

    BuildTarget& target = app.targets[targetIndex];
    if (target.state != TargetState::Success) {
        setStatus(label + " is not built yet.", ERROR);
        return;
    }

    error_code error;
    if (!fs::exists(target.exe, error)) {
        setStatus(label + " executable was not found.", ERROR);
        return;
    }

    std::intptr_t result = 0;
    if (!platform::shellOpen(target.exe.wstring(), target.workDir.wstring(), &result)) {
        setStatus("Could not launch " + label + " (error " +
                  to_string((long long)result) + ").", ERROR);
    } else {
        setStatus("Launched " + label + ".", SUCCESS);
    }
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

static Rectangle rebuildButton() {
    return Rectangle{ SCREEN_W - 224.0f, 26.0f, 196.0f, 46.0f };
}

static Rectangle summaryChip() {
    return Rectangle{ SCREEN_W - 224.0f - 12.0f - 172.0f, 30.0f, 172.0f, 38.0f };
}

static Rectangle viewportRect() {
    return Rectangle{ VIEWPORT_X, VIEWPORT_Y, VIEWPORT_W, VIEWPORT_H };
}

static int programRowCount() {
    return ((int)app.programs.size() + 1) / 2;
}

static float contentHeight() {
    int rows = programRowCount();
    if (rows <= 0) {
        return 0.0f;
    }
    return (float)rows * CARD_H + (float)(rows - 1) * CARD_GAP;
}

static float maxScroll() {
    return max(0.0f, contentHeight() - VIEWPORT_H);
}

static Rectangle cardRect(int index) {
    int column = index % 2;
    int row = index / 2;
    return Rectangle{
        CARD_X + (float)column * (CARD_W + COL_GAP),
        CARD_Y + (float)row * (CARD_H + CARD_GAP) - app.scrollY,
        CARD_W,
        CARD_H
    };
}

static Rectangle cliButtonRect(int index) {
    Rectangle card = cardRect(index);
    return Rectangle{
        card.x + card.width - 196.0f,
        card.y + 26.0f,
        BUTTON_W,
        BUTTON_H
    };
}

static Rectangle guiButtonRect(int index) {
    Rectangle card = cardRect(index);
    return Rectangle{
        card.x + card.width - 100.0f,
        card.y + 26.0f,
        BUTTON_W,
        BUTTON_H
    };
}

static Rectangle scrollbarTrack() {
    return Rectangle{ SCROLLBAR_X, VIEWPORT_Y, SCROLLBAR_W, VIEWPORT_H };
}

static Rectangle scrollbarThumb() {
    if (maxScroll() <= 0.0f) {
        return Rectangle{ 0.0f, 0.0f, 0.0f, 0.0f };
    }

    float ratio = VIEWPORT_H / contentHeight();
    float thumbHeight = max(44.0f, VIEWPORT_H * ratio);
    float t = maxScroll() > 0.0f ? app.scrollY / maxScroll() : 0.0f;
    return Rectangle{
        SCROLLBAR_X,
        VIEWPORT_Y + (VIEWPORT_H - thumbHeight) * clampf(t, 0.0f, 1.0f),
        SCROLLBAR_W,
        thumbHeight
    };
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

static void drawDotGrid() {
    for (int x = 40; x < SCREEN_W; x += 40) {
        for (int y = (int)TOP_BAR_H + 20; y < SCREEN_H - (int)BOTTOM_BAR_H; y += 40) {
            DrawCircle(x, y, 1.2f, Color{ 255, 255, 255, 10 });
        }
    }
}

static void drawTopBar() {
    DrawRectangle(0, 0, SCREEN_W, (int)TOP_BAR_H, PANEL);
    DrawLine(0, (int)TOP_BAR_H, SCREEN_W, (int)TOP_BAR_H, BORDER);

    drawText("Project Launcher", 24.0f, 12.0f, 32.0f, TEXT, true);
    drawText("Compile every target, then open any CLI or GUI in one click.",
             24.0f, 52.0f, 16.0f, MUTED);

    int ready = countTargets(TargetState::Success);
    int failed = countTargets(TargetState::Failed);
    int building = countTargets(TargetState::Building);
    int total = (int)app.targets.size();

    Rectangle chip = summaryChip();
    DrawRectangleRounded(chip, 0.24f, 8, PANEL_ALT);
    DrawRectangleRoundedLinesEx(chip, 0.24f, 8, 1.0f, BORDER);

    string summary;
    Color summaryColor = MUTED;
    if (app.building) {
        summary = "BUILDING " + to_string(ready + failed) + " / " + to_string(total);
        if (building > 0) {
            summary = "BUILDING " + to_string(ready + failed + 1) + " / " + to_string(total);
        }
        summaryColor = PROBE;
    } else if (failed > 0) {
        summary = "FAILED " + to_string(failed) + " / " + to_string(total);
        summaryColor = ERROR;
    } else if (ready == total && total > 0) {
        summary = "READY " + to_string(ready) + " / " + to_string(total);
        summaryColor = SUCCESS;
    } else {
        summary = "WAITING " + to_string(ready) + " / " + to_string(total);
    }

    DrawCircle((int)(chip.x + 18.0f), (int)(chip.y + chip.height / 2.0f),
               4.0f, summaryColor);
    drawText(summary, chip.x + 30.0f, chip.y + 10.0f, 15.0f, summaryColor, true);

    drawButton(rebuildButton(), app.building ? "Building..." : "Rebuild All",
               !app.building, true, true);

    int done = ready + failed;
    float progress = total > 0 ? (float)done / (float)total : 0.0f;
    DrawRectangle(0, (int)TOP_BAR_H - 4, SCREEN_W, 4, PANEL_ALT);
    if (progress > 0.0f) {
        Color progressColor = failed > 0 ? ERROR : (app.building ? PROBE : SUCCESS);
        DrawRectangle(0, (int)TOP_BAR_H - 4,
                      (int)(SCREEN_W * clampf(progress, 0.0f, 1.0f)), 4,
                      progressColor);
    }
}

static void drawStatusItem(float x, float y, const string& label,
                           int targetIndex, const string& note) {
    Color color = stateColor(targetIndex);
    DrawCircle((int)x, (int)(y + 7.0f), 4.0f, color);
    drawText(label, x + 10.0f, y, 12.0f, MUTED, true);
    drawText(stateText(targetIndex, note), x + 44.0f, y, 12.0f, color, true);
}

static void drawProgramCard(int index) {
    const Program& program = app.programs[index];
    Rectangle card = cardRect(index);

    DrawRectangleRounded(card, 0.055f, 8, PANEL);
    DrawRectangleRoundedLinesEx(card, 0.055f, 8, 1.0f, BORDER);
    DrawRectangleRounded(Rectangle{ card.x, card.y + 12.0f, 4.0f,
                                    card.height - 24.0f },
                         0.5f, 4, ACCENT);

    drawText(program.name, card.x + 18.0f, card.y + 10.0f, 20.0f, TEXT, true);
    drawText(program.subtitle, card.x + 18.0f, card.y + 35.0f, 12.0f, MUTED);

    drawStatusItem(card.x + 18.0f, card.y + 58.0f, "CLI",
                   program.cliTarget, program.cliNote);
    drawStatusItem(card.x + 168.0f, card.y + 58.0f, "GUI",
                   program.guiTarget, program.guiNote);

    bool cliEnabled = program.cliTarget >= 0 &&
        app.targets[program.cliTarget].state == TargetState::Success;
    bool guiEnabled = program.guiTarget >= 0 &&
        app.targets[program.guiTarget].state == TargetState::Success;

    drawButton(cliButtonRect(index), "Run CLI", cliEnabled, false);
    drawButton(guiButtonRect(index), "Run GUI", guiEnabled, true);
}

static void drawScrollbar() {
    if (maxScroll() <= 0.0f) {
        return;
    }

    Rectangle track = scrollbarTrack();
    Rectangle thumb = scrollbarThumb();
    DrawRectangleRounded(track, 0.5f, 8, Color{ 12, 16, 24, 255 });
    DrawRectangleRounded(thumb, 0.5f, 8,
                         app.scrollbarDragging ? ACCENT : Color{ 88, 108, 140, 255 });
}

static void drawProgramArea() {
    if (app.programs.empty()) {
        Rectangle panel = viewportRect();
        DrawRectangleRounded(panel, 0.02f, 8, PANEL);
        DrawRectangleRoundedLinesEx(panel, 0.02f, 8, 1.0f, BORDER);
        drawTextCentered("No programs found.", panel.x + panel.width / 2.0f,
                         panel.y + panel.height / 2.0f - 30.0f, 22.0f, TEXT, true);
        drawTextCentered("Add a line to Launcher\\programs.txt, then press F5.",
                         panel.x + panel.width / 2.0f,
                         panel.y + panel.height / 2.0f + 2.0f, 16.0f, MUTED);
        drawTextCentered("See HOW_TO_ADD_A_PROGRAM.md for the format.",
                         panel.x + panel.width / 2.0f,
                         panel.y + panel.height / 2.0f + 28.0f, 14.0f, INFO);
        return;
    }

    BeginScissorMode((int)VIEWPORT_X, (int)VIEWPORT_Y,
                     (int)VIEWPORT_W, (int)VIEWPORT_H);
    for (int i = 0; i < (int)app.programs.size(); i++) {
        drawProgramCard(i);
    }
    EndScissorMode();

    drawScrollbar();
}

static void drawFooter() {
    Rectangle panel = { 24.0f, FOOTER_Y, 1132.0f, FOOTER_H };
    DrawRectangleRounded(panel, 0.07f, 8, PANEL);
    DrawRectangleRoundedLinesEx(panel, 0.07f, 8, 1.0f, BORDER);
    DrawRectangleRounded(Rectangle{ panel.x, panel.y + 12.0f, 4.0f,
                                    panel.height - 24.0f },
                         0.5f, 4, INFO);

    drawText("HELP", 40.0f, 632.0f, 14.0f, INFO, true);

    float x = 92.0f;
    drawText("F5", x, 629.0f, 15.0f, PROBE, true);
    x += measureText("F5", 15.0f, true) + 4.0f;
    drawText("rebuilds all targets.   Build logs:", x, 629.0f, 15.0f, TEXT);
    x += measureText("rebuilds all targets.   Build logs:", 15.0f) + 6.0f;
    drawText("Launcher\\build\\logs", x, 629.0f, 15.0f, INFO, true);

    drawText("CLI opens a console window; GUI opens its own window. Buttons unlock after a successful build.",
             40.0f, 653.0f, 15.0f, TEXT);
    drawText("Add new programs in Launcher\\programs.txt - guide: HOW_TO_ADD_A_PROGRAM.md",
             40.0f, 677.0f, 15.0f, INFO);
}

static void drawBottomBar() {
    int bottomY = SCREEN_H - (int)BOTTOM_BAR_H;
    DrawRectangle(0, bottomY, SCREEN_W, (int)BOTTOM_BAR_H, PANEL);
    DrawLine(0, bottomY, SCREEN_W, bottomY, BORDER);

    DrawCircle(34, bottomY + 22, 5.0f, app.statusColor);
    drawText(app.status, 48.0f, bottomY + 11.0f, 18.0f, TEXT);

    drawText("F5: rebuild all   |   Esc: quit   |   Mouse wheel: scroll",
             24.0f, bottomY + 40.0f, 13.0f, MUTED);

    int ready = countTargets(TargetState::Success);
    string countText = to_string(ready) + " / " + to_string(app.targets.size()) +
                       " executables ready";
    drawText(countText, SCREEN_W - measureText(countText, 14.0f, true) - 24.0f,
             bottomY + 15.0f, 14.0f, PROBE, true);
}

static void draw() {
    ClearBackground(BG);
    drawDotGrid();
    drawTopBar();
    drawProgramArea();
    drawFooter();
    drawBottomBar();
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

static void updateScrolling() {
    float dt = GetFrameTime();
    Vector2 mouse = GetMousePosition();
    float limit = maxScroll();

    if (pointInRectangle(mouse, viewportRect()) && !app.scrollbarDragging) {
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f) {
            app.scrollTarget -= wheel * 90.0f;
        }
    }

    if (IsKeyPressed(KEY_PAGE_DOWN)) {
        app.scrollTarget += VIEWPORT_H * 0.8f;
    }
    if (IsKeyPressed(KEY_PAGE_UP)) {
        app.scrollTarget -= VIEWPORT_H * 0.8f;
    }
    if (IsKeyPressed(KEY_HOME)) {
        app.scrollTarget = 0.0f;
    }
    if (IsKeyPressed(KEY_END)) {
        app.scrollTarget = limit;
    }

    Rectangle track = scrollbarTrack();
    Rectangle thumb = scrollbarThumb();
    if (limit > 0.0f) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (pointInRectangle(mouse, thumb)) {
                app.scrollbarDragging = true;
                app.scrollbarDragOffset = mouse.y - thumb.y;
            } else if (pointInRectangle(mouse, track)) {
                float usable = VIEWPORT_H - thumb.height;
                if (usable > 0.0f) {
                    float t = (mouse.y - VIEWPORT_Y - thumb.height / 2.0f) / usable;
                    app.scrollTarget = clampf(t, 0.0f, 1.0f) * limit;
                }
            }
        }

        if (app.scrollbarDragging) {
            if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
                float usable = VIEWPORT_H - thumb.height;
                if (usable > 0.0f) {
                    float t = (mouse.y - VIEWPORT_Y - app.scrollbarDragOffset) / usable;
                    app.scrollTarget = clampf(t, 0.0f, 1.0f) * limit;
                }
            } else {
                app.scrollbarDragging = false;
            }
        }
    }

    app.scrollTarget = clampf(app.scrollTarget, 0.0f, limit);
    app.scrollY += (app.scrollTarget - app.scrollY) * clampf(dt * 18.0f, 0.0f, 1.0f);
    if (fabsf(app.scrollTarget - app.scrollY) < 0.4f) {
        app.scrollY = app.scrollTarget;
    }
    app.scrollY = clampf(app.scrollY, 0.0f, limit);
}

static void update() {
    pollBuild();
    updateScrolling();

    if (IsKeyPressed(KEY_F5) && !app.building) {
        startBuild();
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        app.quit = true;
    }

    if (buttonClicked(rebuildButton()) && !app.building) {
        startBuild();
    }

    Vector2 mouse = GetMousePosition();
    bool pointerInViewport = pointInRectangle(mouse, viewportRect());

    for (int i = 0; i < (int)app.programs.size(); i++) {
        const Program& program = app.programs[i];

        if (pointerInViewport && program.cliTarget >= 0 &&
            app.targets[program.cliTarget].state == TargetState::Success &&
            buttonClicked(cliButtonRect(i))) {
            launchTarget(program.cliTarget, program.name + " CLI");
        }
        if (pointerInViewport && program.guiTarget >= 0 &&
            app.targets[program.guiTarget].state == TargetState::Success &&
            buttonClicked(guiButtonRect(i))) {
            launchTarget(program.guiTarget, program.name + " GUI");
        }
    }

    bool overEnabled = !app.building && buttonHovered(rebuildButton());
    for (int i = 0; i < (int)app.programs.size() && pointerInViewport; i++) {
        const Program& program = app.programs[i];
        if (program.cliTarget >= 0 &&
            app.targets[program.cliTarget].state == TargetState::Success &&
            buttonHovered(cliButtonRect(i))) {
            overEnabled = true;
        }
        if (program.guiTarget >= 0 &&
            app.targets[program.guiTarget].state == TargetState::Success &&
            buttonHovered(guiButtonRect(i))) {
            overEnabled = true;
        }
    }
    if (maxScroll() > 0.0f && buttonHovered(scrollbarTrack())) {
        overEnabled = true;
    }
    SetMouseCursor(overEnabled ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);

    if (app.smokeTest && ++app.frame > 30) {
        app.quit = true;
    }
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

int main(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        string argument = argv[i];
        if (argument == "--smoke-test") {
            app.smokeTest = true;
            app.autoBuild = false;
        }
        if (argument == "--no-build") {
            app.autoBuild = false;
        }
    }

    wstring modulePath = platform::modulePath();
    app.launcherDir = fs::path(modulePath).parent_path();
    app.root = app.launcherDir.parent_path();
    app.scriptPath = app.launcherDir / "build_all.ps1";
    app.manifestPath = app.launcherDir / "programs.txt";
    app.statusPath = app.launcherDir / "build" / "status.txt";
    app.logDir = app.launcherDir / "build" / "logs";

    loadManifest();
    readStatusFile();

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(SCREEN_W, SCREEN_H, "Project Launcher");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    loadFonts();

    if (app.autoBuild) {
        startBuild();
    } else if (!app.smokeTest) {
        setStatus("Showing the last build status. Press F5 to rebuild.", INFO);
    }

    while (!WindowShouldClose() && !app.quit) {
        update();

        BeginDrawing();
        draw();
        EndDrawing();
    }

    if (app.buildProcess) {
        platform::closeHandle(app.buildProcess);
        app.buildProcess = nullptr;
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
