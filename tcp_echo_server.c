#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define PORT 5000
#define MAX_NUMBER_OF_CONNECTIONS 3
int main(int argc, char *argv[]) {
  int server_fd = 0;
  int client_fd = 1;
  struct sockaddr_in my_addr;
  struct sockaddr_in peer_addr = {0};
  char buffer[1024] = {0};
  // Create an IPv4 TCP socket that will become a listening socket
  if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("[SERVER] socket failed");
    exit(EXIT_FAILURE);
  }

  // lets assign a address to this socket for using it via bind function
  /*
  * In C network programming, sockaddr, sockaddr_in, sockaddr_in6, and
  sockaddr_un are structures that describe where a socket should communicate.
  * The main difference between them is the type of address they represent.
  * sockaddr: generic interface, Address Family: Family-Dependent
  * sockaddr_in: IPv4 address + Port, Address Family: AF_INET
  * sockaddr_in6: IPv6 address + Port, Address Family: AF_INET6
  * sockaddr_un: Local Unix socket address, Adress Family: AF_UNIX
  * Think them as different address formats. and socket API support all of these
  formats without seperate connect or bind function for each individual one.
  *
  */

  // Configure the local endpoint of the server socket.
  // AF_INET specifies the IPv4 address family.
  // INADDR_ANY allows binding to all local IPv4 addresses.
  // htons() converts the port from host byte order
  // to network byte order.
  my_addr.sin_family = AF_INET;
  my_addr.sin_addr.s_addr = INADDR_ANY;
  my_addr.sin_port = htons(PORT);

  // bind() assigns a local address and port to the socket.
  //
  // bind() is a generic socket API function that expects
  // a pointer to struct sockaddr, while my_addr is an
  // IPv4-specific struct sockaddr_in.
  //
  // The cast changes the pointer type, not the underlying data.
  //
  // The kernel interprets and validates the address structure
  // according to the socket's address family, the supplied
  // address family, and the address structure length.
  if (bind(server_fd, (struct sockaddr *)&my_addr, sizeof(my_addr)) != 0) {
    printf("[SERVER] bind failed with errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  // listen() marks the socket as a passive listening socket,
  // allowing the kernel to handle incoming TCP connections.
  //
  // The second argument is the backlog, which specifies
  // the requested limit for the pending connection queue.
  //
  // It does not specify the maximum number of simultaneously
  // connected clients.
  //
  // The listening socket is used for connection management,
  // not for exchanging application data with clients.
  if (listen(server_fd, MAX_NUMBER_OF_CONNECTIONS) != 0) {
    printf("[SERVER] listen failed with errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  // accept() retrieves an incoming connection from the pending
  // connection queue of the listening socket.
  //
  // By default, accept() blocks the calling thread until
  // a connection becomes available or an error occurs.
  //
  // First argument:
  //     The listening socket descriptor.
  //
  // Second argument:
  //     An output buffer where the kernel writes the remote
  //     client's address and port.
  //
  // Third argument:
  //     An input/output parameter containing the available
  //     address buffer size before the call and the actual
  //     address length after the call.
  //
  // On success, accept() returns a new connected socket
  // descriptor representing the server-side endpoint
  // of the TCP connection.
  //
  // The original listening socket remains unchanged.
  //
  // To handle multiple clients sequentially, accept() can
  // be called repeatedly inside a loop.
  //
  // To handle multiple clients concurrently, additional
  // mechanisms such as threads, processes or I/O
  // multiplexing are required.
  socklen_t peer_addr_len = sizeof(peer_addr);
  if ((client_fd = accept(server_fd, (struct sockaddr *)&peer_addr,
                          &peer_addr_len)) == -1) {
    printf("[SERVER] accept failed with errno: %d", errno);
    exit(EXIT_FAILURE);
  }

  // After accept() returns successfully, the server has
  // a connected socket for communicating with the client.
  //
  // recv() receives available bytes from the connected socket.
  //
  // First argument:
  //     The server-side connected socket descriptor,
  //     returned by accept(), not the listening socket.
  //
  // Second argument:
  //     The destination buffer where received data is stored.
  //
  // Third argument:
  //     The maximum number of bytes to receive.
  //
  // Fourth argument:
  //     Flags controlling the receive operation.
  //     Zero means default behavior.
  //
  // By default, recv() blocks until data becomes available,
  // the peer closes its sending side, or an error occurs.
  //
  // Return values:
  //     > 0 : Number of bytes received.
  //     = 0 : Peer has closed its sending side (EOF).
  //     < 0 : An error occurred.
  //
  // TCP is a byte-stream protocol and does not preserve
  // application-level message boundaries. A single recv()
  // call may receive part of a message, a complete message,
  // or data belonging to multiple messages.
  ssize_t byte_received = recv(client_fd, &buffer, sizeof(buffer) - 1, 0);

  if (byte_received > 0) {

    // recv() does not automatically null-terminate received data.
    //
    // Since we expect text data, we reserve one byte in the
    // buffer for the null terminator.
    //
    // Append '\0' after the last received byte so that the
    // buffer can safely be treated as a C string.
    buffer[byte_received] = '\0';

    printf("[SERVER] client said: %s\n", buffer);

    // create what server side will send to the client side
    char *response = "[SERVER] Hello from server mate!!";
    ssize_t bytes_send;

    // send() submits bytes to the local connected socket
    // for transmission to its associated remote endpoint.
    //
    // In this case, client_fd is the server-side connected
    // socket descriptor returned by accept().
    //
    // TCP is full-duplex, meaning the same connected socket
    // can be used for both sending and receiving data.
    //
    // First argument:
    //     The local connected socket descriptor.
    //
    // Second argument:
    //     The source buffer containing the data to transmit.
    //
    // Third argument:
    //     The number of bytes requested to be sent.
    //
    // Fourth argument:
    //     Flags controlling the send operation.
    //     Zero means default behavior.
    //
    // By default, send() may block if sufficient space is
    // not available in the socket's send buffer.
    //
    // On success, send() returns the number of bytes accepted
    // by the kernel for transmission. This number may be
    // smaller than the requested length.
    //
    // A successful send() does not guarantee that the remote
    // application has received or processed the data.
    //
    // A negative return value indicates an error.
    if ((bytes_send = send(client_fd, response, strlen(response), 0)) < 0) {
      printf("[SERVER] response send error!:");
      exit(EXIT_FAILURE);
    }
  }

  // lastly close the sockets for not
  // blocked other cases or processes
  // which can be use those addresses or
  // ports.
  close(client_fd);
  close(server_fd);
}