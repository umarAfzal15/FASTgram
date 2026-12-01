#include "Post.h"
#include "../core/BinaryIO.h"

int Post::nextId = 1;

Post::Post()
    : id(0), authorId(0), caption(""), timestamp(), archived(false), pinned(false) {
}

Post::Post(int authorId, const std::string& caption)
    : id(nextId++), authorId(authorId), caption(caption), timestamp(Time::now()),
    archived(false), pinned(false) {
}

Post::Post(int authorId, const std::string& caption, const Time& timestamp)
    : id(nextId++), authorId(authorId), caption(caption), timestamp(timestamp),
    archived(false), pinned(false) {
}

Post::Post(int id, int authorId, const std::string& caption, const Time& timestamp)
    : id(id), authorId(authorId), caption(caption), timestamp(timestamp),
    archived(false), pinned(false) {
    if (id >= nextId) {
        nextId = id + 1;
    }
}

int Post::getId() const {
    return id;
}

int Post::getAuthorId() const {
    return authorId;
}

std::string Post::getCaption() const {
    return caption;
}

const Time& Post::getTimestamp() const {
    return timestamp;
}

bool Post::getIsArchived() const {
    return archived;
}

bool Post::getIsPinned() const {
    return pinned;
}

bool Post::isArchived() const {
    return archived;
}

bool Post::isPinned() const {
    return pinned;
}

void Post::setCaption(const std::string& newCaption) {
    caption = newCaption;
}

void Post::setArchived(bool value) {
    archived = value;
}

void Post::setPinned(bool value) {
    pinned = value;
}

void Post::toggleLike(int userId) {
    for (int i = 0; i < static_cast<int>(likedUserIds.size()); i++) {
        if (likedUserIds[i] == userId) {
            likedUserIds.erase(likedUserIds.begin() + i);
            return;
        }
    }
    likedUserIds.push_back(userId);
}

int Post::getLikeCount() const {
    return static_cast<int>(likedUserIds.size());
}

bool Post::isLikedBy(int userId) const {
    for (int i = 0; i < static_cast<int>(likedUserIds.size()); i++) {
        if (likedUserIds[i] == userId) {
            return true;
        }
    }
    return false;
}

bool Post::operator<(const Post& other) const {
    if (timestamp != other.timestamp) {
        return timestamp < other.timestamp;
    }
    return id < other.id;
}

void Post::write(std::ostream& out) const {
    BinaryIO::writeInt(out, id);
    BinaryIO::writeInt(out, authorId);
    BinaryIO::writeString(out, caption);
    timestamp.write(out);
    BinaryIO::writeIntList(out, likedUserIds);
    BinaryIO::writeBool(out, archived);
    BinaryIO::writeBool(out, pinned);
}

void Post::read(std::istream& in) {
    id = BinaryIO::readInt(in);
    authorId = BinaryIO::readInt(in);
    caption = BinaryIO::readString(in);
    timestamp.read(in);
    likedUserIds = BinaryIO::readIntList(in);
    archived = BinaryIO::readBool(in);
    pinned = BinaryIO::readBool(in);

    if (id >= nextId) {
        nextId = id + 1;
    }
}

int Post::getNextId() {
    return nextId;
}

void Post::setNextId(int value) {
    nextId = value;
}
