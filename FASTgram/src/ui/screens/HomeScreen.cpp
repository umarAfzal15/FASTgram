#include "HomeScreen.h"
#include "raylib.h"

#include "../../models/PhotoPost.h"
#include "../../models/Post.h"
#include "../../models/Account.h"
#include "../../models/SocialGraph.h"

#include "../../services/UserManager.h"
#include "../../services/ImageStore.h"
#include "../../services/PostManager.h"

#include "../../core/Theme.h"
#include "../Widgets/Avatar.h"
#include "MainShellScreen.h"
#include "../../core/Logger.h"

#include <cmath>
#include <vector>

namespace {
    Rectangle centeredColumn(float screenW, float screenH, float topOffset, float height) {
        float maxW = 480.0f;
        float w = (screenW < maxW) ? screenW : maxW;
        float x = (screenW - w) * 0.5f;
        if (x < 0.0f) x = 0.0f;
        float h = (height < 100.0f) ? 100.0f : height;
        return { x, topOffset, w, h };
    }

    void drawHoverTooltip(Vector2 mouse, Rectangle bounds, const char* tip) {
        if (!tip || !CheckCollisionPointRec(mouse, bounds)) return;
        float fontSize = 12.0f;
        Vector2 sz = MeasureTextEx(Theme::appFont, tip, fontSize, 1.0f);
        float padX = 8.0f;
        float padY = 5.0f;
        float boxW = sz.x + padX * 2.0f;
        float boxH = sz.y + padY * 2.0f;
        float sw = (float)GetScreenWidth();
        float sh = (float)GetScreenHeight();
        float x = mouse.x + 12.0f;
        float y = mouse.y - boxH - 6.0f;
        if (x + boxW > sw - 6.0f) x = sw - boxW - 6.0f;
        if (x < 6.0f) x = 6.0f;
        if (y < 6.0f) y = mouse.y + 16.0f;
        if (y + boxH > sh - 6.0f) y = sh - boxH - 6.0f;

        Rectangle r = { x, y, boxW, boxH };
        DrawRectangleRounded(r, 0.3f, 6, { 15, 15, 19, 240 });
        DrawRectangleRoundedLinesEx(r, 0.3f, 6, 1.0f, Theme::accent());
        DrawTextEx(Theme::appFont, tip, { x + padX, y + padY }, fontSize, 1.0f, WHITE);
    }
}

HomeScreen::HomeScreen(MainShellScreen* shell,
    PostManager* postMgr,
    SocialGraph* graph,
    ImageStore* imgStore,
    Account* user,
    UserManager* userMgr)
    : followingSorter(graph, user != nullptr ? user->getId() : -1),
    feedScroll(shell != nullptr ? shell->getContentBounds() : Rectangle{ 0, 60, 480, 680 }) {
    mainShell = shell;
    postManager = postMgr;
    socialGraph = graph;
    imageStore = imgStore;
    currentUser = user;
    userManager = userMgr;

    activeSorter = &newestSorter;
    activeSortIndex = 0;

    visiblePostCount = 0;
    for (int i = 0; i < MAX_FEED_POSTS; i++) {
        visiblePosts[i] = nullptr;
    }

    lastClickedPostId = -1;
    lastClickTime = 0.0;

    rebuildFeed();
}

