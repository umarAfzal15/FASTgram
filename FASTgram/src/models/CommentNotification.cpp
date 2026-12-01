// CommentNotification.cpp
#include "CommentNotification.h"
#include "core/Exceptions.h"
#include <cstdint>

CommentNotification::CommentNotification() : Notification(), postId(-1), commentId(-1) {}

CommentNotification::CommentNotification(int id, int targetUserId, int actorUserId, int postId, int commentId, const std::string& text, const std::string& timestamp)
	: Notification(id, targetUserId, actorUserId, text, timestamp), postId(postId), commentId(commentId) {
}

int CommentNotification::getPostId() const {
	return postId;
}

int CommentNotification::getCommentId() const {
	return commentId;
}

std::string CommentNotification::getIconType() const {
	return "comment";
}

std::string CommentNotification::getActionRoute() const {
	return "/post/" + std::to_string(postId);
}

void CommentNotification::write(std::ostream& out) const {
	Notification::write(out);
	int32_t rawPost = static_cast<int32_t>(postId);
	int32_t rawComment = static_cast<int32_t>(commentId);
	out.write(reinterpret_cast<const char*>(&rawPost), sizeof(rawPost));
	out.write(reinterpret_cast<const char*>(&rawComment), sizeof(rawComment));
}

void CommentNotification::read(std::istream& in) {
	Notification::read(in);
	int32_t rawPost = 0;
	int32_t rawComment = 0;
	in.read(reinterpret_cast<char*>(&rawPost), sizeof(rawPost));
	in.read(reinterpret_cast<char*>(&rawComment), sizeof(rawComment));
	if (!in) {
		throw FileCorruptException("Corrupt CommentNotification IDs");
	}
	postId = static_cast<int>(rawPost);
	commentId = static_cast<int>(rawComment);
}