#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdint>

#pragma comment(lib, "ws2_32.lib")

static uint32_t rotate_left_32(uint32_t value, int bits) {
    return (value << bits) | (value >> (32 - bits));
}

static std::vector<uint8_t> compute_sha1(const std::string& input_text) {
    uint32_t h0 = 0x67452301;
    uint32_t h1 = 0xEFCDAB89;
    uint32_t h2 = 0x98BADCFE;
    uint32_t h3 = 0x10325476;
    uint32_t h4 = 0xC3D2E1F0;

    uint64_t total_bits = static_cast<uint64_t>(input_text.size()) * 8;
    std::vector<uint8_t> padded(input_text.begin(), input_text.end());
    padded.push_back(0x80);

    while ((padded.size() % 64) != 56) {
        padded.push_back(0x00);
    }
    for (int i = 7; i >= 0; --i) {
        padded.push_back(static_cast<uint8_t>((total_bits >> (i * 8)) & 0xFF));
    }

    for (size_t chunk = 0; chunk < padded.size(); chunk += 64) {
        uint32_t w[80];
        for (int i = 0; i < 16; ++i) {
            w[i] = (static_cast<uint32_t>(padded[chunk + i * 4]) << 24) |
                   (static_cast<uint32_t>(padded[chunk + i * 4 + 1]) << 16) |
                   (static_cast<uint32_t>(padded[chunk + i * 4 + 2]) << 8) |
                   (static_cast<uint32_t>(padded[chunk + i * 4 + 3]));
        }
        for (int i = 16; i < 80; ++i) {
            w[i] = rotate_left_32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        }

        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        for (int i = 0; i < 80; ++i) {
            uint32_t f = 0, k = 0;
            if (i < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999;
            } else if (i < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            } else if (i < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }
            uint32_t temp = rotate_left_32(a, 5) + f + e + k + w[i];
            e = d;
            d = c;
            c = rotate_left_32(b, 30);
            b = a;
            a = temp;
        }
        h0 += a; h1 += b; h2 += c; h3 += d; h4 += e;
    }

    std::vector<uint8_t> digest(20);
    uint32_t state[5] = { h0, h1, h2, h3, h4 };
    for (int i = 0; i < 5; ++i) {
        digest[i * 4]     = static_cast<uint8_t>((state[i] >> 24) & 0xFF);
        digest[i * 4 + 1] = static_cast<uint8_t>((state[i] >> 16) & 0xFF);
        digest[i * 4 + 2] = static_cast<uint8_t>((state[i] >> 8) & 0xFF);
        digest[i * 4 + 3] = static_cast<uint8_t>(state[i] & 0xFF);
    }
    return digest;
}

static std::string encode_base64(const std::vector<uint8_t>& bytes) {
    static const char* alpha =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    size_t i = 0;
    while (i + 2 < bytes.size()) {
        uint32_t b = (static_cast<uint32_t>(bytes[i]) << 16) |
                     (static_cast<uint32_t>(bytes[i + 1]) << 8) |
                     (static_cast<uint32_t>(bytes[i + 2]));
        out.push_back(alpha[(b >> 18) & 0x3F]);
        out.push_back(alpha[(b >> 12) & 0x3F]);
        out.push_back(alpha[(b >> 6) & 0x3F]);
        out.push_back(alpha[b & 0x3F]);
        i += 3;
    }
    if (i + 1 == bytes.size()) {
        uint32_t b = static_cast<uint32_t>(bytes[i]) << 16;
        out.push_back(alpha[(b >> 18) & 0x3F]);
        out.push_back(alpha[(b >> 12) & 0x3F]);
        out.push_back('=');
        out.push_back('=');
    } else if (i + 2 == bytes.size()) {
        uint32_t b = (static_cast<uint32_t>(bytes[i]) << 16) |
                     (static_cast<uint32_t>(bytes[i + 1]) << 8);
        out.push_back(alpha[(b >> 18) & 0x3F]);
        out.push_back(alpha[(b >> 12) & 0x3F]);
        out.push_back(alpha[(b >> 6) & 0x3F]);
        out.push_back('=');
    }
    return out;
}

