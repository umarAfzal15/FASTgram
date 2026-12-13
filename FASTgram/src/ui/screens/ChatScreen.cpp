#include "ChatScreen.h"
#include "MainShellScreen.h"
#include "../../core/Theme.h"
#include <ctime>
#include <cstdio>
#include <algorithm>

static const float CHAT_HEADER_H = 56.0f;
static const float CHAT_SUBBAR_H = 44.0f;
static const float CHAT_INPUT_H = 56.0f;
static const float CHAT_ROW_H = 68.0f;
static const float CHAT_ROW_GAP = 8.0f;
static const float CHAT_PAD_X = 14.0f;

ChatScreen::ChatScreen(MainShellScreen* shell,
    ChatManager* chatMgr,
    UserManager* userMgr,
    SocialGraph* graph,
    Account* user,
    int initialPartnerId)
    : mainShell(shell),
    chatManager(chatMgr),
    userManager(userMgr),
    socialGraph(graph),
    currentUser(user),
    scrollView({ 0.0f, 100.0f, 480.0f, 640.0f }),
    backBtn({ 0, 0, 68, 32 }, "Back", ButtonStyle::Secondary, 13),
    inboxTabBtn({ 0, 0, 110, 30 }, "Primary", ButtonStyle::Primary, 13),
    requestsTabBtn({ 0, 0, 110, 30 }, "Requests", ButtonStyle::Secondary, 13),
    newChatBtn({ 0, 0, 84, 30 }, "+ New", ButtonStyle::Secondary, 13),
    sendBtn({ 0, 0, 74, 36 }, "Send", ButtonStyle::Primary, 14),
    mode(ChatViewMode::Inbox),
    activePartnerId(-1),
    cursorBlinkTimer(0.0f) {
    updateLayout();
    if (initialPartnerId > 0) {
        openConversation(initialPartnerId);
    }
    else {
        updateTabStyles();
        rebuildContentHeight();
    }
}

void ChatScreen::updateLayout() {
    Rectangle content = (mainShell != nullptr)
        ? mainShell->getContentBounds()
        : Rectangle{ 0.0f, 56.0f, 480.0f, 684.0f };

    headerBounds = { content.x, content.y, content.width, CHAT_HEADER_H };
    backBtn.setBounds({ headerBounds.x + 12.0f, headerBounds.y + (CHAT_HEADER_H - 32.0f) * 0.5f, 68.0f, 32.0f });

    if (mode == ChatViewMode::Conversation) {
        subBarBounds = { 0.0f, 0.0f, 0.0f, 0.0f };
        inputBarBounds = { content.x, content.y + content.height - CHAT_INPUT_H, content.width, CHAT_INPUT_H };
        listBounds = {
            content.x,
            content.y + CHAT_HEADER_H,
            content.width,
            content.height - CHAT_HEADER_H - CHAT_INPUT_H
        };

        float sendW = 74.0f;
        float inputH = 38.0f;
        float inputY = inputBarBounds.y + (CHAT_INPUT_H - inputH) * 0.5f;
        sendBtn.setBounds({ inputBarBounds.x + inputBarBounds.width - sendW - 12.0f, inputY, sendW, inputH });
        textBoxBounds = {
            inputBarBounds.x + 12.0f,
            inputY,
            inputBarBounds.width - sendW - 32.0f,
            inputH
        };
    }
    else {
        inputBarBounds = { 0.0f, 0.0f, 0.0f, 0.0f };
        subBarBounds = { content.x, content.y + CHAT_HEADER_H, content.width, CHAT_SUBBAR_H };
        listBounds = {
            content.x,
            content.y + CHAT_HEADER_H + CHAT_SUBBAR_H,
            content.width,
            content.height - CHAT_HEADER_H - CHAT_SUBBAR_H
        };

        float btnY = subBarBounds.y + (CHAT_SUBBAR_H - 30.0f) * 0.5f;
        float gap = 8.0f;
        float newW = 84.0f;
        float tabW = (subBarBounds.width - (CHAT_PAD_X * 2.0f) - newW - (gap * 2.0f)) * 0.5f;

        inboxTabBtn.setBounds({ subBarBounds.x + CHAT_PAD_X, btnY, tabW, 30.0f });
        requestsTabBtn.setBounds({ subBarBounds.x + CHAT_PAD_X + tabW + gap, btnY, tabW, 30.0f });
        newChatBtn.setBounds({ subBarBounds.x + subBarBounds.width - CHAT_PAD_X - newW, btnY, newW, 30.0f });
    }

    scrollView.setBounds(listBounds);
}

