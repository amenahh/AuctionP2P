#include "../headers/struct_mess.h" 
#include "../headers/network.h"
#include "../headers/peers.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>


message create_join_request() {
    message m = {0};
    m.code = 3; // JOIN_REQUEST_CODE
    return m;
}

message create_peer_info_response(uint16_t id,  uint8_t ip[16], uint16_t port) {
    message m = {0};
    m.code = 4; // PEER_INFO_CODE
    m.id = id;
    memcpy(m.ip, ip, 16);
    m.port = port;
    return m;
}


message create_peer_info_broadcast(uint16_t id, uint8_t ip[16], uint16_t port, char *public_key) {
    message msg = {0};
    msg.code = 6; // PEER_INFO_BROADCAST_CODE
    msg.id = id;
    memcpy(msg.ip, ip, 16);
    msg.port = port;
    
    if (public_key) {
        strncpy(msg.cle, public_key, sizeof(msg.cle) - 1);
        msg.cle[sizeof(msg.cle) - 1] = '\0';
    }
    
    return msg;
}

message create_id_confirmation(uint16_t id) {
    message msg;
    
    // Initialize all fields to 0 or empty
    memset(&msg, 0, sizeof(message));
    
    // Set the required fields
    msg.code = 51;  // Confirmation code for new ID
    msg.id = id;    // The new ID to assign
    
    // All other fields can remain empty/zero as they're not used in this message type
    msg.lmess = 0;
    msg.lsig = 0;
    msg.mess[0] = '\0';
    msg.sig[0] = '\0';
    msg.nb = 0;
    msg.numv = 0;
    msg.prix = 0;
    memset(msg.ip, 0, sizeof(msg.ip));
    msg.port = 0;
    msg.cle[0] = '\0';
    
    return msg;
}
/**
Creer un message CODE 5  */
message create_peer_connection_request(uint16_t id, uint8_t ip[16], uint16_t port,  char *public_key) {
    message m = {0};
    
    // Set message code (5 for peer connection request)
    m.code = 5;
    
    // Set peer ID (2 bytes)
    m.id = id;
    
    // Set IP address (16 bytes)
    if (ip) {
        memcpy(m.ip, ip, 16);
    } else {
        memset(m.ip, 0, 16);
    }
    
    // Set port number (2 bytes)
    m.port = port;
    
    // Set public key (113 bytes + null terminator)
    if (public_key) {
        // Ensure we don't overflow the cle field (114 bytes total)
        size_t key_len = strlen(public_key);
        if (key_len >= sizeof(m.cle)) {
            key_len = sizeof(m.cle) - 1;
        }
        strncpy(m.cle, public_key, key_len);
        m.cle[key_len] = '\0'; // Ensure null termination
    } else {
        m.cle[0] = '\0'; // Empty key if none provided
    }
    
    // Other fields are zero-initialized by the {0} initializer
    return m;
}

int struct2buf(message m, char *buf)
{
    // & Pour les champs d'un octet pas nécessaire de mettre en big-endian
    int index = 0;
    // Code
    memcpy(buf + index, &m.code, sizeof(uint8_t));
    index += sizeof(uint8_t);
    // ID
    uint16_t id_be = htons(m.id);
    memcpy(buf + index, &id_be, sizeof(uint16_t));
    index += sizeof(uint16_t);
    // Longueur du message
    memcpy(buf + index, &m.lmess, sizeof(uint8_t));
    index += sizeof(uint8_t);
    // Longueur de la signature
    memcpy(buf + index, &m.lsig, sizeof(uint8_t));
    index += sizeof(uint8_t);
    // Message
    memcpy(buf + index, m.mess, strlen(m.mess) + 1);
    index += strlen(m.mess) + 1;
    // Signature
    memcpy(buf + index, m.sig, strlen(m.sig) + 1);
    index += strlen(m.sig) + 1;
    // Nombre de pairs (qui signe ou qui abandonne la vente)
    uint16_t nb_be = htons(m.nb);
    memcpy(buf + index, &nb_be, sizeof(uint16_t));
    index += sizeof(uint16_t);
    // Numéro de la vente
    uint32_t numv_be = htonl(m.numv);
    memcpy(buf + index, &numv_be, sizeof(uint32_t));
    index += sizeof(uint32_t);
    // Prix de la vente
    uint32_t prix_be = htonl(m.prix);
    memcpy(buf + index, &prix_be, sizeof(uint32_t));
    index += sizeof(uint32_t);
    // Adresse IP
    uint16_t ip_be[8];
    for (int i = 0; i < 8; i++)
    {
        ip_be[i] = htons(m.ip[i]);
    }
    memcpy(buf + index, ip_be, sizeof(ip_be));
    index += sizeof(ip_be);
    // Port
    uint16_t port_be = htons(m.port);
    memcpy(buf + index, &port_be, sizeof(uint16_t));
    index += sizeof(uint16_t);
    // Clé
    memcpy(buf + index, m.cle, strlen(m.cle) + 1);
    index += strlen(m.cle) + 1;

    return index;
}

