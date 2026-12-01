#pragma once
#include <string>
#include <fstream>
#include <ctime>
#include <filesystem>

class Logger {
public:
    static void log(const std::string& action) {
        std::filesystem::create_directories("data");
        std::ofstream file("data/activity.log", std::ios::app);
        if (!file.is_open()) return;

        std::time_t now = std::time(nullptr);
        std::tm localTime;
        localtime_s(&localTime, &now);

        char timeStr[20];
        std::strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", &localTime);

        file << "[" << timeStr << "] " << action << "\n";
    }

    // Feature N3: Interaction logging helpers
    static void logPostLike(int userId, int postId, bool liked) {
        log("User " + std::to_string(userId) + (liked ? " liked" : " unliked") + " post #" + std::to_string(postId));
    }

    static void logComment(int userId, int postId, bool isReply) {
        log("User " + std::to_string(userId) + (isReply ? " replied on" : " commented on") + " post #" + std::to_string(postId));
    }

    static void logPostEdit(int userId, int postId) {
        log("User " + std::to_string(userId) + " edited caption of post #" + std::to_string(postId));
    }

    static void logPostDelete(int userId, int postId) {
        log("User " + std::to_string(userId) + " deleted post #" + std::to_string(postId));
    }
};

inline void logActivity(const std::string& action) {
    Logger::log(action);
}