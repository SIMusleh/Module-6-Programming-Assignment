/* Program name: client.cpp
 * Author: Sahar Musleh
 * Date last updated: 12/06/2025
 * Purpose: TCP client for port 9431 that sends a color enum value in binary to the server,
 *          receives the binary length + ANSI format string response, and prints the color name
 *          with the received format code applied.
 */

#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include <cstdlib>
#include <cstdint>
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

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <server-ip>\n";
        return 1;
    }

    const char* server_ip = argv[1];

    // Menu per assignment sample
    const std::vector<std::string> names = {
        "Sunset Orange",    // 0 SUNSET
        "Cherry Bomb",      // 1 CHERRY
        "Phantom Black",    // 2 PHANTOM
        "Titanium Silver",  // 3 TITANIUM
        "Geaux Gold",       // 4 GEAUX
        "Lightning Yellow", // 5 LIGHTNING
        "Forest Green",     // 6 FOREST
        "Midnight Blue",    // 7 MIDNIGHT
        "Passion Purple",   // 8 PASSION
        "Root Beer",        // 9 ROOT
        "Storm Surge",      // 10 STORM
        "Ocean's Rip",      // 11 OCEAN
        "Glacial White"     // 12 GLACIAL
    };

    for (size_t i = 0; i < names.size(); ++i) {
        std::cout << i << ". " << names[i] << '\n';
    }

    std::cout << "\nEnter enum value (0-12): ";
    int choice = -1;
    if (!(std::cin >> choice)) {
        std::cerr << "Invalid input.\n";
        return 1;
    }

    // Open socket and connect
    int sockfd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        std::perror("socket");
        return 1;
    }

    sockaddr_in srv{};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(PORT);
    if (::inet_pton(AF_INET, server_ip, &srv.sin_addr) != 1) {
        std::cerr << "Invalid IP address: " << server_ip << "\n";
        ::close(sockfd);
        return 1;
    }

    if (::connect(sockfd, reinterpret_cast<sockaddr*>(&srv), sizeof(srv)) < 0) {
        std::perror("connect");
        ::close(sockfd);
        return 1;
    }

    // Send enum value as 32-bit integer in network byte order
    uint32_t value = static_cast<uint32_t>(choice);
    uint32_t net_value = htonl(value);
    if (!send_all(sockfd, &net_value, sizeof(net_value))) {
        std::cerr << "Failed to send enum value.\n";
        ::close(sockfd);
        return 1;
    }

    // Receive response length (uint32) then payload
    uint32_t net_len = 0;
    if (!recv_all(sockfd, &net_len, sizeof(net_len))) {
        std::cerr << "Failed to receive response length.\n";
        ::close(sockfd);
        return 1;
    }
    uint32_t len = ntohl(net_len);
    std::string payload;
    payload.resize(len);
    if (len > 0) {
        if (!recv_all(sockfd, payload.data(), len)) {
            std::cerr << "Failed to receive response payload.\n";
            ::close(sockfd);
            return 1;
        }
    }

    ::close(sockfd);

    // Determine name (client supplies the name); if invalid, name may be unknown
    std::string name;
    if (choice >= 0 && choice < static_cast<int>(names.size())) {
        name = names[static_cast<size_t>(choice)];
    } else {
        name = "<Invalid Enum>";
    }

    // Print: response format code + color name; then reset format
    // The server sends only the format code (ANSI escapes). Applying it to the color name here.
    std::cout << "\nServer Response: " << payload << name << "\033[0m\n";

    return 0;
}
