#include "ExploreScreen.h"
#include "../../core/Theme.h"
#include "../../services/ImageStore.h"
#include "../../models/PhotoPost.h"
#include "../../models/Student.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <string>

ExploreScreen::ExploreScreen(PostManager* posts,
    UserManager* users,
    SocialGraph* graph,
    Account* viewer,
    std::function<void(Post*)> onSelect)
    : postManager(posts),
    userManager(users),
    socialGraph(graph),
    currentUser(viewer),
    searchEngine(users, posts),
    searchBox({ 0, 56, 400, 34 }, "Search @users, roll#, captions, #tags...", false, 60, 14),
    clearSearchBtn({ 0, 56, 56, 34 }, "Clear", ButtonStyle::Secondary, 12),
    scrollView({ 0, 142, 480, 578 }, 35.0f),
    onPostSelected(onSelect) {
    rebuildTrendingTags();
    refreshResults();
}

void ExploreScreen::setCurrentUser(Account* viewer) {
    currentUser = viewer;
    refreshResults();
}

void ExploreScreen::setOnPostSelected(std::function<void(Post*)> callback) {
    onPostSelected = callback;
}

void ExploreScreen::setOnUserSelected(std::function<void(Account*)> callback) {
    onUserSelected = callback;
}

Rectangle ExploreScreen::getContentArea() const {
    float screenW = (float)Theme::getWindowWidth();
    float screenH = (float)Theme::getWindowHeight();
    float colX = (screenW - COLUMN_WIDTH) / 2.0f;
    if (colX < 0.0f) colX = 0.0f;

    float topBarH = 56.0f;
    float bottomBarH = 56.0f;
    float contentH = screenH - topBarH - bottomBarH;
    if (contentH < 140.0f) contentH = 140.0f;

    return { colX, topBarH, COLUMN_WIDTH, contentH };
}

Rectangle ExploreScreen::getGridArea() const {
    Rectangle area = getContentArea();
    float headerOffset = SEARCH_BAR_H + CHIP_BAR_H;
    return {
        area.x,
        area.y + headerOffset,
        area.width,
        std::max(60.0f, area.height - headerOffset)
    };
}

void ExploreScreen::rebuildTrendingTags() {
    trendingTags.clear();
    std::map<std::string, int> tagCounts;

    if (postManager && userManager) {
        std::vector<Post*> publicPosts = postManager->getPublicPosts(*userManager);
        for (Post* post : publicPosts) {
            if (!post) continue;
            const std::string& cap = post->getCaption();
            size_t i = 0;
            while (i < cap.size()) {
                if (cap[i] == '#') {
                    size_t start = i;
                    ++i;
                    while (i < cap.size() && (std::isalnum(static_cast<unsigned char>(cap[i])) || cap[i] == '_')) {
                        ++i;
                    }
                    if (i > start + 1) {
                        std::string tag = cap.substr(start, i - start);
                        for (char& ch : tag) {
                            ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
                        }
                        tagCounts[tag]++;
                    }
                }
                else {
                    ++i;
                }
            }
        }
    }

    std::vector<std::pair<std::string, int>> sortedTags(tagCounts.begin(), tagCounts.end());
    std::sort(sortedTags.begin(), sortedTags.end(),
        [](const auto& a, const auto& b) { return a.second > b.second; });

    for (size_t i = 0; i < sortedTags.size() && trendingTags.size() < 5; ++i) {
        trendingTags.push_back(sortedTags[i].first);
    }

    // Ensure campus default chips appear if few hashtags exist yet
    const char* defaults[] = { "#fastnuces", "#campus", "#oop", "#notice", "#lostfound" };
    for (const char* def : defaults) {
        if (trendingTags.size() >= 5) break;
        if (std::find(trendingTags.begin(), trendingTags.end(), def) == trendingTags.end()) {
            trendingTags.push_back(def);
        }
    }
}

