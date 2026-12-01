#include "Group.h"
#include "../core/BinaryIO.h"
#include <stdexcept>

int Group::nextId = 1;

Group::Group() : id(0), creatorId(0) {}

Group::Group(const std::string& name,
    const std::string& courseCode,
    const std::string& description,
    int creatorId)
    : id(nextId++), creatorId(creatorId) {
    setName(name);
    setCourseCode(courseCode);
    setDescription(description);

    if (creatorId > 0) {
        memberIds.push_back(creatorId);
    }
}

int Group::getId() const {
    return id;
}

const std::string& Group::getName() const {
    return name;
}

const std::string& Group::getCourseCode() const {
    return courseCode;
}

const std::string& Group::getDescription() const {
    return description;
}

int Group::getCreatorId() const {
    return creatorId;
}

const std::vector<int>& Group::getMemberIds() const {
    return memberIds;
}

int Group::getMemberCount() const {
    return static_cast<int>(memberIds.size());
}

void Group::setName(const std::string& newName) {
    if (newName.empty() || newName.length() > 50) {
        throw std::invalid_argument("Group name must be between 1 and 50 characters");
    }
    name = newName;
}

void Group::setCourseCode(const std::string& code) {
    if (code.length() > 16) {
        throw std::invalid_argument("Course code cannot exceed 16 characters");
    }
    courseCode = code;
}

void Group::setDescription(const std::string& desc) {
    if (desc.length() > 200) {
        throw std::invalid_argument("Description cannot exceed 200 characters");
    }
    description = desc;
}

bool Group::isMember(int userId) const {
    for (int id : memberIds) {
        if (id == userId) {
            return true;
        }
    }
    return false;
}

bool Group::join(int userId) {
    if (userId <= 0 || isMember(userId)) {
        return false;
    }
    memberIds.push_back(userId);
    return true;
}

bool Group::leave(int userId) {
    for (size_t i = 0; i < memberIds.size(); ++i) {
        if (memberIds[i] == userId) {
            memberIds.erase(memberIds.begin() + static_cast<long long>(i));
            return true;
        }
    }
    return false;
}

int Group::getNextId() {
    return nextId;
}

void Group::setNextId(int value) {
    if (value < 1) {
        throw std::invalid_argument("nextId must be at least 1");
    }
    nextId = value;
}

void Group::write(std::ostream& out) const {
    BinaryIO::writeInt(out, id);
    BinaryIO::writeString(out, name);
    BinaryIO::writeString(out, courseCode);
    BinaryIO::writeString(out, description);
    BinaryIO::writeInt(out, creatorId);

    BinaryIO::writeInt(out, static_cast<int>(memberIds.size()));
    for (int memberId : memberIds) {
        BinaryIO::writeInt(out, memberId);
    }
}

void Group::read(std::istream& in) {
    int readId = BinaryIO::readInt(in);
    std::string readName = BinaryIO::readString(in);
    std::string readCode = BinaryIO::readString(in);
    std::string readDesc = BinaryIO::readString(in);
    int readCreatorId = BinaryIO::readInt(in);

    int memberCount = BinaryIO::readInt(in);
    std::vector<int> readMembers;
    readMembers.reserve(memberCount);
    for (int i = 0; i < memberCount; ++i) {
        readMembers.push_back(BinaryIO::readInt(in));
    }

    id = readId;
    name = readName;
    courseCode = readCode;
    description = readDesc;
    creatorId = readCreatorId;
    memberIds = std::move(readMembers);

    if (id >= nextId) {
        nextId = id + 1;
    }
}