#include "headers/network.h"
#include "headers/peers.h"
#include "headers/udp_message_recv.h"
#include "headers/struct_mess.h"
#include "headers/structs/sale.h"
#include "headers/sales.h"
#include "headers/structs/config.h"
#include "headers/messages.h"
#include "headers/structs/message.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <sys/select.h>
#include "headers/sales.h"
#include "headers/structs/sale.h"
#include "headers/utils.h"

message *handle_udp_message(int udp_sock, PeerList *peers, sale *sales_list, int *cmpt_sale, int *vente, time_t *last_enchere)
{
    message *msg = malloc(sizeof(message));
    initialize_message(msg);
    struct sockaddr_in6 sender_addr;
    socklen_t addr_len = sizeof(sender_addr);

    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(udp_sock, &fds);

    struct timeval tv = {5, 0};

    int ready = select(udp_sock + 1, &fds, NULL, NULL, &tv);
    if (ready <= 0)
    {
        return NULL;
    }

    char buffer[MTU];
    int n = recvfrom(udp_sock, buffer, MTU, 0, (struct sockaddr *)&sender_addr, &addr_len);
    if (n < 0)
    {
        perror("recvfrom failed");
        return NULL;
    }

    int r = 0;
    msg = buf2struct(buffer, &r);

    switch (msg->code)
    {
    case 2:
        printf("%s[INFO]%s Message de consensus de code 2.\n", COLOR_CYAN, COLOR_RESET);
        break;
    case 3:
        handle_join_request(udp_sock, peers, &sender_addr);
        break;
    case 4:
        printf("%s[INFO]%s Informations reçues du pair %u.\n", COLOR_CYAN, COLOR_RESET, msg->id);
        break;
    case 8:
        handle_sale_init(sales_list, cmpt_sale, msg);
        break;
    case 9:
        if (handle_bid(peers, sales_list, vente, last_enchere, cmpt_sale, msg))
            return msg;
        break;
    case 10:
        printf("MESSAGE DE CODE 10 RECU\n");
        handle_new_bid(peers, sales_list, cmpt_sale, msg, udp_sock, buffer, sender_addr);
        break;
    case 11:
        handle_closure_announce(msg);
        break;
    case 12:
        handle_closure(peers, msg, buffer, sender_addr, udp_sock, sales_list, *cmpt_sale);
        break;
    case 13:
        handle_peer_departure(peers, msg,buffer,sales_list,sender_addr,udp_sock,cmpt_sale);
        break;
    default:
        printf("%s[INFO]%s Code message inconnu : %d\n", COLOR_RED, COLOR_RESET, msg->code);
        break;
    }
    return msg;
}

void handle_join_request(int udp_sock, PeerList *peers, struct sockaddr_in6 *sender_addr)
{
    printf("%s[INFO]%s Nouvelle demande de connexion reçue.\n", COLOR_CYAN, COLOR_RESET);
    message *response = rejoindre_enchere_mess3(
        peers->self_id,
        peers->peers[0].ip,
        peers->peers[0].port);
    if (send_message_udp_unicast(udp_sock, response, sender_addr) != 0)
    {
        fprintf(stderr, "%s[ERREUR]%s Erreur lors de l'envoi de la réponse UDP\n", COLOR_RED, COLOR_RESET);
    }
}

void handle_sale_init(sale *sales_list, int *cmpt_sale, message *msg)
{
    printf("\n%s[INFO]%s Nouvelle vente initialisée par le pair %u\n", COLOR_CYAN, COLOR_RESET, msg->id);
    printf("    → Vente #%u | Prix de départ : %u\n\n", msg->numv, msg->prix);
    sale_init(&sales_list[*cmpt_sale], msg->numv, msg->prix, msg->id);
    (*cmpt_sale)++;
}
// CODE 9
int handle_bid(PeerList *peers, sale *sales_list, int *vente, time_t *last_enchere, int *cmpt_sale, message *msg)
{
    if (*cmpt_sale == 0)
    {
        sale_init(&sales_list[*cmpt_sale], msg->numv, msg->prix, 0);
        *cmpt_sale = *cmpt_sale + 1;
    }
    int i = find_sale(msg->numv, sales_list, *cmpt_sale);

    if (msg->id == sales_list[i].superviseur_id)
    {
        printf("\n%s[ERREUR]%s Le superviseur ne peut pas enchérir sur sa propre vente.\n\n", COLOR_RED, COLOR_RESET);
    }
    // Verifier que la liste de vente est vide et si c'est le cas

    if (peers->self_id == sales_list[i].superviseur_id)
    {
        *vente = 2;
        *last_enchere = time(NULL);
    }
    printf("\n%s[INFO]%s Offre d'enchère reçue\n", COLOR_CYAN, COLOR_RESET);
    printf("    → Vente #%u | Offre : %u | Par pair : %u\n\n", msg->numv, msg->prix, msg->id);
    return 1;
}

