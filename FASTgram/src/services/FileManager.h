// FileManager: Binary persistence, FTG1 integrity verification, and recovery

#pragma once
#include <cstdint>
#include <string>
#include <vector>
#include "UserManager.h"
#include "PostManager.h"
#include "ChatManager.h"
#include "NotificationManager.h"
#include "models/Comment.h"
#include "models/SocialGraph.h"
#include "models/Group.h"

struct StartupReport {
	bool allOk = true;
	std::vector<std::string> problems;

	std::string summary() const {
		if (problems.empty()) {
			return "";
		}
		std::string joined;
		for (size_t i = 0; i < problems.size(); ++i) {
			if (i > 0) {
				joined += " | ";
			}
			joined += problems[i];
		}
		return joined;
	}
};

// FileManager holds non-owning pointers to the application's managers and collections.
// It owns no manager memory; Application creates and destroys all managers first.
class FileManager
{
private:
	std::string dataFolder;

	UserManager* usersPtr = nullptr;
	SocialGraph* graphPtr = nullptr;
	PostManager* postsPtr = nullptr;
	std::vector<Comment*>* commentsPtr = nullptr;
	std::vector<Group*>* groupsPtr = nullptr;
	ChatManager* chatsPtr = nullptr;
	NotificationManager* notificationsPtr = nullptr;

	Account* createAccount(uint8_t tag) const;
	Message* createMessage(uint8_t tag) const;
	Notification* createNotification(uint8_t tag) const;

	enum class FileFormat {
		FramedRecords,
		CommentsRaw,
		FollowsRaw
	};

	bool checkBinaryFile(const std::string& filename, FileFormat format, std::string& outError) const;
	void quarantineCorruptFile(const std::string& filename) const;
	void cleanupTempFiles() const;

public:
	explicit FileManager(const std::string& dataFolder = "data");

	FileManager(const std::string& dataFolder,
		UserManager& users,
		SocialGraph& graph,
		PostManager& posts,
		std::vector<Comment*>& comments,
		std::vector<Group*>& groups,
		ChatManager& chats,
		NotificationManager& notifications);

	// Day 6: D3 Startup integrity validation, safe full-state save & cascade audit
	StartupReport verifyAndLoadAll();
	bool saveAll() const;
	std::vector<std::string> auditDanglingIds(int botUserId = 999) const;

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