void HomeScreen::rebuildFeed() {
    visiblePostCount = 0;
    for (int i = 0; i < MAX_FEED_POSTS; i++) {
        visiblePosts[i] = nullptr;
    }

    if (postManager == nullptr || activeSorter == nullptr || currentUser == nullptr || userManager == nullptr) {
        return;
    }

    int viewerId = currentUser->getId();
    int totalPosts = postManager->getPostCount();
    for (int i = 0; i < totalPosts; i++) {
        Post* post = postManager->getPostByIndex(i);
        if (post == nullptr) continue;

        int authorId = post->getAuthorId();
        bool isOwnerPrivate = false;
        Account* author = userManager->findById(authorId);
        if (author != nullptr) {
            isOwnerPrivate = author->getIsPrivate();
        }

        bool canView = true;
        if (socialGraph != nullptr) {
            canView = socialGraph->canViewContent(viewerId, authorId, isOwnerPrivate)
                && !socialGraph->isMuted(viewerId, authorId);
        }

        if (canView && activeSorter->shouldInclude(post)) {
            if (visiblePostCount < MAX_FEED_POSTS) {
                visiblePosts[visiblePostCount] = post;
                visiblePostCount++;
            }
        }
    }

    for (int i = 0; i < visiblePostCount - 1; i++) {
        for (int j = 0; j < visiblePostCount - i - 1; j++) {
            if ((*activeSorter)(visiblePosts[j + 1], visiblePosts[j])) {
                Post* temp = visiblePosts[j];
                visiblePosts[j] = visiblePosts[j + 1];
                visiblePosts[j + 1] = temp;
            }
        }
    }

    float colW = (mainShell != nullptr)
        ? std::min(mainShell->getContentBounds().width, 480.0f)
        : std::min((float)GetScreenWidth(), 480.0f);
    float cardWidth = colW - 32.0f;
    float cardSpacing = 12.0f;
    float totalHeight = 0.0f;

    for (int i = 0; i < visiblePostCount; i++) {
        totalHeight += calculateCardHeight(visiblePosts[i], cardWidth) + cardSpacing;
    }

    feedScroll.setContentHeight(totalHeight);
    feedScroll.resetScroll();
}

void HomeScreen::setSortMode(int index) {
    if (index < 0 || index > 2 || activeSortIndex == index) {
        return;
    }

    activeSortIndex = index;
    if (index == 0) activeSorter = &newestSorter;
    else if (index == 1) activeSorter = &mostLikedSorter;
    else activeSorter = &followingSorter;

    rebuildFeed();
}

void HomeScreen::handleSortBarInput(Rectangle bounds) {
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;

    Vector2 mousePos = GetMousePosition();
    if (!CheckCollisionPointRec(mousePos, bounds)) return;

    const int tabCount = 3;
    float paddingX = 12.0f;
    float gap = 8.0f;
    float totalAvailableWidth = bounds.width - (paddingX * 2.0f) - (gap * (tabCount - 1));
    float tabWidth = totalAvailableWidth / static_cast<float>(tabCount);
    float tabHeight = bounds.height - 12.0f;
    float tabY = bounds.y + 6.0f;

    for (int i = 0; i < tabCount; i++) {
        Rectangle tabRect = { bounds.x + paddingX + i * (tabWidth + gap), tabY, tabWidth, tabHeight };
        if (CheckCollisionPointRec(mousePos, tabRect)) {
            setSortMode(i);
            break;
        }
    }
}

void HomeScreen::handlePostCardInput(Post* post, Rectangle cardRect) {
    if (post == nullptr || currentUser == nullptr) return;
    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;

    Vector2 mousePos = GetMousePosition();
    if (!CheckCollisionPointRec(mousePos, cardRect)) return;

    int currentUserId = currentUser->getId();
    int postId = post->getId();

    Rectangle authorHeaderRect = {
        cardRect.x + 12.0f,
        cardRect.y + 8.0f,
        cardRect.width - 80.0f,
        36.0f
    };

    if (CheckCollisionPointRec(mousePos, authorHeaderRect)) {
        if (mainShell != nullptr) {
            mainShell->openProfile(post->getAuthorId());
        }
        return;
    }

    float footerHeight = 36.0f;
    Rectangle likeBtnRect = {
        cardRect.x + 12.0f,
        cardRect.y + cardRect.height - footerHeight + 4.0f,
        72.0f,
        28.0f
    };

    if (CheckCollisionPointRec(mousePos, likeBtnRect)) {
        post->toggleLike(currentUserId);
        Logger::logPostLike(currentUserId, post->getId(), post->isLikedBy(currentUserId));
        return;
    }

    double now = GetTime();
    if (lastClickedPostId == postId && (now - lastClickTime) <= 0.30) {
        if (!post->isLikedBy(currentUserId)) {
            post->toggleLike(currentUserId);
            Logger::logPostLike(currentUserId, post->getId(), post->isLikedBy(currentUserId));
        }
        lastClickedPostId = -1;
        lastClickTime = 0.0;
        return;
    }

    lastClickedPostId = postId;
    lastClickTime = now;

    if (mainShell != nullptr) {
        mainShell->openPostDetail(postId);
    }
}

