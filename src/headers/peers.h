// peer.h
#ifndef PEERS_H
#define PEERS_H

#include <stdint.h>
#include <netinet/in.h>
#include <time.h>
#include "./structs/peer.h"
#include "./structs/peerList.h"
#include "./structs/message.h"


void print_peer_list(const PeerList *list);
void print_peer_info( Peer *peer);
PeerList *peer_list_create(size_t initial_capacity);
void peer_list_destroy(PeerList *list);
int peer_list_add(PeerList *list,  Peer *peer);
int peer_list_remove(PeerList *list, uint16_t id);
Peer *peer_list_find(PeerList *list, uint16_t id);
int peer_list_load(PeerList *list, message *msg);
int peer_list_save( PeerList *list, message *msg);

#endif