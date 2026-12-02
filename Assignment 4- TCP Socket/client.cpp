#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <iostream>
#include <string>

using namespace std;

int main() {
    // 1. Create socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);

    // 2. Define server address (127.0.0.1:8080)
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    inet_pton(AF_INET, "127.0.0.1", &addr.sin_addr);

    // 3. Connect to server
    if (connect(sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
        cerr << "Connection failed\n";
        return 1;
    }

    // 4. Send message
    cout << "Enter message: ";
    string msg;
    getline(cin, msg);
    send(sock, msg.c_str(), msg.size(), 0);

    // 5. Receive response
    char buffer[1024] = {0};
    int bytes = recv(sock, buffer, sizeof(buffer) - 1, 0);
    if (bytes > 0) {
        cout << "Server response: " << buffer << '\n';
    }

    // 6. Close socket
    close(sock);
    return 0;
}