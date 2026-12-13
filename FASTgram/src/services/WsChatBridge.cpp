#include <winsock2.h>
#include <ws2tcpip.h>
#include "WsChatBridge.h"

#include <iostream>
#include <vector>
#include <cstring>
#include <cstdlib>

#pragma comment(lib, "ws2_32.lib")

namespace {

    static SOCKET to_socket(uintptr_t handle) {
        return static_cast<SOCKET>(handle);
    }

    static uintptr_t from_socket(SOCKET s) {
        return static_cast<uintptr_t>(s);
    }

    std::string encode_base64(const uint8_t* data, size_t len) {
        static const char* alphabet =
            "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string out;
        size_t i = 0;

        while (i + 2 < len) {
            uint32_t block = (static_cast<uint32_t>(data[i]) << 16) |
                (static_cast<uint32_t>(data[i + 1]) << 8) |
                (static_cast<uint32_t>(data[i + 2]));
            out.push_back(alphabet[(block >> 18) & 0x3F]);
            out.push_back(alphabet[(block >> 12) & 0x3F]);
            out.push_back(alphabet[(block >> 6) & 0x3F]);
            out.push_back(alphabet[block & 0x3F]);
            i += 3;
        }

        if (i + 1 == len) {
            uint32_t block = static_cast<uint32_t>(data[i]) << 16;
            out.push_back(alphabet[(block >> 18) & 0x3F]);
            out.push_back(alphabet[(block >> 12) & 0x3F]);
            out.push_back('=');
            out.push_back('=');
        }
        else if (i + 2 == len) {
            uint32_t block = (static_cast<uint32_t>(data[i]) << 16) |
                (static_cast<uint32_t>(data[i + 1]) << 8);
            out.push_back(alphabet[(block >> 18) & 0x3F]);
            out.push_back(alphabet[(block >> 12) & 0x3F]);
            out.push_back(alphabet[(block >> 6) & 0x3F]);
            out.push_back('=');
        }

        return out;
    }

    bool recv_exact(SOCKET s, uint8_t* dst, size_t len) {
        size_t total = 0;
        while (total < len) {
            int got = recv(
                s,
                reinterpret_cast<char*>(dst + total),
                static_cast<int>(len - total),
                0
            );
            if (got <= 0) {
                return false;
            }
            total += static_cast<size_t>(got);
        }
        return true;
    }

    bool parse_recv_frame_text(const std::string& raw, std::string& outSender, std::string& outMsg) {
        const std::string prefix = "RECV|";
        if (raw.compare(0, prefix.size(), prefix) != 0) {
            return false;
        }

        size_t senderStart = prefix.size();
        size_t sep = raw.find('|', senderStart);
        if (sep == std::string::npos) {
            return false;
        }

        outSender = raw.substr(senderStart, sep - senderStart);
        outMsg = raw.substr(sep + 1);
        return true;
    }

} // namespace

WsChatBridge::WsChatBridge()
    : sockHandle_(from_socket(INVALID_SOCKET)),
    wsaInitialized_(false),
    connected_(false) {
    std::srand(12345);
}

WsChatBridge::~WsChatBridge() {
    disconnect();
}

bool WsChatBridge::isConnected() const {
    return connected_;
}

bool WsChatBridge::connectToServer(const std::string& host, uint16_t port) {
    disconnect();

    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cout << "[WsChatBridge] WSAStartup failed\n";
        return false;
    }
    wsaInitialized_ = true;

    addrinfo hints;
    std::memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    std::string portStr = std::to_string(port);
    addrinfo* result = nullptr;
    if (getaddrinfo(host.c_str(), portStr.c_str(), &hints, &result) != 0 || result == nullptr) {
        std::cout << "[WsChatBridge] getaddrinfo failed for " << host << ":" << portStr << "\n";
        disconnect();
        return false;
    }

    SOCKET s = socket(result->ai_family, result->ai_socktype, result->ai_protocol);
    if (s == INVALID_SOCKET) {
        std::cout << "[WsChatBridge] socket() failed\n";
        freeaddrinfo(result);
        disconnect();
        return false;
    }
    sockHandle_ = from_socket(s);

    if (connect(s, result->ai_addr, static_cast<int>(result->ai_addrlen)) == SOCKET_ERROR) {
        std::cout << "[WsChatBridge] connect() failed\n";
        freeaddrinfo(result);
        disconnect();
        return false;
    }

    freeaddrinfo(result);

    if (!performClientHandshake(host, port)) {
        std::cout << "[WsChatBridge] WebSocket handshake failed\n";
        disconnect();
        return false;
    }

    u_long nonBlocking = 1;
    if (ioctlsocket(s, FIONBIO, &nonBlocking) != 0) {
        std::cout << "[WsChatBridge] ioctlsocket(FIONBIO) failed\n";
        disconnect();
        return false;
    }

    connected_ = true;
    std::cout << "[WsChatBridge] Connected to ws://" << host << ":" << port << "\n";
    return true;
}

void WsChatBridge::disconnect() {
    connected_ = false;

    SOCKET s = to_socket(sockHandle_);
    if (s != INVALID_SOCKET) {
        closesocket(s);
        sockHandle_ = from_socket(INVALID_SOCKET);
    }
    if (wsaInitialized_) {
        WSACleanup();
        wsaInitialized_ = false;
    }
}

