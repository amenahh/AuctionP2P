#include "../headers/peers.h"
#include "../headers/network.h"
#include "../headers/struct_mess.h"
#include <stdlib.h>
#include "struct_mess.h"
#include <string.h>
#include <time.h>
#include <sys/select.h>
#include <stdio.h>
#include <ctype.h>
#include <inttypes.h>
#include <arpa/inet.h>
#include <stdbool.h>

void print_peer_info(Peer *peer)
{
    char ip_str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, &peer->ip, ip_str, sizeof(ip_str));

    printf("Peer Information:\n");
    printf("-----------------\n");
    printf("ID: %u\n", peer->id);
    printf("IP Address: %s\n", ip_str);
    printf("Port: %d\n", peer->port);

    // printf("Public Key (%zu bytes):\n", strlen(peer->public_key));
    // printf("ASCII: ");
    // for (int i = 0; i < 113 && peer->public_key[i] != '\0'; i++) {
    //     isprint(peer->public_key[i]) ? putchar(peer->public_key[i]) : putchar('.');
    // }
    // printf("\nHEX: ");
    // for (int i = 0; i < 113 && i < 20; i++) { // First 20 bytes only
    //     printf("%02x ", (unsigned char)peer->public_key[i]);
    // }
    // printf("%s\n", strlen(peer->public_key) > 20 ? "..." : "");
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
            printf("Updating existing peer: ID %u\n", peer->id);
            // Update existing peer
            list->peers[i] = *peer;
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

    printf("\n╔═════════════════════════════════════════════════════════╗\n");
    printf("║                PEER LIST SUMMARY                        ║\n");
    printf("╠═════════════════════════════════════════════════════════╣\n");

    // Print self information
    char self_ip_str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, list->peers[0].ip, self_ip_str, sizeof(self_ip_str));
    printf("║ Self ID: %-6" PRIu16 " %-15s:%-5" PRIu16 "          ║\n",
           list->self_id, self_ip_str, list->peers[0].port);

    char mcast_ip_str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, list->enchere_ip, mcast_ip_str, sizeof(mcast_ip_str));
    printf("║ Multicast: %-39s:%-5" PRIu16 "║\n", mcast_ip_str, list->enchere_port);

    printf("╠═════════════════════════════════════════════════════════╣\n");
    printf("║ Connected Peers: %-30zu         ║\n", list->count - 1); // Subtract self

    if (list->count > 1)
    {
        printf("╠═════════════════════════════════════════════════════════╣\n");
        printf("║ %-4s %-36s %-5s       ║\n", "ID", "IPv6 Address", "    Port");
        printf("╠═════════════════════════════════════════════════════════╣\n");

        for (size_t i = 1; i < list->count; i++)
        {
            char ip_str[INET6_ADDRSTRLEN];
            inet_ntop(AF_INET6, list->peers[i].ip, ip_str, sizeof(ip_str));
            printf("║ %-4" PRIu16 " %-36s %-5" PRIu16 "      ║\n",
                   list->peers[i].id, ip_str, list->peers[i].port);
        }
    }

    printf("╚═════════════════════════════════════════════════════════╝\n\n");
}

int peer_list_load(PeerList *list, message *msg)
{
    if (!list || !msg || msg->code != 7)
    {
        fprintf(stderr, "peer_list_load: Parametres invalides\n");
        return -1;
    }

    // Sauvegarde du pair local (soi-meme)
    uint16_t self_id = list->self_id;
    Peer self_peer;
    bool has_self = false;
    Peer *self = peer_list_find(list, self_id);
    if (self)
    {
        memcpy(&self_peer, self, sizeof(Peer));
        has_self = true;
    }

    // Reinitialisation de la liste
    list->count = 0;

    // Restauration du pair local si existant
    if (has_self)
    {
        peer_list_add(list, &self_peer);
    }

    // Met a jour les infos multicast
    memcpy(list->enchere_ip, msg->ip, 16);
    list->enchere_port = msg->port;

    // Parse les donnees binaires
    const char *ptr = msg->mess;
    size_t remaining = msg->lmess;
    // Ajuste pour correspondre a create_peer_list: ID(2) + IP(16) + PORT(2) + CLE(114)
    const size_t peer_entry_size = 2 + 16 + 2;
    // printf("Attempting to load %d peers, message size: %u, entry size: %u\n",
    //        msg->nb, (unsigned int)msg->lmess, (unsigned int)peer_entry_size);
    for (uint16_t i = 0; i < msg->nb && remaining >= peer_entry_size; i++)
    {
        Peer peer = {0};

        // 1. Lire ID (2 octets)
        peer.id = ntohs(*(uint16_t *)ptr);
        ptr += 2;
        remaining -= 2;

        // 2. Lire IP (16 octets)
        memcpy(peer.ip, ptr, 16);
        ptr += 16;
        remaining -= 16;

        // 3. Lire Port (2 octets)
        peer.port = ntohs(*(uint16_t *)ptr);
        ptr += 2;
        remaining -= 2;

        // 4. Lire Cle (114 octets)
        // memcpy(peer.public_key, ptr, 114);
        // ptr += 114;
        // remaining -= 114;

        // Ajoute le pair (sauf soi-meme)
        if (peer.id != self_id)
        {
            peer_list_add(list, &peer);
        }

        // printf("Loaded peer ID %d, remaining bytes: %zu\n", peer.id, remaining);
    }

    if (remaining != 0)
    {
        fprintf(stderr, "peer_list_load: Attention: %zu octets non lus\n", remaining);
        // Afficher les octets restants pour debug
        for (size_t i = 0; i < remaining; i++)
        {
            fprintf(stderr, "%02x ", (unsigned char)ptr[i]);
        }
        fprintf(stderr, "\n");
    }

    printf("Liste mise a jour: %zu pairs charges\n", list->count - (has_self ? 1 : 0));
    return 0;
}
