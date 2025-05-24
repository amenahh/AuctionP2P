#ifndef UDP_MESSAGE_RECV_H
#define UDP_MESSAGE_RECV_H

#include "../headers/peers.h"
#include "structs/sale.h"

message *handle_udp_message(int udp_sock, PeerList *peers, sale *sales_list, int *cmpt_sale, int *vente, time_t *last_enchere);

void handle_join_request(int udp_sock, PeerList *peers, struct sockaddr_in6 *sender_addr);
void handle_sale_init(sale *sales_list, int *cmpt_sale, message *msg);
int handle_bid(PeerList *peers, sale *sales_list, int *vente, time_t *last_enchere, int *cmpt_sale, message *msg);
void handle_new_bid(PeerList *peers, sale *sales_list, int *cmpt_sale, message *msg, int udp_sock, char *buffer, struct sockaddr_in6 sender_addr);
void handle_closure_announce(message *msg);
void handle_closure(PeerList *peers, message *msg, char *buffer, struct sockaddr_in6 sender_addr, int udp_sock, sale *sales_list, int cmpt);
int handle_udp_liaison(int udp_sock, PeerList *peers);
// void handle_peer_departure(PeerList *peers, message *msg);
void handle_peer_departure(PeerList *peers, message *msg, char *buffer, struct sockaddr_in6 sender_addr, int udp_sock, sale *sales_list, int cmpt);
void handle_disparition(PeerList *peers, message **msg, char *buffer, struct sockaddr_in6 sender_addr, int udp_sock, size_t count);
void handle_mauvaise_enchere(message *msg);
#endif