#include "NoticePost.h"
#include "../core/BinaryIO.h"
#include <stdexcept>

NoticePost::NoticePost() : Post() {
    setPinned(true);
}

NoticePost::NoticePost(const Account& author, const std::string& title, const std::string& caption)
    : Post(author.getId(), caption) {
    if (!author.canPostNotice()) {
        throw std::runtime_error("Only Faculty, Society, or Admin accounts can publish notices");
    }
    setTitle(title);
    setPinned(true);
}

NoticePost::NoticePost(int authorId, const std::string& title, const std::string& caption)
    : Post(authorId, caption) {
    setTitle(title);
    setPinned(true);
}

const std::string& NoticePost::getTitle() const {
    return title;
}

void NoticePost::setTitle(const std::string& newTitle) {
    if (newTitle.empty() || newTitle.length() > 100) {
        throw std::invalid_argument("Notice title must be between 1 and 100 characters");
    }
    title = newTitle;
}

PostType NoticePost::getPostType() const {
    return PostType::Notice;
}

void NoticePost::write(std::ostream& out) const {
    Post::write(out);
    BinaryIO::writeString(out, title);
}

void NoticePost::read(std::istream& in) {
    Post::read(in);
    title = BinaryIO::readString(in);
}
