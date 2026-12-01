#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cctype>
#include <cstdio>
#include <iostream>
#include <string>

using namespace std;

bool replyToClient(int client) {
    string message;
    char buffer[1024];
    int count;
    while ((count = recv(client, buffer, sizeof(buffer), 0)) > 0) {
        message.append(buffer, count);
    }
    if (count < 0) {
        return false;
    }
    cout << "Received: " << message << '\n';

    for (char& ch : message) {
        ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    }

    for (size_t sent = 0; sent < message.size();) {
        auto written = send(client, message.data() + sent, message.size() - sent, MSG_NOSIGNAL);
        if (written <= 0) {
            return false;
        }
        sent += written;
    }
    cout << "Sent: " << message << '\n';
    return true;
}

int main() {
    int server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(8080);
    address.sin_addr.s_addr = INADDR_ANY;

    int client = -1;
    if (server >= 0 &&
        bind(server, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0 &&
        listen(server, 1) == 0) {
        cout << "Server waiting on port 8080..." << endl;
        client = accept(server, nullptr, nullptr);
    }

    bool ok = client >= 0 && replyToClient(client);
    if (!ok) {
        perror("Server failed");
    }
    if (client >= 0) {
        close(client);
    }
    if (server >= 0) {
        close(server);
    }
    return ok ? 0 : 1;
}
