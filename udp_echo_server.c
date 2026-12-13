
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
  int server_fd;
  struct sockaddr_in my_addr = {0};
  struct sockaddr_in peer_addr = {0};
  char buffer[1024] = {0};

  // Unlike our TCP server, which uses SOCK_STREAM,
  // here we create a UDP socket using SOCK_DGRAM.
  //
  // This socket will be used directly for receiving
  // and sending datagrams.
  //
  // There is no distinction between a listening socket
  // and an accepted connection socket in UDP.
  //
  // A single unconnected UDP socket can communicate
  // with multiple remote endpoints without creating
  // a separate socket descriptor for each client.

  if ((server_fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    printf("[SERVER] socket failed. errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  my_addr.sin_family = AF_INET;
  my_addr.sin_addr.s_addr = INADDR_ANY;
  my_addr.sin_port = htons(PORT);

  // Unlike TCP, a UDP server does not need to call
  // listen() after successfully binding its socket.
  //
  // Once bind() succeeds, the OS networking stack can
  // receive and queue UDP datagrams addressed to the
  // configured local endpoint.
  //
  // Incoming datagrams can be queued even before our
  // application calls recvfrom(), provided that there
  // is sufficient space in the socket's receive buffer.
  //
  // There is no pending connection queue or backlog
  // as there is with a TCP listening socket.
  //
  // Instead, the socket has a receive queue containing
  // incoming datagrams waiting to be processed.
  //
  // If the receive queue becomes full, additional
  // incoming datagrams may be dropped.
  //
  // Unlike TCP, UDP does not provide transport-layer
  // flow control to notify the sender that the receiver
  // cannot process incoming data fast enough.

  if (bind(server_fd, (struct sockaddr *)&my_addr, sizeof(my_addr)) != 0) {
    printf("[SERVER] bind failed. errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  // In our TCP implementation, after bind(), we called:
  //
  //     listen(server_fd, backlog);
  //     client_fd = accept(server_fd, ...);
  //
  // These operations are not supported by UDP because
  // there are no incoming connections to establish
  // or accept.
  //
  // TCP requires independent connection state for each
  // connected client, which is exposed to the application
  // through separate connected socket descriptors.
  //
  // UDP does not maintain such per-client transport
  // connection state.
  //
  // Therefore, we continue using our original server_fd
  // directly for receiving and sending datagrams.
  //
  // Unlike the client in our UDP implementation, this
  // server does not call connect().
  //
  // This allows the server socket to receive datagrams
  // from different remote IP addresses and ports.

  socklen_t addr_len = sizeof(peer_addr);
  ssize_t received_bytes = 0;

  // In TCP, accept() provides the remote client's
  // address information when retrieving an incoming
  // connection.
  //
  // The resulting connected socket is associated with
  // that specific remote endpoint.
  //
  // In UDP, there is no accept() call and our server_fd
  // is not associated with a specific remote endpoint.
  //
  // Therefore, when receiving a datagram, we may need
  // to determine which remote endpoint sent it.
  //
  // recvfrom() allows us to retrieve both the datagram
  // payload and its source address information.
  //
  // Fifth argument:
  //     Unlike our connected UDP client, here we provide
  //     the address of peer_addr instead of NULL.
  //
  //     The kernel fills this structure with the source
  //     IP address and source port of the received
  //     datagram.
  //
  // Sixth argument:
  //     We provide the address of addr_len so the kernel
  //     knows the available address buffer size.
  //
  //     After recvfrom() returns successfully, addr_len
  //     contains the actual length of the returned
  //     sender address.
  //
  // This is similar to the address output parameters
  // of accept() in our TCP server.
  //
  // However, recvfrom() does not create or return a
  // new socket descriptor.
  //
  // It only returns the number of received bytes and
  // optionally provides information about the sender.
  //
  // If we call recvfrom() repeatedly, each datagram
  // may originate from a different remote endpoint.
  //
  // Therefore, peer_addr may contain different source
  // addresses and ports after each successful call.
  //
  // When using recvfrom() inside a loop, addr_len
  // should be initialized to sizeof(peer_addr) before
  // each call because it is an input/output parameter.
  //
  // We could also use recv() on this unconnected UDP
  // server socket if we only needed the datagram payload.
  //
  // However, recv() would not provide the sender's
  // address, which we need in order to send a response.

  if ((received_bytes = recvfrom(server_fd, buffer, sizeof(buffer) - 1, 0,
                                 (struct sockaddr *)&peer_addr, &addr_len)) <
      0) {
    printf("[SERVER] recvfrom failed. errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  buffer[received_bytes] = '\0';

  printf("[SERVER] received request is: %s", buffer);

  ssize_t response_bytes = 0;
  char *response = "[SERVER] Hello from server!";

  // In our TCP server, we used send() with the connected
  // socket descriptor returned by accept().
  //
  // The OS already knew the destination endpoint because
  // that socket represented a specific TCP connection.
  //
  // In this UDP server, server_fd is not connected to
  // any specific remote endpoint.
  //
  // Therefore, the OS does not have a default destination
  // address for outgoing datagrams on this socket.
  //
  // Calling send() without configuring a remote endpoint
  // would fail, typically with EDESTADDRREQ on Linux.
  //
  // Instead, we use sendto() and explicitly provide
  // the destination endpoint for our response.
  //
  // Fifth argument:
  //     We pass peer_addr, which was previously filled
  //     by recvfrom() with the source IP address and
  //     source port of the client's request.
  //
  //     This source endpoint now becomes the destination
  //     endpoint of our response.
  //
  // Sixth argument:
  //     Unlike recvfrom(), which expects a pointer to
  //     the address length, sendto() expects the address
  //     length directly as a value.
  //
  //     Therefore, we pass addr_len instead of &addr_len.
  //
  // Notice that we use the same server_fd for both
  // receiving the request and sending the response.
  //
  // No additional socket descriptor was created for
  // communicating with this client.
  //
  // Since server_fd is bound to PORT 5001, the response
  // also uses 5001 as its UDP source port.
  //
  // The destination port is the client's source port
  // obtained through recvfrom().
  //
  // This allows the response to reach the appropriate
  // client socket.
  //
  // UDP itself does not associate this outgoing datagram
  // with the previously received request.
  //
  // The relationship between the request and response
  // exists only because of the application logic we
  // implemented here.
  //
  // If the response is lost, UDP does not automatically
  // retransmit it or notify our application of the loss.

  if ((response_bytes = sendto(server_fd, response, strlen(response), 0,
                               (struct sockaddr *)&peer_addr, addr_len)) < 0) {
    printf("[SERVER] sendto failed. errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  // Unlike our TCP server, we only have one socket
  // descriptor to close.
  //
  // There is no separate client_fd because no individual
  // transport-layer connection was established.
  //
  // Our current implementation processes only one
  // request and then terminates.
  //
  // To create a persistent UDP server capable of
  // processing multiple requests, we could place
  // recvfrom(), request processing and sendto() inside
  // a loop while keeping server_fd open.
  //
  // The same socket descriptor could then be used
  // for communicating with different clients without
  // calling accept() or creating additional sockets.

  close(server_fd);
}
