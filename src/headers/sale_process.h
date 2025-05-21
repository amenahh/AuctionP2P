#ifndef SALE_PROCESS_H
#define SALE_PROCESS_H

#include <../structs/sale.h>

int inputUserSale(int res, sale *sales_list, int *cmpt_sale, int *vente, int udp_sock, PeerList *peers, time_t *last_enchere);
int sale_start(int udpsock, PeerList *list, sale *sale_list, int *cmpt_sale, int prixb);
message *encherir(uint32_t info[2], int udp_sock, PeerList *list, sale *sales_list, int cmpt_sale);
void prix_numvente(uint32_t info[2]);
void demarrer_vente(sale *sales_list, int *cmpt_sale, int *vente, int udp_sock, PeerList *peers, time_t *last_enchere, int prix);
void finalisation_enchere(message *msg_copy, sale *sales_list, int udp_sock, int cmpt_sale, int nombre_peer);
int alerte_fin_enchere(message *msg_copy, sale *sales_list, int udp_sock, time_t *last_enchere, int cmpt_sale);

int verifier_enchere(message *msg_copy, sale *sales_list, time_t *last_enchere, uint16_t me_id, int udp_sock, int cmpt_sale, int nombre_peer);
#endif