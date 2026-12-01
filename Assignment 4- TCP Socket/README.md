# Assignment 4 — TCP Client and Server

The client sends a line of text over TCP. The server converts it to uppercase, sends it back, and closes the connection. The server listens on port `8080` and handles one client per run.

The two `.cpp` files use Linux socket headers. Use Ubuntu in Windows Subsystem for Linux (WSL) to practice on Windows with the same code and commands you'll use at college.

## One-time setup on Windows

1. If Ubuntu isn't installed yet, open PowerShell as administrator and run this command. Restart if prompted. [Microsoft's WSL installation guide](https://learn.microsoft.com/en-us/windows/wsl/install)

   ```powershell
   wsl --install -d Ubuntu
   ```

2. Open Ubuntu from the Start menu and complete its first-time setup. If `g++ --version` reports that the compiler is missing, install it in Ubuntu.

   ```bash
   sudo apt update
   sudo apt install g++
   ```

3. In Ubuntu, go to the project folder.

   ```bash
   cd "/mnt/c/sarthak/code/college_codes/cncc/TCP Socket"
   ```

## Build and run on Ubuntu in WSL or on Linux

Start in the `TCP Socket` folder, which contains `server.cpp` and `client.cpp`. In each terminal, change to that folder before running the commands.

1. Build both programs using `g++`.

   ```bash
   g++ server.cpp -o server
   g++ client.cpp -o client
   ```

2. Start the server in the first terminal.

   ```bash
   ./server
   ```

3. Open a second terminal in the same folder and start the client.

   ```bash
   ./client
   ```

## Check the result

In the client terminal, type `Hello TCP` and press Enter. The client should show `Server response: HELLO TCP`. When you omit the IP address, the client connects to `127.0.0.1` (the same computer). Restart the server before each new test.

## Demo on two Linux computers at college

1. Connect both computers to the same Wi‑Fi or wired network.
2. Run `hostname -I` on the server computer and find its LAN IPv4 address.
3. Build and start `./server` on the first computer. Build `client` on the second computer.
4. Run the client on the second computer with the server's IP. Replace `192.168.1.20` with the address from step 2.

   ```bash
   ./client 192.168.1.20
   ```

5. Type `Hello TCP` and check for `Server response: HELLO TCP`.

## Remember the order

- Server: `socket → bind → listen → accept → recv → uppercase → send → close`
- Client: `socket → connect → send → shutdown(SHUT_WR) → recv → close`

`shutdown(SHUT_WR)` tells the server the request is complete. The client can still receive the reply.
