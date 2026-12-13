# c-tcp-echo-server-client

Minimal TCP and UDP echo servers and clients written in C using POSIX sockets (IPv4).
The sources are heavily commented and meant as a learning reference for socket programming.
The UDP sources explain each step by comparing it with the TCP version.

## Files

- `tcp_echo_server.c`: listens on TCP port 5000 and replies to the client's message
- `tcp_echo_client.c`: connects to the TCP server, sends a message, and prints the reply
- `udp_echo_server.c`: binds UDP port 5001, receives one datagram, and replies to its sender
- `udp_echo_client.c`: sends one datagram to the UDP server and prints the reply

## Build

```sh
gcc -Wall -o tcp_echo_server tcp_echo_server.c
gcc -Wall -o tcp_echo_client tcp_echo_client.c
gcc -Wall -o udp_echo_server udp_echo_server.c
gcc -Wall -o udp_echo_client udp_echo_client.c
```

## Run

Both clients use a hardcoded server address (the `inet_pton` call in each client).
Change it to the server's IP, or to `127.0.0.1` when both run on the same machine.
The UDP client already uses `127.0.0.1`.

Start the server in one terminal and the client in another:

```sh
./tcp_echo_server      # terminal 1
./tcp_echo_client      # terminal 2
```

```sh
./udp_echo_server      # terminal 1
./udp_echo_client      # terminal 2
```

Start the UDP server first. If nothing is bound to the port, the datagram is dropped.
Because the client called `connect()`, the kernel reports the ICMP "port unreachable"
reply to it, and `recvfrom()` fails with `ECONNREFUSED` (errno 111). If the datagram
is lost somewhere on the network instead, no error comes back and the client blocks in `recvfrom()`.

## Call flow

### TCP

![TCP client and server call flow: socket, bind, listen, accept, three-way handshake, send/recv, close](TCP.png)

### UDP

![UDP client and server call flow: socket, bind, sendto/recvfrom datagrams, close, with no handshake](UDP.png)

## Differences between TCP and UDP

### Protocol

| | TCP | UDP |
|---|---|---|
| Connection | Connection-oriented: three-way handshake before data, FIN/ACK exchange on close | Connectionless: no handshake, no teardown |
| Reliability | Lost segments are acknowledged and retransmitted | No acknowledgments or retransmission; datagrams can be lost |
| Ordering | Bytes arrive in the order they were sent | Datagrams can arrive out of order or duplicated |
| Data model | Byte stream: no message boundaries | Datagrams: each send is one message, boundaries are preserved |
| Flow and congestion control | Yes: the sender slows down for the receiver and the network | None: a full receive queue simply drops datagrams |
| Header size | 20 bytes minimum | 8 bytes |
| Typical uses | HTTP, SSH, file transfer, anything that must arrive intact | DNS, VoIP, video streaming, games, where speed matters more than every packet |

### Implementation in this repository

| Step | TCP | UDP |
|---|---|---|
| Socket type | `socket(AF_INET, SOCK_STREAM, 0)` | `socket(AF_INET, SOCK_DGRAM, 0)` |
| Server setup | `bind()` → `listen()` → `accept()` | `bind()` only; no `listen()` or `accept()` |
| Sockets on the server | One listening socket plus one new socket per client from `accept()` | One socket serves every client |
| Learning who the client is | `accept()` returns the client's address | `recvfrom()` returns the sender's address with each datagram |
| Client `connect()` | Required; performs the handshake and fails if no server is listening | Optional; only sets a default destination and filters incoming datagrams, and succeeds even if no server exists |
| Sending | `send()` on the connected socket | `sendto()` with the destination address (the server replies to the address `recvfrom()` gave it); a connected UDP client can use `send()` or `sendto(..., NULL, 0)` |
| Receiving | `recv()` may return part of a message or several messages joined together | `recvfrom()` returns exactly one datagram; bytes beyond the buffer size are discarded |
| `recv()` returns 0 | The peer closed the connection (EOF) | A valid empty datagram; UDP has no way to signal that the peer closed |
| Lost reply | TCP retransmits it | The client blocks in `recvfrom()` forever unless the application adds a timeout and retry |
| `close()` | Sends FIN and the peer is notified | Releases the local socket only; the peer is not notified |