void print_message(message m)
{
    printf("code: %d\n", m.code);
    printf("id: %d\n", m.id);
    printf("lmess: %d\n", m.lmess);
    printf("lsig: %d\n", m.lsig);
    printf("mess: %s\n", m.mess);
    printf("sig: %s\n", m.sig);
    printf("nb: %d\n", m.nb);
    printf("numv: %d\n", m.numv);
    printf("prix: %d\n", m.prix);
    for (int i = 0; i < 8; i++)
        printf("ip[%d]: %x\n", i, m.ip[i]);
    printf("port: %d\n", m.port);
    printf("cle: %s\n", m.cle);
}

void initialize_message(message *m)
{
    m->code = 0;
    m->id = 0;
    m->lmess = 0;
    m->lsig = 0;
    m->mess[0] = '\0';
    m->sig[0] = '\0';
    m->nb = 0;
    m->numv = 0;
    m->prix = 0;
    memset(m->ip, 0, sizeof(m->ip));
    m->port = 0;
    m->cle[0] = '\0';
}

message buf2struct(char *buffer)
{
    message m;
    int index = 0;

    memcpy(&m.code, buffer + index, sizeof(uint8_t));
    index += sizeof(uint8_t);

    uint16_t id_be;
    memcpy(&id_be, buffer + index, sizeof(uint16_t));
    m.id = ntohs(id_be); // Conversion en little-endian
    index += sizeof(uint16_t);

    memcpy(&m.lmess, buffer + index, sizeof(uint8_t));
    index += sizeof(uint8_t);

    memcpy(&m.lsig, buffer + index, sizeof(uint8_t));
    index += sizeof(uint8_t);

    strcpy(m.mess, buffer + index);
    index += strlen(m.mess) + 1;

    strcpy(m.sig, buffer + index);
    index += strlen(m.sig) + 1;

    uint16_t nb_le;
    memcpy(&nb_le, buffer + index, sizeof(uint16_t));
    m.nb = ntohs(nb_le);
    index += sizeof(uint16_t);

    uint32_t numv_le;
    memcpy(&numv_le, buffer + index, sizeof(uint32_t));
    m.numv = ntohl(numv_le);
    index += sizeof(uint32_t);

    uint32_t prix_le;
    memcpy(&prix_le, buffer + index, sizeof(uint32_t));
    m.prix = ntohl(prix_le);
    index += sizeof(uint32_t);

    uint16_t ip_le[8];
    memcpy(ip_le, buffer + index, sizeof(ip_le));
    for (int i = 0; i < 8; i++)
    {
        m.ip[i] = ntohs(ip_le[i]);
    }
    index += sizeof(m.ip);

    uint16_t port_le;
    memcpy(&port_le, buffer + index, sizeof(uint16_t));
    m.port = ntohs(port_le);
    index += sizeof(uint16_t);

    strcpy(m.cle, buffer + index);
    index += strlen(m.cle) + 1;

    return m;
}

message processus_consensus_mess1(uint16_t id, char *mess, char *sig)
{
    message m;
    initialize_message(&m);
    m.code = 1;
    m.id = id;
    m.lmess = strlen(mess);
    m.lsig = strlen(sig);
    strcpy(m.mess, mess);
    strcpy(m.sig, sig);

    return m;
}

// TODO: à revoir je crois j'ai pas capté cette partie, il faut concaténer d'autre message au message de base
message processus_consensus_mess4(uint16_t nb, char *mess, char *sig)
{
    message m;
    initialize_message(&m);
    m.code = 2;
    m.nb = nb;
    m.lmess = strlen(mess);
    m.lsig = strlen(sig);
    strcpy(m.mess, mess);
    strcpy(m.sig, sig);

    if (nb <= 3)
    {
    }
    else
    {
        m.code = 20;
    }

    return m;
}

message rejoindre_enchere_mess1()
{
    message m;
    initialize_message(&m);
    m.code = 3;
    return m;
}

message rejoindre_enchere_mess3(uint16_t id, uint16_t ip[8], uint16_t port)
{
    message m;
    initialize_message(&m);
    m.code = 4;
    m.id = id;
    memcpy(m.ip, ip, sizeof(m.ip));
    m.port = port;

    return m;
}
message rejoindre_enchere_mess3_bis(uint16_t id, struct in6_addr ip, uint16_t port) {
    message msg;
    memset(&msg, 0, sizeof(message));
    msg.code = 4;
    msg.id = id;
    memcpy(msg.ip, &ip, 16);
    msg.port = port;
    return msg;
}
message rejoindre_enchere_mess4_bis(uint16_t id, struct in6_addr ip, uint16_t port) {
    message msg;
    memset(&msg, 0, sizeof(message));
    msg.code = 5;
    msg.id = id;
    memcpy(msg.ip, &ip, 16);
    msg.port = port;
    return msg;
}


message rejoindre_enchere_mess4(uint16_t id, uint16_t ip[8], uint16_t port)
{
    message m;
    initialize_message(&m);
    m.code = 5;
    m.id = id;
    memcpy(m.ip, ip, sizeof(m.ip));
    m.port = port;

    return m;
}


