#ifndef CONSENSUS_H
#define CONSENSUS_H

#include "peers.h"
#include "message.h"
#include "join.h"
#include "network.h"
#include "messages.h"
#include "peer.h"
#include <string.h>
#include <openssl/evp.h>
#include <message.h>
#include <messages.h>
#include <stdbool.h>

bool pas_encore_rep(int *tab,int id,ssize_t size);
bool update_reponse(message *m_superviseur,message *recu,Peer *ont_rep,int *rep_cmp);
struct sockaddr_in6 initialise_addr(Peer p);
int relance(int udp_sock,message *m,Peer p,message *recu);
void section_g(int udp_sock,Peer *doit_rep,int pas_rep_cmp,Peer *ont_rep,int *rep_cmp,message *a_envoyer, Peer *disparus,int *dispa_cmp);
// int consensus(int udp_sock,message *m_pair_Q,int total_Peer,PeerList *l);
int consensus(int udp_sock, message **m_pair_Q,int nb_mess, int total_Peer,PeerList *peers);
#endif