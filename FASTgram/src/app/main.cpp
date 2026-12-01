<<<<<<< HEAD
#include "raylib.h"
#include "../src/core/Theme.h"
#include "../src/core/Logger.h"
#include "../src/core/Exceptions.h"
#include "../services/UserManager.h"
#include "../services/PostManager.h"
#include "../services/ChatManager.h"
#include "../services/NotificationManager.h"
#include "../services/SearchEngine.h"
#include "../services/FileManager.h"
#include "../models/Group.h"
#include "../models/LikeNotification.h"
#include "../models/CommentNotification.h"
#include "../models/FollowNotification.h"
#include "../src/ui/screens/ScreenManager.h"
#include "../src/ui/screens/LoginScreen.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <vector>

namespace {
    void runDay5SelfTest() {
        namespace fs = std::filesystem;
        const std::string testDir = "data_day5_test";
        fs::remove_all(testDir);

        FileManager testFiles(testDir);

        {
            ChatManager outChats(999);
            outChats.sendTextMessage(1, 2, "2026-11-28 10:00", "Hello FAST!");
            outChats.sendPhotoMessage(2, 1, "2026-11-28 10:01", "assets/campus.png");
            outChats.sendSharedPostMessage(1, 2, "2026-11-28 10:02", 42);
            testFiles.saveMessages(outChats);

            ChatManager inChats(999);
            testFiles.loadMessages(inChats);
            assert(inChats.getAllMessages().size() == 3);
            assert(inChats.getAllMessages()[0]->getType() == "TEXT");
            assert(inChats.getAllMessages()[0]->getPreview() == "Hello FAST!");
            assert(inChats.getAllMessages()[1]->getType() == "PHOTO");
            assert(inChats.getAllMessages()[2]->getType() == "SHARED_POST");
        }

        {
            NotificationManager outNotifs;
            outNotifs.addNotification(new LikeNotification(1, 10, 20, 5, "liked your post", "2026-11-28 11:00"));
            outNotifs.addNotification(new CommentNotification(2, 10, 21, 5, 9, "commented on your post", "2026-11-28 11:05"));
            outNotifs.addNotification(new FollowNotification(3, 10, 22, "started following you", "2026-11-28 11:10"));
            testFiles.saveNotifications(outNotifs);

            NotificationManager inNotifs;
            testFiles.loadNotifications(inNotifs);
            assert(inNotifs.getTotalCount() == 3);
            assert(inNotifs.getAt(0)->getIconType() == "heart");
            assert(inNotifs.getAt(1)->getIconType() == "comment");
            assert(inNotifs.getAt(2)->getIconType() == "user");
        }

        {
            std::vector<Group*> outGroups;
            Group* soc = new Group(1, "FAST Computing Society", "Official CS society", true, 10);
            soc->addMember(11, GroupRole::Moderator);
            soc->addMember(12, GroupRole::Member);

            Group* study = new Group(2, "CS2001 OOP Study Group", "Exam prep", false, 15);
            study->addMember(16, GroupRole::Member);

            outGroups.push_back(soc);
            outGroups.push_back(study);
            testFiles.saveGroups(outGroups);

            for (Group* g : outGroups) delete g;
            outGroups.clear();

            std::vector<Group*> inGroups;
            testFiles.loadGroups(inGroups);
            assert(inGroups.size() == 2);
            assert(inGroups[0]->getIsSociety() == true);
            assert(inGroups[0]->getMemberCount() == 3);
            assert(inGroups[0]->getMemberRole(11) == GroupRole::Moderator);
            assert(inGroups[1]->getIsSociety() == false);
            assert(inGroups[1]->hasMember(16) == true);

            for (Group* g : inGroups) delete g;
        }

        {
            const fs::path msgFile = fs::path(testDir) / "messages.dat";
            auto origSize = fs::file_size(msgFile);
            fs::resize_file(msgFile, origSize > 3 ? origSize - 3 : 0);

            ChatManager corruptChats(999);
            bool threwCorrupt = false;
            try {
                testFiles.loadMessages(corruptChats);
            }
            catch (const FileCorruptException&) {
                threwCorrupt = true;
            }
            assert(threwCorrupt);
        }

        {
            UserManager testUsers;
            testUsers.registerStudent("ali_khan", "Ali Khan", "Pass1234", "24I-0123");
            testUsers.registerStudent("bilal_a", "Muhammad Ali", "Pass1234", "24I-0456");

            PostManager testPosts;
            SearchEngine engine(testUsers, testPosts);
            auto userMatches = engine.searchUsers("ali");
            assert(userMatches.size() == 2);
            assert(userMatches[0]->getUsername() == "ali_khan"); 

            auto rollMatches = engine.searchUsers("24I-0456");
            assert(rollMatches.size() == 1);
            assert(rollMatches[0]->getUsername() == "bilal_a");
        }

        fs::remove_all(testDir);
        Logger::log("Day 5 self-test passed (round-trip, corruption check, SearchEngine)");
    }
}

int main() {
    runDay5SelfTest();

    Theme::loadConfig();


    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(Theme::getWindowWidth(), Theme::getWindowHeight(), "FASTgram");
    SetWindowMinSize(360, 640);
    SetExitKey(KEY_NULL); 
    SetTargetFPS(60);

 
    Font fontTitle = LoadFontEx("resources/fonts/LexendDeca.ttf", 50, nullptr, 0);
    SetTextureFilter(fontTitle.texture, TEXTURE_FILTER_BILINEAR);
    Theme::appFont = fontTitle;


    UserManager userManager;
    ChatManager chatManager;
    NotificationManager notificationManager;
    std::vector<Group*> groups;

    FileManager fileManager("data");
    fileManager.loadUsers(userManager);
    fileManager.loadMessages(chatManager);
    fileManager.loadNotifications(notificationManager);
    fileManager.loadGroups(groups);
    Logger::log("Application started");

    ScreenManager screenManager;
    screenManager.setScreen(new LoginScreen(&screenManager, &userManager, &fileManager, GetScreenWidth(), GetScreenHeight()));

    while (!WindowShouldClose()) {
        if (IsKeyPressed(KEY_F11)) {
            ToggleFullscreen();
        }

        screenManager.update();

        BeginDrawing();

       
        ClearBackground(Theme::outerBackground());


        float windowW = (float)GetScreenWidth();
        float windowH = (float)GetScreenHeight();
        float appWidth = (windowW < 480.0f) ? windowW : 480.0f;
        float appX = (windowW - appWidth) / 2.0f;

        Rectangle appColumn = { appX, 0.0f, appWidth, windowH };
        DrawRectangleRec(appColumn, Theme::background());

        if (windowW > 480.0f) {
            DrawRectangleLinesEx(appColumn, 1.0f, Theme::border());
        }

        screenManager.draw();

        EndDrawing();
    }

    
    fileManager.saveUsers(userManager);
    fileManager.saveMessages(chatManager);
    fileManager.saveNotifications(notificationManager);
    fileManager.saveGroups(groups);

    for (Group* g : groups) {
        delete g;
    }
    groups.clear();

    UnloadFont(fontTitle);
    CloseWindow();

    return 0;
=======
#include "Application.h"

int main() {
    Application app("data");
    return app.run();
>>>>>>> origin/main
}