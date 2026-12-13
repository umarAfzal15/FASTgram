#pragma once

#include <string>
#include <cstdint>

class WsChatBridge {
public:
    WsChatBridge();
    ~WsChatBridge();

    bool connectToServer(const std::string& host, uint16_t port);
    void disconnect();
    bool isConnected() const;

    bool sendChatMessage(
        const std::string& sender,
        const std::string& receiver,
        const std::string& message
    );

    bool pollIncomingMessage(std::string& outSender, std::string& outMessage);

private:
    uintptr_t sockHandle_;
    bool wsaInitialized_;
    bool connected_;

    bool performClientHandshake(const std::string& host, uint16_t port);
    bool sendRawTextFrame(const std::string& text);
    bool tryReadTextFrame(std::string& outText);
};