void ChatScreen::updateTabStyles() {
    inboxTabBtn.setStyle(mode == ChatViewMode::Inbox ? ButtonStyle::Primary : ButtonStyle::Secondary);
    requestsTabBtn.setStyle(mode == ChatViewMode::Requests ? ButtonStyle::Primary : ButtonStyle::Secondary);
    newChatBtn.setStyle(mode == ChatViewMode::NewChat ? ButtonStyle::Primary : ButtonStyle::Secondary);
}

std::string ChatScreen::getCurrentTimestamp() const {
    std::time_t now = std::time(nullptr);
    std::tm localTm{};
#ifdef _WIN32
    localtime_s(&localTm, &now);
#else
    localtime_r(&now, &localTm);
#endif
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", localTm.tm_hour, localTm.tm_min);
    return std::string(buf);
}

std::string ChatScreen::getPartnerDisplayName(int partnerId) const {
    if (partnerId == 999) {
        return "FASTgram Assistant";
    }
    if (userManager != nullptr) {
        Account* acc = userManager->findById(partnerId);
        if (acc != nullptr) {
            return acc->getDisplayName();
        }
    }
    return "User #" + std::to_string(partnerId);
}

std::string ChatScreen::getPartnerHandle(int partnerId) const {
    if (partnerId == 999) {
        return "@fastgram_bot";
    }
    if (userManager != nullptr) {
        Account* acc = userManager->findById(partnerId);
        if (acc != nullptr) {
            return "@" + acc->getUsername();
        }
    }
    return "@user";
}

void ChatScreen::rebuildContentHeight() {
    if (currentUser == nullptr) {
        scrollView.setContentHeight(0.0f);
        scrollView.resetScroll();
        return;
    }

    int viewerId = currentUser->getId();

    if (mode == ChatViewMode::Inbox || mode == ChatViewMode::Requests) {
        int count = 0;
        if (chatManager != nullptr && socialGraph != nullptr) {
            std::vector<int> partners = (mode == ChatViewMode::Inbox)
                ? chatManager->getInboxPartners(viewerId, *socialGraph)
                : chatManager->getMessageRequestPartners(viewerId, *socialGraph);
            count = static_cast<int>(partners.size());
        }
        // Always include FASTgram Assistant at the top of Primary Inbox if not already listed
        if (mode == ChatViewMode::Inbox) {
            count = std::max(count, 1);
        }
        float totalH = (count > 0) ? (count * (CHAT_ROW_H + CHAT_ROW_GAP) + 12.0f) : 0.0f;
        scrollView.setContentHeight(totalH);
        scrollView.resetScroll();
    }
    else if (mode == ChatViewMode::NewChat) {
        int count = 1; // FASTgram Assistant
        if (userManager != nullptr) {
            for (Account* acc : userManager->getAllAccounts()) {
                if (acc != nullptr && acc->getId() != viewerId) {
                    ++count;
                }
            }
        }
        float totalH = count * (CHAT_ROW_H + CHAT_ROW_GAP) + 12.0f;
        scrollView.setContentHeight(totalH);
        scrollView.resetScroll();
    }
    else if (mode == ChatViewMode::Conversation) {
        float totalH = 16.0f;
        if (chatManager != nullptr && activePartnerId > 0) {
            std::vector<Message*> convo = chatManager->getConversation(viewerId, activePartnerId);
            for (Message* msg : convo) {
                if (msg == nullptr) continue;
                float bubbleH = (msg->getType() == "Photo" || msg->getType() == "SharedPost") ? 74.0f : 54.0f;
                totalH += bubbleH + 10.0f;
            }
        }
        scrollView.setContentHeight(totalH);
        scrollView.resetScroll();
    }
}

