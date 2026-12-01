#pragma once
#include <string>
#include "Post.h"

enum class LostFoundStatus {
    Open = 0,
    Claimed = 1
};

class LostFoundPost : public Post {
private:
    std::string itemName;
    std::string location;
    LostFoundStatus status;

public:
    LostFoundPost();
    LostFoundPost(int authorId, const std::string& itemName, const std::string& location, const std::string& caption);

    const std::string& getItemName() const;
    const std::string& getLocation() const;
    LostFoundStatus getStatus() const;
    bool isClaimed() const;

    void setItemName(const std::string& item);
    void setLocation(const std::string& loc);

    // Feature X4: Only the original poster may transition Open -> Claimed
    void markClaimed(int requesterId);

    PostType getPostType() const override;
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;
};
