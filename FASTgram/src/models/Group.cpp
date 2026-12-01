#include "Group.h"
<<<<<<< HEAD
#include "core/Exceptions.h"
#include <cstdint>

namespace {
    constexpr uint32_t MAX_GROUP_STR = 1000000;
    constexpr uint32_t MAX_GROUP_MEMBERS = 100000;

    void writeStr(std::ostream& out, const std::string& str) {
        uint32_t len = static_cast<uint32_t>(str.size());
        out.write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (len > 0) {
            out.write(str.data(), static_cast<std::streamsize>(len));
        }
    }

    std::string readStr(std::istream& in) {
        uint32_t len = 0;
        in.read(reinterpret_cast<char*>(&len), sizeof(len));
        if (!in || len > MAX_GROUP_STR) {
            throw FileCorruptException("Corrupt group string length");
        }
        std::string str(len, '\0');
        if (len > 0) {
            in.read(&str[0], static_cast<std::streamsize>(len));
            if (!in) {
                throw FileCorruptException("Corrupt group string payload");
            }
        }
        return str;
    }
}

Group::Group()
    : id(0), name(""), description(""), isSociety(false) {
}

Group::Group(int id, const std::string& name, const std::string& description, bool isSociety, int ownerUserId)
    : id(id), name(name), description(description), isSociety(isSociety) {
    if (ownerUserId > 0) {
        members.push_back({ ownerUserId, GroupRole::Owner });
=======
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
>>>>>>> origin/main
    }
}

int Group::getId() const {
    return id;
}

const std::string& Group::getName() const {
    return name;
}

<<<<<<< HEAD
=======
const std::string& Group::getCourseCode() const {
    return courseCode;
}

>>>>>>> origin/main
const std::string& Group::getDescription() const {
    return description;
}

<<<<<<< HEAD
bool Group::getIsSociety() const {
    return isSociety;
}

const std::vector<GroupMember>& Group::getMembers() const {
    return members;
}

void Group::setName(const std::string& newName) {
    name = newName;
}

void Group::setDescription(const std::string& newDesc) {
    description = newDesc;
}

void Group::addMember(int userId, GroupRole role) {
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].userId == userId) {
            members[i].role = role;
            return;
        }
    }
    members.push_back({ userId, role });
}

void Group::removeMember(int userId) {
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].userId == userId) {
            members.erase(members.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
}

bool Group::hasMember(int userId) const {
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].userId == userId) {
=======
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
>>>>>>> origin/main
            return true;
        }
    }
    return false;
}

<<<<<<< HEAD
GroupRole Group::getMemberRole(int userId) const {
    for (size_t i = 0; i < members.size(); ++i) {
        if (members[i].userId == userId) {
            return members[i].role;
        }
    }
    return GroupRole::Member;
}

int Group::getMemberCount() const {
    return static_cast<int>(members.size());
}

void Group::write(std::ostream& out) const {
    int32_t rawId = static_cast<int32_t>(id);
    out.write(reinterpret_cast<const char*>(&rawId), sizeof(rawId));
    writeStr(out, name);
    writeStr(out, description);

    uint8_t societyFlag = isSociety ? 1 : 0;
    out.write(reinterpret_cast<const char*>(&societyFlag), sizeof(societyFlag));

    uint32_t memberCount = static_cast<uint32_t>(members.size());
    out.write(reinterpret_cast<const char*>(&memberCount), sizeof(memberCount));
    for (size_t i = 0; i < members.size(); ++i) {
        int32_t uid = static_cast<int32_t>(members[i].userId);
        uint8_t roleByte = static_cast<uint8_t>(members[i].role);
        out.write(reinterpret_cast<const char*>(&uid), sizeof(uid));
        out.write(reinterpret_cast<const char*>(&roleByte), sizeof(roleByte));
=======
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
>>>>>>> origin/main
    }
}

void Group::read(std::istream& in) {
<<<<<<< HEAD
    int32_t rawId = 0;
    in.read(reinterpret_cast<char*>(&rawId), sizeof(rawId));
    if (!in) {
        throw FileCorruptException("Corrupt group id");
    }
    id = static_cast<int>(rawId);

    name = readStr(in);
    description = readStr(in);

    uint8_t societyFlag = 0;
    in.read(reinterpret_cast<char*>(&societyFlag), sizeof(societyFlag));
    if (!in) {
        throw FileCorruptException("Corrupt group society flag");
    }
    isSociety = (societyFlag != 0);

    uint32_t memberCount = 0;
    in.read(reinterpret_cast<char*>(&memberCount), sizeof(memberCount));
    if (!in || memberCount > MAX_GROUP_MEMBERS) {
        throw FileCorruptException("Corrupt group member count");
    }

    members.clear();
    members.reserve(memberCount);
    for (uint32_t i = 0; i < memberCount; ++i) {
        int32_t uid = 0;
        uint8_t roleByte = 0;
        in.read(reinterpret_cast<char*>(&uid), sizeof(uid));
        in.read(reinterpret_cast<char*>(&roleByte), sizeof(roleByte));
        if (!in || roleByte > 2) {
            throw FileCorruptException("Corrupt group member entry");
        }
        members.push_back({ static_cast<int>(uid), static_cast<GroupRole>(roleByte) });
=======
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
>>>>>>> origin/main
    }
}