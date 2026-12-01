#pragma once
#include <string>
#include "Post.h"
#include "Account.h"

class NoticePost : public Post {
private:
    std::string title;

public:
    NoticePost();
    NoticePost(const Account& author, const std::string& title, const std::string& caption);
    NoticePost(int authorId, const std::string& title, const std::string& caption);

    const std::string& getTitle() const;
    void setTitle(const std::string& newTitle);

    PostType getPostType() const override;
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;
};