void ChatScreen::openConversation(int partnerId) {
    activePartnerId = partnerId;
    mode = ChatViewMode::Conversation;
    inputBuffer.clear();

    if (chatManager != nullptr && currentUser != nullptr) {
        chatManager->markConversationSeen(currentUser->getId(), partnerId);
    }

    updateLayout();
    rebuildContentHeight();
}

void ChatScreen::sendCurrentInput() {
    if (chatManager == nullptr || currentUser == nullptr || activePartnerId <= 0) {
        return;
    }

    size_t start = inputBuffer.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) {
        inputBuffer.clear();
        return;
    }
    size_t end = inputBuffer.find_last_not_of(" \t\r\n");
    std::string trimmed = inputBuffer.substr(start, end - start + 1);
    std::string ts = getCurrentTimestamp();

    chatManager->sendTextMessage(currentUser->getId(), activePartnerId, ts, trimmed);
    chatManager->sendSocketMessage(currentUser->getId(), activePartnerId, ts, trimmed);
    inputBuffer.clear();
    rebuildContentHeight();
}

void ChatScreen::onEnter() {
    if (chatManager != nullptr && !chatManager->isSocketConnected()) {
        chatManager->connectSocket("127.0.0.1", 8080);
    }
    updateLayout();
    updateTabStyles();
    rebuildContentHeight();
}

void ChatScreen::onExit() {
    scrollView.resetScroll();
}

void ChatScreen::handleInboxInput() {
    inboxTabBtn.update();
    requestsTabBtn.update();
    newChatBtn.update();

    if (inboxTabBtn.isClicked() && mode != ChatViewMode::Inbox) {
        mode = ChatViewMode::Inbox;
        updateTabStyles();
        rebuildContentHeight();
        return;
    }
    if (requestsTabBtn.isClicked() && mode != ChatViewMode::Requests) {
        mode = ChatViewMode::Requests;
        updateTabStyles();
        rebuildContentHeight();
        return;
    }
    if (newChatBtn.isClicked() && mode != ChatViewMode::NewChat) {
        mode = ChatViewMode::NewChat;
        updateTabStyles();
        rebuildContentHeight();
        return;
    }

    if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || currentUser == nullptr) {
        return;
    }

    Vector2 mouse = GetMousePosition();
    if (!CheckCollisionPointRec(mouse, listBounds)) {
        return;
    }

    int viewerId = currentUser->getId();
    float rowW = listBounds.width - (CHAT_PAD_X * 2.0f);
    float currentY = listBounds.y + 10.0f - scrollView.getScrollOffset();

    std::vector<int> candidates;
    if (mode == ChatViewMode::NewChat) {
        candidates.push_back(999);
        if (userManager != nullptr) {
            for (Account* acc : userManager->getAllAccounts()) {
                if (acc != nullptr && acc->getId() != viewerId) {
                    candidates.push_back(acc->getId());
                }
            }
        }
    }
    else {
        if (chatManager != nullptr && socialGraph != nullptr) {
            candidates = (mode == ChatViewMode::Inbox)
                ? chatManager->getInboxPartners(viewerId, *socialGraph)
                : chatManager->getMessageRequestPartners(viewerId, *socialGraph);
        }
        if (mode == ChatViewMode::Inbox) {
            if (std::find(candidates.begin(), candidates.end(), 999) == candidates.end()) {
                candidates.insert(candidates.begin(), 999);
            }
        }
    }

    for (int partnerId : candidates) {
        Rectangle rowRect = { listBounds.x + CHAT_PAD_X, currentY, rowW, CHAT_ROW_H };
        if (CheckCollisionPointRec(mouse, rowRect)) {
            openConversation(partnerId);
            return;
        }
        currentY += CHAT_ROW_H + CHAT_ROW_GAP;
    }
}

