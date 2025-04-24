// peer.h
#ifndef PEER_H
#define PEER_H

#include <stdint.h>
#include <netinet/in.h>
#include <time.h>

typedef struct {
    uint16_t id;
    uint8_t ip[16];  // IPv6 address
    uint16_t port;
    char public_key[114]; // ED25519 public key
    time_t last_seen;
} Peer;


#endif