void HomeScreen::drawSortBar(Rectangle bounds) const {
    const char* labels[3] = { "Newest", "Most Liked", "Following" };
    const int tabCount = 3;

    DrawRectangleRec(bounds, { 24, 24, 28, 255 });
    DrawLine(static_cast<int>(bounds.x),
        static_cast<int>(bounds.y + bounds.height),
        static_cast<int>(bounds.x + bounds.width),
        static_cast<int>(bounds.y + bounds.height),
        { 45, 45, 52, 255 });

    float paddingX = 12.0f;
    float gap = 8.0f;
    float totalAvailableWidth = bounds.width - (paddingX * 2.0f) - (gap * (tabCount - 1));
    float tabWidth = totalAvailableWidth / static_cast<float>(tabCount);
    float tabHeight = bounds.height - 12.0f;
    float tabY = bounds.y + 6.0f;
    int fontSize = 15;

    for (int i = 0; i < tabCount; i++) {
        Rectangle tabRect = { bounds.x + paddingX + i * (tabWidth + gap), tabY, tabWidth, tabHeight };
        bool isSelected = (activeSortIndex == i);
        Color pillColor = isSelected ? Color{ 70, 130, 255, 255 } : Color{ 38, 38, 44, 255 };
        Color textColor = isSelected ? WHITE : Color{ 175, 175, 185, 255 };

        DrawRectangleRounded(tabRect, 0.35f, 8, pillColor);

        float textWidth = MeasureTextEx(Theme::appFont, labels[i], (float)fontSize, 1.0f).x;
        float textX = tabRect.x + (tabRect.width - textWidth) * 0.5f;
        float textY = tabRect.y + (tabRect.height - fontSize) * 0.5f;
        DrawTextEx(Theme::appFont, labels[i], { textX, textY }, (float)fontSize, 1.0f, textColor);
    }
}

