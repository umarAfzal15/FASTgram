#include "Application.h"
#include "../core/Logger.h"
#include "../services/ImageStore.h"
#include <algorithm>

Application::Application(const std::string& dataDirectory)
    : dataDir(dataDirectory),
    running(true),
    showHelpOverlay(false),
    fontTitle{ 0 },
    fontLoaded(false),
    fileManager(dataDirectory) {
}

Application::~Application() {
    for (Comment* c : comments) {
        delete c;
    }
    comments.clear();
}

void Application::initWindow() {
    Theme::loadConfig();

    int initW = (Theme::getWindowWidth() >= MIN_WIDTH) ? Theme::getWindowWidth() : DEFAULT_WIDTH;
    int initH = (Theme::getWindowHeight() >= MIN_HEIGHT) ? Theme::getWindowHeight() : DEFAULT_HEIGHT;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(initW, initH, "FASTgram");
    SetWindowMinSize(MIN_WIDTH, MIN_HEIGHT);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    Theme::setWindowSize(initW, initH);

    fontTitle = LoadFontEx("resources/fonts/LexendDeca.ttf", 50, nullptr, 0);
    if (fontTitle.texture.id != 0) {
        SetTextureFilter(fontTitle.texture, TEXTURE_FILTER_BILINEAR);
        Theme::appFont = fontTitle;
        fontLoaded = true;
    }
}

void Application::loadStartupData() {
    fileManager.loadUsers(userManager);
    fileManager.loadComments(comments);
    fileManager.loadSocialGraph(socialGraph);
    Logger::log("Application started");

    screenManager.setScreen(
        new LoginScreen(&screenManager, &userManager, &fileManager, GetScreenWidth(), GetScreenHeight())
    );
}

void Application::saveShutdownData() {
    fileManager.saveUsers(userManager);
    fileManager.saveComments(comments);
    fileManager.saveSocialGraph(socialGraph);
    Theme::saveConfig(GetScreenWidth(), GetScreenHeight());
    ImageStore::clearAll();
    Logger::log("Shutting down FASTgram");
}

void Application::handleGlobalShortcuts() {
    if (IsKeyPressed(KEY_F1)) {
        showHelpOverlay = !showHelpOverlay;
    }

    if (IsKeyPressed(KEY_F11)) {
        ToggleFullscreen();
        Theme::setWindowSize(GetScreenWidth(), GetScreenHeight());
    }

    if (IsKeyPressed(KEY_ESCAPE)) {
        if (showHelpOverlay) {
            showHelpOverlay = false;
            return;
        }
    }
}

void Application::update() {
    if (IsWindowResized() && !IsWindowFullscreen()) {
        int w = std::max(MIN_WIDTH, GetScreenWidth());
        int h = std::max(MIN_HEIGHT, GetScreenHeight());
        Theme::setWindowSize(w, h);
    }

    handleGlobalShortcuts();
    screenManager.update();
}

void Application::drawShortcutOverlay() const {
    if (!showHelpOverlay) {
        return;
    }

    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    DrawRectangle(0, 0, sw, sh, Color{ 0, 0, 0, 175 });

    float boxW = std::min(400.0f, static_cast<float>(sw) - 32.0f);
    float boxH = 240.0f;
    Rectangle panel = {
        (static_cast<float>(sw) - boxW) * 0.5f,
        (static_cast<float>(sh) - boxH) * 0.5f,
        boxW,
        boxH
    };

    DrawRectangleRounded(panel, 0.08f, 8, Theme::surface());
    DrawRectangleRoundedLinesEx(panel, 0.08f, 8, 1.5f, Theme::accent());

    float x = panel.x + 20.0f;
    float y = panel.y + 18.0f;
    DrawTextEx(Theme::appFont, "Shortcuts & Layout Guide", { x, y }, 18.0f, 1.0f, Theme::primaryText());
    y += 34.0f;

    const char* lines[] = {
        "Esc       : Close overlay / go back",
        "F11       : Toggle fullscreen",
        "F1        : Toggle this shortcut overlay",
        "Viewport  : Centered column up to 480px"
    };

    for (const char* line : lines) {
        DrawTextEx(Theme::appFont, line, { x, y }, 14.0f, 1.0f, Theme::secondaryText());
        y += 28.0f;
    }

    DrawTextEx(Theme::appFont, "Press F1 or Esc to close", { x, panel.y + panel.height - 30.0f }, 12.0f, 1.0f, Theme::accent());
}

void Application::draw() const {
    BeginDrawing();
    ClearBackground(Theme::outerBackground());

    float windowW = static_cast<float>(GetScreenWidth());
    float windowH = static_cast<float>(GetScreenHeight());
    float appWidth = (windowW < COLUMN_MAX_WIDTH) ? windowW : COLUMN_MAX_WIDTH;
    float appX = (windowW - appWidth) * 0.5f;

    Rectangle appColumn = { appX, 0.0f, appWidth, windowH };
    DrawRectangleRec(appColumn, Theme::background());

    if (windowW > COLUMN_MAX_WIDTH) {
        DrawRectangleLinesEx(appColumn, 1.0f, Theme::border());
    }

    screenManager.draw();
    drawShortcutOverlay();

    EndDrawing();
}

int Application::run() {
    initWindow();
    loadStartupData();

    while (running && !WindowShouldClose()) {
        update();
        draw();
    }

    saveShutdownData();

    if (fontLoaded) {
        UnloadFont(fontTitle);
        fontLoaded = false;
    }

    CloseWindow();
    return 0;
}

void Application::quit() {
    running = false;
}