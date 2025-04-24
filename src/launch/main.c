#include "peer.h"
#include "network.h"
#include "message.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

#define LIAISON_IP "ff15::1234"
#define LIAISON_PORT 1234
#define PEER_PORT 12345
#define JOIN_TIMEOUT 5
#define MAX_JOIN_ATTEMPTS 3

int join_existing_network(PeerList *peers, int udp_sock) {
    message join_msg = create_join_request();
    
    for (int attempt = 0; attempt < MAX_JOIN_ATTEMPTS; attempt++) {
        printf("Attempt %d to join network...\n", attempt + 1);
        
        if (send_message(udp_sock, &join_msg) < 0) {
            perror("Failed to send join request");
            continue;
        }

        message response;
        int ret = receive_message(udp_sock, &response, JOIN_TIMEOUT);
        if (ret > 0 && response.code == 4) { // PEER_INFO_CODE
            printf("Received peer info from ID %d\n", response.id);
            
            // Add the responding peer to our list
            Peer peer = {
                .id = response.id,
                .port = response.port
            };
            memcpy(peer.ip, response.ip, 16);
            peer_list_add(peers, &peer);

            // Establish TCP connection to this peer
            int tcp_sock = connect_to_peer(response.ip, response.port);
            if (tcp_sock < 0) {
                fprintf(stderr, "Failed to connect to peer\n");
                continue;
            }

            // Send our info
            message conn_req = create_peer_connection_request(
                peers->self_id, 
                peers->peers[0].ip, // Our IP
                PEER_PORT,         // Our port
                peers->peers[0].public_key
            );
            
            if (send_message(tcp_sock, &conn_req) < 0) {
                perror("Failed to send connection request");
                close_socket(tcp_sock);
                continue;
            }

            // Get ID confirmation
            if (receive_message(tcp_sock, &response, JOIN_TIMEOUT) <= 0) {
                perror("Failed to receive ID confirmation");
                close_socket(tcp_sock);
                continue;
            }

            if (response.code == 51) { // ID_CHANGED_CODE
                peers->self_id = response.id;
                printf("Assigned new ID: %d\n", peers->self_id);
            }

            // Get peer list
            if (receive_message(tcp_sock, &response, JOIN_TIMEOUT) > 0 && response.code == 7) {
                peer_list_load(peers, &response);
                memcpy(peers->enchere_ip, response.ip, 16);
                peers->enchere_port = response.port;
            }

            close_socket(tcp_sock);
            return 0;
        }
    }
    
    return -1; // Failed to join
}

void handle_incoming_tcp(int tcp_sock, PeerList *peers) {
    int client_sock = accept_tcp_connection(tcp_sock);
    if (client_sock < 0) {
        perror("Failed to accept TCP connection");
        return;
    }

    message request;
    if (receive_message(client_sock, &request, -1) <= 0) {
        close_socket(client_sock);
        return;
    }

    switch (request.code) {
        case 5: { // PEER_CONNECTION_REQUEST
            // Check if ID is available
            message response;
            if (peer_list_find(peers, request.id)) {
                // ID taken, assign new one
                uint16_t new_id = 1;
                while (peer_list_find(peers, new_id)) new_id++;
                
                response = create_id_confirmation(new_id);
                send_message(client_sock, &response);
                
                // Update request with new ID
                request.id = new_id;
            } else {
                response.code = 50; // ID_ACCEPTED_CODE
                send_message(client_sock, &response);
            }

            // Add new peer to our list
            Peer new_peer = {
                .id = request.id,
                .port = request.port
            };
            memcpy(new_peer.ip, request.ip, 16);
            strncpy(new_peer.public_key, request.cle, sizeof(new_peer.public_key));
            peer_list_add(peers, &new_peer);

            // Send peer list back
            response = create_peer_list(peers, peers->enchere_ip, peers->enchere_port);
            send_message(client_sock, &response);
            break;
        }
        default:
            fprintf(stderr, "Unknown message code: %d\n", request.code);
    }

    close_socket(client_sock);
}

int main() {
    // Initialize random seed
    srand(time(NULL));

    // Create peer list
    PeerList *peers = peer_list_create(10);
    if (!peers) {
        fprintf(stderr, "Failed to create peer list\n");
        return EXIT_FAILURE;
    }

    // Initialize our own peer info
    peers->self_id = rand() % 65535 + 1; // Random ID between 1 and 65535
    peers->peers[0].id = peers->self_id;
    peers->peers[0].port = PEER_PORT;
    // TODO: Set our actual IP and public key
    peers->count = 1;

    // Create network sockets
    int udp_sock = create_udp_socket(LIAISON_IP, LIAISON_PORT, "eth0");
    int tcp_sock = create_tcp_listener(PEER_PORT);
    
    if (udp_sock < 0 || tcp_sock < 0) {
        peer_list_destroy(peers);
        return EXIT_FAILURE;
    }

    // Try to join existing network
    if (join_existing_network(peers, udp_sock) < 0) {
        printf("No existing network found. Creating new network.\n");
        // We are the first peer - initialize multicast address
        memcpy(peers->enchere_ip, (uint8_t[]){0xff, 0x15, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
                                              0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x12, 0x36}, 16);
        peers->enchere_port = 12346;
    }

    printf("Network initialized. Self ID: %d\n", peers->self_id);

    // Main loop
    fd_set read_fds;
    int max_fd = (udp_sock > tcp_sock ? udp_sock : tcp_sock) + 1;
    
    while (1) {
        FD_ZERO(&read_fds);
        FD_SET(udp_sock, &read_fds);
        FD_SET(tcp_sock, &read_fds);

        int ready = select(max_fd, &read_fds, NULL, NULL, NULL);
        if (ready < 0) {
            perror("select failed");
            break;
        }

        if (FD_ISSET(udp_sock, &read_fds)) {
            message msg;
            if (receive_message(udp_sock, &msg, 0) > 0) {
                if (msg.code == 3) { // JOIN_REQUEST_CODE
                    printf("Received join request from new peer\n");
                    
                    // Send our info back
                    message response = create_peer_info_response(
                        peers->self_id,
                        peers->peers[0].ip,
                        peers->peers[0].port
                    );
                    
                    // TODO: Need to get sender address to respond directly
                    send_message(udp_sock, &response,);
                }
            }
        }

        if (FD_ISSET(tcp_sock, &read_fds)) {
            handle_incoming_tcp(tcp_sock, peers);
        }
    }

    // Cleanup
    close_socket(udp_sock);
    close_socket(tcp_sock);
    peer_list_destroy(peers);
    
    return EXIT_SUCCESS;
}