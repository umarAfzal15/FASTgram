
#pragma once
#include "../models/Notification.h"

class NotificationManager {
private:
	Notification** list;
	int count;
	int capacity;

	void resize();

public:
	NotificationManager();
	~NotificationManager();

	void addNotification(Notification* notif);
	Notification** getForUser(int userId, int& outCount) const;
	int getUnreadCount(int userId) const;
	void markAllRead(int userId);
	void clearForUser(int userId);
	void removeForUser(int userId);
	void removeForPost(int postId);

	int getTotalCount() const;
	Notification* getAt(int index) const;
	void clearAll();
};