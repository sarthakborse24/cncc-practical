# Assignment 5 — UDP Echo

The client sends one UDP datagram and the server echoes it. If a request or reply is lost, the client stops waiting after three seconds.

## Build and run

Open this folder in a Linux terminal or Ubuntu on WSL. Build both programs.

```bash
g++ server.cpp -o server
g++ client.cpp -o client
```

1. Run `./server` in the first terminal. It listens on UDP port `8081`.
2. Run `./client` in a second terminal in the same folder. Its default server IP is `127.0.0.1`.
3. Type `Hello UDP` and press Enter. The client should print `Server reply: Hello UDP`.
4. Run `./client` again without restarting the server to demonstrate the timeout. The first server exits after one reply. The new client should print `No reply after 3 seconds.`

To use two Linux computers on the same network, run `hostname -I` on the server computer to find its LAN IPv4 address. Run `./client 192.168.1.20` on the other computer, replacing the example address with the server's address.

## Compare with Assignment 4

| | Assignment 4 (TCP) | Assignment 5 (UDP) |
| --- | --- | --- |
| Socket type | `SOCK_STREAM` | `SOCK_DGRAM` |
| Setup | Server uses `listen` and `accept`. Client uses `connect`. | Server uses `bind`, then receives datagrams. Client sends directly to the server IP and port. |
| Data | TCP delivers an ordered byte stream and handles retransmissions. | Each `sendto` sends a datagram. It can be lost, duplicated, or arrive out of order. |
| End of request | The client uses `shutdown(SHUT_WR)` to mark the end of the request. | The server receives a complete message in one `recvfrom` call. |
| Missing reply | TCP handles packet loss, but the application can still wait for a reply. | The client uses `SO_RCVTIMEO` to report a missing reply after three seconds. |

**Remember:** Server `socket → bind → recvfrom → sendto → close`. Client `socket → set timeout → sendto → recvfrom → close`.