void ExploreScreen::refreshResults() {
    visiblePosts.clear();
    matchedUsers.clear();
    if (!postManager || !userManager) return;

    searchEngine.setManagers(userManager, postManager);

    std::string query = searchBox.getText();
    std::string effectiveQuery = !activeTag.empty() ? activeTag : query;

    if (!query.empty() && activeTag.empty()) {
        matchedUsers = searchEngine.searchUsers(query);
    }

    std::vector<Post*> rawPosts = effectiveQuery.empty()
        ? postManager->getPublicPosts(*userManager)
        : searchEngine.searchPosts(effectiveQuery);

    int viewerId = currentUser ? currentUser->getId() : -1;

    for (Post* post : rawPosts) {
        if (!post) continue;

        if (socialGraph && viewerId != -1) {
            if (!socialGraph->canViewContent(viewerId, post->getAuthorId(), false)) {
                continue;
            }
        }
        visiblePosts.push_back(post);
    }
}

void ExploreScreen::onEnter() {
    scrollView.resetScroll();
    rebuildTrendingTags();
    refreshResults();
}

void ExploreScreen::update() {
    Rectangle area = getContentArea();
    Rectangle gridArea = getGridArea();

    bool hasQuery = !searchBox.getText().empty() || !activeTag.empty();
    float padX = 10.0f;
    float clearW = hasQuery ? 56.0f : 0.0f;
    float gapW = hasQuery ? 6.0f : 0.0f;

    searchBox.setBounds({
        area.x + padX,
        area.y + 7.0f,
        area.width - (padX * 2.0f) - clearW - gapW,
        34.0f
        });
    if (hasQuery) {
        clearSearchBtn.setBounds({
            area.x + area.width - padX - clearW,
            area.y + 7.0f,
            clearW,
            34.0f
            });
    }

    searchBox.update();

    std::string currentText = searchBox.getText();
    if (currentText != lastQuery) {
        lastQuery = currentText;
        if (!currentText.empty()) {
            activeTag.clear();
        }
        scrollView.resetScroll();
    }

    if (hasQuery) {
        clearSearchBtn.update();
        if (clearSearchBtn.isClicked()) {
            searchBox.clear();
            lastQuery.clear();
            activeTag.clear();
            scrollView.resetScroll();
        }
    }

    // Handle #hashtag chip clicks
    Vector2 mouse = GetMousePosition();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        float chipX = area.x + 10.0f;
        float chipY = area.y + SEARCH_BAR_H + 5.0f;
        float chipH = 26.0f;

        for (const std::string& tag : trendingTags) {
            Vector2 ts = MeasureTextEx(Theme::appFont, tag.c_str(), 12.0f, 1.0f);
            float chipW = ts.x + 16.0f;
            if (chipX + chipW > area.x + area.width - 8.0f) break;

            Rectangle chipRect = { chipX, chipY, chipW, chipH };
            if (CheckCollisionPointRec(mouse, chipRect)) {
                if (activeTag == tag) {
                    activeTag.clear();
                }
                else {
                    activeTag = tag;
                    searchBox.clear();
                    lastQuery.clear();
                }
                scrollView.resetScroll();
                break;
            }
            chipX += chipW + 6.0f;
        }
    }

    refreshResults();

    // Calculate scrollable height (matched user cards + post grid)
    float usersSectionH = matchedUsers.empty()
        ? 0.0f
        : (static_cast<float>(matchedUsers.size()) * (USER_ROW_H + 6.0f) + 10.0f);

    float tileSize = (COLUMN_WIDTH - (COLUMNS - 1) * GAP) / (float)COLUMNS;
    int totalRows = ((int)visiblePosts.size() + COLUMNS - 1) / COLUMNS;
    float gridHeight = totalRows * tileSize + (totalRows > 0 ? (totalRows - 1) * GAP : 0.0f);

    scrollView.setBounds(gridArea);
    scrollView.setContentHeight(usersSectionH + gridHeight + 8.0f);
    scrollView.update();

    if (CheckCollisionPointRec(mouse, gridArea) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        float offset = scrollView.getScrollOffset();

        // Check matched user card clicks
        if (!matchedUsers.empty()) {
            float userY = gridArea.y + 4.0f - offset;
            for (Account* acc : matchedUsers) {
                Rectangle cardRect = { gridArea.x + 10.0f, userY, gridArea.width - 20.0f, USER_ROW_H };
                if (CheckCollisionPointRec(mouse, cardRect)) {
                    if (onUserSelected) {
                        onUserSelected(acc);
                    }
                    return;
                }
                userY += USER_ROW_H + 6.0f;
            }
        }

        // Check post grid tile clicks
        float gridStartY = gridArea.y + usersSectionH - offset;
        for (int i = 0; i < (int)visiblePosts.size(); i++) {
            int row = i / COLUMNS;
            int col = i % COLUMNS;

            Rectangle tileRect = {
                gridArea.x + col * (tileSize + GAP),
                gridStartY + row * (tileSize + GAP),
                tileSize,
                tileSize
            };

            if (CheckCollisionPointRec(mouse, tileRect)) {
                if (onPostSelected) {
                    onPostSelected(visiblePosts[i]);
                }
                break;
            }
        }
    }
}

