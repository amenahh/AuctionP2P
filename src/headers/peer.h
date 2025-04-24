// peer.h
#ifndef PEER_H
#define PEER_H

#include <stdint.h>
#include <netinet/in.h>
#include <time.h>
#include "struct_mess.h"

typedef struct {
    uint16_t id;
    uint8_t ip[16];  // IPv6 address
    uint16_t port;
    char public_key[114]; // ED25519 public key
    time_t last_seen;
} Peer;

typedef struct {
    Peer *peers;
    size_t capacity;
    size_t count;
    uint16_t self_id;
    uint8_t enchere_ip[16];
    uint16_t enchere_port;
} PeerList;

PeerList *peer_list_create(size_t initial_capacity);
void peer_list_destroy(PeerList *list);
int peer_list_add(PeerList *list,  Peer *peer);
int peer_list_remove(PeerList *list, uint16_t id);
Peer *peer_list_find(PeerList *list, uint16_t id);
int peer_list_load(PeerList *list, message *msg);
int peer_list_save( PeerList *list, message *msg);

#endif