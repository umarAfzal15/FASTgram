#pragma once
#include "Notification.h"
#include <string>

class LikeNotification : public Notification {
private:
	int postId;

public:
	LikeNotification();
	LikeNotification(int id, int targetUserId, int actorUserId, int postId, const std::string& text, const std::string& timestamp);
	int getPostId() const;

	std::string getIconType() const override;
	std::string getActionRoute() const override;

	void write(std::ostream& out) const override;
	void read(std::istream& in) override;
};