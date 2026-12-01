#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdio>
#include <iostream>
#include <string>

using namespace std;

bool exchangeMessage(int sock) {
    cout << "Connected to server!\n";
    cout << "Enter message: ";
    string message;
    getline(cin, message);

    // TCP may send fewer bytes than requested.
    for (size_t sent = 0; sent < message.size();) {
        auto written = send(sock, message.data() + sent, message.size() - sent, MSG_NOSIGNAL);
        if (written <= 0) {
            return false;
        }
        sent += written;
    }

    // End the request so the server can reply.
    if (shutdown(sock, SHUT_WR) < 0) {
        return false;
    }

    cout << "Server response: ";
    char buffer[1024];
    int count;
    while ((count = recv(sock, buffer, sizeof(buffer), 0)) > 0) {
        cout.write(buffer, count);
    }
    cout << '\n';
    return count == 0;
}

int main(int argc, char* argv[]) {
    const char* serverIp = argc > 1 ? argv[1] : "127.0.0.1";

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(8080);
    address.sin_addr.s_addr = inet_addr(serverIp);

    bool ok = sock >= 0 &&
              connect(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0 &&
              exchangeMessage(sock);
    if (!ok) {
        perror("Client failed");
    }
    if (sock >= 0) {
        close(sock);
    }
    return ok ? 0 : 1;
}
