#include "TextMessage.h"
#include "core/Exceptions.h"
#include <cstdint>

TextMessage::TextMessage()
	: Message(), text("") {
}

TextMessage::TextMessage(int id, int senderId, int receiverId, const std::string& timestamp, const std::string& text)
	: Message(id, senderId, receiverId, timestamp), text(text) {
}

std::string TextMessage::getText() const {
	return text;
}

std::string TextMessage::getPreview() const {
	return text;
}

std::string TextMessage::getType() const {
	return "TEXT";
}

void TextMessage::write(std::ostream& out) const {
	Message::write(out);
	uint32_t len = static_cast<uint32_t>(text.size());
	out.write(reinterpret_cast<const char*>(&len), sizeof(len));
	if (len > 0) {
		out.write(text.data(), static_cast<std::streamsize>(len));
	}
}

void TextMessage::read(std::istream& in) {
	Message::read(in);
	uint32_t len = 0;
	in.read(reinterpret_cast<char*>(&len), sizeof(len));
	if (!in || len > 1000000) {
		throw FileCorruptException("Corrupt TextMessage payload length");
	}
	text.assign(len, '\0');
	if (len > 0) {
		in.read(&text[0], static_cast<std::streamsize>(len));
		if (!in) {
			throw FileCorruptException("Corrupt TextMessage payload bytes");
		}
	}
}