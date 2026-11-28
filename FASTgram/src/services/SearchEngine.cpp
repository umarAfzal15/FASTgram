#include "SearchEngine.h"
#include "UserManager.h"
#include "PostManager.h"
#include "core/TextParser.h"
#include "models/Account.h"
#include "models/Student.h"
#include "models/Post.h"
#include <algorithm>
#include <cctype>

SearchEngine::SearchEngine(const UserManager& userManager, const PostManager& postManager)
    : users(userManager), posts(postManager) {
}

std::string SearchEngine::toLowerTrimmed(const std::string& input) {
    size_t start = 0;
    while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start]))) {
        ++start;
    }
    size_t end = input.size();
    while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1]))) {
        --end;
    }

    std::string out;
    out.reserve(end - start);
    for (size_t i = start; i < end; ++i) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(input[i]))));
    }
    return out;
}

std::vector<Account*> SearchEngine::searchUsers(const std::string& query) const {
    std::string q = toLowerTrimmed(query);
    if (q.empty()) {
        return {};
    }

    std::vector<Account*> prefixMatches;
    std::vector<Account*> substringMatches;

    const std::vector<Account*>& allAccounts = users.getAllAccounts();
    for (Account* acc : allAccounts) {
        if (acc == nullptr) continue;

        std::string uname = toLowerTrimmed(acc->getUsername());
        std::string dname = toLowerTrimmed(acc->getDisplayName());
        std::string roll = "";

        const Student* stu = dynamic_cast<const Student*>(acc);
        if (stu != nullptr) {
            roll = toLowerTrimmed(stu->getRollNumber().toString());
        }

        bool isPrefix = (uname.rfind(q, 0) == 0) ||
            (dname.rfind(q, 0) == 0) ||
            (!roll.empty() && roll.rfind(q, 0) == 0);

        if (isPrefix) {
            prefixMatches.push_back(acc);
            continue;
        }

        bool isSubstring = (uname.find(q) != std::string::npos) ||
            (dname.find(q) != std::string::npos) ||
            (!roll.empty() && roll.find(q) != std::string::npos);

        if (isSubstring) {
            substringMatches.push_back(acc);
        }
    }

    prefixMatches.insert(prefixMatches.end(), substringMatches.begin(), substringMatches.end());
    return prefixMatches;
}

std::vector<Post*> SearchEngine::searchPosts(const std::string& query) const {
    std::string q = toLowerTrimmed(query);
    if (q.empty()) {
        return {};
    }

    std::vector<Post*> publicPosts = posts.getPublicPosts(users);
    std::vector<Post*> results;

    bool isHashtagSearch = (q[0] == '#');
    std::string targetTag = isHashtagSearch ? q.substr(1) : "";
    if (isHashtagSearch && targetTag.empty()) {
        return {};
    }

    for (Post* post : publicPosts) {
        if (post == nullptr) continue;

        if (isHashtagSearch) {
            std::vector<std::string> tags = TextParser::extractHashtags(post->getCaption());
            bool matched = false;
            for (const std::string& rawTag : tags) {
                std::string normalized = toLowerTrimmed(rawTag);
                if (!normalized.empty() && normalized[0] == '#') {
                    normalized.erase(0, 1);
                }
                if (normalized == targetTag) {
                    matched = true;
                    break;
                }
            }
            if (matched) {
                results.push_back(post);
            }
        }
        else {
            std::string captionLower = toLowerTrimmed(post->getCaption());
            if (captionLower.find(q) != std::string::npos) {
                results.push_back(post);
            }
        }
    }

    std::sort(results.begin(), results.end(), [](const Post* a, const Post* b) {
        return a->getId() > b->getId();
        });

    return results;
}