void ExploreScreen::drawUserCard(Account* acc, Rectangle cardRect, bool isHovered) const {
    if (!acc) return;

    DrawRectangleRounded(cardRect, 0.2f, 6, isHovered ? Theme::surfaceHover() : Theme::surface());
    DrawRectangleRoundedLinesEx(cardRect, 0.2f, 6, 1.0f, Theme::border());

    char initial[2] = { acc->getDisplayName().empty() ? '?' : static_cast<char>(std::toupper(acc->getDisplayName()[0])), '\0' };
    Vector2 center = { cardRect.x + 26.0f, cardRect.y + cardRect.height * 0.5f };
    DrawCircleV(center, 18.0f, Theme::accent());
    Vector2 initSize = MeasureTextEx(Theme::appFont, initial, 15.0f, 1.0f);
    DrawTextEx(Theme::appFont, initial, { center.x - initSize.x * 0.5f, center.y - initSize.y * 0.5f }, 15.0f, 1.0f, WHITE);

    std::string title = acc->getDisplayName() + "  [" + acc->getBadgeLabel() + "]";
    DrawTextEx(Theme::appFont, title.c_str(), { cardRect.x + 54.0f, cardRect.y + 8.0f }, 14.0f, 1.0f, Theme::primaryText());

    std::string sub = "@" + acc->getUsername();
    if (acc->getType() == AccountType::Student) {
        const Student* stu = dynamic_cast<const Student*>(acc);
        if (stu) {
            sub += "  |  " + stu->getRollNumber().toString();
        }
    }
    DrawTextEx(Theme::appFont, sub.c_str(), { cardRect.x + 54.0f, cardRect.y + 28.0f }, 12.0f, 1.0f, Theme::secondaryText());
}

