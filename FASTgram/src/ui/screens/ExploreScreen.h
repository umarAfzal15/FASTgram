#pragma once
#include "Screen.h"
#include "../Widgets/ScrollView.h"
#include "../Widgets/TextBox.h"
#include "../Widgets/Button.h"
#include "../../services/PostManager.h"
#include "../../services/UserManager.h"
#include "../../services/SearchEngine.h"
#include "../../models/SocialGraph.h"
#include "../../models/Account.h"
#include "raylib.h"
#include <string>
#include <vector>
#include <functional>

class ExploreScreen : public Screen {
private:
    PostManager* postManager;
    UserManager* userManager;
    SocialGraph* socialGraph;
    Account* currentUser;
    SearchEngine searchEngine;

    TextBox searchBox;
    Button clearSearchBtn;
    ScrollView scrollView;

    std::vector<std::string> trendingTags;
    std::string activeTag;
    std::string lastQuery;

    std::vector<Account*> matchedUsers;
    std::vector<Post*> visiblePosts;

    std::function<void(Post*)> onPostSelected;
    std::function<void(Account*)> onUserSelected;

    static constexpr float COLUMN_WIDTH = 480.0f;
    static constexpr float GAP = 4.0f;
    static constexpr int COLUMNS = 3;
    static constexpr float SEARCH_BAR_H = 48.0f;
    static constexpr float CHIP_BAR_H = 38.0f;
    static constexpr float USER_ROW_H = 54.0f;

    Rectangle getContentArea() const;
    Rectangle getGridArea() const;
    void rebuildTrendingTags();
    void refreshResults();
    void drawUserCard(Account* acc, Rectangle cardRect, bool isHovered) const;
    void drawTile(Post* post, Rectangle tileRect, bool isHovered) const;

public:
    ExploreScreen(PostManager* posts = nullptr,
        UserManager* users = nullptr,
        SocialGraph* graph = nullptr,
        Account* viewer = nullptr,
        std::function<void(Post*)> onSelect = nullptr);

    void setCurrentUser(Account* viewer);
    void setOnPostSelected(std::function<void(Post*)> callback);
    void setOnUserSelected(std::function<void(Account*)> callback);

    void onEnter() override;
    void update() override;
    void draw() const override;
};