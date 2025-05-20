// network.h
#ifndef NETWORK_H
#define NETWORK_H
#include "./structs/message.h"
#include <stdint.h>
#include <netinet/in.h>

int create_udp_socket(char *mcast_addr, uint16_t port, char *iface);
int create_tcp_listener(uint16_t port);
int accept_tcp_connection(int listen_sock);
int connect_to_peer(uint8_t ip[16], uint16_t port);
ssize_t send_message(int sock, message *msg);
<<<<<<< HEAD
int receive_message_tcp(int sock, message *msg, int timeout_sec);
// ssize_t send_message_to_liaison_addr(int udp_sock, message *msg);
ssize_t send_message_to_liaison_addr(int udp,char *message,int len);
=======
int receive_message_tcp(int sock, message **msg, int timeout_sec);
ssize_t send_message_to_liaison_addr(int udp_sock, message *msg);
>>>>>>> deroulement-vente
int send_message_udp_unicast(int udp_sock, message *msg, struct sockaddr_in6 *dest_addr);
void print_ipv6_address(uint8_t ip[16]);
// int receive_message(int sock, message *msg, int timeout_sec);
void close_socket(int sock);
void convert_ip(uint16_t ip16[8], uint8_t ip8[16]);
int receive_message_udp_and_extract_adr(int sock, message **msg, struct sockaddr_in6 *src_addr, socklen_t *addrlen, int timeout_sec);
#endif