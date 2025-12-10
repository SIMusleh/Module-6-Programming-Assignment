/* Program name: server.cpp
 * Author: Sahar Musleh
 * Date last updated: 12/06/2025
 * Purpose: Single-threaded TCP server on port 9431 that accepts a connection, reads a binary
 *          enum value, responds with a binary length + ANSI format string for the color, and
 *          closes the connection. The server serializes service to clients in a loop.
 */

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <cstdint>
#include <cstring>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

static const uint16_t PORT = 9431; // per assignment

// Robust send: ensure all bytes are written
bool send_all(int fd, const void* data, size_t bytes) {
    const char* p = static_cast<const char*>(data);
    size_t sent = 0;
    while (sent < bytes) {
        ssize_t n = ::send(fd, p + sent, bytes - sent, 0);
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

// Robust recv: read exactly N bytes
bool recv_all(int fd, void* data, size_t bytes) {
    char* p = static_cast<char*>(data);
    size_t got = 0;
    while (got < bytes) {
        ssize_t n = ::recv(fd, p + got, bytes - got, 0);
        if (n <= 0) return false;
        got += static_cast<size_t>(n);
    }
    return true;
}

// Mapping enum value -> format string (ANSI escape codes). If invalid, return "Error".
std::string format_for_enum(int value) {
    switch (value) {
        case 0: return "\033[1m\033[38;5;166m"; // SUNSET
        case 1: return "\033[1m\033[38;5;160m"; // CHERRY
        case 2: return "\033[1m\033[38;5;0m\033[48;5;15m"; // PHANTOM
        case 3: return "\033[1m\033[38;5;249m"; // TITANIUM
        case 4: return "\033[1m\033[38;5;179m"; // GEAUX
        case 5: return "\033[1m\033[38;5;11m"; // LIGHTNING
        case 6: return "\033[1m\033[38;5;2m"; // FOREST
        case 7: return "\033[1m\033[38;5;17m\033[48;5;15m"; // MIDNIGHT
        case 8: return "\033[1m\033[38;5;5m"; // PASSION
        case 9: return "\033[1m\033[38;5;94m"; // ROOT
        case 10: return "\033[1m\033[38;5;242m"; // STORM
        case 11: return "\033[1m\033[38;5;27m"; // OCEAN
        case 12: return "\033[1m\033[38;5;15m"; // GLACIAL
        default: return "Error";
    }
}

int main() {
    // Create listening socket
    int listen_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) {
        std::perror("socket");
        return 1;
    }

    // Allow quick restart
    int opt = 1;
    ::setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(PORT);

    if (::bind(listen_fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::perror("bind");
        ::close(listen_fd);
        return 1;
    }

    if (::listen(listen_fd, 8) < 0) {
        std::perror("listen");
        ::close(listen_fd);
        return 1;
    }

    std::cout << "Server listening on port " << PORT << "..." << std::endl;

    while (true) {
        sockaddr_in cli{};
        socklen_t cli_len = sizeof(cli);
        int client_fd = ::accept(listen_fd, reinterpret_cast<sockaddr*>(&cli), &cli_len);
        if (client_fd < 0) {
            std::perror("accept");
            continue; // keep server alive
        }

        // Read the 32-bit enum value
        uint32_t net_value = 0;
        if (!recv_all(client_fd, &net_value, sizeof(net_value))) {
            std::cerr << "Failed to read enum value from client.\n";
            ::close(client_fd);
            continue;
        }
        uint32_t value = ntohl(net_value);
        std::cout << "Request Received\n";
        std::cout << "receiving: " << value << std::endl;

        // Map to format string
        std::string fmt = format_for_enum(static_cast<int>(value));
        uint32_t len = static_cast<uint32_t>(fmt.size());
        uint32_t net_len = htonl(len);

        // Send length then payload (c_str data)
        if (!send_all(client_fd, &net_len, sizeof(net_len)) ||
            (len > 0 && !send_all(client_fd, fmt.c_str(), len))) {
            std::cerr << "Failed to send response to client.\n";
            // fall-through to close
        }

        ::close(client_fd);
    }

    ::close(listen_fd);
    return 0;
}
