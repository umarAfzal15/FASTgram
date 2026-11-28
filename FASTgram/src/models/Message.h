#pragma once
#include <string>
#include "core/Serializable.h"

class Message : public Serializable {
protected:
	int id;
	int senderId;
	int receiverId;
	std::string timestamp;
	std::string status;

public:
	Message();
	Message(int id, int senderId, int receiverId, const std::string& timestamp);
	virtual ~Message() {}

	int getId() const;
	int getSenderId() const;
	int getReceiverId() const;
	std::string getTimestamp() const;
	std::string getStatus() const;

	void markDelivered();
	void markSeen();

	virtual std::string getPreview() const = 0;
	virtual std::string getType() const = 0;

	void write(std::ostream& out) const override;
	void read(std::istream& in) override;
};