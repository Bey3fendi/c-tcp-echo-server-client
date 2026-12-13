
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define PORT 5001

int main(int argc, char *argv[]) {
  int sock_fd = 0;
  char buffer[1024] = {0};
  struct sockaddr_in my_addr = {0};

  // Unlike our TCP implementation, where we used SOCK_STREAM,
  // here we use SOCK_DGRAM to create a datagram socket.
  //
  // SOCK_STREAM provides a connection-oriented byte stream,
  // whereas SOCK_DGRAM provides connectionless communication
  // with preserved datagram boundaries.
  //
  // With AF_INET and SOCK_DGRAM, passing 0 as the protocol
  // argument selects UDP as the default transport protocol.
  //
  // The OS networking stack does not maintain TCP-like
  // connection state, sequence numbers, acknowledgments,
  // retransmission timers or flow control for UDP.

  if ((sock_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket failed");
    exit(EXIT_FAILURE);
  }

  my_addr.sin_family = AF_INET;
  my_addr.sin_port = htons(PORT);
  inet_pton(AF_INET, "127.0.0.1", &my_addr.sin_addr);

  // Unlike TCP, calling connect() is optional for UDP.
  //
  // In TCP, connect() initiates a three-way handshake to
  // establish a connection with the remote endpoint.
  //
  // In UDP, connect() does not perform any handshake
  // or establish a transport-layer connection.
  //
  // Instead, it associates our local socket with a default
  // remote endpoint consisting of an IP address and port.
  //
  // This association is maintained locally by the OS
  // networking stack.
  //
  // After connect() succeeds:
  //
  //     - The socket has a default destination for sending.
  //
  //     - send() can be used instead of sendto().
  //
  //     - Incoming datagrams are filtered according to
  //       the configured remote IP address and port.
  //
  //     - recv() can be used without needing to identify
  //       the sender of each datagram.
  //
  // If the socket has not been explicitly bound, the kernel
  // normally assigns an appropriate local address and
  // an ephemeral source port.
  //
  // A successful UDP connect() does not indicate that:
  //
  //     - The remote server is running.
  //     - The remote port is open.
  //     - The remote endpoint is reachable end-to-end.
  //
  // The remote server does not need to perform any operation
  // corresponding to our UDP connect() call.
  //
  // UDP remains connectionless at the protocol level even
  // though our socket is now considered a connected socket
  // at the socket API level.

  if (connect(sock_fd, (struct sockaddr *)&my_addr, sizeof(my_addr)) != 0) {
    printf("[CLIENT] connect failed with errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  char *response = "[CLIENT] hello from client!";
  ssize_t request_bytes = 0;

  // sendto() is commonly used with UDP because it allows
  // the destination endpoint to be specified for each
  // individual datagram.
  //
  // Unlike send(), sendto() has two additional arguments.
  //
  // Fifth argument:
  //     A pointer to the address structure containing
  //     the destination IP address and port.
  //
  // Sixth argument:
  //     The size of the destination address structure.
  //
  // Since we previously called connect(), the OS already
  // knows our default destination endpoint.
  //
  // Therefore, we can pass NULL as the destination address
  // and 0 as the destination address length.
  //
  // In this particular case, the following calls are
  // equivalent for our connected UDP socket:
  //
  //     sendto(sock_fd, response, strlen(response),
  //            0, NULL, 0);
  //
  //     send(sock_fd, response, strlen(response), 0);
  //
  // If we had not called connect(), we would need to
  // explicitly specify the destination endpoint:
  //
  //     sendto(sock_fd, response, strlen(response), 0,
  //            (struct sockaddr *)&my_addr,
  //            sizeof(my_addr));
  //
  // Unlike TCP, UDP preserves message boundaries.
  //
  // Each successful sendto() call normally submits one
  // complete UDP datagram for transmission.
  //
  // TCP may accept only part of the requested byte stream,
  // requiring the application to send the remaining bytes
  // through additional send() calls.
  //
  // UDP does not normally perform such partial writes.
  // The entire datagram is accepted or the operation fails.
  //
  // If the datagram cannot be transmitted atomically due
  // to message size restrictions, sendto() may fail with
  // EMSGSIZE.
  //
  // A successful sendto() does not guarantee that the
  // datagram reaches the remote endpoint.
  //
  // Unlike TCP, UDP does not automatically acknowledge
  // or retransmit lost datagrams.

  if ((request_bytes = sendto(sock_fd, response, strlen(response), 0,
                              (struct sockaddr *)NULL, 0)) < 0) {
    printf("[CLIENT] sendto failed. errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  ssize_t response_bytes = 0;

  // recvfrom() is commonly used with UDP because an
  // unconnected UDP socket can receive datagrams from
  // multiple remote endpoints.
  //
  // Unlike recv(), recvfrom() has two additional arguments.
  //
  // Fifth argument:
  //     A pointer to an output address structure where
  //     the kernel stores the sender's IP address and port.
  //
  // Sixth argument:
  //     A pointer to a socklen_t variable containing the
  //     available address structure size before the call.
  //
  //     After the call, it contains the actual length
  //     of the returned sender address.
  //
  // Since our UDP socket is connected to a specific remote
  // endpoint, we do not need to retrieve the sender's
  // address for every received datagram.
  //
  // Therefore, we pass NULL for both additional arguments.
  //
  // In this particular case, the following calls are
  // equivalent:
  //
  //     recvfrom(sock_fd, buffer, sizeof(buffer) - 1,
  //              0, NULL, NULL);
  //
  //     recv(sock_fd, buffer, sizeof(buffer) - 1, 0);
  //
  // Neither recv() nor recvfrom() requires a connected
  // socket when used with UDP.
  //
  // Unlike TCP, a single recvfrom() call retrieves at
  // most one UDP datagram.
  //
  // If multiple datagrams are waiting in the socket's
  // receive queue, additional recvfrom() calls are needed
  // to retrieve them individually.
  //
  // If the receive buffer is smaller than the incoming
  // datagram, the datagram is truncated and the remaining
  // bytes are discarded.
  //
  // Unlike TCP, the remaining bytes cannot be retrieved
  // through a subsequent recvfrom() call.
  //
  // Return values:
  //
  //     > 0 : Number of bytes received.
  //     = 0 : A valid zero-length UDP datagram.
  //     < 0 : An error occurred.
  //
  // In TCP, a return value of 0 indicates EOF because
  // the peer has closed its sending side.
  //
  // UDP has no equivalent connection termination mechanism.
  // Therefore, receiving 0 bytes does not indicate that
  // the remote endpoint has closed its socket.
  //
  // If the server never sends a response, recvfrom() may
  // block indefinitely unless a timeout, non-blocking mode
  // or another error-handling mechanism is configured.
  //
  // UDP itself does not implement request-response timeouts
  // or retransmission of our original request.

  if ((response_bytes = recvfrom(sock_fd, buffer, sizeof(buffer) - 1, 0,
                                 (struct sockaddr *)NULL, NULL)) < 0) {
    printf("[CLIENT] recvfrom failed. errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  buffer[response_bytes] = '\0';

  printf("[CLIENT] server response is: %s", buffer);

  // Unlike TCP, closing a UDP socket does not initiate
  // a connection termination handshake.
  //
  // There are no TCP-like FIN or ACK messages exchanged
  // with the remote endpoint as part of close().
  //
  // The remote server is not automatically notified
  // that our local UDP socket has been closed.
  //
  // close() releases our local socket descriptor and
  // its associated resources when no references remain.

  close(sock_fd);
}
