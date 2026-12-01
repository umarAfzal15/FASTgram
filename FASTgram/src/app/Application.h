#pragma once

#include "raylib.h"
#include <string>
#include <vector>

#include "../ui/screens/ScreenManager.h"
#include "../ui/screens/LoginScreen.h"
#include "../core/Session.h"
#include "../core/Theme.h"
#include "../services/FileManager.h"
#include "../services/UserManager.h"
#include "../models/SocialGraph.h"
#include "../models/Comment.h"

class Application {
private:
    static constexpr int DEFAULT_WIDTH = 480;
    static constexpr int DEFAULT_HEIGHT = 820;
    static constexpr int MIN_WIDTH = 360;
    static constexpr int MIN_HEIGHT = 640;
    static constexpr float COLUMN_MAX_WIDTH = 480.0f;

    std::string dataDir;
    bool running;
    bool showHelpOverlay;

    Font fontTitle;
    bool fontLoaded;

    UserManager userManager;
    FileManager fileManager;
    Session session;
    ScreenManager screenManager;
    SocialGraph socialGraph;
    std::vector<Comment*> comments;

    void initWindow();
    void loadStartupData();
    void saveShutdownData();
    void handleGlobalShortcuts();
    void update();
    void draw() const;
    void drawShortcutOverlay() const;

public:
    explicit Application(const std::string& dataDirectory = "data");
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    int run();
    void quit();
};