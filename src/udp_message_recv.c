#include "headers/network.h"
#include "headers/peers.h"
#include "headers/struct_mess.h"
#include "headers/structs/config.h"
#include "headers/messages.h"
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

message *handle_udp_message(int udp_sock, PeerList *peers, sale *sales_list, int *cmpt_sale)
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
        return NULL; // Timeout or error
    }

    // Buffer pour recevoir les données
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

    if (msg->code == 8) // init vente
    {
        printf("%s[INFO]%sInitialisation d'une vente.\n", COLOR_GREEN, COLOR_RESET);
        printf("Vente initialier par : %u \n", msg->id);
        printf("Numéro de la vente : %u \n", msg->numv);
        printf("Prix de base : %u \n", msg->prix);
        sale_init(&sales_list[*cmpt_sale], msg->numv, msg->prix, msg->id);
        *cmpt_sale = *cmpt_sale + 1;
    }
    else if (msg->code == 3)
    {
        // JOIN_REQUEST_CODE
        printf("Received join request from new peer\n");

        message response = create_peer_info_response(
            peers->self_id,
            peers->peers[0].ip,
            peers->peers[0].port);

        if (send_message_udp_unicast(udp_sock, &response, &sender_addr) != 0)
        {
            fprintf(stderr, "Failed to send UDP response\n");
        }
    }
    else if (msg->code == 9)
    { // encherir
        int i = find_sale(msg->numv, sales_list, *cmpt_sale);
        if (msg->id == sales_list[i].superviseur_id)
        {
            printf("%s[ERREUR]%s le superviseur peut pas enchérir sur sa propre vente.\n", COLOR_RED, COLOR_RESET);
        }
        printf("%s[INFO]%s Offre d'enchère reçue.\n", COLOR_CYAN, COLOR_RESET);
        return msg;
    }
    else if (msg->code == 10)
    { // message d'enchere envoyé par le superviseur
        if (msg->id != peers->self_id)
        {
            printf("%s[SUCCÉS]%s Nouvelle enchère d'un pair.\n", COLOR_GREEN, COLOR_RESET);
            printf("%s[INFO]%s De la part du paire n°%u pour la vente #%u au prix %u.\n", COLOR_CYAN, COLOR_RESET, msg->id, msg->numv, msg->prix);
        }
        if (peers->peers[0].id != sales_list->superviseur_id){ // si c pas le superviseur
            printf("je vais envoyer le message au superviseur pour le code 10 \n");
            char*sig=malloc(sizeof(char)*SIG_SIZE);
            memset(sig,0,strlen(sig));
            message *msg_peer = processus_consensus_mess1(peers->self_id,buffer,sig);
            int s = send_message_udp_unicast(udp_sock,msg_peer,&sender_addr);
            if (s < 0){
                perror("problème lors du send de la validation à envoyer au superviseur pour le code dix");
                return NULL;
            }
        }
        
        int i = find_sale(msg->numv, sales_list, *cmpt_sale);
        if (i < 0)
        {
            perror("find_sale");
            return NULL;
        }
        // print_message(msg);
        sale_update(&sales_list[i], msg->prix, msg->id);
        printf("%s[Mise à jour]%s Vente #%u : prix courant = %u, encherisseur = %u\n",
               COLOR_YELLOW, COLOR_RESET, sales_list[i].num_vente, sales_list[i].prix_courant, sales_list[i].encherisseur_en_tete);
    }
    else if (msg->code == 11)
    {
        printf("%s[ANNONCE DE CLÔTURE]%s La vente #%u vas être clôturer dans 30 seconde. \n", COLOR_MAGENTA, COLOR_RESET, msg->numv);
    }
    else if (msg->code == 12)
    {
        printf("%s[CLÔTURE]%s La vente #%u est clôturer. \n", COLOR_MAGENTA, COLOR_RESET, msg->numv);
        if (msg->id == peers->self_id)
        {
            printf("%s[GAGNER]%s Je suis le gagnant de l'enchère.\n", COLOR_YELLOW, COLOR_RESET);
        }
        else
        {
            printf("%s[PERDU]%s J'ai perdu l'enchère.\n", COLOR_PINK, COLOR_RESET);
        }

        if (peers->peers[0].id != sales_list->superviseur_id){ // si c pas le superviseur
            printf("je vais envoyer le message au superviseur pour le code douze\n");
            char*sig=malloc(sizeof(char)*SIG_SIZE);
            memset(sig,0,strlen(sig));
            message *msg_peer = processus_consensus_mess1(peers->self_id,buffer,sig);
            int s = send_message_udp_unicast(udp_sock,msg_peer,&sender_addr);
            if (s < 0){
                perror("problème lors du send de la validation à envoyer au superviseur pour le code douze");
                return NULL;
            }
        }
    }
    return msg;
}