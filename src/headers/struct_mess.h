#ifndef STRUCT_MESS_H
#define STRUCT_MESS_H

#include "./structs/peerList.h"
#include "./structs/message.h"



/* Fonction de transformation structure -> buffer.*/
int struct2buf(message m, char *buf);
/* Fonction de debuggage, affichage du message à partir de la structure.*/
void print_message(message m);
/* Initialisation de la structure message avec que des 0.*/
void initialize_message(message *m);
/* Fonction de transformation buffer -> structure. */
message buf2struct(char *buffer);
/* Fonction de itution du message de l'étape 1 du processus de consensus. */
message processus_consensus_mess1(uint16_t id, char *mess, char *sig);
/* Fonction de itution du message de l'étape 4 du processus de consensus. */
message processus_consensus_mess4(uint16_t nb, char *mess, char *sig);
/* Fonction de itution du message de l'étape 1 pour rejoindre une enchère. */
message rejoindre_enchere_mess1();
/* Fonction de itution du message de l'étape 3 pour rejoindre une enchère. */
message rejoindre_enchere_mess3(uint16_t id, uint16_t ip[8], uint16_t port);
/* Fonction de itution du message de l'étape 4 pour rejoindre une enchère. */
message rejoindre_enchere_mess4(uint16_t id, uint16_t ip[8], uint16_t port);

message create_peer_info_broadcast(uint16_t id, uint8_t ip[16], uint16_t port, char *public_key);
/************
FCTS A SUPP MAYBE
 */
message rejoindre_enchere_mess3_bis(uint16_t id, struct in6_addr ip, uint16_t port);
message rejoindre_enchere_mess4_bis(uint16_t id, struct in6_addr ip, uint16_t port);
// Message creation functions
message create_join_request();
message create_peer_info_response(uint16_t id,  uint8_t ip[16], uint16_t port);
message create_peer_connection_request(uint16_t id,  uint8_t ip[16], uint16_t port,  char *public_key);
message create_id_confirmation(uint16_t id);
message create_peer_list( PeerList *peers,  uint8_t enchere_ip[16], uint16_t enchere_port);

#endif