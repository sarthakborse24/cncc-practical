#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cctype>
#include <iostream>
#include <string>

using namespace std;

int main() {
    // 1. Create socket
    int server = socket(AF_INET, SOCK_STREAM, 0);

    // 2. Bind to port 8080
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(server, (sockaddr*)&addr, sizeof(addr)) < 0) {
        cerr << "Bind failed\n";
        return 1;
    }

    // 3. Listen and accept one client
    listen(server, 1);
    cout << "Waiting for client on port 8080...\n";
    int client = accept(server, nullptr, nullptr);

    // 4. Receive message
    char buffer[1024] = {0};
    int bytes = recv(client, buffer, sizeof(buffer) - 1, 0);
    if (bytes > 0) {
        string msg(buffer, bytes);
        cout << "Received: " << msg << '\n';

        // Convert to uppercase
        for (char& c : msg) c = toupper(c);

        // 5. Send reply
        send(client, msg.c_str(), msg.size(), 0);
        cout << "Sent: " << msg << '\n';
    }

    // 6. Close sockets
    close(client);
    close(server);
    return 0;
}