#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

constexpr int CHUNK_SIZE = 1024;
constexpr int PORT = 8082;

bool receiveFile(int sock, ofstream& file, const string& partial, const char* output) {
    char packet[sizeof(uint32_t) + CHUNK_SIZE];
    sockaddr_in sender{};
    uint32_t expected = 0;
    bool started = false;
    bool finished = false;
    pollfd input{sock, POLLIN, 0};

    while (true) {
        // Stay briefly after the final ACK in case the sender needs it again.
        int timeout = finished ? 5500 : (started ? 8000 : -1);
        int ready = poll(&input, 1, timeout);
        if (ready == 0) {
            if (!finished) {
                cerr << "Transfer timed out.\n";
            }
            return finished;
        }
        if (ready < 0) {
            perror("poll");
            return false;
        }

        sockaddr_in from{};
        socklen_t fromSize = sizeof(from);
        auto count = recvfrom(sock, packet, sizeof(packet), MSG_TRUNC,
                              reinterpret_cast<sockaddr*>(&from), &fromSize);
        if (count < 0) {
            perror("recvfrom");
            return false;
        }
        if (count < static_cast<ssize_t>(sizeof(uint32_t)) ||
            count > static_cast<ssize_t>(sizeof(packet))) {
            continue;
        }

        uint32_t number{};
        memcpy(&number, packet, sizeof(number));
        uint32_t sequence = ntohl(number);
        if (!started && sequence == 0) {
            sender = from;
            started = true;
        }
        if (!started || from.sin_addr.s_addr != sender.sin_addr.s_addr ||
            from.sin_port != sender.sin_port) {
            continue;
        }

        if (!finished && sequence == expected) {
            auto bytes = count - static_cast<ssize_t>(sizeof(number));
            if (bytes > 0) {
                file.write(packet + sizeof(number), bytes);
                if (!file) {
                    cerr << "Could not write to the output file.\n";
                    return false;
                }
            } else {
                file.close();
                if (!file || rename(partial.c_str(), output) != 0) {
                    cerr << "Could not save the output file.\n";
                    return false;
                }
                finished = true;
                cout << "File saved to " << output << endl;
            }
            ++expected;
        } else if (sequence != expected - 1) {
            continue;
        }

        // A duplicate gets another ACK without writing its bytes again.
        if (sendto(sock, &number, sizeof(number), 0,
                   reinterpret_cast<sockaddr*>(&from), fromSize) < 0) {
            perror("sendto");
            return false;
        }
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: ./receiver OUTPUT_FILE\n";
        return 1;
    }
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = INADDR_ANY;
    if (bind(sock, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        perror("bind");
        close(sock);
        return 1;
    }

    string partial = string(argv[1]) + ".part";
    ofstream file(partial, ios::binary);
    if (!file) {
        cerr << "Could not create the output file.\n";
        close(sock);
        return 1;
    }

    cout << "Receiver waiting on port " << PORT << "..." << endl;
    bool ok = receiveFile(sock, file, partial, argv[1]);
    if (file.is_open()) {
        file.close();
    }
    if (!ok) {
        remove(partial.c_str());
    }
    close(sock);
    return ok ? 0 : 1;
}
