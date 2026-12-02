# Assignment 6 — UDP File Transfer

The sender transfers one file to the receiver on `127.0.0.1:8082`. The receiver saves it in binary mode, so the same program works for text, images, and other files.

## Build and test on one computer

Open this folder in a Linux terminal or Ubuntu on WSL.

```bash
g++ receiver.cpp -o receiver
g++ sender.cpp -o sender
printf 'Hello from UDP\n%.0s' {1..200} > original.txt
```

Run the receiver first, choosing an output filename different from the input file.

```bash
./receiver received.txt
```

Open a second terminal in the same folder and send the file.

```bash
./sender original.txt
sha256sum original.txt received.txt
```

The two SHA-256 values should match. On one computer, you can also run `cmp original.txt received.txt`. It prints nothing when the files are identical. Restart the receiver for each new transfer.

## Remember Stop-and-Wait

1. **Sender** reads up to 1,024 bytes, adds a four-byte sequence number starting at `0`, and sends one datagram.
2. **Receiver** writes the next expected chunk and replies with its sequence number as the acknowledgement (ACK). If the same chunk arrives again, the receiver resends its ACK without writing the chunk twice.
3. **Sender** waits up to one second for the ACK. It resends the same chunk if needed, with up to five total attempts. It advances only after the matching ACK arrives.
4. A datagram containing only the sequence number marks the end. The receiver renames the `.part` file to the requested filename before acknowledging the end. It waits briefly so it can resend the final ACK if needed.