bool WsChatBridge::performClientHandshake(const std::string& host, uint16_t port) {
    SOCKET s = to_socket(sockHandle_);
    if (s == INVALID_SOCKET) {
        return false;
    }

    uint8_t nonce[16];
    for (int i = 0; i < 16; ++i) {
        nonce[i] = static_cast<uint8_t>(std::rand() & 0xFF);
    }
    std::string secKey = encode_base64(nonce, 16);

    std::string req =
        "GET / HTTP/1.1\r\n"
        "Host: " + host + ":" + std::to_string(port) + "\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Key: " + secKey + "\r\n"
        "Sec-WebSocket-Version: 13\r\n\r\n";

    int sent = send(s, req.c_str(), static_cast<int>(req.size()), 0);
    if (sent == SOCKET_ERROR) {
        return false;
    }

    char respBuf[2048];
    int got = recv(s, respBuf, sizeof(respBuf) - 1, 0);
    if (got <= 0) {
        return false;
    }
    respBuf[got] = '\0';
    std::string response(respBuf);

    if (response.find("101 Switching Protocols") == std::string::npos) {
        return false;
    }
    return true;
}

bool WsChatBridge::sendRawTextFrame(const std::string& text) {
    SOCKET s = to_socket(sockHandle_);
    if (!connected_ || s == INVALID_SOCKET) {
        return false;
    }

    uint8_t maskKey[4];
    for (int i = 0; i < 4; ++i) {
        maskKey[i] = static_cast<uint8_t>(std::rand() & 0xFF);
    }

    std::vector<uint8_t> frame;
    frame.push_back(0x81);

    if (text.size() < 126) {
        frame.push_back(static_cast<uint8_t>(0x80 | text.size()));
    }
    else if (text.size() <= 65535) {
        frame.push_back(static_cast<uint8_t>(0x80 | 126));
        frame.push_back(static_cast<uint8_t>((text.size() >> 8) & 0xFF));
        frame.push_back(static_cast<uint8_t>(text.size() & 0xFF));
    }
    else {
        frame.push_back(static_cast<uint8_t>(0x80 | 127));
        uint64_t len = text.size();
        for (int i = 7; i >= 0; --i) {
            frame.push_back(static_cast<uint8_t>((len >> (i * 8)) & 0xFF));
        }
    }

    for (int i = 0; i < 4; ++i) {
        frame.push_back(maskKey[i]);
    }

    for (size_t i = 0; i < text.size(); ++i) {
        uint8_t b = static_cast<uint8_t>(text[i]);
        frame.push_back(static_cast<uint8_t>(b ^ maskKey[i % 4]));
    }

    int sent = send(
        s,
        reinterpret_cast<const char*>(frame.data()),
        static_cast<int>(frame.size()),
        0
    );
    if (sent == SOCKET_ERROR) {
        int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK) {
            return false;
        }
        disconnect();
        return false;
    }
    return true;
}

bool WsChatBridge::tryReadTextFrame(std::string& outText) {
    SOCKET s = to_socket(sockHandle_);
    if (!connected_ || s == INVALID_SOCKET) {
        return false;
    }

    uint8_t header[2];
    int hGot = recv(s, reinterpret_cast<char*>(header), 2, 0);
    if (hGot == 0) {
        std::cout << "[WsChatBridge] Server closed connection\n";
        disconnect();
        return false;
    }
    if (hGot < 0) {
        if (WSAGetLastError() == WSAEWOULDBLOCK) {
            return false;
        }
        disconnect();
        return false;
    }
    if (hGot != 2) {
        return false;
    }

    uint8_t opcode = header[0] & 0x0F;
    bool masked = (header[1] & 0x80) != 0;
    uint64_t payloadLen = header[1] & 0x7F;

    if (payloadLen == 126) {
        uint8_t ext[2];
        if (!recv_exact(s, ext, 2)) {
            disconnect();
            return false;
        }
        payloadLen = (static_cast<uint64_t>(ext[0]) << 8) | ext[1];
    }
    else if (payloadLen == 127) {
        uint8_t ext[8];
        if (!recv_exact(s, ext, 8)) {
            disconnect();
            return false;
        }
        payloadLen = 0;
        for (int i = 0; i < 8; ++i) {
            payloadLen = (payloadLen << 8) | ext[i];
        }
    }

    uint8_t maskKey[4] = { 0, 0, 0, 0 };
    if (masked) {
        if (!recv_exact(s, maskKey, 4)) {
            disconnect();
            return false;
        }
    }

    std::vector<uint8_t> payload(static_cast<size_t>(payloadLen));
    if (payloadLen > 0 && !recv_exact(s, payload.data(), static_cast<size_t>(payloadLen))) {
        disconnect();
        return false;
    }

    std::string decoded(payload.size(), '\0');
    for (size_t i = 0; i < payload.size(); ++i) {
        decoded[i] = masked
            ? static_cast<char>(payload[i] ^ maskKey[i % 4])
            : static_cast<char>(payload[i]);
    }

    if (opcode == 0x8) {
        disconnect();
        return false;
    }

    if (opcode == 0x1) {
        outText = decoded;
        return true;
    }

    return false;
}

bool WsChatBridge::sendChatMessage(
    const std::string& sender,
    const std::string& receiver,
    const std::string& message
) {
    std::string wire = "SEND|" + sender + "|" + receiver + "|" + message;
    return sendRawTextFrame(wire);
}

bool WsChatBridge::pollIncomingMessage(std::string& outSender, std::string& outMessage) {
    std::string frameText;
    if (!tryReadTextFrame(frameText)) {
        return false;
    }
    return parse_recv_frame_text(frameText, outSender, outMessage);
}