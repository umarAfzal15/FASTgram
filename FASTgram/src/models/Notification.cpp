#include "Notification.h"
#include "core/Exceptions.h"
#include <cstdint>

namespace {
	constexpr uint32_t MAX_NOTIF_STR = 1000000;

	void writeNotifStr(std::ostream& out, const std::string& str) {
		uint32_t len = static_cast<uint32_t>(str.size());
		out.write(reinterpret_cast<const char*>(&len), sizeof(len));
		if (len > 0) {
			out.write(str.data(), static_cast<std::streamsize>(len));
		}
	}

	std::string readNotifStr(std::istream& in) {
		uint32_t len = 0;
		in.read(reinterpret_cast<char*>(&len), sizeof(len));
		if (!in || len > MAX_NOTIF_STR) {
			throw FileCorruptException("Corrupt notification string length");
		}
		std::string str(len, '\0');
		if (len > 0) {
			in.read(&str[0], static_cast<std::streamsize>(len));
			if (!in) {
				throw FileCorruptException("Corrupt notification string payload");
			}
		}
		return str;
	}
}

Notification::Notification() {
	id = 0;
	targetUserId = 0;
	actorUserId = 0;
	text = "";
	isRead = false;
	timestamp = "";
}

Notification::Notification(int id, int targetUserId, int actorUserId, const std::string& text, const std::string& timestamp) {
	this->id = id;
	this->targetUserId = targetUserId;
	this->actorUserId = actorUserId;
	this->text = text;
	this->isRead = false;
	this->timestamp = timestamp;
}

int Notification::getId() const {
	return id;
}

int Notification::getTargetUserId() const {
	return targetUserId;
}

int Notification::getActorUserId() const {
	return actorUserId;
}

std::string Notification::getText() const {
	return text;
}

bool Notification::getIsRead() const {
	return isRead;
}

std::string Notification::getTimestamp() const {
	return timestamp;
}

void Notification::markAsRead() {
	isRead = true;
}

void Notification::write(std::ostream& out) const {
	int32_t rawId = static_cast<int32_t>(id);
	int32_t rawTarget = static_cast<int32_t>(targetUserId);
	int32_t rawActor = static_cast<int32_t>(actorUserId);
	uint8_t readByte = isRead ? 1 : 0;

	out.write(reinterpret_cast<const char*>(&rawId), sizeof(rawId));
	out.write(reinterpret_cast<const char*>(&rawTarget), sizeof(rawTarget));
	out.write(reinterpret_cast<const char*>(&rawActor), sizeof(rawActor));
	writeNotifStr(out, text);
	out.write(reinterpret_cast<const char*>(&readByte), sizeof(readByte));
	writeNotifStr(out, timestamp);
}

void Notification::read(std::istream& in) {
	int32_t rawId = 0;
	int32_t rawTarget = 0;
	int32_t rawActor = 0;

	in.read(reinterpret_cast<char*>(&rawId), sizeof(rawId));
	in.read(reinterpret_cast<char*>(&rawTarget), sizeof(rawTarget));
	in.read(reinterpret_cast<char*>(&rawActor), sizeof(rawActor));
	if (!in) {
		throw FileCorruptException("Corrupt notification header fields");
	}

	id = static_cast<int>(rawId);
	targetUserId = static_cast<int>(rawTarget);
	actorUserId = static_cast<int>(rawActor);
	text = readNotifStr(in);

	uint8_t readByte = 0;
	in.read(reinterpret_cast<char*>(&readByte), sizeof(readByte));
	if (!in) {
		throw FileCorruptException("Corrupt notification read flag");
	}
	isRead = (readByte != 0);
	timestamp = readNotifStr(in);
}