void ChatScreen::handleConversationInput() {
    cursorBlinkTimer += GetFrameTime();
    if (cursorBlinkTimer >= 1.0f) {
        cursorBlinkTimer = 0.0f;
    }

    int key = GetCharPressed();
    while (key > 0) {
        if (key >= 32 && key <= 126 && inputBuffer.size() < 240) {
            inputBuffer.push_back(static_cast<char>(key));
        }
        key = GetCharPressed();
    }

    if (IsKeyPressed(KEY_BACKSPACE) && !inputBuffer.empty()) {
        inputBuffer.pop_back();
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        sendCurrentInput();
        return;
    }

    sendBtn.update();
    if (sendBtn.isClicked()) {
        sendCurrentInput();
        return;
    }

    // Allow clicking a SharedPost bubble to open PostDetailScreen
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && chatManager != nullptr && currentUser != nullptr && mainShell != nullptr) {
        Vector2 mouse = GetMousePosition();
        if (CheckCollisionPointRec(mouse, listBounds)) {
            int viewerId = currentUser->getId();
            std::vector<Message*> convo = chatManager->getConversation(viewerId, activePartnerId);
            float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();
            float maxBubbleW = listBounds.width * 0.72f;

            for (Message* msg : convo) {
                if (msg == nullptr) continue;
                bool isShared = (msg->getType() == "SharedPost");
                float bubbleH = (msg->getType() == "Photo" || isShared) ? 74.0f : 54.0f;

                if (isShared) {
                    bool isMine = (msg->getSenderId() == viewerId);
                    float bubbleX = isMine
                        ? (listBounds.x + listBounds.width - CHAT_PAD_X - maxBubbleW)
                        : (listBounds.x + CHAT_PAD_X);
                    Rectangle bubbleRect = { bubbleX, currentY, maxBubbleW, bubbleH };
                    if (CheckCollisionPointRec(mouse, bubbleRect)) {
                        SharedPostMessage* shared = static_cast<SharedPostMessage*>(msg);
                        mainShell->openPostDetail(shared->getSharedPostId());
                        return;
                    }
                }
                currentY += bubbleH + 10.0f;
            }
        }
    }
}

void ChatScreen::update() {
    updateLayout();

    backBtn.update();
    if (backBtn.isClicked()) {
        if (mode == ChatViewMode::Conversation) {
            mode = ChatViewMode::Inbox;
            activePartnerId = -1;
            updateLayout();
            updateTabStyles();
            rebuildContentHeight();
        }
        else if (mainShell != nullptr) {
            mainShell->popDetailScreen();
        }
        return;
    }

    scrollView.update();

    if (chatManager != nullptr && currentUser != nullptr) {
        int inSender = 0;
        int inReceiver = 0;
        std::string inTs;
        std::string inText;
        bool addedAny = false;

        while (chatManager->pollSocketMessage(inSender, inReceiver, inTs, inText)) {
            if (inReceiver == currentUser->getId() && inSender != currentUser->getId()) {
                chatManager->receiveRemoteTextMessage(inSender, inReceiver, inTs, inText);
                if (mode == ChatViewMode::Conversation && activePartnerId == inSender) {
                    chatManager->markConversationSeen(currentUser->getId(), activePartnerId);
                }
                addedAny = true;
            }
        }

        if (addedAny) {
            rebuildContentHeight();
        }
    }

    if (mode == ChatViewMode::Conversation) {
        handleConversationInput();
    }
    else {
        handleInboxInput();
    }
}

void ChatScreen::drawHeader() const {
    DrawRectangleRec(headerBounds, Theme::surface());
    DrawLineEx(
        { headerBounds.x, headerBounds.y + headerBounds.height },
        { headerBounds.x + headerBounds.width, headerBounds.y + headerBounds.height },
        1.0f,
        Theme::border()
    );

    backBtn.draw();

    std::string title = (mode == ChatViewMode::Conversation)
        ? getPartnerDisplayName(activePartnerId)
        : "Direct Messages";

    float titleX = headerBounds.x + 92.0f;
    float maxTitleW = headerBounds.width - 106.0f;
    if (MeasureTextEx(Theme::appFont, title.c_str(), 18.0f, 1.0f).x > maxTitleW) {
        while (title.size() > 3 && MeasureTextEx(Theme::appFont, (title + "...").c_str(), 18.0f, 1.0f).x > maxTitleW) {
            title.pop_back();
        }
        title += "...";
    }

    if (mode == ChatViewMode::Conversation) {
        DrawTextEx(Theme::appFont, title.c_str(), { titleX, headerBounds.y + 10.0f }, 17.0f, 1.0f, Theme::primaryText());
        std::string handle = getPartnerHandle(activePartnerId);
        DrawTextEx(Theme::appFont, handle.c_str(), { titleX, headerBounds.y + 31.0f }, 12.0f, 1.0f, Theme::secondaryText());
    }
    else {
        DrawTextEx(Theme::appFont, title.c_str(), { titleX, headerBounds.y + (CHAT_HEADER_H - 18.0f) * 0.5f }, 18.0f, 1.0f, Theme::primaryText());
    }
}