void HomeScreen::drawPostCard(const Post* post, Rectangle cardRect) const {
    if (post == nullptr) return;

    DrawRectangleRounded(cardRect, 0.04f, 8, { 28, 28, 34, 255 });
    DrawRectangleRoundedLinesEx(cardRect, 0.04f, 8, 1.0f, { 50, 50, 58, 255 });

    float pad = 12.0f;
    float headerHeight = 40.0f;
    float footerHeight = 36.0f;

    std::string authorName = "Unknown";
    std::string badgeLabel = "";
    if (userManager != nullptr) {
        Account* author = userManager->findById(post->getAuthorId());
        if (author != nullptr) {
            authorName = author->getDisplayName();
            badgeLabel = author->getBadgeLabel();
        }
    }

    float avatarRadius = 15.0f;
    Vector2 avatarCenter = { cardRect.x + pad + avatarRadius, cardRect.y + pad + avatarRadius };
    DrawCircleV(avatarCenter, avatarRadius, { 70, 130, 255, 255 });
    if (!authorName.empty()) {
        char initial[2] = { authorName[0], '\0' };
        float initW = MeasureTextEx(Theme::appFont, initial, 16.0f, 1.0f).x;
        DrawTextEx(Theme::appFont, initial, { avatarCenter.x - initW * 0.5f, avatarCenter.y - 8.0f }, 16.0f, 1.0f, WHITE);
    }

    float nameX = cardRect.x + pad + avatarRadius * 2.0f + 10.0f;
    float nameY = cardRect.y + pad + 6.0f;
    DrawTextEx(Theme::appFont, authorName.c_str(), { nameX, nameY }, 16.0f, 1.0f, WHITE);

    if (!badgeLabel.empty()) {
        float badgeX = nameX + MeasureTextEx(Theme::appFont, authorName.c_str(), 16.0f, 1.0f).x + 8.0f;
        DrawTextEx(Theme::appFont, badgeLabel.c_str(), { badgeX, nameY + 2.0f }, 13.0f, 1.0f, { 130, 180, 255, 255 });
    }

    if (post->getIsPinned()) {
        const char* pinText = "PINNED";
        float pinW = MeasureTextEx(Theme::appFont, pinText, 12.0f, 1.0f).x;
        DrawTextEx(Theme::appFont, pinText, { cardRect.x + cardRect.width - pad - pinW, nameY + 2.0f }, 12.0f, 1.0f, { 255, 200, 90, 255 });
    }

    float bodyY = cardRect.y + pad + headerHeight;
    DrawTextEx(Theme::appFont, post->getCaption().c_str(),
        { cardRect.x + pad, bodyY }, 15.0f, 1.0f, { 225, 225, 232, 255 });

    if (post->getPostType() == PostType::Photo) {
        const PhotoPost* photoPost = static_cast<const PhotoPost*>(post);
        float mediaY = bodyY + 26.0f;
        float mediaH = 190.0f;
        float mediaW = cardRect.width - (pad * 2.0f);
        Rectangle mediaRect = { cardRect.x + pad, mediaY, mediaW, mediaH };
        DrawRectangleRounded(mediaRect, 0.06f, 6, { 18, 18, 22, 255 });

        const std::string& imgPath = photoPost->getImagePath();
        bool drewTexture = false;

        if (!imgPath.empty()) {
            Texture2D tex = ImageStore::getTexture(imgPath);
            if (IsTextureValid(tex) && tex.width > 0 && tex.height > 0) {
                Rectangle src = { 0.0f, 0.0f, static_cast<float>(tex.width), static_cast<float>(tex.height) };
                float scale = fminf(mediaRect.width / src.width, mediaRect.height / src.height);
                float drawW = src.width * scale;
                float drawH = src.height * scale;
                Rectangle dst = {
                    mediaRect.x + (mediaRect.width - drawW) * 0.5f,
                    mediaRect.y + (mediaRect.height - drawH) * 0.5f,
                    drawW,
                    drawH
                };
                DrawTexturePro(tex, src, dst, { 0.0f, 0.0f }, 0.0f, WHITE);
                drewTexture = true;
            }
        }

        if (!drewTexture) {
            const char* fallback = imgPath.empty() ? "No image attached" : imgPath.c_str();
            float fw = MeasureTextEx(Theme::appFont, fallback, 13.0f, 1.0f).x;
            DrawTextEx(Theme::appFont, fallback,
                { mediaRect.x + (mediaRect.width - fw) * 0.5f, mediaRect.y + (mediaRect.height - 13.0f) * 0.5f },
                13.0f, 1.0f, { 150, 150, 165, 255 });
        }
    }

    float footerY = cardRect.y + cardRect.height - footerHeight;
    DrawLine(static_cast<int>(cardRect.x + pad), static_cast<int>(footerY),
        static_cast<int>(cardRect.x + cardRect.width - pad), static_cast<int>(footerY), { 45, 45, 52, 255 });

    Rectangle likeBtnRect = { cardRect.x + 12.0f, footerY + 4.0f, 72.0f, 28.0f };
    bool liked = (currentUser != nullptr) && post->isLikedBy(currentUser->getId());
    Color likeBg = liked ? Color{ 220, 65, 85, 255 } : Color{ 42, 42, 50, 255 };
    DrawRectangleRounded(likeBtnRect, 0.35f, 6, likeBg);

    std::string likeLabel = (liked ? "Liked " : "Like ") + std::to_string(post->getLikeCount());
    float likeTextW = MeasureTextEx(Theme::appFont, likeLabel.c_str(), 13.0f, 1.0f).x;
    DrawTextEx(Theme::appFont, likeLabel.c_str(),
        { likeBtnRect.x + (likeBtnRect.width - likeTextW) * 0.5f, likeBtnRect.y + 7.0f },
        13.0f, 1.0f, WHITE);
}

