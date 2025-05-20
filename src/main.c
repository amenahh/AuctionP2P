<<<<<<< HEAD
#include "../headers/peers.h"
#include "../headers/structs/config.h"

#include "../headers/network.h"
#include "../headers/struct_mess.h"
=======
#include "headers/peers.h"
#include "headers/structs/config.h"

#include "headers/network.h"
#include "headers/struct_mess.h"
#include "headers/sale_process.h"
#include "headers/udp_message_recv.h"
>>>>>>> deroulement-vente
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
<<<<<<< HEAD
#include <../headers/join_enchere.h>
/*Handles incoming udp */
void handle_udp_message(int udp_sock, PeerList *peers)
{
    message msg;
    struct sockaddr_in6 sender_addr;
    socklen_t addr_len = sizeof(sender_addr);

    if (receive_message_udp_and_extract_adr(udp_sock, &msg, &sender_addr, &addr_len, 5) > 0)
    {
        if (msg.code == 3)
        { // JOIN_REQUEST_CODE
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
    }
}

void main_event_loop(int udp_sock, int tcp_sock, PeerList *peers)
{
    fd_set read_fds;
    int max_fd = (udp_sock > tcp_sock ? udp_sock : tcp_sock) + 1;
=======
#include <fcntl.h>
#include "headers/messages.h"
#include "headers/join_enchere.h"
#include "headers/sales.h"
#include <string.h>
#include <stdlib.h>
#include "headers/utils.h"

int main_event_loop(int udp_sock, int tcp_sock, PeerList *peers)
{
    fd_set read_fds;
    fd_set write_fds;
    int stdin_fd = STDIN_FILENO;
    int max_fd = (udp_sock > tcp_sock ? udp_sock : tcp_sock) + 1;
    sale **sales_list = malloc(100 * sizeof(sale *));
    for (int i = 0; i < 100; i++)
        sales_list[i] = NULL;
    int cmpt_sale = 0;
    int vente = -1;
    message *msg = NULL;
    time_t last_enchere = 0;
    int last_bidder = -1;
    Peer *me = peer_list_find(peers, peers->self_id);
    message *msg_copy = NULL;
>>>>>>> deroulement-vente

    while (1)
    {
        FD_ZERO(&read_fds);
<<<<<<< HEAD
        FD_SET(udp_sock, &read_fds);
        FD_SET(tcp_sock, &read_fds);

        int ready = select(max_fd, &read_fds, NULL, NULL, NULL);
=======
        FD_ZERO(&write_fds);
        FD_SET(udp_sock, &read_fds);
        FD_SET(tcp_sock, &read_fds);
        FD_SET(stdin_fd, &read_fds);
        FD_SET(udp_sock, &write_fds);

        int ready = select(max_fd, &read_fds, &write_fds, NULL, NULL);
>>>>>>> deroulement-vente
        if (ready < 0)
        {
            perror("select failed");
            break;
        }
        /*Gere tous les msgs udp entrants (multicast et autres )*/
<<<<<<< HEAD
        if (FD_ISSET(udp_sock, &read_fds))
        {
            handle_udp_message(udp_sock, peers);
        }
        /*Gere toutes les connexions tcp entrants */

=======
>>>>>>> deroulement-vente
        if (FD_ISSET(tcp_sock, &read_fds))
        {
            handle_incoming_tcp(tcp_sock, peers);
        }
<<<<<<< HEAD
    }
=======

        if (FD_ISSET(stdin_fd, &read_fds))
        {
            inputUser(stdin_fd, sales_list, &cmpt_sale, &vente, udp_sock, peers, &last_enchere);
        }
        if (FD_ISSET(udp_sock, &read_fds))
        {
            if ((msg = handle_udp_message(udp_sock, peers, sales_list, &cmpt_sale)) == NULL)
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

            if (vente == 2 && time(NULL) - last_enchere >= 45)
            {
                terminer_enchere(msg_copy, sales_list, last_bidder, &vente);
                continue;
            }

            if (vente == 2 && msg_copy != NULL)
            {
                if (verifier_enchere(msg_copy, sales_list, &last_enchere, me->id, udp_sock, &last_bidder) < 0)
                    break;
                else
                    continue;
            }
        }
    }
    // FREE
    for (int i = 0; i < 100; i++)
    {
        if (sales_list[i] != NULL)
        {
            free(sales_list[i]);
        }
    }
    free(sales_list);

    if (msg != NULL)
    {
        free(msg);
    }
    if (msg_copy != NULL)
    {
        free(msg_copy);
    }

    return 0;
>>>>>>> deroulement-vente
}

/***************************************************************************************************
**************************************************************************************************** */

int main()
{
    srand(time(NULL));

    PeerList *peers = peer_list_create(10);
    if (!peers)
    {
<<<<<<< HEAD
        fprintf(stderr, "Failed to create peer list\n");
=======
        fprintf(stderr, "%s[FAIL]%s Failed to create peer list\n", COLOR_RED, COLOR_RESET);
>>>>>>> deroulement-vente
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
<<<<<<< HEAD
    // TODO A MODIFIER PSK IL FAUT TROIS SOCKETS UDP
=======
>>>>>>> deroulement-vente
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
<<<<<<< HEAD
        printf("No existing network found. Creating new network.\n");
        initialize_multicast_info(peers);
    }

    printf("Network initialized. Self ID: %d\n", peers->self_id);

=======
        printf("%s[FAIL]%s No existing network found. Creating new network.\n", COLOR_RED, COLOR_RESET);
        initialize_multicast_info(peers);
        printf("%s[INFO]%s Network initialized. Self ID: %d\n", COLOR_CYAN, COLOR_RESET,peers->self_id);
    }

>>>>>>> deroulement-vente
    main_event_loop(udp_sock, tcp_sock, peers);

    close_socket(udp_sock);
    close_socket(tcp_sock);
    peer_list_destroy(peers);

    return EXIT_SUCCESS;
}
