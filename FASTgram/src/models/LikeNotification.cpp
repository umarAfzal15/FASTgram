#include "LikeNotification.h"
#include "core/Exceptions.h"
#include <cstdint>

LikeNotification::LikeNotification() : Notification(), postId(-1) {}

LikeNotification::LikeNotification(int id, int targetUserId, int actorUserId, int postId, const std::string& text, const std::string& timestamp)
	: Notification(id, targetUserId, actorUserId, text, timestamp), postId(postId) {
}

int LikeNotification::getPostId() const {
	return postId;
}

std::string LikeNotification::getIconType() const {
	return "heart";
}

std::string LikeNotification::getActionRoute() const {
	return "/post/" + std::to_string(postId);
}

void LikeNotification::write(std::ostream& out) const {
	Notification::write(out);
	int32_t rawPost = static_cast<int32_t>(postId);
	out.write(reinterpret_cast<const char*>(&rawPost), sizeof(rawPost));
}

void LikeNotification::read(std::istream& in) {
	Notification::read(in);
	int32_t rawPost = 0;
	in.read(reinterpret_cast<char*>(&rawPost), sizeof(rawPost));
	if (!in) {
		throw FileCorruptException("Corrupt LikeNotification postId");
	}
	postId = static_cast<int>(rawPost);
}