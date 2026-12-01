#pragma once
#include "raylib.h"
#include "Screen.h"
#include "../Widgets/ScrollView.h"
#include "../Widgets/Button.h"
#include "../../models/Account.h"
#include "../../models/NoticePost.h"
#include "../../models/LostFoundPost.h"
#include "../../models/Group.h"
#include "../../services/PostManager.h"
#include "../../services/UserManager.h"
#include <vector>
#include <string>

class MainShellScreen;

enum class CampusTab {
    Notices = 0,
    LostAndFound = 1,
    StudyGroups = 2
};

class CampusScreen : public Screen {
private:
    // Dependencies (non-owning pointers)
    MainShellScreen* mainShell;
    PostManager* postManager;
    UserManager* userManager;
    Account* currentUser;
    std::vector<Group*>* studyGroups;

    // UI Components
    ScrollView scrollView;
    Button noticesTabBtn;
    Button lostFoundTabBtn;
    Button studyGroupsTabBtn;

    // Tab & Layout Bounds
    CampusTab activeTab;
    Rectangle headerBounds;
    Rectangle tabBarBounds;
    Rectangle listBounds;

    // Internal Helper Methods
    void updateLayout();
    void updateTabButtonStyles();
    void rebuildContentHeight();

    void handleTabInput();
    void handleNoticesInput();
    void handleLostFoundInput();
    void handleStudyGroupsInput();

    void drawHeaderAndTabs() const;
    void drawNoticesTab() const;
    void drawLostFoundTab() const;
    void drawStudyGroupsTab() const;
    void drawEmptyState(const char* message) const;

public:
    CampusScreen(MainShellScreen* shell,
        PostManager* postMgr,
        UserManager* userMgr,
        Account* user,
        std::vector<Group*>* groups = nullptr);
    ~CampusScreen() override = default;

    void setActiveTab(CampusTab tab);

    // Lifecycle Methods (inherited from Screen)
    void onEnter() override;
    void onExit() override;
    void update() override;
    void draw() const override;
};