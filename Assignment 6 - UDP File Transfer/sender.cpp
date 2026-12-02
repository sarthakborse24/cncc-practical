#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>

using namespace std;

struct Packet {
    uint32_t number;
    char data[1024];
};

bool sendChunk(int sock, const Packet& packet, int bytes) {
    for (int attempt = 1; attempt <= 5; ++attempt) {
        if (send(sock, &packet, sizeof(packet.number) + bytes, 0) < 0) {
            perror("send");
            return false;
        }

        uint32_t ack;
        int count = recv(sock, &ack, sizeof(ack), MSG_TRUNC);
        if (count == static_cast<int>(sizeof(ack)) && ack == packet.number) {
            return true;
        }
        if (count < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("recv");
            return false;
        }
        if (attempt < 5) {
            cout << "Retrying chunk " << ntohl(packet.number) << endl;
        }
    }
    return false;
}

int main(int argc, char* argv[]) {
    // 1. Open the file and create a UDP socket
    if (argc != 2) {
        cerr << "Usage: ./sender INPUT_FILE\n";
        return 1;
    }
    ifstream file(argv[1], ios::binary);
    if (!file) {
        cerr << "Could not open the input file.\n";
        return 1;
    }
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    // 2. Set the UDP destination and a one-second ACK timeout
    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(8082);
    receiver.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    timeval timeout{1, 0};
    if (connect(sock, (sockaddr*)&receiver, sizeof(receiver)) < 0 ||
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Sender setup");
        close(sock);
        return 1;
    }

    // 3. Read, number and send one chunk at a time
    Packet packet{};
    bool complete = false;
    for (uint32_t number = 0; ; ++number) {
        file.read(packet.data, sizeof(packet.data));
        int bytes = file.gcount();
        if (file.bad() || (file.fail() && !file.eof())) {
            cerr << "Could not read the input file.\n";
            break;
        }

        packet.number = htonl(number);
        if (!sendChunk(sock, packet, bytes)) {
            cerr << "No acknowledgement for chunk " << number << ".\n";
            break;
        }
        if (bytes == 0) {  // A chunk with no data marks the end
            cout << "Transfer complete.\n";
            complete = true;
            break;
        }
    }

    // 4. Close the socket
    close(sock);
    return complete ? 0 : 1;
}
