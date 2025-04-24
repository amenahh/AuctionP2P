// peer.c
#include "../headers/peers.h"
#include "../headers/network.h"
#include "../headers/struct_mess.h"
#include <stdlib.h>
#include "struct_mess.h"
#include <string.h>
#include <time.h>
#include <sys/select.h>
#include <stdio.h>
#include <arpa/inet.h>


void print_peer_info( Peer *peer) {
    char ip_str[INET6_ADDRSTRLEN];
    
    // Convert binary IPv6 address to printable string
    inet_ntop(AF_INET6, &peer->ip, ip_str, sizeof(ip_str));
    
    printf("Peer Information:\n");
    printf("-----------------\n");
    printf("ID: %u\n", peer->id);
    printf("IP Address: %s\n", ip_str);
    printf("Port: %d\n", peer->port);
    
    // Print public key (first 16 chars for brevity, then ellipsis)
    // printf("Public Key: ");
    // for (int i = 0; i < 16 && peer->public_key[i] != '\0'; i++) {
    //     putchar(peer->public_key[i]);
    // }
    printf("...\n");
    
    // Print last seen time if available
    if (peer->last_seen != 0) {
        printf("Last Seen: %s", ctime(&peer->last_seen));  // ctime adds newline
    } else {
        printf("Last Seen: Never\n");
    }
    printf("\n");
}


PeerList *peer_list_create(size_t initial_capacity) {
    PeerList *list = malloc(sizeof(PeerList));
    if (!list) return NULL;

    list->peers = malloc(initial_capacity * sizeof(Peer));
    if (!list->peers) {
        free(list);
        return NULL;
    }

    list->capacity = initial_capacity;
    list->count = 0;
    list->self_id = 0;
    memset(list->enchere_ip, 0, 16);
    list->enchere_port = 0;

    return list;
}

void peer_list_destroy(PeerList *list) {
    if (list) {
        free(list->peers);
        free(list);
    }
}

int peer_list_add(PeerList *list,  Peer *peer) {
    if (!list || !peer) return -1;

    // Check if peer already exists
    for (size_t i = 0; i < list->count; i++) {
        if (list->peers[i].id == peer->id) {
            // Update existing peer
            list->peers[i] = *peer;
            list->peers[i].last_seen = time(NULL);
            return 0;
        }
    }

    // Resize if needed
    if (list->count >= list->capacity) {
        size_t new_capacity = list->capacity * 2;
        Peer *new_peers = realloc(list->peers, new_capacity * sizeof(Peer));
        if (!new_peers) return -1;
        
        list->peers = new_peers;
        list->capacity = new_capacity;
    }

    // Add new peer
    list->peers[list->count] = *peer;
    list->peers[list->count].last_seen = time(NULL);
    list->count++;

    return 0;
}

int peer_list_remove(PeerList *list, uint16_t id) {
    if (!list) return -1;

    for (size_t i = 0; i < list->count; i++) {
        if (list->peers[i].id == id) {
            // Move last element to this position
            if (i < list->count - 1) {
                list->peers[i] = list->peers[list->count - 1];
            }
            list->count--;
            return 0;
        }
    }

    return -1; // Not found
}

Peer *peer_list_find(PeerList *list, uint16_t id) {
    if (!list) return NULL;

    for (size_t i = 0; i < list->count; i++) {
        if (list->peers[i].id == id) {
            return &list->peers[i];
        }
    }

    return NULL;
}

int peer_list_load(PeerList *list, message *msg) {
    if (!list || !msg) return -1;

    // TODO: Implement loading from message format
    // This would parse the peer information from the message
    // and add each peer to the list

    return 0;
}

int peer_list_save( PeerList *list, message *msg) {
    if (!list || !msg) return -1;

    // TODO: Implement saving to message format
    // This would encode the peer list into the message structure

    return 0;
}