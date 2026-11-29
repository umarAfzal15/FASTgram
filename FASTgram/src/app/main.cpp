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
#include "../models/SocialGraph.h"
#include "../models/Comment.h"
#include "../models/Group.h"
#include "../models/TextPost.h"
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
    void runDay6SelfTest() {
        namespace fs = std::filesystem;
        const std::string testDir = "data_day6_test";
        fs::remove_all(testDir);

        // Test 1: Missing users.dat -> clean startup with allOk = true (seeder handles empty state)
        {
            UserManager users;
            SocialGraph graph;
            PostManager posts;
            std::vector<Comment*> comments;
            std::vector<Group*> groups;
            ChatManager chats(999);
            NotificationManager notifs;

            FileManager fm(testDir, users, graph, posts, comments, groups, chats, notifs);
            StartupReport report = fm.verifyAndLoadAll();
            assert(report.allOk == true);
            assert(users.getAllAccounts().empty());
        }

        int savedPostId = -1;
        int savedMsgId = -1;
        int targetDeleteUserId = -1;

        // Populate full 7-file dataset and saveAll()
        {
            UserManager users;
            users.registerStudent("ali_khan", "Ali Khan", "Pass1234", "24I-0123");
            users.registerStudent("sara_dev", "Sara Dev", "Pass1234", "24I-0456");
            Account* ali = users.findByUsername("ali_khan");
            Account* sara = users.findByUsername("sara_dev");
            assert(ali != nullptr && sara != nullptr);
            targetDeleteUserId = sara->getId();

            SocialGraph graph;
            graph.follow(ali->getId(), sara->getId(), false);
            graph.follow(sara->getId(), ali->getId(), false);

            PostManager posts;
            Post* p1 = new TextPost(ali->getId(), "Hello #FASTgram campus!");
            Post* p2 = new TextPost(sara->getId(), "Studying #OOP for finals");
            p1->toggleLike(sara->getId());
            posts.addPost(p1);
            posts.addPost(p2);
            savedPostId = p2->getId();

            std::vector<Comment*> comments;
            comments.push_back(new Comment(1, sara->getId(), "Great post!", "2026-11-30 01:00"));

            std::vector<Group*> groups;
            Group* soc = new Group(1, "FAST Computing Society", "Official CS society", true, ali->getId());
            soc->addMember(sara->getId(), GroupRole::Member);
            groups.push_back(soc);

            ChatManager chats(999);
            chats.sendTextMessage(ali->getId(), sara->getId(), "2026-11-30 01:05", "Hey Sara!");
            savedMsgId = chats.getAllMessages().back()->getId();

            NotificationManager notifs;
            notifs.addNotification(new LikeNotification(1, ali->getId(), sara->getId(), p1->getId(), "liked your post", "2026-11-30 01:06"));
            notifs.addNotification(new FollowNotification(2, ali->getId(), sara->getId(), "started following you", "2026-11-30 01:07"));

            FileManager fm(testDir, users, graph, posts, comments, groups, chats, notifs);
            bool saved = fm.saveAll();
            assert(saved == true);
            assert(fm.auditDanglingIds(999).empty());

            for (Comment* c : comments) delete c;
            for (Group* g : groups) delete g;
        }

        // Test 4 & Test 5: Restart -> verifyAndLoadAll() reloads everything & new IDs do not collide
        {
            UserManager users;
            SocialGraph graph;
            PostManager posts;
            std::vector<Comment*> comments;
            std::vector<Group*> groups;
            ChatManager chats(999);
            NotificationManager notifs;

            FileManager fm(testDir, users, graph, posts, comments, groups, chats, notifs);
            StartupReport report = fm.verifyAndLoadAll();
            assert(report.allOk == true);
            assert(users.getAllAccounts().size() == 2);
            assert(posts.getAllPosts().size() == 2);
            assert(comments.size() == 1);
            assert(groups.size() == 1);
            assert(chats.getAllMessages().size() == 1);
            assert(notifs.getTotalCount() == 2);

            Account* ali = users.findByUsername("ali_khan");
            Account* sara = users.findByUsername("sara_dev");

            // Create new post & message after restart: IDs must exceed loaded IDs
            Post* p3 = new TextPost(ali->getId(), "Fresh post after restart");
            assert(p3->getId() > savedPostId);
            posts.addPost(p3);

            chats.sendTextMessage(sara->getId(), ali->getId(), "2026-11-30 01:15", "New message after restart");
            assert(chats.getAllMessages().back()->getId() > savedMsgId);

            // Test 6: Cascade delete account -> zero dangling IDs across all managers
            bool deleted = users.deleteAccount(targetDeleteUserId, posts, comments, graph, groups, chats, notifs);
            assert(deleted == true);
            assert(users.findById(targetDeleteUserId) == nullptr);
            assert(graph.getFollowerCount(ali->getId()) == 0);
            assert(comments.empty());
            assert(groups[0]->getMemberCount() == 1);
            assert(chats.getAllMessages().empty());
            assert(notifs.getTotalCount() == 0);
            assert(fm.auditDanglingIds(999).empty());

            for (Comment* c : comments) delete c;
            for (Group* g : groups) delete g;
        }

        // Test 2 & Test 3: Cut messages.dat in half & corrupt first byte of groups.dat
        {
            const fs::path msgFile = fs::path(testDir) / "messages.dat";
            auto origSize = fs::file_size(msgFile);
            fs::resize_file(msgFile, origSize / 2);

            const fs::path grpFile = fs::path(testDir) / "groups.dat";
            std::fstream grpStream(grpFile, std::ios::in | std::ios::out | std::ios::binary);
            char badByte = 'X';
            grpStream.seekp(0);
            grpStream.write(&badByte, 1);
            grpStream.close();

            UserManager users;
            SocialGraph graph;
            PostManager posts;
            std::vector<Comment*> comments;
            std::vector<Group*> groups;
            ChatManager chats(999);
            NotificationManager notifs;

            FileManager fm(testDir, users, graph, posts, comments, groups, chats, notifs);
            StartupReport report = fm.verifyAndLoadAll();
            assert(report.allOk == false);
            assert(report.problems.size() == 2);
            assert(!report.summary().empty());
            assert(fs::exists(fs::path(testDir) / "messages.dat.corrupt"));
            assert(fs::exists(fs::path(testDir) / "groups.dat.corrupt"));
            // Valid files (users, posts, comments) still loaded without crashing
            assert(users.getAllAccounts().size() == 2);
            assert(posts.getAllPosts().size() == 2);

            for (Comment* c : comments) delete c;
            for (Group* g : groups) delete g;
        }

        fs::remove_all(testDir);
        Logger::log("Day 6 self-test passed (integrity checks, .corrupt quarantine, ID bumps, cascade audit)");
    }
}

int main() {
    runDay6SelfTest();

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
    SocialGraph socialGraph;
    PostManager postManager;
    std::vector<Comment*> comments;
    std::vector<Group*> groups;
    ChatManager chatManager;
    NotificationManager notificationManager;

    FileManager fileManager("data", userManager, socialGraph, postManager, comments, groups, chatManager, notificationManager);
    StartupReport startupReport = fileManager.verifyAndLoadAll();
    if (!startupReport.allOk) {
        Logger::log("Startup recovery notice: " + startupReport.summary());
    }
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

    fileManager.saveAll();

    for (Comment* c : comments) {
        delete c;
    }
    comments.clear();

    for (Group* g : groups) {
        delete g;
    }
    groups.clear();

    UnloadFont(fontTitle);
    CloseWindow();

    return 0;
}