// network.c

#include "../headers/network.h"
#include "../headers/peer.h"
#include "../headers/struct_mess.h"
#include <sys/select.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <errno.h>

int create_udp_socket( char *mcast_addr, uint16_t port,  char *iface) {
    int sock = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket creation failed");
        return -1;
    }

    // Set socket options
    int reuse = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("setsockopt SO_REUSEADDR failed");
        close(sock);
        return -1;
    }

    // Bind to any address
    struct sockaddr_in6 addr = {0};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(port);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind failed");
        close(sock);
        return -1;
    }

    // Join multicast group
    struct ipv6_mreq mreq;
    inet_pton(AF_INET6, mcast_addr, &mreq.ipv6mr_multiaddr);
    mreq.ipv6mr_interface = if_nametoindex(iface);
    
    if (setsockopt(sock, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
        perror("setsockopt IPV6_ADD_MEMBERSHIP failed");
        close(sock);
        return -1;
    }

    return sock;
}

int create_tcp_listener(uint16_t port) {
    int sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("TCP socket creation failed");
        return -1;
    }

    int reuse = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("setsockopt SO_REUSEADDR failed");
        close(sock);
        return -1;
    }

    struct sockaddr_in6 addr = {0};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(port);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("TCP bind failed");
        close(sock);
        return -1;
    }

    if (listen(sock, 10) < 0) {
        perror("TCP listen failed");
        close(sock);
        return -1;
    }

    return sock;
}

int connect_to_peer( uint8_t ip[16], uint16_t port) {
    int sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (sock < 0) {
        perror("TCP socket creation failed");
        return -1;
    }

    struct sockaddr_in6 peer_addr = {0};
    peer_addr.sin6_family = AF_INET6;
    memcpy(&peer_addr.sin6_addr.s6_addr, ip, 16);
    peer_addr.sin6_port = htons(port);

    if (connect(sock, (struct sockaddr *)&peer_addr, sizeof(peer_addr)) < 0) {
        perror("TCP connect failed");
        close(sock);
        return -1;
    }

    return sock;
}

ssize_t send_message(int sock,  message *msg) {
    char buffer[1024]; // Taille suffisante pour contenir le plus grand message
    int len = struct_to_buffer(msg, buffer);
    if (len < 0) {
        return -1;
    }
    return send(sock, buffer, len, 0);
}

int receive_message(int sock, message *msg, int timeout_sec) {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(sock, &fds);

    struct timeval tv = {timeout_sec, 0};
    
    int ready = select(sock + 1, &fds, NULL, NULL, timeout_sec >= 0 ? &tv : NULL);
    if (ready <= 0) {
        return ready; // Timeout or error
    }

    char buffer[1024];
    ssize_t len = recv(sock, buffer, sizeof(buffer), 0);
    if (len <= 0) {
        return -1; // Error or connection closed
    }

    *msg = buffer_to_struct(buffer);
    return 1;
}

void close_socket(int sock) {
    if (sock >= 0) {
        close(sock);
    }
}