void ChatScreen::drawInboxList(const std::vector<int>& partnerIds, const char* emptyMsg) const {
    if (partnerIds.empty()) {
        float textW = MeasureTextEx(Theme::appFont, emptyMsg, 15.0f, 1.0f).x;
        DrawTextEx(
            Theme::appFont,
            emptyMsg,
            { listBounds.x + (listBounds.width - textW) * 0.5f, listBounds.y + listBounds.height * 0.42f },
            15.0f,
            1.0f,
            Theme::secondaryText()
        );
        return;
    }

    int viewerId = (currentUser != nullptr) ? currentUser->getId() : -1;
    float rowW = listBounds.width - (CHAT_PAD_X * 2.0f);
    float currentY = listBounds.y + 10.0f - scrollView.getScrollOffset();

    for (int partnerId : partnerIds) {
        Rectangle rowRect = { listBounds.x + CHAT_PAD_X, currentY, rowW, CHAT_ROW_H };

        if (rowRect.y + rowRect.height >= listBounds.y && rowRect.y <= listBounds.y + listBounds.height) {
            bool hovered = CheckCollisionPointRec(GetMousePosition(), rowRect);
            DrawRectangleRounded(rowRect, 0.16f, 8, hovered ? Theme::surfaceHover() : Theme::surface());
            DrawRectangleRoundedLinesEx(rowRect, 0.16f, 8, 1.0f, Theme::border());

            std::string name = getPartnerDisplayName(partnerId);
            char initial[2] = { name.empty() ? '?' : static_cast<char>(std::toupper(name[0])), '\0' };

            Vector2 avatarCenter = { rowRect.x + 30.0f, rowRect.y + rowRect.height * 0.5f };
            Color avatarCol = (partnerId == 999) ? Theme::accent() : Color{ 70, 120, 180, 255 };
            DrawCircleV(avatarCenter, 20.0f, avatarCol);
            Vector2 initSize = MeasureTextEx(Theme::appFont, initial, 16.0f, 1.0f);
            DrawTextEx(Theme::appFont, initial, { avatarCenter.x - initSize.x * 0.5f, avatarCenter.y - initSize.y * 0.5f }, 16.0f, 1.0f, WHITE);

            int unread = (chatManager != nullptr && viewerId > 0)
                ? chatManager->getUnreadCount(viewerId, partnerId)
                : 0;

            float textX = rowRect.x + 60.0f;
            float maxTextW = rowRect.width - (unread > 0 ? 104.0f : 74.0f);

            DrawTextEx(Theme::appFont, name.c_str(), { textX, rowRect.y + 13.0f }, 15.0f, 1.0f, Theme::primaryText());

            std::string preview = (chatManager != nullptr && viewerId > 0)
                ? chatManager->getLastMessageSummary(viewerId, partnerId)
                : getPartnerHandle(partnerId);
            if (preview.empty()) {
                preview = (partnerId == 999) ? "Ask anything about FASTgram..." : "Tap to start chatting";
            }

            if (MeasureTextEx(Theme::appFont, preview.c_str(), 13.0f, 1.0f).x > maxTextW) {
                while (preview.size() > 3 && MeasureTextEx(Theme::appFont, (preview + "...").c_str(), 13.0f, 1.0f).x > maxTextW) {
                    preview.pop_back();
                }
                preview += "...";
            }
            DrawTextEx(Theme::appFont, preview.c_str(), { textX, rowRect.y + 37.0f }, 13.0f, 1.0f, Theme::secondaryText());

            if (unread > 0) {
                Rectangle badge = { rowRect.x + rowRect.width - 36.0f, rowRect.y + (rowRect.height - 22.0f) * 0.5f, 24.0f, 22.0f };
                DrawRectangleRounded(badge, 0.5f, 8, Theme::accent());
                std::string countStr = std::to_string(unread);
                float cw = MeasureTextEx(Theme::appFont, countStr.c_str(), 12.0f, 1.0f).x;
                DrawTextEx(Theme::appFont, countStr.c_str(), { badge.x + (badge.width - cw) * 0.5f, badge.y + 5.0f }, 12.0f, 1.0f, WHITE);
            }
        }

        currentY += CHAT_ROW_H + CHAT_ROW_GAP;
    }
}