void ExploreScreen::drawTile(Post* post, Rectangle tileRect, bool isHovered) const {
    PostType type = post->getPostType();

    Color tileBg = Theme::surface();
    const char* typeBadge = "POST";

    if (type == PostType::Photo || type == PostType::Carousel) {
        tileBg = Theme::isDark() ? Color{ 44, 52, 68, 255 } : Color{ 218, 226, 240, 255 };
        typeBadge = (type == PostType::Carousel) ? "ALBUM" : "PHOTO";
    }
    else if (type == PostType::Poll) {
        tileBg = Theme::isDark() ? Color{ 58, 44, 74, 255 } : Color{ 235, 224, 248, 255 };
        typeBadge = "POLL";
    }
    else if (type == PostType::Text) {
        tileBg = Theme::isDark() ? Color{ 38, 60, 56, 255 } : Color{ 220, 242, 236, 255 };
        typeBadge = "TEXT";
    }
    else if (type == PostType::Notice) {
        tileBg = Theme::isDark() ? Color{ 72, 54, 36, 255 } : Color{ 252, 236, 214, 255 };
        typeBadge = "NOTICE";
    }
    else if (type == PostType::LostFound) {
        tileBg = Theme::isDark() ? Color{ 70, 42, 46, 255 } : Color{ 250, 222, 226, 255 };
        typeBadge = "LOST/FOUND";
    }

    DrawRectangleRec(tileRect, tileBg);

    bool drewPhoto = false;
    if (type == PostType::Photo) {
        PhotoPost* photo = dynamic_cast<PhotoPost*>(post);
        if (photo && !photo->getImagePath().empty()) {
            Texture2D tex = ImageStore::getTexture(photo->getImagePath());
            if (tex.id > 0) {
                float side = (float)std::min(tex.width, tex.height);
                Rectangle src = {
                    (tex.width - side) / 2.0f,
                    (tex.height - side) / 2.0f,
                    side,
                    side
                };
                DrawTexturePro(tex, src, tileRect, { 0, 0 }, 0.0f, WHITE);
                drewPhoto = true;
            }
        }
    }

    float badgeFontSize = 11.0f;
    Vector2 badgeTextSize = MeasureTextEx(Theme::appFont, typeBadge, badgeFontSize, 1.0f);
    Rectangle badgeRect = {
        tileRect.x + tileRect.width - badgeTextSize.x - 14.0f,
        tileRect.y + 6.0f,
        badgeTextSize.x + 10.0f,
        badgeTextSize.y + 4.0f
    };
    DrawRectangleRounded(badgeRect, 0.4f, 6, Fade(BLACK, 0.45f));
    DrawTextEx(Theme::appFont, typeBadge, { badgeRect.x + 5.0f, badgeRect.y + 2.0f }, badgeFontSize, 1.0f, WHITE);

    if (!drewPhoto) {
        std::string snippet = post->getCaption();
        if (snippet.empty()) {
            snippet = (type == PostType::Photo || type == PostType::Carousel) ? "[Photo Post]" : "(No caption)";
        }
        else if (snippet.length() > 42) {
            snippet = snippet.substr(0, 39) + "...";
        }

        float textX = tileRect.x + 10.0f;
        float textY = tileRect.y + 34.0f;
        float fontSize = 14.0f;

        std::string line1 = snippet;
        std::string line2 = "";
        if (snippet.length() > 18) {
            size_t split = snippet.rfind(' ', 18);
            if (split == std::string::npos) split = 18;
            line1 = snippet.substr(0, split);
            line2 = snippet.substr(split + (snippet[split] == ' ' ? 1 : 0));
            if (line2.length() > 20) line2 = line2.substr(0, 17) + "...";
        }

        DrawTextEx(Theme::appFont, line1.c_str(), { textX, textY }, fontSize, 1.0f, Theme::primaryText());
        if (!line2.empty()) {
            DrawTextEx(Theme::appFont, line2.c_str(), { textX, textY + 18.0f }, fontSize, 1.0f, Theme::primaryText());
        }
    }

    std::string likesLabel = std::to_string(post->getLikeCount()) + " likes";
    if (drewPhoto) {
        Rectangle footerRect = { tileRect.x, tileRect.y + tileRect.height - 26.0f, tileRect.width, 26.0f };
        DrawRectangleRec(footerRect, Fade(BLACK, 0.45f));
        DrawTextEx(Theme::appFont, likesLabel.c_str(), { tileRect.x + 10.0f, tileRect.y + tileRect.height - 20.0f }, 12.0f, 1.0f, WHITE);
    }
    else {
        DrawTextEx(Theme::appFont, likesLabel.c_str(), { tileRect.x + 10.0f, tileRect.y + tileRect.height - 22.0f }, 12.0f, 1.0f, Theme::secondaryText());
    }

    if (isHovered) {
        DrawRectangleRec(tileRect, Fade(BLACK, 0.18f));
        DrawRectangleLinesEx(tileRect, 2.0f, Theme::accent());
    }
}

