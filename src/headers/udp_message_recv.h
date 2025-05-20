#ifndef UDP_MESSAGE_RECV_H
#define UDP_MESSAGE_RECV_H

#include "../headers/peers.h"



// Déclare la fonction pour qu'elle soit utilisable ailleurs
message *handle_udp_message(int udp_sock, PeerList *peers, sale** sales_list, int* cmpt_sale);

#endif