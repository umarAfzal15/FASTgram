#include "SearchEngine.h"
#include "TextFileManager.h"
#include "../models/Student.h"
#include <algorithm>
#include <cctype>

SearchEngine::SearchEngine(UserManager* users, PostManager* posts)
    : userManager(users), postManager(posts) {
}

void SearchEngine::setManagers(UserManager* users, PostManager* posts) {
    userManager = users;
    postManager = posts;
}

std::string SearchEngine::toLower(const std::string& str) {
    std::string out = str;
    for (char& ch : out) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return out;
}

std::string SearchEngine::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}

std::vector<Account*> SearchEngine::searchUsers(const std::string& query) const {
    std::vector<Account*> results;
    if (!userManager) return results;

    std::string clean = trim(query);
    if (clean.empty()) return results;

    if (clean[0] == '@') {
        clean = clean.substr(1);
    }
    if (clean.empty()) return results;

    std::string lowerQuery = toLower(clean);

    for (Account* acc : userManager->getAllAccounts()) {
        if (!acc) continue;

        std::string uname = toLower(acc->getUsername());
        std::string dname = toLower(acc->getDisplayName());

        if (uname.find(lowerQuery) != std::string::npos ||
            dname.find(lowerQuery) != std::string::npos) {
            results.push_back(acc);
            continue;
        }

        if (acc->getType() == AccountType::Student) {
            const Student* stu = dynamic_cast<const Student*>(acc);
            if (stu) {
                std::string rollStr = toLower(stu->getRollNumber().toString());
                if (rollStr.find(lowerQuery) != std::string::npos) {
                    results.push_back(acc);
                }
            }
        }
    }

    return results;
}

std::vector<Post*> SearchEngine::searchPosts(const std::string& query) const {
    std::vector<Post*> results;
    if (!postManager || !userManager) return results;

    std::string clean = trim(query);
    if (clean.empty()) {
        return postManager->getPublicPosts(*userManager);
    }

    if (clean[0] == '#') {
        return searchByHashtag(clean);
    }

    std::string lowerQuery = toLower(clean);
    std::vector<Post*> publicPosts = postManager->getPublicPosts(*userManager);

    for (Post* post : publicPosts) {
        if (!post) continue;
        std::string lowerCaption = toLower(post->getCaption());
        if (lowerCaption.find(lowerQuery) != std::string::npos) {
            results.push_back(post);
        }
    }

    return results;
}

std::vector<Post*> SearchEngine::searchByHashtag(const std::string& tag) const {
    std::vector<Post*> results;
    if (!postManager || !userManager) return results;

    std::string clean = trim(tag);
    if (clean.empty()) return results;
    if (clean[0] == '#') {
        clean = clean.substr(1);
    }
    if (clean.empty()) return results;

    std::string lowerTag = "#" + toLower(clean);

    // Primary lookup via data/tags.txt index
    std::vector<int> indexedIds = TextFileManager::getPostIdsByTag(lowerTag);
    if (!indexedIds.empty()) {
        for (int id : indexedIds) {
            Post* post = postManager->findById(id);
            if (!post || post->isArchived()) continue;

            Account* author = userManager->findById(post->getAuthorId());
            if (author && !author->getIsPrivate()) {
                results.push_back(post);
            }
        }
        if (!results.empty()) {
            return results;
        }
    }

    // Fallback scan across public post captions if tags.txt hasn't been rebuilt yet
    std::vector<Post*> publicPosts = postManager->getPublicPosts(*userManager);
    for (Post* post : publicPosts) {
        if (!post) continue;
        std::string lowerCaption = toLower(post->getCaption());
        if (lowerCaption.find(lowerTag) != std::string::npos) {
            results.push_back(post);
        }
    }

    return results;
}