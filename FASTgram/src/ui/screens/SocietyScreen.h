#pragma once
#include "raylib.h"
#include "Screen.h"
#include "../Widgets/ScrollView.h"
#include "../Widgets/Button.h"
#include "../Widgets/Avatar.h"
#include "../../models/Group.h"
#include "../../models/Account.h"
#include "../../models/Post.h"
#include "../../models/NoticePost.h"
#include "../../services/PostManager.h"
#include "../../services/UserManager.h"
#include <string>
#include <vector>

class MainShellScreen;

class SocietyScreen : public Screen {
private:
    MainShellScreen* mainShell;
    Group* societyGroup;
    PostManager* postManager;
    UserManager* userManager;
    Account* currentUser;

    ScrollView scrollView;
    Button backBtn;
    Button joinLeaveBtn;

    Rectangle areaBounds;
    Rectangle headerCardBounds;
    Rectangle feedBounds;

    std::string makeInitials(const std::string& name) const;
    void updateLayout();
    void updateActionButtonState();
    void rebuildFeedHeight();

    void handleFeedClicks();
    void drawSocietyHeader() const;
    void drawPostCard(const Post* post, Rectangle cardRect) const;
    void drawEmptyState() const;

public:
    SocietyScreen(MainShellScreen* shell,
        Group* society,
        PostManager* postMgr,
        UserManager* userMgr,
        Account* user);
    ~SocietyScreen() override = default;

    void onEnter() override;
    void onExit() override;
    void update() override;
    void draw() const override;
};