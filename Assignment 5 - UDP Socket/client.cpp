#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <iostream>
#include <string>

using namespace std;

int main() {
    // 1. Read a message and create a UDP socket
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

    // 2. Set the server address and a three-second timeout
    sockaddr_in server{};
    server.sin_family = AF_INET;
    server.sin_port = htons(8081);
    server.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    timeval timeout{3, 0};
    if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("setsockopt");
        close(sock);
        return 1;
    }

    // 3. Send one datagram
    if (sendto(sock, message.data(), message.size(), 0,
               (sockaddr*)&server, sizeof(server)) < 0) {
        perror("sendto");
        close(sock);
        return 1;
    }

    // 4. Receive the reply or report a timeout
    char reply[1024];
    sockaddr_in from{};
    socklen_t fromSize = sizeof(from);
    int bytes = recvfrom(sock, reply, sizeof(reply), MSG_TRUNC, (sockaddr*)&from, &fromSize);
    bool ok = bytes >= 0 && bytes <= static_cast<int>(sizeof(reply)) &&
              from.sin_port == server.sin_port && from.sin_addr.s_addr == server.sin_addr.s_addr;
    if (ok) {
        cout << "Server reply: ";
        cout.write(reply, bytes) << '\n';
    } else if (bytes < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
        cerr << "No reply after 3 seconds.\n";
    } else {
        cerr << "Could not receive a valid reply.\n";
    }

    // 5. Close the socket
    close(sock);
    return ok ? 0 : 1;
}
