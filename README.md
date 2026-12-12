# c-tcp-echo-server-client

A minimal TCP echo server and client written in C using POSIX sockets (IPv4).
The sources are heavily commented and meant as a learning reference for socket programming.

## Files

- `tcp_echo_server.c`: listens on port 5000 and echoes back what the client sends
- `tcp_echo_client.c`: connects to the server, sends a message, and prints the reply

## Build

```sh
gcc -Wall -o tcp_echo_server tcp_echo_server.c
gcc -Wall -o tcp_echo_client tcp_echo_client.c
```

## Run

The client connects to a hardcoded server address (`inet_pton` call in `tcp_echo_client.c`). Change it to the server's IP, or to `127.0.0.1` when both run on the same machine.


In one terminal:

```sh
./tcp_echo_server
```

In another:

```sh
./tcp_echo_client
```