void ExploreScreen::draw() const {
    Rectangle area = getContentArea();
    Rectangle gridArea = getGridArea();
    DrawRectangleRec(area, Theme::background());

    // Top search bar & #hashtag chips header
    Rectangle topHeader = { area.x, area.y, area.width, SEARCH_BAR_H + CHIP_BAR_H };
    DrawRectangleRec(topHeader, Theme::surface());
    DrawLineEx(
        { topHeader.x, topHeader.y + topHeader.height },
        { topHeader.x + topHeader.width, topHeader.y + topHeader.height },
        1.0f,
        Theme::border()
    );

    searchBox.draw();
    bool hasQuery = !searchBox.getText().empty() || !activeTag.empty();
    if (hasQuery) {
        clearSearchBtn.draw();
    }

    // Draw #hashtag filter chips
    Vector2 mouse = GetMousePosition();
    float chipX = area.x + 10.0f;
    float chipY = area.y + SEARCH_BAR_H + 5.0f;
    float chipH = 26.0f;

    for (const std::string& tag : trendingTags) {
        Vector2 ts = MeasureTextEx(Theme::appFont, tag.c_str(), 12.0f, 1.0f);
        float chipW = ts.x + 16.0f;
        if (chipX + chipW > area.x + area.width - 8.0f) break;

        Rectangle chipRect = { chipX, chipY, chipW, chipH };
        bool selected = (activeTag == tag);
        bool hovered = CheckCollisionPointRec(mouse, chipRect);

        Color bg = selected ? Theme::accent() : (hovered ? Theme::surfaceHover() : Theme::background());
        Color txt = selected ? WHITE : Theme::primaryText();

        DrawRectangleRounded(chipRect, 0.5f, 8, bg);
        DrawRectangleRoundedLinesEx(chipRect, 0.5f, 8, 1.0f, selected ? Theme::accent() : Theme::border());
        DrawTextEx(Theme::appFont, tag.c_str(), { chipRect.x + 8.0f, chipRect.y + 6.0f }, 12.0f, 1.0f, txt);

        chipX += chipW + 6.0f;
    }

    if (visiblePosts.empty() && matchedUsers.empty()) {
        const char* emptyMsg = hasQuery
            ? "No matching users or posts found"
            : "No public posts to explore yet";
        Vector2 msgSize = MeasureTextEx(Theme::appFont, emptyMsg, 16.0f, 1.0f);
        DrawTextEx(Theme::appFont,
            emptyMsg,
            { gridArea.x + (gridArea.width - msgSize.x) / 2.0f, gridArea.y + gridArea.height / 2.0f - msgSize.y / 2.0f },
            16.0f,
            1.0f,
            Theme::secondaryText());
        return;
    }

    float offset = scrollView.getScrollOffset();
    bool mouseInGrid = CheckCollisionPointRec(mouse, gridArea);

    scrollView.beginClip();

    float usersSectionH = 0.0f;
    if (!matchedUsers.empty()) {
        float userY = gridArea.y + 4.0f - offset;
        for (Account* acc : matchedUsers) {
            Rectangle cardRect = { gridArea.x + 10.0f, userY, gridArea.width - 20.0f, USER_ROW_H };
            if (cardRect.y + cardRect.height >= gridArea.y && cardRect.y <= gridArea.y + gridArea.height) {
                bool isHovered = mouseInGrid && CheckCollisionPointRec(mouse, cardRect);
                drawUserCard(acc, cardRect, isHovered);
            }
            userY += USER_ROW_H + 6.0f;
        }
        usersSectionH = static_cast<float>(matchedUsers.size()) * (USER_ROW_H + 6.0f) + 10.0f;
    }

    float tileSize = (COLUMN_WIDTH - (COLUMNS - 1) * GAP) / (float)COLUMNS;
    float gridStartY = gridArea.y + usersSectionH - offset;

    for (int i = 0; i < (int)visiblePosts.size(); i++) {
        int row = i / COLUMNS;
        int col = i % COLUMNS;

        Rectangle tileRect = {
            gridArea.x + col * (tileSize + GAP),
            gridStartY + row * (tileSize + GAP),
            tileSize,
            tileSize
        };

        if (tileRect.y + tileRect.height < gridArea.y || tileRect.y > gridArea.y + gridArea.height) {
            continue;
        }

        bool isHovered = mouseInGrid && CheckCollisionPointRec(mouse, tileRect);
        drawTile(visiblePosts[i], tileRect, isHovered);
    }

    scrollView.endClip();
    scrollView.draw();
}