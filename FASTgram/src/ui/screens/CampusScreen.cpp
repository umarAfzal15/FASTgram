#include "CampusScreen.h"
#include "MainShellScreen.h"
#include "../../core/Theme.h"
#include "SocietyScreen.h"

static const float HEADER_HEIGHT = 56.0f;
static const float TAB_BAR_HEIGHT = 44.0f;
static const float CARD_SPACING = 12.0f;
static const float CARD_PAD_X = 16.0f;
static const float NOTICE_CARD_HEIGHT = 112.0f;
static const float LOST_FOUND_CARD_HEIGHT = 124.0f;
static const float GROUP_CARD_HEIGHT = 116.0f;

CampusScreen::CampusScreen(MainShellScreen* shell,
    PostManager* postMgr,
    UserManager* userMgr,
    Account* user,
    std::vector<Group*>* groups)
    : mainShell(shell),
    postManager(postMgr),
    userManager(userMgr),
    currentUser(user),
    studyGroups(groups),
    scrollView({ 0.0f, 100.0f, 600.0f, 640.0f }),
    noticesTabBtn({ 0, 0, 120, 32 }, "Notices", ButtonStyle::Primary, 14),
    lostFoundTabBtn({ 0, 0, 140, 32 }, "Lost & Found", ButtonStyle::Secondary, 14),
    studyGroupsTabBtn({ 0, 0, 140, 32 }, "Study Groups", ButtonStyle::Secondary, 14),
    activeTab(CampusTab::Notices) {
    updateLayout();
    updateTabButtonStyles();
}

void CampusScreen::updateLayout() {

    if (mainShell != nullptr) {
        Rectangle content = mainShell->getContentBounds();
        tabBarBounds = { content.x, content.y, content.width, 48.0f };
        listBounds = { content.x, content.y + 48.0f, content.width, content.height - 48.0f };
        scrollView.setBounds(listBounds);
    }

    Rectangle content = (mainShell != nullptr)
        ? mainShell->getContentBounds()
        : Rectangle{ 0.0f, 60.0f, 600.0f, 680.0f };

    headerBounds = { content.x, content.y, content.width, HEADER_HEIGHT };
    tabBarBounds = { content.x, content.y + HEADER_HEIGHT, content.width, TAB_BAR_HEIGHT };
    listBounds = {
        content.x,
        content.y + HEADER_HEIGHT + TAB_BAR_HEIGHT,
        content.width,
        content.height - HEADER_HEIGHT - TAB_BAR_HEIGHT
    };

    scrollView.setBounds(listBounds);

    float tabGap = 10.0f;
    float tabY = tabBarBounds.y + (tabBarBounds.height - 32.0f) * 0.5f;
    float startX = tabBarBounds.x + CARD_PAD_X;
    float btnWidth = (tabBarBounds.width - (CARD_PAD_X * 2.0f) - (tabGap * 2.0f)) / 3.0f;

    noticesTabBtn.setBounds({ startX, tabY, btnWidth, 32.0f });
    lostFoundTabBtn.setBounds({ startX + btnWidth + tabGap, tabY, btnWidth, 32.0f });
    studyGroupsTabBtn.setBounds({ startX + (btnWidth + tabGap) * 2.0f, tabY, btnWidth, 32.0f });
}

void CampusScreen::updateTabButtonStyles() {
    noticesTabBtn.setStyle(activeTab == CampusTab::Notices ? ButtonStyle::Primary : ButtonStyle::Secondary);
    lostFoundTabBtn.setStyle(activeTab == CampusTab::LostAndFound ? ButtonStyle::Primary : ButtonStyle::Secondary);
    studyGroupsTabBtn.setStyle(activeTab == CampusTab::StudyGroups ? ButtonStyle::Primary : ButtonStyle::Secondary);
}

void CampusScreen::rebuildContentHeight() {
    int count = 0;
    float itemH = NOTICE_CARD_HEIGHT;

    if (activeTab == CampusTab::Notices && postManager != nullptr) {
        itemH = NOTICE_CARD_HEIGHT;
        int total = postManager->getPostCount();
        for (int i = 0; i < total; ++i) {
            Post* post = postManager->getPostByIndex(i);
            if (post != nullptr && post->getPostType() == PostType::Notice) {
                ++count;
            }
        }
    }
    else if (activeTab == CampusTab::LostAndFound && postManager != nullptr) {
        itemH = LOST_FOUND_CARD_HEIGHT;
        int total = postManager->getPostCount();
        for (int i = 0; i < total; ++i) {
            Post* post = postManager->getPostByIndex(i);
            if (post != nullptr && post->getPostType() == PostType::LostFound) {
                ++count;
            }
        }
    }
    else if (activeTab == CampusTab::StudyGroups && studyGroups != nullptr) {
        itemH = GROUP_CARD_HEIGHT;
        for (Group* group : *studyGroups) {
            if (group != nullptr) {
                ++count;
            }
        }
    }

    float totalHeight = (count > 0) ? (count * (itemH + CARD_SPACING) + 12.0f) : 0.0f;
    scrollView.setContentHeight(totalHeight);
    scrollView.resetScroll();
}

