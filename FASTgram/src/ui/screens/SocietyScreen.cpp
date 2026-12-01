#include "SocietyScreen.h"
#include "MainShellScreen.h"
#include "../../core/Theme.h"
#include <cctype>

static const float COLUMN_MAX_WIDTH = 480.0f;
static const float TOP_BAR_HEIGHT = 56.0f;
static const float BOTTOM_BAR_HEIGHT = 56.0f;
static const float HEADER_CARD_HEIGHT = 176.0f;
static const float POST_CARD_HEIGHT = 114.0f;
static const float CARD_SPACING = 12.0f;
static const float PAD_X = 16.0f;

SocietyScreen::SocietyScreen(MainShellScreen* shell,
    Group* society,
    PostManager* postMgr,
    UserManager* userMgr,
    Account* user)
    : mainShell(shell),
    societyGroup(society),
    postManager(postMgr),
    userManager(userMgr),
    currentUser(user),
    scrollView({ 0.0f, 240.0f, 480.0f, 500.0f }),
    backBtn({ 0.0f, 0.0f, 74.0f, 32.0f }, "< Back", ButtonStyle::Secondary, 14),
    joinLeaveBtn({ 0.0f, 0.0f, 108.0f, 34.0f }, "Join", ButtonStyle::Primary, 14) {
    updateLayout();
    updateActionButtonState();
    rebuildFeedHeight();
}

std::string SocietyScreen::makeInitials(const std::string& name) const {
    if (name.empty()) {
        return "S";
    }
    std::string result;
    result += static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));
    for (size_t i = 1; i < name.size(); ++i) {
        if (name[i - 1] == ' ' && name[i] != ' ') {
            result += static_cast<char>(std::toupper(static_cast<unsigned char>(name[i])));
            break;
        }
    }
    return result;
}

void SocietyScreen::updateLayout() {
    float windowW = static_cast<float>(GetScreenWidth());
    float windowH = static_cast<float>(GetScreenHeight());
    float appWidth = (windowW < COLUMN_MAX_WIDTH) ? windowW : COLUMN_MAX_WIDTH;
    float colX = (windowW - appWidth) * 0.5f;
    if (colX < 0.0f) {
        colX = 0.0f;
    }

    float contentH = windowH - TOP_BAR_HEIGHT - BOTTOM_BAR_HEIGHT;
    if (contentH < 240.0f) {
        contentH = 240.0f;
    }

    areaBounds = { colX, TOP_BAR_HEIGHT, appWidth, contentH };
    headerCardBounds = { areaBounds.x, areaBounds.y, areaBounds.width, HEADER_CARD_HEIGHT };
    feedBounds = {
        areaBounds.x,
        areaBounds.y + HEADER_CARD_HEIGHT,
        areaBounds.width,
        areaBounds.height - HEADER_CARD_HEIGHT
    };

    scrollView.setBounds(feedBounds);

    backBtn.setBounds({
        headerCardBounds.x + PAD_X,
        headerCardBounds.y + 12.0f,
        74.0f,
        32.0f
        });

    joinLeaveBtn.setBounds({
        headerCardBounds.x + headerCardBounds.width - PAD_X - 108.0f,
        headerCardBounds.y + 56.0f,
        108.0f,
        34.0f
        });
}

void SocietyScreen::updateActionButtonState() {
    if (societyGroup == nullptr || currentUser == nullptr) {
        return;
    }

    bool joined = societyGroup->isMember(currentUser->getId());
    if (joined) {
        joinLeaveBtn.setText("Leave");
        joinLeaveBtn.setStyle(ButtonStyle::Danger);
    }
    else {
        joinLeaveBtn.setText("Join");
        joinLeaveBtn.setStyle(ButtonStyle::Primary);
    }
}

void SocietyScreen::rebuildFeedHeight() {
    if (postManager == nullptr || societyGroup == nullptr) {
        scrollView.setContentHeight(0.0f);
        return;
    }

    int count = 0;
    int total = postManager->getPostCount();
    int societyCreatorId = societyGroup->getCreatorId();

    for (int i = 0; i < total; ++i) {
        Post* post = postManager->getPostByIndex(i);
        if (post == nullptr) {
            continue;
        }
        bool isSocietyPost = (post->getAuthorId() == societyCreatorId) ||
            (post->getPostType() == PostType::Notice);
        if (isSocietyPost) {
            ++count;
        }
    }

    float totalHeight = (count > 0) ? (count * (POST_CARD_HEIGHT + CARD_SPACING) + 12.0f) : 0.0f;
    scrollView.setContentHeight(totalHeight);
}

void SocietyScreen::onEnter() {
    updateLayout();
    updateActionButtonState();
    scrollView.resetScroll();
    rebuildFeedHeight();
}

void SocietyScreen::onExit() {
    scrollView.resetScroll();
}

