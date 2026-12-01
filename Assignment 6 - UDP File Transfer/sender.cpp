#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <cerrno>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>

using namespace std;

constexpr int CHUNK_SIZE = 1024;
constexpr int PORT = 8082;

bool sendAndWait(int sock, char* packet, int bytes, uint32_t sequence) {
    uint32_t number = htonl(sequence);
    memcpy(packet, &number, sizeof(number));
    size_t packetSize = sizeof(number) + bytes;

    for (int attempt = 0; attempt < 5; ++attempt) {
        if (send(sock, packet, packetSize, 0) < 0) {
            perror("send");
            return false;
        }

        uint32_t ack{};
        auto count = recv(sock, &ack, sizeof(ack), MSG_TRUNC);
        if (count == static_cast<ssize_t>(sizeof(ack)) && ack == number) {
            return true;
        }
        if (count < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("recv");
            return false;
        }
        if (attempt < 4) {
            cerr << "Retrying chunk " << sequence << '\n';
        }
    }

    cerr << "No acknowledgement for chunk " << sequence << '\n';
    return false;
}

bool sendFile(int sock, ifstream& file) {
    // Four bytes for the sequence number, followed by up to 1024 file bytes.
    char packet[sizeof(uint32_t) + CHUNK_SIZE];
    for (uint32_t sequence = 0;; ++sequence) {
        file.read(packet + sizeof(uint32_t), CHUNK_SIZE);
        int bytes = static_cast<int>(file.gcount());
        if (file.bad() || (file.fail() && !file.eof())) {
            cerr << "Could not read the input file.\n";
            return false;
        }
        if (!sendAndWait(sock, packet, bytes, sequence)) {
            return false;
        }
        // A packet with just the sequence number marks the end of the file.
        if (bytes == 0) {
            cout << "Transfer complete.\n";
            return true;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: ./sender RECEIVER_IP INPUT_FILE\n";
        return 1;
    }

    sockaddr_in receiver{};
    receiver.sin_family = AF_INET;
    receiver.sin_port = htons(PORT);
    if (inet_pton(AF_INET, argv[1], &receiver.sin_addr) != 1) {
        cerr << "Enter a valid receiver IPv4 address.\n";
        return 1;
    }
    ifstream file(argv[2], ios::binary);
    if (!file) {
        cerr << "Could not open the input file.\n";
        return 1;
    }

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    // On UDP, connect sets the destination and filters incoming ACKs by peer.
    timeval timeout{1, 0};
    bool ready = setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == 0 &&
                 connect(sock, reinterpret_cast<sockaddr*>(&receiver), sizeof(receiver)) == 0;
    if (!ready) {
        perror("Sender setup");
    }
    bool ok = ready && sendFile(sock, file);
    close(sock);
    return ok ? 0 : 1;
}
