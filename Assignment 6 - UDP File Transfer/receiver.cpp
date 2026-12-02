#include <arpa/inet.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

struct Packet {
    uint32_t number;
    char data[1024];
};

bool receiveFile(int sock, const string& output) {
    string partial = output + ".part";
    ofstream file(partial, ios::binary);
    if (!file) {
        cerr << "Could not create the output file.\n";
        return false;
    }

    // 3. Receive chunks in order and write each one once
    cout << "Receiver waiting on port 8082..." << endl;
    uint32_t expected = 0;
    bool complete = false;
    pollfd input{sock, POLLIN, 0};
    int waitTime = -1;  // Wait for the sender to start
    int ready;
    while ((ready = poll(&input, 1, waitTime)) > 0) {
        Packet packet;
        sockaddr_in sender{};
        socklen_t senderSize = sizeof(sender);
        int bytes = recvfrom(sock, &packet, sizeof(packet), MSG_TRUNC,
                             (sockaddr*)&sender, &senderSize);
        int header = sizeof(packet.number);
        if (bytes < 0) {
            perror("recvfrom");
            break;
        }
        if (bytes < header || bytes > static_cast<int>(sizeof(packet))) {
            continue;
        }

        uint32_t number = ntohl(packet.number);
        if (!complete && number == expected) {
            if (waitTime == -1 &&
                connect(sock, (sockaddr*)&sender, senderSize) < 0) {
                perror("connect");
                break;
            }
            waitTime = 8000;
            if (bytes == header) {
                file.close();
                if (!file || rename(partial.c_str(), output.c_str()) != 0) {
                    cerr << "Could not save the file.\n";
                    break;
                }
                complete = true;
                waitTime = 5500;  // Allow retries if the final ACK is lost
                cout << "File saved to " << output << endl;
            } else {
                file.write(packet.data, bytes - header);
                if (!file) {
                    cerr << "Could not write the file.\n";
                    break;
                }
            }
            ++expected;
        } else if (waitTime == -1 || number != expected - 1) {
            continue;
        }

        // 4. ACK the chunk, even if it was a duplicate
        if (send(sock, &packet.number, sizeof(packet.number), 0) < 0) {
            perror("send");
            break;
        }
    }

    if (ready < 0) {
        perror("poll");
    }
    if (!complete) {
        file.close();
        remove(partial.c_str());
        cerr << "Transfer did not complete.\n";
    }
    return complete && ready == 0;
}

int main(int argc, char* argv[]) {
    // 1. Choose an output file and create a UDP socket
    if (argc != 2) {
        cerr << "Usage: ./receiver OUTPUT_FILE\n";
        return 1;
    }
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket");
        return 1;
    }

    // 2. Bind to localhost on port 8082
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(8082);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(sock, (sockaddr*)&address, sizeof(address)) < 0) {
        perror("bind");
        close(sock);
        return 1;
    }

    bool complete = receiveFile(sock, argv[1]);

    // 5. Close the socket
    close(sock);
    return complete ? 0 : 1;
}
