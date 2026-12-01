#include "LostFoundPost.h"
#include "../core/BinaryIO.h"
#include <cstdint>
#include <stdexcept>

LostFoundPost::LostFoundPost()
    : Post(), status(LostFoundStatus::Open) {
}

LostFoundPost::LostFoundPost(int authorId, const std::string& itemName, const std::string& location, const std::string& caption)
    : Post(authorId, caption), status(LostFoundStatus::Open) {
    setItemName(itemName);
    setLocation(location);
}

const std::string& LostFoundPost::getItemName() const {
    return itemName;
}

const std::string& LostFoundPost::getLocation() const {
    return location;
}

LostFoundStatus LostFoundPost::getStatus() const {
    return status;
}

bool LostFoundPost::isClaimed() const {
    return status == LostFoundStatus::Claimed;
}

void LostFoundPost::setItemName(const std::string& item) {
    if (item.empty() || item.length() > 80) {
        throw std::invalid_argument("Lost & Found item name must be between 1 and 80 characters");
    }
    itemName = item;
}

void LostFoundPost::setLocation(const std::string& loc) {
    if (loc.empty() || loc.length() > 80) {
        throw std::invalid_argument("Lost & Found location must be between 1 and 80 characters");
    }
    location = loc;
}

void LostFoundPost::markClaimed(int requesterId) {
    if (requesterId != getAuthorId()) {
        throw std::runtime_error("Only the original poster can mark this item as claimed");
    }
    if (status == LostFoundStatus::Claimed) {
        return;
    }
    status = LostFoundStatus::Claimed;
}

PostType LostFoundPost::getPostType() const {
    return PostType::LostFound;
}

void LostFoundPost::write(std::ostream& out) const {
    Post::write(out);
    BinaryIO::writeString(out, itemName);
    BinaryIO::writeString(out, location);
    int statusCode = static_cast<int>(status);
    BinaryIO::writeInt(out, statusCode);
}

void LostFoundPost::read(std::istream& in) {
    Post::read(in);
    itemName = BinaryIO::readString(in);
    location = BinaryIO::readString(in);
    int statusCode = BinaryIO::readInt(in);
    if (statusCode == 1) {
        status = LostFoundStatus::Claimed;
    } else if (statusCode == 0) {
        status = LostFoundStatus::Open;
    } else {
        throw std::runtime_error("Corrupted LostFoundPost status in stream");
    }
}
