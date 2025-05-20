#ifndef SALE_PROCESS_H
#define SALE_PROCESS_H

#include <../structs/sale.h>

int inputUser(int stdin_fd, sale **sales_list, int *cmpt_sale, int *vente, int udp_sock, PeerList *peers, time_t *last_enchere);

int sale_start(int udpsock, PeerList *list, sale *vente, int prixb);
message *encherir(uint32_t info[2], int udp_sock, PeerList *list, sale **sales_list);
void prix_numvente(uint32_t info[2]);
void demarrer_vente(sale **sales_list, int *cmpt_sale, int *vente, int udp_sock, PeerList *peers, time_t *last_enchere, int prix);
void terminer_enchere(message *msg_copy, sale **sales_list, int last_bidder, int *vente);
int verifier_enchere(message *msg_copy, sale **sales_list, time_t *last_enchere, uint16_t me_id, int udp_sock, int *last_bidder);
int inputUser(int stdin_fd, sale **sales_list, int *cmpt_sale, int *vente, int udp_sock, PeerList *peers, time_t *last_enchere);
#endif