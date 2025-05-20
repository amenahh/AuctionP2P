#ifndef JOIN_ENCHERE_H
#define JOIN_ENCHERE_H

#include "peers.h"
#include "message.h"


// Envoie une requête de join (CODE 3)
int send_join_request(int udp_sock, message *join_msg);

// Ajoute un pair ayant répondu à la liste
int add_responding_peer(PeerList *peers, message *response);

// Connexion TCP + handshake (CODE 5, 50, 51)
int connect_and_handshake(PeerList *peers, message *response);

// Gère la réception du CODE 7 (liste des pairs)
void handle_peer_list_sync(int tcp_sock, PeerList *peers);

// Tente de rejoindre un réseau existant, retourne 0 si succès, -1 sinon
int join_existing_network(PeerList *peers, int udp_sock);

// Crée un message contenant la liste des pairs
message create_peer_list(PeerList *peers, uint8_t enchere_ip[16], uint16_t enchere_port);

// Gère un message CODE 6 (nouveau pair)
void handle_code6_message(message *msg, PeerList *peers);

// Gère une connexion TCP entrante
void handle_incoming_tcp(int tcp_sock, PeerList *peers);

// Initialise les infos du premier pair
void initialize_1st_peer_info(PeerList *peers);

// Récupère l'adresse IPv6 de l'interface eth0
int set_own_ipv6_address(PeerList *peers);

// Initialise les sockets UDP et TCP
int initialize_sockets(int *udp_sock, int *tcp_sock);

// Initialise les infos multicast pour la vente
void initialize_multicast_info(PeerList *peers);

#endif // JOIN_ENCHERE_H