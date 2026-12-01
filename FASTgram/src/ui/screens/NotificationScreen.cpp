#include "NotificationScreen.h"
#include "MainShellScreen.h"
#include "../../core/Theme.h"

void NotificationScreen::handleHeaderActions() {
    if (notificationManager == nullptr || currentUser == nullptr) {
        return;
    }

    markAllReadBtn.update();
    clearBtn.update();

    if (markAllReadBtn.isClicked()) {
        notificationManager->markAllRead(currentUser->getId());
    }

    if (clearBtn.isClicked()) {
        notificationManager->clearForUser(currentUser->getId());
        scrollView.setContentHeight(0.0f);
        scrollView.resetScroll();
    }
}

void NotificationScreen::handleItemClicks(Notification* notification, Rectangle itemRect) {
    if (notification == nullptr) {
        return;
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        return;
    }

    Vector2 mousePos = GetMousePosition();
    if (!CheckCollisionPointRec(mousePos, itemRect)) {
        return;
    }

    notification->markAsRead();

    std::string route = notification->getActionRoute();
    int actorUserId = notification->getActorUserId();

    if (route.rfind("post:", 0) == 0 && route.size() > 5) {
        int postId = std::stoi(route.substr(5));
        selectedPostId = postId;
        if (mainShell != nullptr) {
            mainShell->openPostDetail(postId);
        }
    }
    else if (actorUserId > 0) {
        selectedUserId = actorUserId;
        if (mainShell != nullptr) {
            mainShell->openProfile(actorUserId);
        }
    }
}

void NotificationScreen::drawHeader() const {
    DrawRectangleRec(headerBounds, { 24, 24, 28, 255 });
    DrawLine(static_cast<int>(headerBounds.x),
        static_cast<int>(headerBounds.y + headerBounds.height),
        static_cast<int>(headerBounds.x + headerBounds.width),
        static_cast<int>(headerBounds.y + headerBounds.height),
        { 45, 45, 52, 255 });

    float titleX = headerBounds.x + 16.0f;
    float titleY = headerBounds.y + (headerBounds.height - 20.0f) * 0.5f;
    DrawTextEx(Theme::appFont, "Notifications", { titleX, titleY }, 20.0f, 1.0f, WHITE);

    if (notificationManager != nullptr && currentUser != nullptr) {
        int unread = notificationManager->getUnreadCount(currentUser->getId());
        if (unread > 0) {
            std::string badge = std::to_string(unread) + " unread";
            float badgeX = titleX + MeasureTextEx(Theme::appFont, "Notifications", 20.0f, 1.0f).x + 12.0f;
            DrawTextEx(Theme::appFont, badge.c_str(), { badgeX, titleY + 4.0f }, 14.0f, 1.0f, { 100, 165, 255, 255 });
        }
    }

    markAllReadBtn.draw();
    clearBtn.draw();
}

