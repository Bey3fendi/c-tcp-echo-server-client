#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define PORT 5000

int main(int argc, char *argv[]) {
  int sock_fd = 0;
  struct sockaddr_in my_addr;
  char buffer[1024] = {0};

  // Create an IPv4 TCP socket that will be used to establish
  // a connection with the server
  if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket failed");
    exit(EXIT_FAILURE);
  }

  // Unlike the server side, where we fill sockaddr_in with
  // our local address for bind(), here we fill it with
  // the remote server's address for connect().
  //
  // AF_INET specifies that the destination address is IPv4.
  //
  // htons() converts the port number from host byte order
  // to network byte order (big-endian).
  //
  // The destination port must match the port on which
  // the server is listening.
  my_addr.sin_family = AF_INET;
  my_addr.sin_port = htons(PORT);

  // inet_pton() stands for Internet Presentation to Network.
  //
  // It converts an IP address from its human-readable string
  // representation into its binary network representation.
  //
  // First argument:
  //     The address family of the IP address.
  //
  // Second argument:
  //     The human-readable IP address of the remote server.
  //
  // Third argument:
  //     The destination where the converted binary IP
  //     address will be stored.
  //
  // Return values:
  //      1 : Successful conversion.
  //      0 : Invalid IP address string.
  //     -1 : Unsupported address family.
  //
  // In our case, 172.31.199.216 is the IP address assigned
  // to our WSL environment.
  //
  // Since both the client and server run inside the same
  // WSL environment, we could also use 127.0.0.1.
  //
  // Although 172.31.199.216 is assigned to eth0, the kernel
  // recognizes it as a local destination and delivers the
  // traffic internally through the loopback device.
  //
  // Unlike bind(), connect() requires a meaningful remote
  // destination address which server side listen. 
  // INADDR_ANY (0.0.0.0) should not be used as a 
  // remote destination address.
  inet_pton(AF_INET, "172.31.199.216", &my_addr.sin_addr);

  // connect() is used to establish a connection between
  // our local socket and the specified remote endpoint.
  //
  // Unlike the server side, the client does not normally
  // need to explicitly call bind(), listen() or accept().
  // Because these steps needed for listening socket
  //
  // First argument:
  //     Our existing local socket descriptor, created
  //     previously by socket().
  //
  // Second argument:
  //     The address structure containing the one of the 
  //     remote server's IP address and listening port.
  //
  //     connect() is a generic socket API function that
  //     expects a pointer to struct sockaddr, while my_addr
  //     is an IPv4-specific struct sockaddr_in.
  //
  // By default, connect() is a blocking operation.
  // It blocks the calling thread until the connection
  // is established or an error occurs.
  //
  // For TCP, establishing a connection involves the
  // three-way handshake:
  //
  //     Client  ---- SYN ----> Server
  //     Client  <-- SYN-ACK -- Server
  //     Client  ---- ACK ----> Server
  //
  // This handshake is handled by the OS networking stack,
  // not manually by the client or server application.
  //
  // Return values:
  //      0 : Connection successfully established.
  //     -1 : An error occurred.
  //
  // Unlike accept(), connect() does not return a new
  // connected socket descriptor.
  //
  // Instead, our existing sock_fd becomes a connected
  // socket after connect() succeeds.
  //
  // On the server side, accept() returns a separate socket
  // descriptor representing the server-side endpoint of
  // the same TCP connection which peer with the sock_fd
  // in this example
  //
  // One TCP connection has two independent endpoints.
  // Each process uses its own local socket descriptor.

  if (connect(sock_fd, (struct sockaddr *)&my_addr, sizeof(my_addr)) != 0) {
    printf("[CLIENT] connect failed with errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  // After connect() succeeds, sock_fd is a connected socket
  // which we can use for communication with the server.
  //
  // TCP is full-duplex, meaning both endpoints can send
  // and receive data independently and simultaneously.
  //
  // In our application-level communication flow, the client
  // sends a request first and then waits for a response.
  //
  // This request-response order is defined by our application,
  // not enforced by TCP itself.

  char *request = "[CLIENT] Hello from client mate!!";
  ssize_t bytes_send;

  // send() submits bytes through our local connected socket
  // for transmission to its associated remote endpoint.
  //
  // First argument:
  //     Our local connected socket descriptor.
  //
  //     The descriptor identifies the local sending socket,
  //     not the remote server's socket descriptor.
  //     The OS already knows the associated remote endpoint
  //     because we previously called connect().
  //
  // Second argument:
  //     The source buffer containing the data to transmit.
  //
  // Third argument:
  //     The number of bytes requested to be sent.
  //
  //     strlen() returns the length of the string without
  //     including the terminating null character ('\0').
  //
  // Fourth argument:
  //     Flags controlling the send operation.
  //     Zero means default behavior.
  //
  // By default, send() may block if there is insufficient
  // space in the socket's send buffer.
  //
  // Return values:
  //     >= 0 : Number of bytes accepted for transmission.
  //       -1 : An error occurred.
  //
  // A successful send() does not necessarily mean that
  // all requested bytes were accepted for transmission.
  // Partial writes are possible.
  //
  // It also does not guarantee that the remote application
  // has received or processed the data.
  //
  // TCP is a byte-stream protocol. It does not preserve
  // application-level message boundaries.

  if ((bytes_send = send(sock_fd, request, strlen(request), 0)) < 0) {
    printf("[CLIENT] response send error!:");
    exit(EXIT_FAILURE);
  }

  // After sending our request, we wait for the server's response.
  //
  // recv() receives available bytes through our local
  // connected socket.
  //
  // We use the same sock_fd for both send() and recv()
  // because TCP communication is bidirectional.
  //
  // The socket descriptor identifies the connection,
  // while send() and recv() determine the direction
  // of the data transfer.
  //
  // First argument:
  //     Our local connected socket descriptor.
  //
  // Second argument:
  //     The destination buffer where the received bytes
  //     will be stored.
  //
  // Third argument:
  //     The maximum number of bytes to receive.
  //
  //     We subtract one from the buffer size to reserve
  //     space for the terminating null character ('\0').
  //
  // Fourth argument:
  //     Flags controlling the receive operation.
  //     Zero means default behavior.
  //
  // By default, recv() blocks the calling thread until
  // data becomes available, the peer closes its sending
  // side, or an error occurs.
  //
  // Return values:
  //     > 0 : Number of bytes received.
  //     = 0 : The peer has closed its sending side (EOF).
  //     < 0 : An error occurred.
  //
  // TCP does not preserve application-level message boundaries.
  // A single recv() call may receive:
  //
  //     - Part of a message.
  //     - A complete message.
  //     - Data belonging to multiple messages.
  //
  // Therefore, a single recv() call does not guarantee
  // that the entire server response has been received.

  ssize_t byte_received = recv(sock_fd, &buffer, sizeof(buffer) - 1, 0);

  if (byte_received > 0) {

    // recv() does not automatically null-terminate
    // the received data.
    //
    // Since we expect text data, we append '\0' immediately
    // after the last received byte so that the buffer can
    // be safely treated as a C string.
    //
    // This is necessary for functions such as printf()
    // with the %s format specifier.
    //
    // Binary network data does not generally require
    // null termination.

    buffer[byte_received] = '\0';

    // Process the received data.
    // In our case, we simply print the server's response.

    printf("[CLIENT] server said: %s\n", buffer);
  }

  // lastly close the sockets for not
  // blocked other cases or processes
  // which can be use those addresses or
  // ports.
  close(sock_fd);
}