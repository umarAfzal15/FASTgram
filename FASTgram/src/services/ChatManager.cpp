#include "ChatManager.h"

ChatManager::ChatManager(int botUserId) : nextMessageId(1), botUserId(botUserId) {}

ChatManager::~ChatManager() {
    for (int i = 0; i < (int)messages.size(); i++) {
        delete messages[i];
    }
    messages.clear();
}

bool ChatManager::connectSocket(const std::string& host, uint16_t port) {
    return wsBridge.connectToServer(host, port);
}

void ChatManager::disconnectSocket() {
    wsBridge.disconnect();
}

bool ChatManager::isSocketConnected() const {
    return wsBridge.isConnected();
}

bool ChatManager::sendSocketMessage(int senderId, int receiverId, const std::string& timestamp, const std::string& text) {
    if (!wsBridge.isConnected()) {
        return false;
    }
    return wsBridge.sendChatMessage(
        std::to_string(senderId),
        std::to_string(receiverId),
        timestamp + "|" + text
    );
}

bool ChatManager::pollSocketMessage(int& outSenderId, int& outReceiverId, std::string& outTimestamp, std::string& outText) {
    std::string rawSender;
    std::string rawBody;
    if (!wsBridge.pollIncomingMessage(rawSender, rawBody)) {
        return false;
    }

    size_t p1 = rawBody.find('|');
    if (p1 == std::string::npos) {
        return false;
    }
    size_t p2 = rawBody.find('|', p1 + 1);
    if (p2 == std::string::npos) {
        return false;
    }

    outSenderId = std::stoi(rawSender);
    outReceiverId = std::stoi(rawBody.substr(0, p1));
    outTimestamp = rawBody.substr(p1 + 1, p2 - (p1 + 1));
    outText = rawBody.substr(p2 + 1);
    return true;
}

void ChatManager::receiveRemoteTextMessage(int senderId, int receiverId, const std::string& timestamp, const std::string& text) {
    Message* msg = new TextMessage(nextMessageId++, senderId, receiverId, timestamp, text);
    msg->markDelivered();
    messages.push_back(msg);
}

void ChatManager::sendTextMessage(int senderId, int receiverId, const std::string& timestamp, const std::string& text) {
    Message* msg = new TextMessage(nextMessageId++, senderId, receiverId, timestamp, text);
    messages.push_back(msg);

    if (receiverId == botUserId && senderId != botUserId) {
        triggerBotReply(senderId, text, timestamp);
    }
}

void ChatManager::sendPhotoMessage(int senderId, int receiverId, const std::string& timestamp, const std::string& imagePath) {
    Message* msg = new PhotoMessage(nextMessageId++, senderId, receiverId, timestamp, imagePath);
    messages.push_back(msg);

    if (receiverId == botUserId && senderId != botUserId) {
        triggerBotReply(senderId, "[Photo]", timestamp);
    }
}

void ChatManager::sendSharedPostMessage(int senderId, int receiverId, const std::string& timestamp, int sharedPostId) {
    Message* msg = new SharedPostMessage(nextMessageId++, senderId, receiverId, timestamp, sharedPostId);
    messages.push_back(msg);

    if (receiverId == botUserId && senderId != botUserId) {
        triggerBotReply(senderId, "[Shared Post]", timestamp);
    }
}

void ChatManager::triggerBotReply(int userId, const std::string& userText, const std::string& timestamp) {
    std::string reply = "Bot reply: Got your message (" + userText + ")!";
    Message* botMsg = new TextMessage(nextMessageId++, botUserId, userId, timestamp, reply);
    messages.push_back(botMsg);
}

std::vector<Message*> ChatManager::getConversation(int userA, int userB) const {
    std::vector<Message*> result;
    for (int i = 0; i < (int)messages.size(); i++) {
        int s = messages[i]->getSenderId();
        int r = messages[i]->getReceiverId();
        if ((s == userA && r == userB) || (s == userB && r == userA)) {
            result.push_back(messages[i]);
        }
    }
    return result;
}

void ChatManager::markConversationSeen(int viewerId, int partnerId) {
    for (int i = 0; i < (int)messages.size(); i++) {
        if (messages[i]->getSenderId() == partnerId && messages[i]->getReceiverId() == viewerId) {
            messages[i]->markSeen();
        }
    }
}

int ChatManager::getUnreadCount(int viewerId, int partnerId) const {
    int count = 0;
    for (int i = 0; i < (int)messages.size(); i++) {
        if (messages[i]->getSenderId() == partnerId &&
            messages[i]->getReceiverId() == viewerId &&
            messages[i]->getStatus() != "Seen") {
            count++;
        }
    }
    return count;
}

std::string ChatManager::getLastMessageSummary(int userA, int userB) const {
    for (int i = (int)messages.size() - 1; i >= 0; i--) {
        int s = messages[i]->getSenderId();
        int r = messages[i]->getReceiverId();
        if ((s == userA && r == userB) || (s == userB && r == userA)) {
            return messages[i]->getPreview();
        }
    }
    return "";
}

std::vector<int> ChatManager::getInboxPartners(int userId, const SocialGraph& graph) const {
    std::vector<int> partners;
    for (int i = 0; i < (int)messages.size(); i++) {
        int s = messages[i]->getSenderId();
        int r = messages[i]->getReceiverId();
        int other = -1;

        if (s == userId) other = r;
        else if (r == userId) other = s;

        if (other != -1) {
            if (graph.isFollowing(userId, other) || other == botUserId) {
                bool exists = false;
                for (int j = 0; j < (int)partners.size(); j++) {
                    if (partners[j] == other) {
                        exists = true;
                        break;
                    }
                }
                if (!exists) partners.push_back(other);
            }
        }
    }
    return partners;
}

std::vector<int> ChatManager::getMessageRequestPartners(int userId, const SocialGraph& graph) const {
    std::vector<int> requests;
    for (int i = 0; i < (int)messages.size(); i++) {
        int s = messages[i]->getSenderId();
        int r = messages[i]->getReceiverId();

        if (r == userId && s != botUserId && !graph.isFollowing(userId, s)) {
            bool exists = false;
            for (int j = 0; j < (int)requests.size(); j++) {
                if (requests[j] == s) {
                    exists = true;
                    break;
                }
            }
            if (!exists) requests.push_back(s);
        }
    }
    return requests;
}

const std::vector<Message*>& ChatManager::getAllMessages() const {
    return messages;
}

void ChatManager::addLoadedMessage(Message* msg) {
    if (msg == nullptr) {
        return;
    }
    messages.push_back(msg);
    if (msg->getId() >= nextMessageId) {
        nextMessageId = msg->getId() + 1;
    }
}

void ChatManager::removeMessagesForUser(int userId) {
    int writeIdx = 0;
    for (int i = 0; i < (int)messages.size(); i++) {
        if (messages[i] != nullptr &&
            (messages[i]->getSenderId() == userId || messages[i]->getReceiverId() == userId)) {
            delete messages[i];
        }
        else {
            messages[writeIdx++] = messages[i];
        }
    }
    messages.resize(writeIdx);
}

void ChatManager::clearAll() {
    for (int i = 0; i < (int)messages.size(); i++) {
        delete messages[i];
    }
    messages.clear();
    nextMessageId = 1;
}