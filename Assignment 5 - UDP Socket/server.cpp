#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>

using namespace std;

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(8081);
    address.sin_addr.s_addr = INADDR_ANY;
    if (bind(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        perror("bind");
        close(sock);
        return 1;
    }

    cout << "UDP server waiting on port 8081..." << endl;
    char message[1024];
    sockaddr_in client{};
    socklen_t clientSize = sizeof(client);
    auto count = recvfrom(sock, message, sizeof(message), MSG_TRUNC,
                          reinterpret_cast<sockaddr*>(&client), &clientSize);
    bool ok = false;
    if (count < 0) {
        perror("recvfrom");
    } else if (count > static_cast<ssize_t>(sizeof(message))) {
        cerr << "Message is too long.\n";
    } else {
        cout << "Received: ";
        cout.write(message, count) << '\n';
        ok = sendto(sock, message, count, 0,
                    reinterpret_cast<sockaddr*>(&client), clientSize) == count;
        if (!ok) {
            perror("sendto");
        }
    }

    close(sock);
    return ok ? 0 : 1;
}
