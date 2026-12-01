#include "PhotoMessage.h"
#include "core/Exceptions.h"
#include <cstdint>

PhotoMessage::PhotoMessage()
	: Message(), imagePath("") {
}

PhotoMessage::PhotoMessage(int id, int senderId, int receiverId, const std::string& timestamp, const std::string& imagePath)
	: Message(id, senderId, receiverId, timestamp), imagePath(imagePath) {
}

std::string PhotoMessage::getImagePath() const {
	return imagePath;
}

std::string PhotoMessage::getPreview() const {
	return "[Photo]";
}

std::string PhotoMessage::getType() const {
	return "PHOTO";
}

void PhotoMessage::write(std::ostream& out) const {
	Message::write(out);
	uint32_t len = static_cast<uint32_t>(imagePath.size());
	out.write(reinterpret_cast<const char*>(&len), sizeof(len));
	if (len > 0) {
		out.write(imagePath.data(), static_cast<std::streamsize>(len));
	}
}

void PhotoMessage::read(std::istream& in) {
	Message::read(in);
	uint32_t len = 0;
	in.read(reinterpret_cast<char*>(&len), sizeof(len));
	if (!in || len > 1000000) {
		throw FileCorruptException("Corrupt PhotoMessage path length");
	}
	imagePath.assign(len, '\0');
	if (len > 0) {
		in.read(&imagePath[0], static_cast<std::streamsize>(len));
		if (!in) {
			throw FileCorruptException("Corrupt PhotoMessage path bytes");
		}
	}
}