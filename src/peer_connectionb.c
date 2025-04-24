// peer_connection.c (version amelioree)
#include "peer.h"
#include "network.h"
#include "struct_mess.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/select.h>
#include <unistd.h>

#define MAX_JOIN_ATTEMPTS 3
#define JOIN_TIMEOUT 5

int join_existing_network(PeerList* peers, int udp_sock) {
    message join_msg = create_join_request();
    
    for (int attempt = 0; attempt < MAX_JOIN_ATTEMPTS; attempt++) {
        if (send_join_request(udp_sock, &join_msg) < 0) {
            continue;
        }

        message response;
        if (receive_peer_response(udp_sock, &response, JOIN_TIMEOUT) > 0) {
            if (response.code == 4) { // Peer info response
                return establish_connection_with_peer(peers, &response);
            }
        }
        
        if (attempt < MAX_JOIN_ATTEMPTS - 1) {
            sleep(1);
        }
    }
    
    return -1; // No network found
}

int main() {
    // Initialisation
    PeerList* peers = peer_list_create(10);
    if (!peers) {
        fprintf(stderr, "Failed to create peer list\n");
        return EXIT_FAILURE;
    }

    // Configuration reseau
    int udp_sock = create_udp_socket(LIAISON_IP, LIAISON_PORT, "eth0");
    int tcp_sock = create_tcp_listener(LIAISON_PORT);
    
    if (udp_sock < 0 || tcp_sock < 0) {
        peer_list_destroy(peers);
        return EXIT_FAILURE;
    }

    // Tentative de rejoindre un reseau existant
    if (join_existing_network(peers, udp_sock) < 0) {
        printf("No existing network found. Creating new network.\n");
        // Initialiser comme premier pair
        Peer self = {
            .id = generate_peer_id(),
            .ip = get_local_ipv6(),
            .port = PEER_PORT
        };
        peer_list_add(peers, &self);
    }

    // Boucle principale
    run_main_loop(peers, udp_sock, tcp_sock);

    // Nettoyage
    close_socket(udp_sock);
    close_socket(tcp_sock);
    peer_list_destroy(peers);
    
    return EXIT_SUCCESS;
}