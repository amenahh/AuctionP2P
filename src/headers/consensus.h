#ifndef CONSENSUS_H
#define CONSENSUS_H

#include "peers.h"
#include "message.h"
#include "join_enchere.h"
#include "network.h"
#include "messages.h"
#include "peer.h"
#include <string.h>
#include <openssl/evp.h>
#include <message.h>
#include <messages.h>
#include <stdbool.h>


bool pas_encore_rep(int *tab,int id,ssize_t size);

int consensus(int udp_sock,message *m_pair_Q,int total_Peer);

#endif