#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <iostream>
#include <string>

using namespace std;

bool echoMessage(int sock, const sockaddr_in& server, const string& message) {
    timeval timeout{3, 0};
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("setsockopt");
        return false;
    }
    if (sendto(sock, message.data(), message.size(), 0,
               reinterpret_cast<const sockaddr*>(&server), sizeof(server)) < 0) {
        perror("sendto");
        return false;
    }

    char reply[1024];
    sockaddr_in from{};
    socklen_t fromSize = sizeof(from);
    auto count = recvfrom(sock, reply, sizeof(reply), MSG_TRUNC,
                          reinterpret_cast<sockaddr*>(&from), &fromSize);
    if (count < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            cerr << "No reply after 3 seconds.\n";
        } else {
            perror("recvfrom");
        }
        return false;
    }
    if (from.sin_addr.s_addr != server.sin_addr.s_addr || from.sin_port != server.sin_port ||
        count > static_cast<ssize_t>(sizeof(reply))) {
        cerr << "Unexpected UDP reply.\n";
        return false;
    }
    cout << "Server reply: ";
    cout.write(reply, count) << '\n';
    return true;
}

int main(int argc, char* argv[]) {
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(8081);
    const char* ip = argc > 1 ? argv[1] : "127.0.0.1";
    if (inet_pton(AF_INET, ip, &server.sin_addr) != 1) {
        cerr << "Enter a valid server IPv4 address.\n";
        return 1;
    }

    cout << "Enter message: ";
    string message;
    if (!getline(cin, message) || message.size() > 1024) {
        cerr << "Enter one line of up to 1024 bytes.\n";
        return 1;
    }
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    bool ok = echoMessage(sock, server, message);
    close(sock);
    return ok ? 0 : 1;
}
