#pragma once

#include <string>
#include <vector>

class UserManager;
class PostManager;
class Account;
class Post;

class SearchEngine {
private:
    const UserManager& users;
    const PostManager& posts;

    static std::string toLowerTrimmed(const std::string& input);

public:
    SearchEngine(const UserManager& userManager, const PostManager& postManager);

    std::vector<Account*> searchUsers(const std::string& query) const;
    std::vector<Post*> searchPosts(const std::string& query) const;
};