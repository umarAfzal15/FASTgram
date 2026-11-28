#pragma once
#include <string>
#include "core/Serializable.h"

class Notification : public Serializable {
protected:
	int id;
	int targetUserId;
	int actorUserId;
	std::string text;
	bool isRead;
	std::string timestamp;

public:
	Notification();
	Notification(int id, int targetUserId, int actorUserId, const std::string& text, const std::string& timestamp);
	virtual ~Notification() = default;

	int getId() const;
	int getTargetUserId() const;
	int getActorUserId() const;
	std::string getText() const;
	bool getIsRead() const;
	std::string getTimestamp() const;

	void markAsRead();
	virtual std::string getIconType() const = 0;
	virtual std::string getActionRoute() const = 0;

	void write(std::ostream& out) const override;
	void read(std::istream& in) override;
};