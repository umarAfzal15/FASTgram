#pragma once
#include "Message.h"

class TextMessage : public Message {
private:
	std::string text;

public:
	TextMessage();
	TextMessage(int id, int senderId, int receiverId, const std::string& timestamp, const std::string& text);
	std::string getText() const;
	std::string getPreview() const override;
	std::string getType() const override;

	void write(std::ostream& out) const override;
	void read(std::istream& in) override;
};