void NotificationScreen::drawNotificationItem(const Notification& notification, Rectangle itemRect) const {
    bool isRead = notification.getIsRead();

    Color cardBg = isRead ? Color{ 26, 26, 32, 255 } : Color{ 34, 40, 56, 255 };
    Color borderCol = isRead ? Color{ 45, 45, 52, 255 } : Color{ 70, 130, 255, 255 };

    DrawRectangleRounded(itemRect, 0.12f, 8, cardBg);
    DrawRectangleRoundedLinesEx(itemRect, 0.12f, 8, 1.0f, borderCol);

    float pad = 12.0f;
    float radius = 16.0f;
    Vector2 iconCenter = { itemRect.x + pad + radius, itemRect.y + itemRect.height * 0.5f };

    std::string iconType = notification.getIconType();
    Color badgeColor = { 70, 130, 255, 255 };
    const char* symbol = "N";

    if (iconType == "like") {
        badgeColor = { 220, 65, 85, 255 };
        symbol = "L";
    }
    else if (iconType == "comment") {
        badgeColor = { 65, 175, 115, 255 };
        symbol = "C";
    }
    else if (iconType == "follow") {
        badgeColor = { 145, 95, 235, 255 };
        symbol = "F";
    }

    DrawCircleV(iconCenter, radius, badgeColor);
    float symW = MeasureTextEx(Theme::appFont, symbol, 15.0f, 1.0f).x;
    DrawTextEx(Theme::appFont, symbol,
        { iconCenter.x - symW * 0.5f, iconCenter.y - 7.5f },
        15.0f,
        1.0f,
        WHITE);

    float textX = itemRect.x + pad + radius * 2.0f + 12.0f;
    float textY = itemRect.y + 12.0f;
    DrawTextEx(Theme::appFont, notification.getText().c_str(), { textX, textY }, 15.0f, 1.0f, WHITE);

    float timeY = itemRect.y + itemRect.height - 22.0f;
    DrawTextEx(Theme::appFont, notification.getTimestamp().c_str(), { textX, timeY }, 12.0f, 1.0f, { 150, 150, 165, 255 });

    if (!isRead) {
        Vector2 dotPos = { itemRect.x + itemRect.width - 16.0f, itemRect.y + itemRect.height * 0.5f };
        DrawCircleV(dotPos, 5.0f, { 70, 150, 255, 255 });
    }
}

void NotificationScreen::drawEmptyState() const {
    const char* title = "No notifications yet";
    const char* subtitle = "Likes, comments, and follows will appear here.";

    float titleFontSize = 18.0f;
    float subFontSize = 14.0f;

    float titleW = MeasureTextEx(Theme::appFont, title, titleFontSize, 1.0f).x;
    float subW = MeasureTextEx(Theme::appFont, subtitle, subFontSize, 1.0f).x;

    float centerX = listBounds.x + listBounds.width * 0.5f;
    float centerY = listBounds.y + listBounds.height * 0.42f;

    DrawTextEx(Theme::appFont, title,
        { centerX - titleW * 0.5f, centerY },
        titleFontSize,
        1.0f,
        WHITE);

    DrawTextEx(Theme::appFont, subtitle,
        { centerX - subW * 0.5f, centerY + 28.0f },
        subFontSize,
        1.0f,
        { 140, 140, 150, 255 });
}

NotificationScreen::NotificationScreen(MainShellScreen* shell, NotificationManager* manager, Account* user)
    : mainShell(shell),
    notificationManager(manager),
    currentUser(user),
    scrollView(shell != nullptr ? shell->getContentBounds() : Rectangle{ 0.0f, 60.0f, 600.0f, 680.0f }),
    markAllReadBtn({ 0, 0, 120, 32 }, "Mark All Read", ButtonStyle::Secondary, 14),
    clearBtn({ 0, 0, 80, 32 }, "Clear", ButtonStyle::Danger, 14),
    itemHeight(68.0f),
    selectedPostId(-1),
    selectedUserId(-1) {

    Rectangle content = (mainShell != nullptr)
        ? mainShell->getContentBounds()
        : Rectangle{ 0.0f, 60.0f, 600.0f, 680.0f };

    float headerHeight = 56.0f;
    headerBounds = { content.x, content.y, content.width, headerHeight };
    listBounds = { content.x, content.y + headerHeight, content.width, content.height - headerHeight };

    scrollView.setBounds(listBounds);

    float pad = 12.0f;
    float btnY = headerBounds.y + (headerBounds.height - 32.0f) * 0.5f;
    clearBtn.setBounds({ headerBounds.x + headerBounds.width - pad - 80.0f, btnY, 80.0f, 32.0f });
    markAllReadBtn.setBounds({ headerBounds.x + headerBounds.width - pad - 80.0f - 8.0f - 120.0f, btnY, 120.0f, 32.0f });
}

NotificationScreen::~NotificationScreen() {
   
}

