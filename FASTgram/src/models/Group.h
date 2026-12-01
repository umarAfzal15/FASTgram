#pragma once
<<<<<<< HEAD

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
=======
#include <string>
#include <vector>
#include "../core/Serializable.h"
>>>>>>> origin/main

class Group : public Serializable {
private:
    int id;
    std::string name;
<<<<<<< HEAD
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

=======
    std::string courseCode;
    std::string description;
    int creatorId;
    std::vector<int> memberIds;

    static int nextId;

public:
    Group();
    Group(const std::string& name,
        const std::string& courseCode,
        const std::string& description,
        int creatorId);
    virtual ~Group() = default;

    // Getters
    int getId() const;
    const std::string& getName() const;
    const std::string& getCourseCode() const;
    const std::string& getDescription() const;
    int getCreatorId() const;
    const std::vector<int>& getMemberIds() const;
    int getMemberCount() const;

    // Setters
    void setName(const std::string& name);
    void setCourseCode(const std::string& code);
    void setDescription(const std::string& desc);

    // Membership Actions (for Join / Leave buttons in CampusScreen)
    bool isMember(int userId) const;
    bool join(int userId);
    bool leave(int userId);

    // ID Tracking
    static int getNextId();
    static void setNextId(int value);

    // Binary Persistence
>>>>>>> origin/main
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;
};