#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>

using namespace std;

int main() {
    // 1. Create a UDP socket
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    // 2. Bind to localhost on port 8081
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(8081);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(sock, (sockaddr*)&address, sizeof(address)) < 0) {
        perror("bind");
        close(sock);
        return 1;
    }

    // 3. Receive one message and remember the client's address
    cout << "UDP server waiting on port 8081..." << endl;
    char message[1024];
    sockaddr_in client{};
    socklen_t clientSize = sizeof(client);
    int bytes = recvfrom(sock, message, sizeof(message), MSG_TRUNC,
                         (sockaddr*)&client, &clientSize);

    // 4. Send the same bytes back
    bool ok = bytes >= 0 && bytes <= static_cast<int>(sizeof(message));
    if (ok) {
        cout << "Received: ";
        cout.write(message, bytes) << '\n';
        ok = sendto(sock, message, bytes, 0, (sockaddr*)&client, clientSize) == bytes;
    }
    if (!ok) {
        cerr << "Could not echo the message.\n";
    }

    // 5. Close the socket
    close(sock);
    return ok ? 0 : 1;
}
