#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>

#include "../utils/struct_mess.h"

// Une fonction struct -> buffer
int struct2buf(message m, char *buf)
{
    int index = 0;

    memcpy(buf + index, &m.code, sizeof(uint8_t));
    index += sizeof(uint8_t);

    memcpy(buf + index, &m.id, sizeof(uint16_t));
    index += sizeof(uint16_t);

    memcpy(buf + index, &m.lmess, sizeof(uint8_t));
    index += sizeof(uint8_t);

    memcpy(buf + index, &m.lsig, sizeof(uint8_t));
    index += sizeof(uint8_t);

    memcpy(buf + index, m.mess, strlen(m.mess) + 1); // Inclure le '\0'
    index += strlen(m.mess) + 1;

    memcpy(buf + index, m.sig, strlen(m.sig) + 1); // Inclure le '\0'
    index += strlen(m.sig) + 1;

    memcpy(buf + index, &m.nb, sizeof(uint16_t));
    index += sizeof(uint16_t);

    memcpy(buf + index, &m.numv, sizeof(uint32_t));
    index += sizeof(uint32_t);

    memcpy(buf + index, &m.prix, sizeof(uint32_t));
    index += sizeof(uint32_t);

    memcpy(buf + index, m.ip, sizeof(m.ip)); // Copier directement le tableau
    index += sizeof(m.ip);

    memcpy(buf + index, &m.port, sizeof(uint16_t));
    index += sizeof(uint16_t);

    memcpy(buf + index, m.cle, strlen(m.cle) + 1); // Inclure le '\0'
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
// Une fonction buffer -> struct
message buf2struct(char *buffer)
{
    message m;
    int index = 0;

    memcpy(&m.code, buffer + index, sizeof(uint8_t));
    index += sizeof(uint8_t);

    memcpy(&m.id, buffer + index, sizeof(uint16_t));
    index += sizeof(uint16_t);

    memcpy(&m.lmess, buffer + index, sizeof(uint8_t));
    index += sizeof(uint8_t);

    memcpy(&m.lsig, buffer + index, sizeof(uint8_t));
    index += sizeof(uint8_t);

    strcpy(m.mess, buffer + index); // Copier la chaîne avec le '\0'
    index += strlen(m.mess) + 1;

    strcpy(m.sig, buffer + index); // Copier la chaîne avec le '\0'
    index += strlen(m.sig) + 1;

    memcpy(&m.nb, buffer + index, sizeof(uint16_t));
    index += sizeof(uint16_t);

    memcpy(&m.numv, buffer + index, sizeof(uint32_t));
    index += sizeof(uint32_t);

    memcpy(&m.prix, buffer + index, sizeof(uint32_t));
    index += sizeof(uint32_t);

    memcpy(m.ip, buffer + index, sizeof(m.ip)); // Copier directement le tableau
    index += sizeof(m.ip);

    memcpy(&m.port, buffer + index, sizeof(uint16_t));
    index += sizeof(uint16_t);

    strcpy(m.cle, buffer + index); // Copier la chaîne avec le '\0'
    index += strlen(m.cle) + 1;

    return m;
}

// Étape 1 du processus de consensus
message processus_consensus_mess1(char *mess, char *sig, uint16_t id)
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

// Étape 4 du processus de consensus
// TODO: à revoir je crois j'ai pas capté cette partie
message processus_consensus_mess4(char *mess, char *sig, uint16_t nb)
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
int main()
{
    message m = processus_consensus_mess1("Hello", "Signature", 123);
    char buffer[sizeof(message)];
    struct2buf(m, buffer);
    message m2 = buf2struct(buffer);
    print_message(m2);
    return 0;
}