void NotificationScreen::onEnter() {
    selectedPostId = -1;
    selectedUserId = -1;

    Rectangle content = (mainShell != nullptr)
        ? mainShell->getContentBounds()
        : Rectangle{ 0.0f, 60.0f, 600.0f, 680.0f };

    float headerHeight = 56.0f;
    headerBounds = { content.x, content.y, content.width, headerHeight };
    listBounds = { content.x, content.y + headerHeight, content.width, content.height - headerHeight };

    scrollView.setBounds(listBounds);

    float pad = 12.0f;
    float btnY = headerBounds.y + (headerBounds.height - 32.0f) * 0.5f;
    clearBtn.setBounds({ headerBounds.x + headerBounds.width - pad - 80.0f, btnY, 80.0f, 32.0f });
    markAllReadBtn.setBounds({ headerBounds.x + headerBounds.width - pad - 80.0f - 8.0f - 120.0f, btnY, 120.0f, 32.0f });

    float totalHeight = 0.0f;
    if (notificationManager != nullptr && currentUser != nullptr) {
        int outCount = 0;
        Notification** items = notificationManager->getForUser(currentUser->getId(), outCount);
        if (items != nullptr) {
            float spacing = 10.0f;
            totalHeight = outCount * (itemHeight + spacing) + 12.0f;
            delete[] items; // free the temporary pointer array returned by getForUser
        }
    }

    scrollView.setContentHeight(totalHeight);
    scrollView.resetScroll();
}

void NotificationScreen::onExit() {
    selectedPostId = -1;
    selectedUserId = -1;
}

void NotificationScreen::update() {
    handleHeaderActions();
    scrollView.update();

    if (notificationManager == nullptr || currentUser == nullptr) {
        return;
    }

    Vector2 mousePos = GetMousePosition();
    if (!CheckCollisionPointRec(mousePos, listBounds)) {
        return;
    }

    int outCount = 0;
    Notification** items = notificationManager->getForUser(currentUser->getId(), outCount);
    if (items == nullptr || outCount == 0) {
        return;
    }

    float padX = 16.0f;
    float cardWidth = listBounds.width - (padX * 2.0f);
    float spacing = 10.0f;
    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();

    // iterate newest first (end of list to start)
    for (int i = outCount - 1; i >= 0; i--) {
        Notification* notif = items[i];
        if (notif == nullptr) {
            continue;
        }

        Rectangle itemRect = {
            listBounds.x + padX,
            currentY,
            cardWidth,
            itemHeight
        };

        if (itemRect.y + itemRect.height >= listBounds.y &&
            itemRect.y <= listBounds.y + listBounds.height) {
            handleItemClicks(notif, itemRect);
        }

        currentY += itemHeight + spacing;
    }

    delete[] items;
}

void NotificationScreen::draw() const {
    drawHeader();

    if (notificationManager == nullptr || currentUser == nullptr) {
        drawEmptyState();
        return;
    }

    int outCount = 0;
    Notification** items = notificationManager->getForUser(currentUser->getId(), outCount);

    if (items == nullptr || outCount == 0) {
        drawEmptyState();
        return;
    }

    BeginScissorMode(
        static_cast<int>(listBounds.x),
        static_cast<int>(listBounds.y),
        static_cast<int>(listBounds.width),
        static_cast<int>(listBounds.height)
    );

    float padX = 16.0f;
    float cardWidth = listBounds.width - (padX * 2.0f);
    float spacing = 10.0f;
    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();

    // render newest first (end of list to start)
    for (int i = outCount - 1; i >= 0; i--) {
        Notification* notif = items[i];
        if (notif == nullptr) {
            continue;
        }

        Rectangle itemRect = {
            listBounds.x + padX,
            currentY,
            cardWidth,
            itemHeight
        };

        if (itemRect.y + itemRect.height >= listBounds.y &&
            itemRect.y <= listBounds.y + listBounds.height) {
            drawNotificationItem(*notif, itemRect);
        }

        currentY += itemHeight + spacing;
    }

    EndScissorMode();
    scrollView.draw();

    delete[] items;
}