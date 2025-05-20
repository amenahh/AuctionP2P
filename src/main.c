#include "../headers/peers.h"
#include "../headers/structs/config.h"

#include "../headers/network.h"
#include "../headers/struct_mess.h"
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

    while (1)
    {
        FD_ZERO(&read_fds);
        FD_SET(udp_sock, &read_fds);
        FD_SET(tcp_sock, &read_fds);

        int ready = select(max_fd, &read_fds, NULL, NULL, NULL);
        if (ready < 0)
        {
            perror("select failed");
            break;
        }
        /*Gere tous les msgs udp entrants (multicast et autres )*/
        if (FD_ISSET(udp_sock, &read_fds))
        {
            handle_udp_message(udp_sock, peers);
        }
        /*Gere toutes les connexions tcp entrants */

        if (FD_ISSET(tcp_sock, &read_fds))
        {
            handle_incoming_tcp(tcp_sock, peers);
        }
    }
}

/***************************************************************************************************
**************************************************************************************************** */

int main()
{
    srand(time(NULL));

    PeerList *peers = peer_list_create(10);
    if (!peers)
    {
        fprintf(stderr, "Failed to create peer list\n");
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
    // TODO A MODIFIER PSK IL FAUT TROIS SOCKETS UDP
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
        printf("No existing network found. Creating new network.\n");
        initialize_multicast_info(peers);
    }

    printf("Network initialized. Self ID: %d\n", peers->self_id);

    main_event_loop(udp_sock, tcp_sock, peers);

    close_socket(udp_sock);
    close_socket(tcp_sock);
    peer_list_destroy(peers);

    return EXIT_SUCCESS;
}