void SocietyScreen::handleFeedClicks() {
    if (postManager == nullptr || societyGroup == nullptr || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    Vector2 mouse = GetMousePosition();
    if (!CheckCollisionPointRec(mouse, feedBounds)) {
        return;
    }

    float cardWidth = feedBounds.width - (PAD_X * 2.0f);
    float currentY = feedBounds.y + 12.0f - scrollView.getScrollOffset();
    int total = postManager->getPostCount();
    int societyCreatorId = societyGroup->getCreatorId();

    for (int i = total - 1; i >= 0; --i) {
        Post* post = postManager->getPostByIndex(i);
        if (post == nullptr) {
            continue;
        }

        bool isSocietyPost = (post->getAuthorId() == societyCreatorId) ||
            (post->getPostType() == PostType::Notice);
        if (!isSocietyPost) {
            continue;
        }

        Rectangle cardRect = { feedBounds.x + PAD_X, currentY, cardWidth, POST_CARD_HEIGHT };
        if (CheckCollisionPointRec(mouse, cardRect) && mainShell != nullptr) {
            mainShell->openPostDetail(post->getId());
            return;
        }

        currentY += POST_CARD_HEIGHT + CARD_SPACING;
    }
}

void SocietyScreen::update() {
    updateLayout();
    updateActionButtonState();

    backBtn.update();
    if (backBtn.isClicked()) {
        if (mainShell != nullptr) {
            mainShell->popDetailScreen();
        }
        return;
    }

    if (societyGroup != nullptr && currentUser != nullptr) {
        joinLeaveBtn.update();
        if (joinLeaveBtn.isClicked()) {
            int userId = currentUser->getId();
            if (societyGroup->isMember(userId)) {
                societyGroup->leave(userId);
            }
            else {
                societyGroup->join(userId);
            }
            updateActionButtonState();
            return;
        }
    }

    scrollView.update();
    handleFeedClicks();
}

void SocietyScreen::drawSocietyHeader() const {
    DrawRectangleRec(headerCardBounds, Theme::surface());
    DrawLineEx(
        { headerCardBounds.x, headerCardBounds.y + headerCardBounds.height },
        { headerCardBounds.x + headerCardBounds.width, headerCardBounds.y + headerCardBounds.height },
        1.0f,
        Theme::border()
    );

    backBtn.draw();

    // official society badge pill
    const char* badgeText = "OFFICIAL SOCIETY";
    Vector2 badgeSize = MeasureTextEx(Theme::appFont, badgeText, 11.0f, 1.0f);
    Rectangle badgeRect = {
        headerCardBounds.x + headerCardBounds.width - PAD_X - badgeSize.x - 16.0f,
        headerCardBounds.y + 15.0f,
        badgeSize.x + 16.0f,
        22.0f
    };
    DrawRectangleRounded(badgeRect, 0.4f, 6, Theme::accent());
    Color badgeTextCol = Theme::isDark() ? Theme::background() : WHITE;
    DrawTextEx(Theme::appFont, badgeText, { badgeRect.x + 8.0f, badgeRect.y + 5.0f }, 11.0f, 1.0f, badgeTextCol);

    std::string societyName = (societyGroup != nullptr) ? societyGroup->getName() : "Campus Society";
    std::string courseCode = (societyGroup != nullptr) ? societyGroup->getCourseCode() : "";
    std::string desc = (societyGroup != nullptr) ? societyGroup->getDescription() : "";
    int memberCount = (societyGroup != nullptr) ? societyGroup->getMemberCount() : 0;

    float avatarX = headerCardBounds.x + PAD_X;
    float avatarY = headerCardBounds.y + 54.0f;
    Avatar avatar({ avatarX, avatarY, 54.0f, 54.0f }, makeInitials(societyName));
    avatar.draw();

    float infoX = avatarX + 66.0f;
    float maxTitleW = (joinLeaveBtn.getBounds().x - 10.0f) - infoX;
    std::string displayTitle = societyName;
    if (!courseCode.empty()) {
        displayTitle += " (" + courseCode + ")";
    }
    while (displayTitle.size() > 6 && MeasureTextEx(Theme::appFont, displayTitle.c_str(), 17.0f, 1.0f).x > maxTitleW) {
        displayTitle.pop_back();
    }

    DrawTextEx(Theme::appFont, displayTitle.c_str(), { infoX, avatarY + 4.0f }, 17.0f, 1.0f, Theme::primaryText());

    std::string membersLabel = std::to_string(memberCount) + (memberCount == 1 ? " member" : " members");
    DrawTextEx(Theme::appFont, membersLabel.c_str(), { infoX, avatarY + 28.0f }, 13.0f, 1.0f, Theme::accent());

    if (societyGroup != nullptr && currentUser != nullptr) {
        joinLeaveBtn.draw();
    }

    if (!desc.empty()) {
        float maxDescW = headerCardBounds.width - (PAD_X * 2.0f);
        std::string trimmedDesc = desc;
        while (trimmedDesc.size() > 8 && MeasureTextEx(Theme::appFont, trimmedDesc.c_str(), 13.5f, 1.0f).x > maxDescW) {
            trimmedDesc.pop_back();
        }
        DrawTextEx(Theme::appFont, trimmedDesc.c_str(), { avatarX, avatarY + 66.0f }, 13.5f, 1.0f, Theme::secondaryText());
    }
}

void SocietyScreen::drawPostCard(const Post* post, Rectangle cardRect) const {
    if (post == nullptr) {
        return;
    }

    DrawRectangleRounded(cardRect, 0.10f, 8, Theme::surface());
    DrawRectangleRoundedLinesEx(cardRect, 0.10f, 8, 1.0f, Theme::border());

    float textX = cardRect.x + 14.0f;
    float topY = cardRect.y + 12.0f;

    bool isNotice = (post->getPostType() == PostType::Notice);
    if (isNotice) {
        const NoticePost* notice = static_cast<const NoticePost*>(post);
        DrawRectangleRounded({ textX, topY, 96.0f, 20.0f }, 0.35f, 6, Theme::accent());
        Color pillTextCol = Theme::isDark() ? Theme::background() : WHITE;
        DrawTextEx(Theme::appFont, "ANNOUNCEMENT", { textX + 7.0f, topY + 4.0f }, 10.5f, 1.0f, pillTextCol);

        DrawTextEx(Theme::appFont, notice->getTitle().c_str(), { textX + 106.0f, topY + 2.0f }, 15.0f, 1.0f, Theme::primaryText());
        DrawTextEx(Theme::appFont, notice->getCaption().c_str(), { textX, topY + 30.0f }, 14.0f, 1.0f, Theme::secondaryText());
    }
    else {
        std::string authorName = (societyGroup != nullptr) ? societyGroup->getName() : "Society";
        if (userManager != nullptr) {
            Account* author = userManager->findById(post->getAuthorId());
            if (author != nullptr) {
                authorName = author->getDisplayName();
            }
        }
        DrawTextEx(Theme::appFont, authorName.c_str(), { textX, topY }, 15.0f, 1.0f, Theme::primaryText());
        DrawTextEx(Theme::appFont, post->getCaption().c_str(), { textX, topY + 26.0f }, 14.0f, 1.0f, Theme::secondaryText());
    }

    std::string likesLabel = std::to_string(post->getLikeCount()) + " likes";
    DrawTextEx(Theme::appFont, likesLabel.c_str(), { textX, cardRect.y + cardRect.height - 24.0f }, 12.0f, 1.0f, Theme::secondaryText());
}

void SocietyScreen::drawEmptyState() const {
    const char* msg = "No official society announcements yet.";
    float textW = MeasureTextEx(Theme::appFont, msg, 15.0f, 1.0f).x;
    float centerX = feedBounds.x + (feedBounds.width - textW) * 0.5f;
    float centerY = feedBounds.y + feedBounds.height * 0.42f;
    DrawTextEx(Theme::appFont, msg, { centerX, centerY }, 15.0f, 1.0f, Theme::secondaryText());
}

void SocietyScreen::draw() const {
    DrawRectangleRec(areaBounds, Theme::background());
    drawSocietyHeader();

    if (postManager == nullptr || societyGroup == nullptr) {
        drawEmptyState();
        return;
    }

    BeginScissorMode(
        static_cast<int>(feedBounds.x),
        static_cast<int>(feedBounds.y),
        static_cast<int>(feedBounds.width),
        static_cast<int>(feedBounds.height)
    );

    float cardWidth = feedBounds.width - (PAD_X * 2.0f);
    float currentY = feedBounds.y + 12.0f - scrollView.getScrollOffset();
    int total = postManager->getPostCount();
    int societyCreatorId = societyGroup->getCreatorId();
    int drawnCount = 0;

    for (int i = total - 1; i >= 0; --i) {
        const Post* post = postManager->getPostByIndex(i);
        if (post == nullptr) {
            continue;
        }

        bool isSocietyPost = (post->getAuthorId() == societyCreatorId) ||
            (post->getPostType() == PostType::Notice);
        if (!isSocietyPost) {
            continue;
        }

        ++drawnCount;
        Rectangle cardRect = { feedBounds.x + PAD_X, currentY, cardWidth, POST_CARD_HEIGHT };
        if (cardRect.y + cardRect.height >= feedBounds.y &&
            cardRect.y <= feedBounds.y + feedBounds.height) {
            drawPostCard(post, cardRect);
        }

        currentY += POST_CARD_HEIGHT + CARD_SPACING;
    }

    if (drawnCount == 0) {
        drawEmptyState();
    }

    EndScissorMode();
    scrollView.draw();
}