void CampusScreen::setActiveTab(CampusTab tab) {
    if (activeTab == tab) {
        return;
    }
    activeTab = tab;
    updateTabButtonStyles();
    rebuildContentHeight();
}

void CampusScreen::onEnter() {
    updateLayout();
    updateTabButtonStyles();
    rebuildContentHeight();
}

void CampusScreen::onExit() {
    scrollView.resetScroll();
}

void CampusScreen::handleTabInput() {
    noticesTabBtn.update();
    lostFoundTabBtn.update();
    studyGroupsTabBtn.update();

    if (noticesTabBtn.isClicked()) {
        setActiveTab(CampusTab::Notices);
    }
    else if (lostFoundTabBtn.isClicked()) {
        setActiveTab(CampusTab::LostAndFound);
    }
    else if (studyGroupsTabBtn.isClicked()) {
        setActiveTab(CampusTab::StudyGroups);
    }
}

void CampusScreen::handleNoticesInput() {
    if (postManager == nullptr || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    Vector2 mousePos = GetMousePosition();
    if (!CheckCollisionPointRec(mousePos, listBounds)) {
        return;
    }

    float cardWidth = listBounds.width - (CARD_PAD_X * 2.0f);
    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();
    int total = postManager->getPostCount();

    // check pinned notices first then regular notices
    for (int pass = 0; pass < 2; ++pass) {
        bool wantPinned = (pass == 0);
        for (int i = total - 1; i >= 0; --i) {
            Post* post = postManager->getPostByIndex(i);
            if (post == nullptr || post->getPostType() != PostType::Notice) {
                continue;
            }
            if (post->getIsPinned() != wantPinned) {
                continue;
            }

            Rectangle cardRect = { listBounds.x + CARD_PAD_X, currentY, cardWidth, NOTICE_CARD_HEIGHT };
            if (CheckCollisionPointRec(mousePos, cardRect) && mainShell != nullptr) {
                mainShell->openPostDetail(post->getId());
                return;
            }

            currentY += NOTICE_CARD_HEIGHT + CARD_SPACING;
        }
    }
}

void CampusScreen::handleLostFoundInput() {
    if (postManager == nullptr || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    Vector2 mousePos = GetMousePosition();
    if (!CheckCollisionPointRec(mousePos, listBounds)) {
        return;
    }

    float cardWidth = listBounds.width - (CARD_PAD_X * 2.0f);
    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();
    int total = postManager->getPostCount();

    for (int i = total - 1; i >= 0; --i) {
        Post* basePost = postManager->getPostByIndex(i);
        if (basePost == nullptr || basePost->getPostType() != PostType::LostFound) {
            continue;
        }

        LostFoundPost* lfPost = static_cast<LostFoundPost*>(basePost);
        Rectangle cardRect = { listBounds.x + CARD_PAD_X, currentY, cardWidth, LOST_FOUND_CARD_HEIGHT };

        bool isOwner = (currentUser != nullptr && lfPost->getAuthorId() == currentUser->getId());
        if (isOwner && !lfPost->isClaimed()) {
            Rectangle claimRect = {
                cardRect.x + cardRect.width - 134.0f,
                cardRect.y + cardRect.height - 40.0f,
                120.0f,
                28.0f
            };
            if (CheckCollisionPointRec(mousePos, claimRect)) {
                lfPost->markClaimed(currentUser->getId());
                return;
            }
        }

        if (CheckCollisionPointRec(mousePos, cardRect) && mainShell != nullptr) {
            mainShell->openPostDetail(lfPost->getId());
            return;
        }

        currentY += LOST_FOUND_CARD_HEIGHT + CARD_SPACING;
    }
}

void CampusScreen::handleStudyGroupsInput() {
    if (studyGroups == nullptr || currentUser == nullptr || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    Vector2 mousePos = GetMousePosition();
    if (!CheckCollisionPointRec(mousePos, listBounds)) {
        return;
    }

    float cardWidth = listBounds.width - (CARD_PAD_X * 2.0f);
    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();
    int userId = currentUser->getId();

    for (Group* group : *studyGroups) {
        if (group == nullptr) {
            continue;
        }

        Rectangle cardRect = { listBounds.x + CARD_PAD_X, currentY, cardWidth, GROUP_CARD_HEIGHT };
        Rectangle actionRect = {
            cardRect.x + cardRect.width - 108.0f,
            cardRect.y + (cardRect.height - 32.0f) * 0.5f,
            92.0f,
            32.0f
        };

        if (CheckCollisionPointRec(mousePos, actionRect)) {
            if (group->isMember(userId)) {
                group->leave(userId);
            }
            else {
                group->join(userId);
            }
            return;
        }

        if (CheckCollisionPointRec(mousePos, cardRect) && mainShell != nullptr) {
            mainShell->pushDetailScreen(new SocietyScreen(mainShell, group, postManager, userManager, currentUser));
            return;
        }

        currentY += GROUP_CARD_HEIGHT + CARD_SPACING;
    }
}

void CampusScreen::update() {

    if (mainShell != nullptr) {
        Rectangle content = mainShell->getContentBounds();
        tabBarBounds = { content.x, content.y, content.width, 48.0f };
        listBounds = { content.x, content.y + 48.0f, content.width, content.height - 48.0f };
        scrollView.setBounds(listBounds);
    }

    handleTabInput();
    scrollView.update();

    if (activeTab == CampusTab::Notices) {
        handleNoticesInput();
    }
    else if (activeTab == CampusTab::LostAndFound) {
        handleLostFoundInput();
    }
    else {
        handleStudyGroupsInput();
    }
}

void CampusScreen::drawHeaderAndTabs() const {
    DrawRectangleRec(headerBounds, { 24, 24, 28, 255 });
    float titleX = headerBounds.x + CARD_PAD_X;
    float titleY = headerBounds.y + (headerBounds.height - 20.0f) * 0.5f;
    DrawTextEx(Theme::appFont, "Campus Board", { titleX, titleY }, 20.0f, 1.0f, WHITE);

    DrawRectangleRec(tabBarBounds, { 20, 20, 24, 255 });
    DrawLine(static_cast<int>(tabBarBounds.x),
        static_cast<int>(tabBarBounds.y + tabBarBounds.height),
        static_cast<int>(tabBarBounds.x + tabBarBounds.width),
        static_cast<int>(tabBarBounds.y + tabBarBounds.height),
        { 45, 45, 52, 255 });

    noticesTabBtn.draw();
    lostFoundTabBtn.draw();
    studyGroupsTabBtn.draw();
}

void CampusScreen::drawEmptyState(const char* message) const {
    float textW = MeasureTextEx(Theme::appFont, message, 16.0f, 1.0f).x;
    float centerX = listBounds.x + listBounds.width * 0.5f;
    float centerY = listBounds.y + listBounds.height * 0.42f;
    DrawTextEx(Theme::appFont, message, { centerX - textW * 0.5f, centerY }, 16.0f, 1.0f, { 150, 150, 165, 255 });
}

void CampusScreen::drawNoticesTab() const {
    if (postManager == nullptr) {
        drawEmptyState("No campus notices available.");
        return;
    }

    float cardWidth = listBounds.width - (CARD_PAD_X * 2.0f);
    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();
    int total = postManager->getPostCount();
    int drawnCount = 0;

    // render pinned notices first then standard notices
    for (int pass = 0; pass < 2; ++pass) {
        bool wantPinned = (pass == 0);
        for (int i = total - 1; i >= 0; --i) {
            Post* basePost = postManager->getPostByIndex(i);
            if (basePost == nullptr || basePost->getPostType() != PostType::Notice) {
                continue;
            }
            if (basePost->getIsPinned() != wantPinned) {
                continue;
            }

            ++drawnCount;
            NoticePost* notice = static_cast<NoticePost*>(basePost);
            Rectangle cardRect = { listBounds.x + CARD_PAD_X, currentY, cardWidth, NOTICE_CARD_HEIGHT };

            if (cardRect.y + cardRect.height >= listBounds.y &&
                cardRect.y <= listBounds.y + listBounds.height) {
                Color borderCol = wantPinned ? Color{ 235, 180, 50, 255 } : Color{ 45, 45, 52, 255 };
                DrawRectangleRounded(cardRect, 0.12f, 8, { 26, 26, 32, 255 });
                DrawRectangleRoundedLinesEx(cardRect, 0.12f, 8, 1.0f, borderCol);

                float textX = cardRect.x + 14.0f;
                float topY = cardRect.y + 12.0f;

                if (wantPinned) {
                    DrawRectangleRounded({ cardRect.x + 14.0f, cardRect.y + 10.0f, 64.0f, 20.0f }, 0.3f, 6, { 235, 180, 50, 255 });
                    DrawTextEx(Theme::appFont, "PINNED", { textX + 8.0f, topY + 2.0f }, 11.0f, 1.0f, BLACK);
                    DrawTextEx(Theme::appFont, notice->getTitle().c_str(), { textX + 74.0f, topY }, 16.0f, 1.0f, WHITE);
                }
                else {
                    DrawTextEx(Theme::appFont, notice->getTitle().c_str(), { textX, topY }, 16.0f, 1.0f, WHITE);
                }

                DrawTextEx(Theme::appFont, notice->getCaption().c_str(), { textX, topY + 28.0f }, 14.0f, 1.0f, { 200, 200, 210, 255 });

                std::string authorLabel = "Official Notice";
                if (userManager != nullptr) {
                    Account* author = userManager->findById(notice->getAuthorId());
                    if (author != nullptr) {
                        authorLabel = "Posted by " + author->getDisplayName();
                    }
                }
                DrawTextEx(Theme::appFont, authorLabel.c_str(), { textX, cardRect.y + cardRect.height - 24.0f }, 12.0f, 1.0f, { 140, 140, 155, 255 });
            }

            currentY += NOTICE_CARD_HEIGHT + CARD_SPACING;
        }
    }

    if (drawnCount == 0) {
        drawEmptyState("No campus notices yet.");
    }
}

void CampusScreen::drawLostFoundTab() const {
    if (postManager == nullptr) {
        drawEmptyState("No Lost & Found posts available.");
        return;
    }

    float cardWidth = listBounds.width - (CARD_PAD_X * 2.0f);
    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();
    int total = postManager->getPostCount();
    int drawnCount = 0;

    for (int i = total - 1; i >= 0; --i) {
        Post* basePost = postManager->getPostByIndex(i);
        if (basePost == nullptr || basePost->getPostType() != PostType::LostFound) {
            continue;
        }

        ++drawnCount;
        LostFoundPost* lfPost = static_cast<LostFoundPost*>(basePost);
        Rectangle cardRect = { listBounds.x + CARD_PAD_X, currentY, cardWidth, LOST_FOUND_CARD_HEIGHT };

        if (cardRect.y + cardRect.height >= listBounds.y &&
            cardRect.y <= listBounds.y + listBounds.height) {
            bool claimed = lfPost->isClaimed();
            Color borderCol = claimed ? Color{ 65, 175, 115, 255 } : Color{ 225, 120, 60, 255 };

            DrawRectangleRounded(cardRect, 0.12f, 8, { 26, 26, 32, 255 });
            DrawRectangleRoundedLinesEx(cardRect, 0.12f, 8, 1.0f, borderCol);

            float textX = cardRect.x + 14.0f;
            float topY = cardRect.y + 12.0f;

            DrawTextEx(Theme::appFont, lfPost->getItemName().c_str(), { textX, topY }, 16.0f, 1.0f, WHITE);

            const char* statusText = claimed ? "CLAIMED" : "OPEN";
            Color badgeCol = claimed ? Color{ 65, 175, 115, 255 } : Color{ 225, 120, 60, 255 };
            Rectangle statusBadge = { cardRect.x + cardRect.width - 92.0f, cardRect.y + 10.0f, 78.0f, 22.0f };
            DrawRectangleRounded(statusBadge, 0.3f, 6, badgeCol);
            float badgeTextW = MeasureTextEx(Theme::appFont, statusText, 11.0f, 1.0f).x;
            DrawTextEx(Theme::appFont, statusText,
                { statusBadge.x + (statusBadge.width - badgeTextW) * 0.5f, statusBadge.y + 5.0f },
                11.0f,
                1.0f,
                WHITE);

            std::string locLine = "Location: " + lfPost->getLocation();
            DrawTextEx(Theme::appFont, locLine.c_str(), { textX, topY + 26.0f }, 13.0f, 1.0f, { 150, 185, 255, 255 });
            DrawTextEx(Theme::appFont, lfPost->getCaption().c_str(), { textX, topY + 48.0f }, 14.0f, 1.0f, { 200, 200, 210, 255 });

            bool isOwner = (currentUser != nullptr && lfPost->getAuthorId() == currentUser->getId());
            if (isOwner && !claimed) {
                Rectangle claimRect = {
                    cardRect.x + cardRect.width - 134.0f,
                    cardRect.y + cardRect.height - 40.0f,
                    120.0f,
                    28.0f
                };
                DrawRectangleRounded(claimRect, 0.25f, 6, Theme::accent());
                float btnW = MeasureTextEx(Theme::appFont, "Mark Claimed", 12.0f, 1.0f).x;
                DrawTextEx(Theme::appFont, "Mark Claimed",
                    { claimRect.x + (claimRect.width - btnW) * 0.5f, claimRect.y + 8.0f },
                    12.0f,
                    1.0f,
                    WHITE);
            }
        }

        currentY += LOST_FOUND_CARD_HEIGHT + CARD_SPACING;
    }

    if (drawnCount == 0) {
        drawEmptyState("No Lost & Found items posted.");
    }
}

void CampusScreen::drawStudyGroupsTab() const {
    if (studyGroups == nullptr || studyGroups->empty()) {
        drawEmptyState("No study groups created yet.");
        return;
    }

    float cardWidth = listBounds.width - (CARD_PAD_X * 2.0f);
    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();
    int userId = (currentUser != nullptr) ? currentUser->getId() : -1;
    int drawnCount = 0;

    for (Group* group : *studyGroups) {
        if (group == nullptr) {
            continue;
        }

        ++drawnCount;
        Rectangle cardRect = { listBounds.x + CARD_PAD_X, currentY, cardWidth, GROUP_CARD_HEIGHT };

        if (cardRect.y + cardRect.height >= listBounds.y &&
            cardRect.y <= listBounds.y + listBounds.height) {
            bool joined = group->isMember(userId);
            DrawRectangleRounded(cardRect, 0.12f, 8, { 26, 26, 32, 255 });
            DrawRectangleRoundedLinesEx(cardRect, 0.12f, 8, 1.0f, { 45, 45, 52, 255 });

            float textX = cardRect.x + 14.0f;
            float topY = cardRect.y + 12.0f;

            std::string headerText = group->getName();
            if (!group->getCourseCode().empty()) {
                headerText += " [" + group->getCourseCode() + "]";
            }
            float maxDescW = (userId > 0) ? (cardRect.width - 134.0f) : (cardRect.width - 28.0f);
            std::string desc = group->getDescription();
            if (MeasureTextEx(Theme::appFont, desc.c_str(), 14.0f, 1.0f).x > maxDescW) {
                while (desc.size() > 3 && MeasureTextEx(Theme::appFont, (desc + "...").c_str(), 14.0f, 1.0f).x > maxDescW) {
                    desc.pop_back();
                }
                desc += "...";
            }
            DrawTextEx(Theme::appFont, desc.c_str(), { textX, topY + 26.0f }, 14.0f, 1.0f, { 200, 200, 210, 255 });

            std::string memberLine = std::to_string(group->getMemberCount()) + (group->getMemberCount() == 1 ? " member" : " members");
            DrawTextEx(Theme::appFont, memberLine.c_str(), { textX, cardRect.y + cardRect.height - 24.0f }, 12.0f, 1.0f, { 140, 140, 155, 255 });

            if (userId > 0) {
                Rectangle actionRect = {
                    cardRect.x + cardRect.width - 108.0f,
                    cardRect.y + (cardRect.height - 32.0f) * 0.5f,
                    92.0f,
                    32.0f
                };
                Color btnColor = joined ? Color{ 190, 48, 68, 255 } : Theme::accent();
                Color btnTextCol = joined ? WHITE : (Theme::isDark() ? Theme::background() : WHITE);
                const char* btnLabel = joined ? "Leave" : "Join";

                DrawRectangleRounded(actionRect, 0.25f, 6, btnColor);
                float labelW = MeasureTextEx(Theme::appFont, btnLabel, 14.0f, 1.0f).x;
                DrawTextEx(Theme::appFont, btnLabel,
                    { actionRect.x + (actionRect.width - labelW) * 0.5f, actionRect.y + 9.0f },
                    14.0f,
                    1.0f,
                    btnTextCol);
            }
        }

        currentY += GROUP_CARD_HEIGHT + CARD_SPACING;
    }

    if (drawnCount == 0) {
        drawEmptyState("No study groups created yet.");
    }
}

void CampusScreen::draw() const {
    drawHeaderAndTabs();

    BeginScissorMode(
        static_cast<int>(listBounds.x),
        static_cast<int>(listBounds.y),
        static_cast<int>(listBounds.width),
        static_cast<int>(listBounds.height)
    );

    if (activeTab == CampusTab::Notices) {
        drawNoticesTab();
    }
    else if (activeTab == CampusTab::LostAndFound) {
        drawLostFoundTab();
    }
    else {
        drawStudyGroupsTab();
    }

    EndScissorMode();
    scrollView.draw();
}