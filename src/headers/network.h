// network.h
#ifndef NETWORK_H
#define NETWORK_H

#include "struct_mess.h"
#include <stdint.h>
#include <netinet/in.h>

int create_udp_socket( char *mcast_addr, uint16_t port,  char *iface);
int create_tcp_listener(uint16_t port);
int accept_tcp_connection(int listen_sock);
int connect_to_peer( uint8_t ip[16], uint16_t port);
ssize_t send_message(int sock, message *msg);
int receive_message(int sock, message *msg, int timeout_sec);
void close_socket(int sock);

#endif