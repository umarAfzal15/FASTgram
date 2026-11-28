#pragma once
#include "raylib.h"
#include "Screen.h"
#include "../Widgets/ScrollView.h"
#include "../Widgets/Button.h"
#include "../../models/Account.h"
#include "../../models/SocialGraph.h"
#include "../../services/ChatManager.h"
#include "../../services/UserManager.h"
#include <string>
#include <vector>

class MainShellScreen;

enum class ChatViewMode {
    Inbox = 0,
    Requests = 1,
    NewChat = 2,
    Conversation = 3
};

class ChatScreen : public Screen {
private:
    MainShellScreen* mainShell;
    ChatManager* chatManager;
    UserManager* userManager;
    SocialGraph* socialGraph;
    Account* currentUser;

    ScrollView scrollView;
    Button backBtn;
    Button inboxTabBtn;
    Button requestsTabBtn;
    Button newChatBtn;
    Button sendBtn;

    ChatViewMode mode;
    int activePartnerId;
    std::string inputBuffer;
    float cursorBlinkTimer;

    Rectangle headerBounds;
    Rectangle subBarBounds;
    Rectangle listBounds;
    Rectangle inputBarBounds;
    Rectangle textBoxBounds;

    void updateLayout();
    void updateTabStyles();
    void rebuildContentHeight();
    std::string getCurrentTimestamp() const;
    std::string getPartnerDisplayName(int partnerId) const;
    std::string getPartnerHandle(int partnerId) const;
    void openConversation(int partnerId);
    void sendCurrentInput();

    void handleInboxInput();
    void handleConversationInput();

    void drawHeader() const;
    void drawInboxList(const std::vector<int>& partnerIds, const char* emptyMsg) const;
    void drawNewChatList() const;
    void drawConversation() const;
    void drawInputBar() const;

public:
    ChatScreen(MainShellScreen* shell,
        ChatManager* chatMgr,
        UserManager* userMgr,
        SocialGraph* graph,
        Account* user,
        int initialPartnerId = -1);
    ~ChatScreen() override = default;

    void onEnter() override;
    void onExit() override;
    void update() override;
    void draw() const override;
};