#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>

#include "../utils/messages.h"

// & processus de consensus
// Message envoyé par tous les pairs au superviseur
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
message *processus_consensus_mess4(uint16_t nb, char *mess, char *sig)
{
    int msg_index = 0;
    message *msgs = malloc(sizeof(message) * (nb + 1));
    initialize_message(&msgs[msg_index]);
    msgs[msg_index].code = 2;
    msgs[msg_index].id = 4; // TODO : l'identifiant du superviseur
    msgs[msg_index].nb = nb;
    msgs[msg_index].lmess = strlen(mess);
    msgs[msg_index].lsig = strlen(sig);
    strcpy(msgs[msg_index].mess, mess);
    strcpy(msgs[msg_index].sig, sig);
    msg_index++;
    if (nb <= 3)
    {
        for (int i = 0; i < nb; i++)
        {
            // TODO : Ici pour signature_individuelle on doit avoir un tableau avec tout les pairs, leurs id et signature
            msgs[msg_index] = signature_individuelle(5, "signature pairs");
            msg_index++;
        }
    }
    else
    {
        // TODO : à gérer plus tard > de 4 pairs
    }

    return msgs;
}

// Remplir une structure pour signature individuel
message signature_individuelle(uint16_t id, char *sig)
{
    message m;
    initialize_message(&m);
    m.id = id;
    strcpy(m.sig, sig);
    m.lsig = strlen(sig);

    return m;
}

message message_code_only(uint8_t code)
{
    message m;
    initialize_message(&m);
    m.code = 3;
    return m;
}

// & rejoindre une enchere
message rejoindre_enchere_mess1()
{
    return message_code_only(3);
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

message identifiant_valide()
{
    return message_code_only(50);
}

message identifiant_non_valide(uint16_t id)
{
    message m;
    initialize_message(&m);
    m.code = 51;
    m.id = id;

    return m;
}

message suffixe_info(uint16_t id, uint16_t ip[8], uint16_t port, char *cle)
{
    message m;
    initialize_message(&m);
    m.id = id;
    memcpy(m.ip, ip, sizeof(m.ip));
    m.port = port;
    strcpy(m.cle, cle);
    return m;
}

message rejoindre_enchere_mess4(uint16_t id, uint16_t ip[8], uint16_t port, char *cle)
{
    message m = suffixe_info(id, ip, port, cle);
    m.code = 5;

    return m;
}

message rejoindre_enchere_mess5(uint16_t id, uint16_t ip[8], uint16_t port, char *cle)
{
    message m = suffixe_info(id, ip, port, cle);
    m.code = 6;
    return m;
}

message *rejoindre_enchere_mess6(uint16_t id, uint16_t ip[8], uint16_t port, uint16_t nb)
{
    message *msgs = malloc(sizeof(message) * (nb + 1));
    if (msgs == NULL)
    {
        perror("malloc");
        return NULL;
    }
    for (int i = 0; i < nb + 1; i++)
    {
        initialize_message(&msgs[i]);
    }
    int index = 0;
    msgs[0].code = 7;
    msgs[0].id = id;
    memcpy(msgs[0].ip, ip, sizeof(msgs[0].ip));
    msgs[0].port = port;
    msgs[0].nb = nb;

    index++;

    while (index <= nb)
    {
        printf("Index : %d\n", index);
        message m = suffixe_info(index, (uint16_t[]){1, 1, 1, 1, 1, 1, 1, 1}, 23, "cle");
        msgs[index] = m;
        index++;
    }

    printf("Index : %d\n", index);

    return msgs;
}

// & éroulement d'une vente
message initier_vente(uint16_t id, uint32_t numv, uint32_t prix)
{
    message m;
    m.code = 8;
    m.id = id;
    m.numv = numv;
    m.prix = prix;

    return m;
}

message encherir_vente(uint16_t id, uint32_t numv, uint32_t prix)
{
    message m;
    m.code = 9;
    m.id = id;
    m.numv = numv;
    m.prix = prix;

    return m;
}

// TODO : revoir ça (page 7)
message encherir_superviseur(uint16_t id, uint32_t numv, uint32_t prix)
{
    message m;
    m.code = 10;
    m.id = id;
    m.numv = numv;
    m.prix = prix;

    return m;
}
