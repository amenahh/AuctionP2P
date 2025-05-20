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
#include <inttypes.h>
#include <arpa/inet.h>
#include <stdbool.h>

void print_peer_info(Peer *peer)
{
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
    if (peer->last_seen != 0)
    {
        printf("Last Seen: %s", ctime(&peer->last_seen)); // ctime adds newline
    }
    else
    {
        printf("Last Seen: Never\n");
    }
    printf("\n");
}

PeerList *peer_list_create(size_t initial_capacity)
{
    PeerList *list = malloc(sizeof(PeerList));
    if (!list)
        return NULL;

    list->peers = malloc(initial_capacity * sizeof(Peer));
    if (!list->peers)
    {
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

void peer_list_destroy(PeerList *list)
{
    if (list)
    {
        free(list->peers);
        free(list);
    }
}

int peer_list_add(PeerList *list, Peer *peer)
{
    if (!list || !peer)
        return -1;

    // Check if peer already exists
    for (size_t i = 0; i < list->count; i++)
    {
        if (list->peers[i].id == peer->id)
        {
            // Update existing peer
            list->peers[i] = *peer;
            list->peers[i].last_seen = time(NULL);
            return 0;
        }
    }

    // Resize if needed
    if (list->count >= list->capacity)
    {
        size_t new_capacity = list->capacity * 2;
        Peer *new_peers = realloc(list->peers, new_capacity * sizeof(Peer));
        if (!new_peers)
            return -1;

        list->peers = new_peers;
        list->capacity = new_capacity;
    }

    // Add new peer
    list->peers[list->count] = *peer;
    list->peers[list->count].last_seen = time(NULL);
    list->count++;

    return 0;
}

int peer_list_remove(PeerList *list, uint16_t id)
{
    if (!list)
        return -1;

    for (size_t i = 0; i < list->count; i++)
    {
        if (list->peers[i].id == id)
        {
            // Move last element to this position
            if (i < list->count - 1)
            {
                list->peers[i] = list->peers[list->count - 1];
            }
            list->count--;
            return 0;
        }
    }

    return -1; // Not found
}

Peer *peer_list_find(PeerList *list, uint16_t id)
{
    if (!list)
        return NULL;

    for (size_t i = 0; i < list->count; i++)
    {
        if (list->peers[i].id == id)
        {
            return &list->peers[i];
        }
    }

    return NULL;
}
void print_peer_list(const PeerList *list)
{
    if (!list)
    {
        printf("PeerList is NULL\n");
        return;
    }

    // Print header with decorative border
    printf("\n╔══════════════════════════════════════════════════════════════╗\n");
      printf("║                PEER LIST SUMMARY                             ║\n");
      printf("╠══════════════════════════════════════════════════════════════╣\n");

    // Print self information
    char self_ip_str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, list->peers[0].ip, self_ip_str, sizeof(self_ip_str));
    printf("║ Self ID: %-6" PRIu16 " %-15s:%-5" PRIu16 "          \n",
           list->self_id, self_ip_str, list->peers[0].port);

    // Print multicast information
    char mcast_ip_str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, list->enchere_ip, mcast_ip_str, sizeof(mcast_ip_str));
    printf("║ Multicast: %-39s:%-5" PRIu16 "\n", mcast_ip_str, list->enchere_port);

    // Print peer count
    printf("╠══════════════════════════════════════════════════════════════╣\n");
    printf("║ Connected Peers: %-30zu                                     \n", list->count - 1); // Subtract self

    // Print each peer's information
    if (list->count > 1)
    {
        printf("╠══════════════════════════════════════════════════════════════╣\n");
        printf("║ %-4s %-36s %-5s  \n", "ID", "IPv6 Address", "    Port");
        printf("╠══════════════════════════════════════════════════════════════╣\n");

        for (size_t i = 1; i < list->count; i++)
        {
            char ip_str[INET6_ADDRSTRLEN];
            inet_ntop(AF_INET6, list->peers[i].ip, ip_str, sizeof(ip_str));
            printf("║ %-4" PRIu16 " %-36s %-5" PRIu16 "                    \n",
                   list->peers[i].id, ip_str, list->peers[i].port);
        }
    }

    // Print footer
    printf("╚══════════════════════════════════════════════════════════════╝\n\n");
}

int peer_list_load(PeerList *list, message *msg)
{
    if (!list || !msg || msg->code != 7)
        return -1;

    // Clear existing peers (except self)
    uint16_t self_id = list->self_id;
    Peer self_peer;
    bool has_self = false;

    // Save self peer if it exists
    Peer *self = peer_list_find(list, self_id);
    if (self)
    {
        memcpy(&self_peer, self, sizeof(Peer));
        has_self = true;
    }

    // Reset peer list
    list->count = 0;

    // Restore self peer if it existed
    if (has_self)
    {
        peer_list_add(list, &self_peer);
    }

    // TODO A SUPP MAYBE PSK EXISTE DEJA DANS LE MAIN
    // Store multicast address info
    // memcpy(list->enchere_ip, msg->ip, 16);
    // list->enchere_port = msg->port;

    // Parse concatenated peer info
    const char *ptr = msg->mess;
    const char *end = ptr + msg->lmess;

    for (uint16_t i = 0; i < msg->nb && ptr < end; i++)
    {
        Peer peer = {0};

        // Read ID (2 bytes, network byte order)
        if (ptr + sizeof(uint16_t) > end)
            break;
        uint16_t net_id;
        memcpy(&net_id, ptr, sizeof(net_id));
        peer.id = ntohs(net_id);
        ptr += sizeof(net_id);

        // Read IP (16 bytes)
        if (ptr + 16 > end)
            break;
        memcpy(peer.ip, ptr, 16);
        ptr += 16;

        // Read Port (2 bytes, network byte order)
        if (ptr + sizeof(uint16_t) > end)
            break;
        uint16_t net_port;
        memcpy(&net_port, ptr, sizeof(net_port));
        peer.port = ntohs(net_port);
        ptr += sizeof(net_port);

        // TODO A MODIFIER
        //  Read Public Key (113 bytes + null terminator)
        //  Note: In create_peer_list, we didn't actually include the key
        //  If we need to include it, we should uncomment the key handling in create_peer_list
        //  if (ptr + 114 > end) break;
        //  strncpy(peer.public_key, ptr, sizeof(peer.public_key) - 1);
        //  peer.public_key[sizeof(peer.public_key) - 1] = '\0';
        //  ptr += strlen(ptr) + 1;

        // Add peer to list (skip self if present)
        if (peer.id != self_id)
        {
            peer.last_seen = time(NULL);
            if (peer_list_add(list, &peer) < 0)
            {
                fprintf(stderr, "Failed to add peer %d to list\n", peer.id);
            }
        }
    }

    // Verify we parsed all data correctly
    if (ptr != end)
    {
        fprintf(stderr, "Warning: Peer list message parsing may be incomplete\n");
        return -1;
    }

    return 0;
}

int peer_list_save(PeerList *list, message *msg)
{
    if (!list || !msg)
        return -1;

    // TODO: Implement saving to message format
    // This would encode the peer list into the message structure

    return 0;
}