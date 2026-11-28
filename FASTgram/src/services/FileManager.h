#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "UserManager.h"
#include "ChatManager.h"
#include "NotificationManager.h"
#include "models/Comment.h"
#include "models/SocialGraph.h"
#include "models/Group.h"

class FileManager
{
private:
	std::string dataFolder;

	Account* createAccount(uint8_t tag) const;
	Message* createMessage(uint8_t tag) const;
	Notification* createNotification(uint8_t tag) const;

public:
	explicit FileManager(const std::string& dataFolder = "data");

	void saveUsers(const UserManager& users) const;
	void loadUsers(UserManager& users) const;

	void saveComments(const std::vector<Comment*>& comments) const;
	void loadComments(std::vector<Comment*>& comments) const;

	void saveSocialGraph(const SocialGraph& graph) const;
	void loadSocialGraph(SocialGraph& graph) const;

	void saveMessages(const ChatManager& chats) const;
	void loadMessages(ChatManager& chats) const;

	void saveNotifications(const NotificationManager& notifications) const;
	void loadNotifications(NotificationManager& notifications) const;

	void saveGroups(const std::vector<Group*>& groups) const;
	void loadGroups(std::vector<Group*>& groups) const;
};