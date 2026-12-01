#pragma once
#include "raylib.h"
#include "Screen.h"
#include "../Widgets/ScrollView.h"
#include "../Widgets/Button.h"
#include "../Widgets/Avatar.h"
#include "../../models/Account.h"
#include "../../services/NotificationManager.h"
#include <string>

class MainShellScreen;

class NotificationScreen : public Screen {
private:
    // Dependencies
    MainShellScreen* mainShell;
    NotificationManager* notificationManager;
    Account* currentUser;

    // UI Components
    ScrollView scrollView;
    Button markAllReadBtn;
    Button clearBtn;

    // Layout & Bounds
    Rectangle headerBounds;
    Rectangle listBounds;
    float itemHeight;

    // Navigation State
    int selectedPostId;
    int selectedUserId;

    // Internal Helper Methods
    void handleHeaderActions();
    void handleItemClicks(Notification* notification, Rectangle itemRect);
    void drawHeader() const;
    void drawNotificationItem(const Notification& notification, Rectangle itemRect) const;
    void drawEmptyState() const;

public:
    NotificationScreen(MainShellScreen* shell, NotificationManager* manager, Account* user);
    ~NotificationScreen() override;

    // Lifecycle Methods (inherited from Screen)
    void onEnter() override;
    void onExit() override;
    void update() override;
    void draw() const override;
};