float HomeScreen::calculateCardHeight(const Post* post, float cardWidth) const {
    if (post == nullptr) return 0.0f;

    float pad = 12.0f;
    float headerHeight = 40.0f;
    float footerHeight = 36.0f;
    int fontSize = 15;
    float lineHeight = 20.0f;

    float usableWidth = cardWidth - (pad * 2.0f);
    if (usableWidth < 40.0f) usableWidth = 40.0f;

    const std::string& caption = post->getCaption();
    int lineCount = 1;
    std::string currentLine = "";

    for (size_t i = 0; i < caption.size(); i++) {
        char c = caption[i];
        if (c == '\n') {
            lineCount++;
            currentLine.clear();
            continue;
        }
        currentLine += c;
        if (MeasureTextEx(Theme::appFont, currentLine.c_str(), (float)fontSize, 1.0f).x > usableWidth) {
            lineCount++;
            currentLine.clear();
            currentLine += c;
        }
    }

    float captionHeight = static_cast<float>(lineCount) * lineHeight;
    float mediaHeight = 0.0f;
    PostType type = post->getPostType();
    if (type == PostType::Photo || type == PostType::Carousel) {
        mediaHeight = 200.0f;
    }

    return pad + headerHeight + captionHeight + mediaHeight + pad + footerHeight;
}

void HomeScreen::onEnter() {
    if (mainShell != nullptr) {
        Rectangle content = mainShell->getContentBounds();
        float sortBarHeight = 48.0f;
        Rectangle col = centeredColumn(content.width, content.height, content.y, content.height);
        col.x = (mainShell->getContentBounds().width < 480.0f)
            ? mainShell->getContentBounds().x
            : (mainShell->getContentBounds().x + (mainShell->getContentBounds().width - 480.0f) * 0.5f);
        col.width = std::min(mainShell->getContentBounds().width, 480.0f);
        feedScroll.setBounds({ col.x, col.y + sortBarHeight, col.width, col.height - sortBarHeight });
    }
    rebuildFeed();
}

void HomeScreen::update() {
    Rectangle raw = (mainShell != nullptr)
        ? mainShell->getContentBounds()
        : Rectangle{ 0.0f, 56.0f, (float)GetScreenWidth(), (float)GetScreenHeight() - 112.0f };

    float colW = std::min(raw.width, 480.0f);
    float colX = raw.x + (raw.width - colW) * 0.5f;
    float sortBarHeight = 48.0f;

    Rectangle sortBarBounds = { colX, raw.y, colW, sortBarHeight };
    Rectangle scrollBounds = { colX, raw.y + sortBarHeight, colW, std::max(80.0f, raw.height - sortBarHeight) };

    handleSortBarInput(sortBarBounds);
    feedScroll.setBounds(scrollBounds);
    feedScroll.update();

    Vector2 mousePos = GetMousePosition();
    bool pointing = false;

    if (CheckCollisionPointRec(mousePos, sortBarBounds)) {
        const int tabCount = 3;
        float paddingX = 12.0f;
        float gap = 8.0f;
        float tabWidth = (sortBarBounds.width - paddingX * 2.0f - gap * (tabCount - 1)) / (float)tabCount;
        for (int i = 0; i < tabCount; i++) {
            Rectangle r = { sortBarBounds.x + paddingX + i * (tabWidth + gap), sortBarBounds.y + 6.0f, tabWidth, sortBarBounds.height - 12.0f };
            if (CheckCollisionPointRec(mousePos, r)) pointing = true;
        }
    }

    if (CheckCollisionPointRec(mousePos, scrollBounds)) {
        float padX = 16.0f;
        float cardWidth = scrollBounds.width - padX * 2.0f;
        float cardSpacing = 12.0f;
        float currentY = scrollBounds.y + 12.0f - feedScroll.getScrollOffset();

        for (int i = 0; i < visiblePostCount; i++) {
            Post* post = visiblePosts[i];
            if (post == nullptr) continue;

            float cardHeight = calculateCardHeight(post, cardWidth);
            Rectangle cardRect = { scrollBounds.x + padX, currentY, cardWidth, cardHeight };

            if (cardRect.y + cardRect.height >= scrollBounds.y && cardRect.y <= scrollBounds.y + scrollBounds.height) {
                Rectangle headerRect = { cardRect.x + 12.0f, cardRect.y + 8.0f, cardRect.width - 80.0f, 36.0f };
                Rectangle likeRect = { cardRect.x + 12.0f, cardRect.y + cardRect.height - 32.0f, 72.0f, 28.0f };
                if (CheckCollisionPointRec(mousePos, headerRect) || CheckCollisionPointRec(mousePos, likeRect)) {
                    pointing = true;
                }
                handlePostCardInput(post, cardRect);
            }

            currentY += cardHeight + cardSpacing;
        }
    }

    SetMouseCursor(pointing ? MOUSE_CURSOR_POINTING_HAND : MOUSE_CURSOR_DEFAULT);
}

