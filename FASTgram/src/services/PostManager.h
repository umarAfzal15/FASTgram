#pragma once
#include <string>
#include <vector>
#include "core/Time.h"
#include "models/Post.h"
#include "models/Account.h"
#include "UserManager.h"
#include "NotificationManager.h"

class PostManager
{
private:
	struct PendingDelete
	{
		Post* post;
		Time deletedAt;
	};

	std::vector<Post*> posts;
	std::vector<PendingDelete> pendingDeletes;
	static constexpr long long UNDO_SECONDS = 5;

	void saveTagsFile(const std::string& dataFolder) const;

public:
	PostManager();
	~PostManager();

	PostManager(const PostManager&) = delete;
	PostManager& operator=(const PostManager&) = delete;

	void addPost(Post* post);
	Post* findById(int postId) const;
	const std::vector<Post*>& getAllPosts() const;
	int getPostCount() const;
	Post* getPostByIndex(int index) const;
	std::vector<Post*> getPostsByUser(int userId) const;
	std::vector<Post*> getPublicPosts(const UserManager& users) const;

	void deletePost(int postId, const Account& requester);
	bool undoDelete(int postId);
	void purgeExpired();
	void purgeExpired(NotificationManager* notifications);

	void removePostsByAuthor(int userId);
	void removeLikesByUser(int userId);

	void save(const std::string& dataFolder) const;
	void load(const std::string& dataFolder);
	void editCaption(int postId, const Account& requester, const std::string& newCaption);
};