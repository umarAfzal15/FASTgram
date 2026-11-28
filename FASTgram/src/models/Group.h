#pragma once

#include <string>
#include <vector>
#include "core/Serializable.h"

enum class GroupRole {
    Member = 0,
    Moderator = 1,
    Owner = 2
};

struct GroupMember {
    int userId;
    GroupRole role;
};

class Group : public Serializable {
private:
    int id;
    std::string name;
    std::string description;
    bool isSociety;
    std::vector<GroupMember> members;

public:
    Group();
    Group(int id, const std::string& name, const std::string& description, bool isSociety, int ownerUserId);

    int getId() const;
    const std::string& getName() const;
    const std::string& getDescription() const;
    bool getIsSociety() const;
    const std::vector<GroupMember>& getMembers() const;

    void setName(const std::string& newName);
    void setDescription(const std::string& newDesc);

    void addMember(int userId, GroupRole role = GroupRole::Member);
    void removeMember(int userId);
    bool hasMember(int userId) const;
    GroupRole getMemberRole(int userId) const;
    int getMemberCount() const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;
};