#include "SharedPostMessage.h"
#include "core/Exceptions.h"
#include <cstdint>

SharedPostMessage::SharedPostMessage()
	: Message(), sharedPostId(-1) {
}

SharedPostMessage::SharedPostMessage(int id, int senderId, int receiverId, const std::string& timestamp, int sharedPostId)
	: Message(id, senderId, receiverId, timestamp), sharedPostId(sharedPostId) {
}

int SharedPostMessage::getSharedPostId() const {
	return sharedPostId;
}

std::string SharedPostMessage::getPreview() const {
	return "[Shared Post]";
}

std::string SharedPostMessage::getType() const {
	return "SHARED_POST";
}

void SharedPostMessage::write(std::ostream& out) const {
	Message::write(out);
	int32_t rawPostId = static_cast<int32_t>(sharedPostId);
	out.write(reinterpret_cast<const char*>(&rawPostId), sizeof(rawPostId));
}

void SharedPostMessage::read(std::istream& in) {
	Message::read(in);
	int32_t rawPostId = 0;
	in.read(reinterpret_cast<char*>(&rawPostId), sizeof(rawPostId));
	if (!in) {
		throw FileCorruptException("Corrupt SharedPostMessage post id");
	}
	sharedPostId = static_cast<int>(rawPostId);
}