static bool do_handshake(SOCKET s) {
    char buf[4096];
    int got = recv(s, buf, sizeof(buf) - 1, 0);
    if (got <= 0) return false;
    buf[got] = '\0';
    std::string req(buf);

    std::string keyHeader = "Sec-WebSocket-Key:";
    size_t pos = req.find(keyHeader);
    if (pos == std::string::npos) return false;

    size_t start = pos + keyHeader.size();
    while (start < req.size() && (req[start] == ' ' || req[start] == '\t')) ++start;
    size_t end = req.find("\r\n", start);
    std::string clientKey = (end == std::string::npos) ? req.substr(start) : req.substr(start, end - start);

    std::string acceptKey = encode_base64(compute_sha1(clientKey + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"));
    std::string resp =
        "HTTP/1.1 101 Switching Protocols\r\n"
        "Upgrade: websocket\r\n"
        "Connection: Upgrade\r\n"
        "Sec-WebSocket-Accept: " + acceptKey + "\r\n\r\n";

    return send(s, resp.c_str(), static_cast<int>(resp.size()), 0) != SOCKET_ERROR;
}

static bool recv_exact(SOCKET s, uint8_t* dst, size_t len) {
    size_t gotTotal = 0;
    while (gotTotal < len) {
        int n = recv(s, reinterpret_cast<char*>(dst + gotTotal), static_cast<int>(len - gotTotal), 0);
        if (n > 0) {
            gotTotal += static_cast<size_t>(n);
        } else if (n < 0 && WSAGetLastError() == WSAEWOULDBLOCK) {
            Sleep(1);
        } else {
            return false;
        }
    }
    return true;
}

static bool try_read_frame(SOCKET s, std::string& outText, bool& outClosed) {
    outClosed = false;
    uint8_t header[2];
    int h = recv(s, reinterpret_cast<char*>(header), 2, 0);
    if (h == 0) {
        outClosed = true;
        return false;
    }
    if (h < 0) {
        if (WSAGetLastError() != WSAEWOULDBLOCK) outClosed = true;
        return false;
    }
    if (h != 2) {
        if (!recv_exact(s, header + 1, 1)) {
            outClosed = true;
            return false;
        }
    }

    uint8_t opcode = header[0] & 0x0F;
    bool masked = (header[1] & 0x80) != 0;
    uint64_t len = header[1] & 0x7F;

    if (len == 126) {
        uint8_t ext[2];
        if (!recv_exact(s, ext, 2)) { outClosed = true; return false; }
        len = (static_cast<uint64_t>(ext[0]) << 8) | ext[1];
    } else if (len == 127) {
        uint8_t ext[8];
        if (!recv_exact(s, ext, 8)) { outClosed = true; return false; }
        len = 0;
        for (int i = 0; i < 8; ++i) len = (len << 8) | ext[i];
    }

    uint8_t mask[4] = { 0, 0, 0, 0 };
    if (masked && !recv_exact(s, mask, 4)) {
        outClosed = true;
        return false;
    }

    std::vector<uint8_t> data(static_cast<size_t>(len));
    if (len > 0 && !recv_exact(s, data.data(), static_cast<size_t>(len))) {
        outClosed = true;
        return false;
    }

    if (opcode == 0x8) {
        outClosed = true;
        return false;
    }
    if (opcode != 0x1) {
        return false;
    }

    outText.resize(data.size());
    for (size_t i = 0; i < data.size(); ++i) {
        outText[i] = masked ? static_cast<char>(data[i] ^ mask[i % 4]) : static_cast<char>(data[i]);
    }
    return true;
}

static bool send_frame(SOCKET s, const std::string& text) {
    std::vector<uint8_t> frame;
    frame.push_back(0x81);
    if (text.size() < 126) {
        frame.push_back(static_cast<uint8_t>(text.size()));
    } else if (text.size() <= 65535) {
        frame.push_back(126);
        frame.push_back(static_cast<uint8_t>((text.size() >> 8) & 0xFF));
        frame.push_back(static_cast<uint8_t>(text.size() & 0xFF));
    } else {
        frame.push_back(127);
        uint64_t len = text.size();
        for (int i = 7; i >= 0; --i) {
            frame.push_back(static_cast<uint8_t>((len >> (i * 8)) & 0xFF));
        }
    }
    for (size_t i = 0; i < text.size(); ++i) {
        frame.push_back(static_cast<uint8_t>(text[i]));
    }
    return send(s, reinterpret_cast<const char*>(frame.data()), static_cast<int>(frame.size()), 0) != SOCKET_ERROR;
}

int main() {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;

    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(8080);

    if (bind(listener, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == SOCKET_ERROR ||
        listen(listener, 2) == SOCKET_ERROR) {
        std::cout << "Failed to bind/listen on port 8080\n";
        return 1;
    }

    std::cout << "Relay listening on ws://127.0.0.1:8080 ...\n";
    std::cout << "Waiting for FASTgram Window 1...\n";
    SOCKET peer1 = accept(listener, nullptr, nullptr);
    if (!do_handshake(peer1)) return 1;
    std::cout << "Window 1 connected! Waiting for FASTgram Window 2...\n";

    SOCKET peer2 = accept(listener, nullptr, nullptr);
    if (!do_handshake(peer2)) return 1;
    std::cout << "Window 2 connected! Relaying messages between both people.\n";

    u_long nb = 1;
    ioctlsocket(peer1, FIONBIO, &nb);
    ioctlsocket(peer2, FIONBIO, &nb);

    while (true) {
        std::string msg;
        bool closed = false;

        if (try_read_frame(peer1, msg, closed)) {
            if (msg.compare(0, 5, "SEND|") == 0) {
                std::string fwd = "RECV|" + msg.substr(5);
                std::cout << "[Window 1 -> Window 2] " << fwd << "\n";
                send_frame(peer2, fwd);
            }
        }
        if (closed) {
            std::cout << "Window 1 disconnected.\n";
            break;
        }

        if (try_read_frame(peer2, msg, closed)) {
            if (msg.compare(0, 5, "SEND|") == 0) {
                std::string fwd = "RECV|" + msg.substr(5);
                std::cout << "[Window 2 -> Window 1] " << fwd << "\n";
                send_frame(peer1, fwd);
            }
        }
        if (closed) {
            std::cout << "Window 2 disconnected.\n";
            break;
        }

        Sleep(5);
    }

    closesocket(peer1);
    closesocket(peer2);
    closesocket(listener);
    WSACleanup();
    return 0;
}