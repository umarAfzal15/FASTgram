#pragma once
<<<<<<< HEAD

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
=======
#include <string>
#include <vector>
#include "../models/Account.h"
#include "../models/Post.h"
#include "UserManager.h"
#include "PostManager.h"

class SearchEngine {
private:
    UserManager* userManager;
    PostManager* postManager;

    static std::string toLower(const std::string& str);
    static std::string trim(const std::string& str);

public:
    SearchEngine(UserManager* users = nullptr, PostManager* posts = nullptr);

    void setManagers(UserManager* users, PostManager* posts);

    // Feature Q1: Live case-insensitive prefix/substring search across username, displayName, and RollNumber
    std::vector<Account*> searchUsers(const std::string& query) const;

    // Feature Q1 & Q2: Search post captions (automatically delegates #hashtag queries to searchByHashtag)
    std::vector<Post*> searchPosts(const std::string& query) const;

    // Feature Q2: Instant #hashtag filtering backed by data/tags.txt (with caption fallback)
    std::vector<Post*> searchByHashtag(const std::string& tag) const;
>>>>>>> origin/main
};