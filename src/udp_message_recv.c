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
        return NULL; // Timeout ou erreur
    }

    char buffer[MTU];
    int n = recvfrom(udp_sock, buffer, MTU, 0, (struct sockaddr *)&sender_addr, &addr_len);
    if (n < 0)
    {
        perror("recvfrom failed");
        return NULL;
    }
    printf("Reçu %d octets sur la socket UDP\n", n);

    int r = 0;
    msg = buf2struct(buffer, &r);

    switch (msg->code)
    {
    case 3:
        handle_join_request(udp_sock, peers, &sender_addr);
        break;
    case 8: // Un pair a init une ventre
        handle_sale_init(sales_list, cmpt_sale, msg);
        break;
    case 9: // Un pair a enchéris
        if (handle_bid(peers, sales_list, vente, last_enchere, cmpt_sale, msg))
            return msg;
        break;
    case 10: // Le superviseur préviens que ya un pair qui a enchéri
        handle_new_bid(peers, sales_list, cmpt_sale, msg, udp_sock, buffer, sender_addr);
        break;
    case 11: // Annonce que l'enchère vas se clôturer
        handle_closure_announce(msg);
        break;
    case 12: // Cloture de l'enchère
        handle_closure(peers, msg, buffer, sender_addr, udp_sock, sales_list);
        break;
    case 13: // Un pair veut partir
        handle_peer_departure(peers, msg);
        break;
    default:
        printf("%s[INFO]%s Code message inconnu : %d\n", COLOR_RED, COLOR_RESET, msg->code);
        break;
    }
    return msg;
}

void handle_join_request(int udp_sock, PeerList *peers, struct sockaddr_in6 *sender_addr)
{
    printf("%s[INFO]%s Demande de connexion reçue d'un nouveau pair\n", COLOR_CYAN, COLOR_RESET);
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
    printf("%s[INFO]%s Nouvelle vente initialisée.\n", COLOR_CYAN, COLOR_RESET);
    printf("    - Vente lancée par : %u\n", msg->id);
    printf("    - Numéro de vente : %u\n", msg->numv);
    printf("    - Prix de départ : %u\n", msg->prix);
    sale_init(&sales_list[*cmpt_sale], msg->numv, msg->prix, msg->id);
    (*cmpt_sale)++;
}

int handle_bid(PeerList *peers, sale *sales_list, int *vente, time_t *last_enchere, int *cmpt_sale, message *msg)
{
    int i = find_sale(msg->numv, sales_list, *cmpt_sale);
    if (msg->id == sales_list[i].superviseur_id)
    {
        printf("%s[ERREUR]%s Le superviseur ne peut pas enchérir sur sa propre vente.\n", COLOR_RED, COLOR_RESET);
    }
    if (peers->self_id == sales_list[i].superviseur_id)
    {
        *vente = 2;
        *last_enchere = time(NULL);
    }
    printf("%s[INFO]%s Offre d'enchère reçue.\n", COLOR_CYAN, COLOR_RESET);
    return 1;
}

// TODO: gérer les erreurs 

void handle_new_bid(PeerList *peers, sale *sales_list, int *cmpt_sale, message *msg, int udp_sock, char *buffer, struct sockaddr_in6 sender_addr)
{
    if (msg->id != peers->self_id)
    {
        printf("%s[SUCCÈS]%s Nouvelle enchère reçue.\n", COLOR_GREEN, COLOR_RESET);
        printf("%s[INFO]%s Pair n°%u pour la vente #%u au prix %u.\n", COLOR_CYAN, COLOR_RESET, msg->id, msg->numv, msg->prix);
    }
    if (peers->peers[0].id != sales_list->superviseur_id)
    { // si c pas le superviseur
        printf("je vais envoyer le message au superviseur pour le code 10 \n");
        char *sig = malloc(sizeof(char) * SIG_SIZE);
        memset(sig, 0, strlen(sig));
        message *msg_peer = processus_consensus_mess1(peers->self_id, buffer, sig);
        int s = send_message_udp_unicast(udp_sock, msg_peer, &sender_addr);
        if (s < 0)
        {
            perror("problème lors du send de la validation à envoyer au superviseur pour le code dix");
            return NULL;
        }
    }
    int i = find_sale(msg->numv, sales_list, *cmpt_sale);
    if (i < 0)
    {
        perror("find_sale");
        return;
    }
    sale_update(&sales_list[i], msg->prix, msg->id);
    printf("%s[Mise à jour]%s Vente #%u : prix courant = %u, encherisseur en tête = %u\n",
           COLOR_YELLOW, COLOR_RESET, sales_list[i].num_vente, sales_list[i].prix_courant, sales_list[i].encherisseur_en_tete);
}

void handle_closure_announce(message *msg)
{
    printf("%s[ANNONCE CLÔTURE]%s Vente #%u : clôture dans 30 secondes.\n", COLOR_MAGENTA, COLOR_RESET, msg->numv);
}

void handle_closure(PeerList *peers, message *msg, char *buffer, struct sockaddr_in6 sender_addr, int udp_sock, sale* sales_list)
{
    printf("%s[CLÔTURE]%s Vente #%u clôturée.\n", COLOR_MAGENTA, COLOR_RESET, msg->numv);
    if (msg->id == peers->self_id)
    {
        printf("%s[GAGNÉ]%s Vous avez remporté l'enchère !\n", COLOR_YELLOW, COLOR_RESET);
    }
    else
    {
        printf("%s[PERDU]%s Vous n'avez pas remporté l'enchère.\n", COLOR_PINK, COLOR_RESET);
    }
    if (peers->peers[0].id != sales_list->superviseur_id)
    { // si c pas le superviseur
        printf("je vais envoyer le message au superviseur pour le code douze\n");
        char *sig = malloc(sizeof(char) * SIG_SIZE);
        memset(sig, 0, strlen(sig));
        message *msg_peer = processus_consensus_mess1(peers->self_id, buffer, sig);
        int s = send_message_udp_unicast(udp_sock, msg_peer, &sender_addr);
        if (s < 0)
        {
            perror("problème lors du send de la validation à envoyer au superviseur pour le code douze");
            return;
        }
    }
}

void handle_peer_departure(PeerList *peers, message *msg)
{
    int id = msg->id;
    if (peer_list_remove(peers, id) < 0)
    {
        perror("peer_list_remove");
        return;
    }
    printf("%s[INFO]%s Le pair %u a quitté le réseau.\n", COLOR_CYAN, COLOR_RESET, id);
}