void ChatScreen::drawNewChatList() const {
    int viewerId = (currentUser != nullptr) ? currentUser->getId() : -1;
    std::vector<int> allTargets;
    allTargets.push_back(999);

    if (userManager != nullptr) {
        for (Account* acc : userManager->getAllAccounts()) {
            if (acc != nullptr && acc->getId() != viewerId) {
                allTargets.push_back(acc->getId());
            }
        }
    }

    drawInboxList(allTargets, "No other users registered yet.");
}

void ChatScreen::drawConversation() const {
    if (chatManager == nullptr || currentUser == nullptr) {
        return;
    }

    int viewerId = currentUser->getId();
    std::vector<Message*> convo = chatManager->getConversation(viewerId, activePartnerId);

    if (convo.empty()) {
        const char* hint = (activePartnerId == 999)
            ? "Say hi to FASTgram Assistant!"
            : "No messages yet. Say hello!";
        float tw = MeasureTextEx(Theme::appFont, hint, 15.0f, 1.0f).x;
        DrawTextEx(
            Theme::appFont,
            hint,
            { listBounds.x + (listBounds.width - tw) * 0.5f, listBounds.y + listBounds.height * 0.42f },
            15.0f,
            1.0f,
            Theme::secondaryText()
        );
        return;
    }

    float currentY = listBounds.y + 12.0f - scrollView.getScrollOffset();
    float maxBubbleW = listBounds.width * 0.72f;

    for (Message* msg : convo) {
        if (msg == nullptr) continue;

        bool isMine = (msg->getSenderId() == viewerId);
        std::string type = msg->getType();
        float bubbleH = (type == "Photo" || type == "SharedPost") ? 74.0f : 54.0f;

        if (currentY + bubbleH >= listBounds.y && currentY <= listBounds.y + listBounds.height) {
            std::string bodyText = msg->getPreview();
            if (type == "Text") {
                bodyText = static_cast<TextMessage*>(msg)->getText();
            }
            else if (type == "Photo") {
                bodyText = "[Photo] " + static_cast<PhotoMessage*>(msg)->getImagePath();
            }
            else if (type == "SharedPost") {
                bodyText = "Shared Post #" + std::to_string(static_cast<SharedPostMessage*>(msg)->getSharedPostId()) + " (Tap to view)";
            }

            float textW = MeasureTextEx(Theme::appFont, bodyText.c_str(), 14.0f, 1.0f).x;
            float bubbleW = std::min(maxBubbleW, std::max(115.0f, textW + 24.0f));

            if (MeasureTextEx(Theme::appFont, bodyText.c_str(), 14.0f, 1.0f).x > bubbleW - 24.0f) {
                while (bodyText.size() > 3 && MeasureTextEx(Theme::appFont, (bodyText + "...").c_str(), 14.0f, 1.0f).x > bubbleW - 24.0f) {
                    bodyText.pop_back();
                }
                bodyText += "...";
            }

            float bubbleX = isMine
                ? (listBounds.x + listBounds.width - CHAT_PAD_X - bubbleW)
                : (listBounds.x + CHAT_PAD_X);

            Rectangle bubbleRect = { bubbleX, currentY, bubbleW, bubbleH };
            Color bubbleBg = isMine ? Theme::accent() : Theme::surface();
            Color textCol = isMine ? WHITE : Theme::primaryText();
            Color metaCol = isMine ? Color{ 230, 235, 255, 255 } : Theme::secondaryText();

            DrawRectangleRounded(bubbleRect, 0.22f, 8, bubbleBg);
            if (!isMine) {
                DrawRectangleRoundedLinesEx(bubbleRect, 0.22f, 8, 1.0f, Theme::border());
            }

            DrawTextEx(Theme::appFont, bodyText.c_str(), { bubbleRect.x + 12.0f, bubbleRect.y + 10.0f }, 14.0f, 1.0f, textCol);

            std::string meta = msg->getTimestamp();
            if (isMine) {
                meta += " • " + msg->getStatus();
            }
            DrawTextEx(Theme::appFont, meta.c_str(), { bubbleRect.x + 12.0f, bubbleRect.y + bubbleH - 20.0f }, 11.0f, 1.0f, metaCol);
        }

        currentY += bubbleH + 10.0f;
    }
}

