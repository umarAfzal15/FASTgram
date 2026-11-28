#include "Message.h"
#include "core/Exceptions.h"
#include <cstdint>

namespace {
	constexpr uint32_t MAX_MSG_STR = 1000000;

	void writeMsgString(std::ostream& out, const std::string& str) {
		uint32_t len = static_cast<uint32_t>(str.size());
		out.write(reinterpret_cast<const char*>(&len), sizeof(len));
		if (len > 0) {
			out.write(str.data(), static_cast<std::streamsize>(len));
		}
	}

	std::string readMsgString(std::istream& in) {
		uint32_t len = 0;
		in.read(reinterpret_cast<char*>(&len), sizeof(len));
		if (!in || len > MAX_MSG_STR) {
			throw FileCorruptException("Corrupt message string length");
		}
		std::string str(len, '\0');
		if (len > 0) {
			in.read(&str[0], static_cast<std::streamsize>(len));
			if (!in) {
				throw FileCorruptException("Corrupt message string payload");
			}
		}
		return str;
	}
}

Message::Message()
	: id(0), senderId(0), receiverId(0), timestamp(""), status("Sent") {
}

Message::Message(int id, int senderId, int receiverId, const std::string& timestamp)
	: id(id), senderId(senderId), receiverId(receiverId), timestamp(timestamp), status("Sent") {
}

int Message::getId() const {
	return id;
}

int Message::getSenderId() const {
	return senderId;
}

int Message::getReceiverId() const {
	return receiverId;
}

std::string Message::getTimestamp() const {
	return timestamp;
}

std::string Message::getStatus() const {
	return status;
}

void Message::markDelivered() {
	if (status == "Sent") {
		status = "Delivered";
	}
}

void Message::markSeen() {
	status = "Seen";
}

void Message::write(std::ostream& out) const {
	int32_t rawId = static_cast<int32_t>(id);
	int32_t rawSender = static_cast<int32_t>(senderId);
	int32_t rawReceiver = static_cast<int32_t>(receiverId);

	out.write(reinterpret_cast<const char*>(&rawId), sizeof(rawId));
	out.write(reinterpret_cast<const char*>(&rawSender), sizeof(rawSender));
	out.write(reinterpret_cast<const char*>(&rawReceiver), sizeof(rawReceiver));
	writeMsgString(out, timestamp);
	writeMsgString(out, status);
}

void Message::read(std::istream& in) {
	int32_t rawId = 0;
	int32_t rawSender = 0;
	int32_t rawReceiver = 0;

	in.read(reinterpret_cast<char*>(&rawId), sizeof(rawId));
	in.read(reinterpret_cast<char*>(&rawSender), sizeof(rawSender));
	in.read(reinterpret_cast<char*>(&rawReceiver), sizeof(rawReceiver));
	if (!in) {
		throw FileCorruptException("Corrupt message header fields");
	}

	id = static_cast<int>(rawId);
	senderId = static_cast<int>(rawSender);
	receiverId = static_cast<int>(rawReceiver);
	timestamp = readMsgString(in);
	status = readMsgString(in);
}