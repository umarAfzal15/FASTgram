#pragma once
#include "services/UserManager.h"
#include "services/PostManager.h"
#include "services/ChatManager.h"
#include "models/SocialGraph.h"
#include "models/Group.h"
#include <vector>

class SampleDataSeeder {
public:
    // Populates default FAST-NUCES Islamabad accounts, posts, follows, groups, and chats if users.dat is empty
    static bool seedIfEmpty(UserManager& users,
        PostManager& posts,
        SocialGraph& graph,
        ChatManager* chatManager = nullptr,
        std::vector<Group>* groups = nullptr);
};