void ChatScreen::drawInputBar() const {
    DrawRectangleRec(inputBarBounds, Theme::surface());
    DrawLineEx(
        { inputBarBounds.x, inputBarBounds.y },
        { inputBarBounds.x + inputBarBounds.width, inputBarBounds.y },
        1.0f,
        Theme::border()
    );

    DrawRectangleRounded(textBoxBounds, 0.25f, 8, Theme::background());
    DrawRectangleRoundedLinesEx(textBoxBounds, 0.25f, 8, 1.0f, Theme::accent());

    if (inputBuffer.empty()) {
        DrawTextEx(
            Theme::appFont,
            "Type a message...",
            { textBoxBounds.x + 12.0f, textBoxBounds.y + (textBoxBounds.height - 14.0f) * 0.5f },
            14.0f,
            1.0f,
            Theme::secondaryText()
        );
    }
    else {
        std::string visible = inputBuffer;
        float maxW = textBoxBounds.width - 24.0f;
        while (!visible.empty() && MeasureTextEx(Theme::appFont, visible.c_str(), 14.0f, 1.0f).x > maxW) {
            visible.erase(0, 1);
        }
        std::string display = (cursorBlinkTimer < 0.5f) ? (visible + "|") : visible;
        DrawTextEx(
            Theme::appFont,
            display.c_str(),
            { textBoxBounds.x + 12.0f, textBoxBounds.y + (textBoxBounds.height - 14.0f) * 0.5f },
            14.0f,
            1.0f,
            Theme::primaryText()
        );
    }

    sendBtn.draw();
}

void ChatScreen::draw() const {
    drawHeader();

    if (mode != ChatViewMode::Conversation) {
        DrawRectangleRec(subBarBounds, Theme::background());
        DrawLineEx(
            { subBarBounds.x, subBarBounds.y + subBarBounds.height },
            { subBarBounds.x + subBarBounds.width, subBarBounds.y + subBarBounds.height },
            1.0f,
            Theme::border()
        );
        inboxTabBtn.draw();
        requestsTabBtn.draw();
        newChatBtn.draw();
    }

    BeginScissorMode(
        static_cast<int>(listBounds.x),
        static_cast<int>(listBounds.y),
        static_cast<int>(listBounds.width),
        static_cast<int>(listBounds.height)
    );

    if (mode == ChatViewMode::Conversation) {
        drawConversation();
    }
    else if (mode == ChatViewMode::NewChat) {
        drawNewChatList();
    }
    else {
        int viewerId = (currentUser != nullptr) ? currentUser->getId() : -1;
        std::vector<int> partners;
        if (chatManager != nullptr && socialGraph != nullptr && viewerId > 0) {
            partners = (mode == ChatViewMode::Inbox)
                ? chatManager->getInboxPartners(viewerId, *socialGraph)
                : chatManager->getMessageRequestPartners(viewerId, *socialGraph);
        }
        if (mode == ChatViewMode::Inbox) {
            if (std::find(partners.begin(), partners.end(), 999) == partners.end()) {
                partners.insert(partners.begin(), 999);
            }
        }
        const char* emptyMsg = (mode == ChatViewMode::Inbox)
            ? "No conversations yet."
            : "No message requests.";
        drawInboxList(partners, emptyMsg);
    }

    EndScissorMode();
    scrollView.draw();

    if (mode == ChatViewMode::Conversation) {
        drawInputBar();
    }
}