// RECEPTION CODE 10
void handle_new_bid(PeerList *peers, sale *sales_list, int *cmpt_sale, message *msg, int udp_sock, char *buffer, struct sockaddr_in6 sender_addr)
{
    if (*cmpt_sale == 0)
    {
        sale_init(&sales_list[*cmpt_sale], msg->numv, msg->prix, 0);
        *cmpt_sale = *cmpt_sale + 1;
    }
    if (msg->id != peers->self_id)
    {
        printf("\n%s[SUCCÈS]%s Nouvelle enchère reçue\n", COLOR_GREEN, COLOR_RESET);
        printf("    → Vente #%u | Offre : %u | Par pair : %u\n\n", msg->numv, msg->prix, msg->id);
    }
    int i = find_sale(msg->numv, sales_list, *cmpt_sale);
    if (i < 0)
    {
        return;
    }
    if (peers->peers[0].id != sales_list[i].superviseur_id)
    {
        char *sig = calloc(SIG_SIZE, sizeof(char));
        message *msg_peer = processus_consensus_mess1(peers->self_id, buffer, sig);
        send_message_udp_unicast(udp_sock, msg_peer, &sender_addr);

        free(sig);
    }
    if (i >= 0)
    {
        sale_update(&sales_list[i], msg->prix, msg->id);
        printf("%s[Mise à jour]%s Vente #%u\n", COLOR_YELLOW, COLOR_RESET, sales_list[i].num_vente);
        printf("    → Prix courant : %u | Enchérisseur en tête : %u\n\n", sales_list[i].prix_courant, sales_list[i].encherisseur_en_tete);
    }
}

void handle_closure_announce(message *msg)
{
    printf("\n%s[ANNONCE CLÔTURE]%s Vente #%u : clôture dans 30 secondes.\n\n", COLOR_MAGENTA, COLOR_RESET, msg->numv);
}

void handle_closure(PeerList *peers, message *msg, char *buffer, struct sockaddr_in6 sender_addr, int udp_sock, sale *sales_list, int cmpt)
{
    int i = find_sale(msg->numv, sales_list, cmpt);
    if (i >= 0)
    {
        sale_close(&sales_list[i]);
    }

    if (msg->id == peers->self_id)
    {
        printf("\n%s[GAGNÉ]%s Félicitations ! Vous avez remporté l'enchère pour la vente #%u !\n", COLOR_YELLOW, COLOR_RESET, msg->numv);
    }
    else
    {
        printf("\n%s[PERDU]%s Vous n'avez pas remporté l'enchère pour la vente #%u.\n", COLOR_PINK, COLOR_RESET, msg->numv);
    }
    printf("%s[CLÔTURE]%s Vente #%u clôturée.\n\n", COLOR_MAGENTA, COLOR_RESET, msg->numv);

    if (peers->peers[0].id != sales_list[i].superviseur_id)
    {
        printf("chui bien ici je vais send\n");
        char *sig = calloc(SIG_SIZE, sizeof(char));
        message *msg_peer = processus_consensus_mess1(peers->self_id, buffer, sig);
        send_message_udp_unicast(udp_sock, msg_peer, &sender_addr);
        free(sig);
    }
}

void handle_peer_departure(PeerList *peers, message *msg,char *buffer,sale *sales_list,struct sockaddr_in6 sender_addr,int udp_sock,int *cmpt_sale)
{
    printf("handle_peer_departure\n");
    int id = msg->id;
    // if (peer_list_remove(peers, id) < 0)
    // {
    //     perror("peer_list_remove");
    //     return;
    // }
    int i = find_sale(msg->numv, sales_list, *cmpt_sale);
    if (i < 0)
    {
        printf("chui inf à 0\n");
        return;
    }
    if (peers->peers[0].id != sales_list[i].superviseur_id)
    {
        printf("je vais send au superviseur\n");
        char *sig = calloc(SIG_SIZE, sizeof(char));
        message *msg_peer = processus_consensus_mess1(peers->self_id, buffer, sig);
        send_message_udp_unicast(udp_sock, msg_peer, &sender_addr);
        free(sig);
    }
    printf("%s[INFO]%s Le pair %u a quitté le réseau.\n", COLOR_CYAN, COLOR_RESET, id);
    peers->count=peers->count-1;
}