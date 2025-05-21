#include "headers/peers.h"
#include "headers/structs/config.h"

#include "headers/network.h"
#include "headers/struct_mess.h"
#include "headers/sale_process.h"
#include "headers/udp_message_recv.h"
#include <sys/select.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <features.h>
#include <netinet/in.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include "headers/messages.h"
#include "headers/join.h"
#include "headers/sales.h"
#include <string.h>
#include <stdlib.h>
#include "headers/utils.h"

#define MAX_SALES 100

int inputUser(int stdin_fd)
{
    char buf[256];
    ssize_t n = read(stdin_fd, buf, sizeof(buf) - 1);
    if (n > 0)
    {
        buf[n] = '\0'; // Assure une chaîne C
        // Enlève le \n final si présent
        char *newline = strchr(buf, '\n');
        if (newline)
            *newline = '\0';

        if (strcmp(buf, "init vente") == 0)
        {
            return 1;
        }
        else if (strcmp(buf, "encherir") == 0)
        {
            return 2;
        }
        else if (strcmp(buf, "pairs") == 0)
        {
            // afficher la liste des pairs
            return 3;
        }
        else if (strcmp(buf, "exit") == 0)
        {
            return 4;
        }
        else
        {
            printf("%s[ERREUR]%s Commande non reconnue. Essayez \"init vente\" ou \"encherir\".\n", COLOR_RED, COLOR_RESET);
            return -1;
        }
    }

    return 0;
}

int main_event_loop(int udp_sock, int tcp_sock, PeerList *peers)
{
    fd_set read_fds;
    fd_set write_fds;
    int stdin_fd = STDIN_FILENO;
    int max_fd = (udp_sock > tcp_sock ? udp_sock : tcp_sock) + 1;
    sale sales_list[MAX_SALES] = {0};
    int cmpt_sale = 0;
    int vente = -1;
    message *msg = NULL;
    time_t last_enchere = 0;
    Peer *me = peer_list_find(peers, peers->self_id);
    message *msg_copy = NULL;

    while (1)
    {
        FD_ZERO(&read_fds);
        FD_ZERO(&write_fds);
        FD_SET(udp_sock, &read_fds);
        FD_SET(tcp_sock, &read_fds);
        FD_SET(stdin_fd, &read_fds);
        FD_SET(udp_sock, &write_fds);

        int ready = select(max_fd, &read_fds, &write_fds, NULL, NULL);
        if (ready < 0)
        {
            perror("select failed");
            break;
        }
        /*Gere tous les msgs udp entrants (multicast et autres )*/
        if (FD_ISSET(tcp_sock, &read_fds))
        {
            handle_incoming_tcp(tcp_sock, peers);
        }

        if (FD_ISSET(stdin_fd, &read_fds))
        {
            int i = inputUser(stdin_fd);
            if (i >= 1 && i <= 2)
            {
                inputUserSale(i, sales_list, &cmpt_sale, &vente, udp_sock, peers, &last_enchere);
            }
            else if (i == 4)
            {
                printf("%s[INFO]%s Je suis %u et je souhaite quitter l'enchère.\n", COLOR_CYAN, COLOR_RESET, peers->self_id);
                message *m = quitter_enchere(peers->self_id);
                char buf[MTU];
                int r = struct2buf(m, buf);
                int s = send_message_to_liaison_addr(udp_sock, buf, r);
                if (s < 0)
                {
                    perror("send udp");
                    return -1;
                }
                // TODO : est ce que faut appeler le processus avant de sortir ou pas ?????
                break;
            }
        }
        if (FD_ISSET(udp_sock, &read_fds))
        {
            if ((msg = handle_udp_message(udp_sock, peers, sales_list, &cmpt_sale, &vente, &last_enchere)) == NULL)
            {
                perror("udp_recv");
                break;
            }
            if (msg->code == 9)
            {
                if (msg_copy)
                    free(msg_copy);
                msg_copy = malloc(sizeof(message));
                memcpy(msg_copy, msg, sizeof(message));
            }
        }

        if (FD_ISSET(udp_sock, &write_fds))
        {
            // & vente = 2 ca veut dire qu'une vente est en cours et j'en suis le proprio
            // & vente = 3 on a envoyé un 1er message apres 30 seconde et on attends de recevoir un autre offre

            if (vente == 2 && time(NULL) - last_enchere >= 30)
            {
                // Envoie code 11
                alerte_fin_enchere(msg_copy, sales_list, udp_sock, &last_enchere, cmpt_sale);
                vente = 3;
                continue;
            }

            if (vente == 3 && time(NULL) - last_enchere >= 30)
            {
                // Envoie code 12
                finalisation_enchere(msg_copy, sales_list, udp_sock, cmpt_sale, peers->count);
                vente = -1;
                continue;
            }

            if (vente == 2 && msg_copy != NULL)
            {
                // Envoie code 10
                if (verifier_enchere(msg_copy, sales_list, &last_enchere, me->id, udp_sock,cmpt_sale ,peers->count) < 0)
                    break;
                else
                    continue;
            }
        }
    }

    if (msg != NULL)
    {
        free(msg);
    }
    if (msg_copy != NULL)
    {
        free(msg_copy);
    }

    return 0;
}

/***************************************************************************************************
**************************************************************************************************** */

int main()
{
    srand(time(NULL));

    PeerList *peers = peer_list_create(10);
    if (!peers)
    {
        fprintf(stderr, "%s[FAIL]%s Failed to create peer list\n", COLOR_RED, COLOR_RESET);
        return EXIT_FAILURE;
    }

    /*On s'ajoute a la liste de pair */
    initialize_1st_peer_info(peers);

    if (set_own_ipv6_address(peers) < 0)
    {
        peer_list_destroy(peers);
        return EXIT_FAILURE;
    }

    print_peer_info(&peers->peers[0]);
    /*On creer les sockets udp (ecoute multicast et en general) et tcp (pour ecoute des connexions entrantes)*/
    int udp_sock, tcp_sock;
    if (initialize_sockets(&udp_sock, &tcp_sock) < 0)
    {
        peer_list_destroy(peers);
        return EXIT_FAILURE;
    }

    /*On tente de rejoindre un reseau --> sil yen a pas -1 */
    if (join_existing_network(peers, udp_sock) < 0)
    {
        printf("%s[FAIL]%s No existing network found. Creating new network.\n", COLOR_RED, COLOR_RESET);
        initialize_multicast_info(peers);
        printf("%s[INFO]%s Network initialized. Self ID: %d\n", COLOR_CYAN, COLOR_RESET, peers->self_id);
    }

    main_event_loop(udp_sock, tcp_sock, peers);

    close_socket(udp_sock);
    close_socket(tcp_sock);
    peer_list_destroy(peers);

    return EXIT_SUCCESS;
}