void HomeScreen::draw() const {
    Rectangle raw = (mainShell != nullptr)
        ? mainShell->getContentBounds()
        : Rectangle{ 0.0f, 56.0f, (float)GetScreenWidth(), (float)GetScreenHeight() - 112.0f };

    float colW = std::min(raw.width, 480.0f);
    float colX = raw.x + (raw.width - colW) * 0.5f;
    float sortBarHeight = 48.0f;

    Rectangle colBounds = { colX, raw.y, colW, raw.height };
    Rectangle sortBarBounds = { colX, raw.y, colW, sortBarHeight };
    Rectangle scrollBounds = { colX, raw.y + sortBarHeight, colW, std::max(80.0f, raw.height - sortBarHeight) };

    DrawRectangleRec(colBounds, { 18, 18, 22, 255 });

    feedScroll.beginClip();

    if (visiblePostCount == 0) {
        const char* emptyMsg = "No posts yet";
        int fontSize = 16;
        float textW = MeasureTextEx(Theme::appFont, emptyMsg, (float)fontSize, 1.0f).x;
        float textX = scrollBounds.x + (scrollBounds.width - textW) * 0.5f;
        float textY = scrollBounds.y + scrollBounds.height * 0.4f;
        DrawTextEx(Theme::appFont, emptyMsg, { textX, textY }, (float)fontSize, 1.0f, { 140, 140, 150, 255 });
    }
    else {
        float padX = 16.0f;
        float cardWidth = scrollBounds.width - padX * 2.0f;
        float cardSpacing = 12.0f;
        float currentY = scrollBounds.y + 12.0f - feedScroll.getScrollOffset();

        for (int i = 0; i < visiblePostCount; i++) {
            const Post* post = visiblePosts[i];
            if (post == nullptr) continue;

            float cardHeight = calculateCardHeight(post, cardWidth);
            Rectangle cardRect = { scrollBounds.x + padX, currentY, cardWidth, cardHeight };

            if (cardRect.y + cardRect.height >= scrollBounds.y && cardRect.y <= scrollBounds.y + scrollBounds.height) {
                drawPostCard(post, cardRect);
            }

            currentY += cardHeight + cardSpacing;
        }
    }

    feedScroll.endClip();
    feedScroll.draw();
    drawSortBar(sortBarBounds);

    Vector2 mousePos = GetMousePosition();
    if (CheckCollisionPointRec(mousePos, scrollBounds)) {
        float padX = 16.0f;
        float cardWidth = scrollBounds.width - padX * 2.0f;
        float cardSpacing = 12.0f;
        float currentY = scrollBounds.y + 12.0f - feedScroll.getScrollOffset();
        for (int i = 0; i < visiblePostCount; i++) {
            const Post* post = visiblePosts[i];
            if (!post) continue;
            float cardHeight = calculateCardHeight(post, cardWidth);
            Rectangle cardRect = { scrollBounds.x + padX, currentY, cardWidth, cardHeight };
            Rectangle headerRect = { cardRect.x + 12.0f, cardRect.y + 8.0f, cardRect.width - 80.0f, 36.0f };
            Rectangle likeRect = { cardRect.x + 12.0f, cardRect.y + cardRect.height - 32.0f, 72.0f, 28.0f };
            drawHoverTooltip(mousePos, headerRect, "View profile");
            drawHoverTooltip(mousePos, likeRect, "Toggle like");
            currentY += cardHeight + cardSpacing;
        }
    }
}