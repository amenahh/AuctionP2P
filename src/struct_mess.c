#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <arpa/inet.h>

#include "../utils/struct_mess.h"

int struct2buf(message m, char *buf)
{
    if (buf == NULL)
        return -1;

    // Vérifier la taille des champs avant copie
    if (m.lmess >= MESS_SIZE || m.lsig >= SIG_SIZE)
    {
        return -1;
    }

    // & Pour les champs d'un octet pas nécessaire de mettre en big-endian
    memset(buf, 0, MESS_SIZE);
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

void print_message(message *msg)
{
    printf("+----------------------+-----------------------------------------+\n");
    printf("| Field                | Value                                   |\n");
    printf("+----------------------+-----------------------------------------+\n");

    // Affiche le code seulement s'il n'est pas 0
    if (msg->code != 0)
        printf("| code                 | %-39u |\n", msg->code);

    // Affiche l'ID seulement s'il n'est pas 0
    if (msg->id != 0)
        printf("| id                   | %-39u |\n", msg->id);

    // Affiche lmess et le message seulement si lmess n'est pas 0
    if (msg->lmess != 0)
    {
        printf("| lmess                | %-39u |\n", msg->lmess);

        // Affiche le message avec une terminaison correcte
        char mess_display[MESS_SIZE + 1];
        strncpy(mess_display, msg->mess, msg->lmess);
        mess_display[msg->lmess] = '\0';
        printf("| mess                 | %-39.39s |\n", mess_display);
    }

    // Affiche lsig et la signature seulement si lsig n'est pas 0
    if (msg->lsig != 0)
    {
        printf("| lsig                 | %-39u |\n", msg->lsig);

        // Affiche la signature avec une terminaison correcte
        char sig_display[SIG_SIZE + 1];
        strncpy(sig_display, msg->sig, msg->lsig);
        sig_display[msg->lsig] = '\0';
        printf("| sig                  | %-39.39s |\n", sig_display);
    }

    // Affiche nb seulement s'il n'est pas 0
    if (msg->nb != 0)
        printf("| nb                   | %-39u |\n", msg->nb);

    // Affiche numv seulement s'il n'est pas 0
    if (msg->numv != 0)
        printf("| numv                 | %-39u |\n", msg->numv);

    // Affiche prix seulement s'il n'est pas 0
    if (msg->prix != 0)
        printf("| prix                 | %-39u |\n", msg->prix);

    // Vérifie si l'adresse IP n'est pas composée que de 0
    int ip_is_zero = 1;
    for (int i = 0; i < 8; i++)
    {
        if (msg->ip[i] != 0)
        {
            ip_is_zero = 0;
            break;
        }
    }

    // Affiche l'adresse IP seulement si elle n'est pas composée que de zéros
    if (!ip_is_zero)
    {
        char ip_str[40];
        snprintf(ip_str, sizeof(ip_str), "%04x:%04x:%04x:%04x:%04x:%04x:%04x:%04x",
                 msg->ip[0], msg->ip[1], msg->ip[2], msg->ip[3],
                 msg->ip[4], msg->ip[5], msg->ip[6], msg->ip[7]);
        printf("| ip                   | %-39s |\n", ip_str);
    }

    // Affiche le port seulement s'il n'est pas 0
    if (msg->port != 0)
        printf("| port                 | %-39u |\n", msg->port);

    // Affiche la clé seulement si elle n'est pas vide
    if (msg->cle[0] != '\0')
        printf("| cle                  | %-39.39s |\n", msg->cle);

    printf("+----------------------+-----------------------------------------+\n");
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

message buf2struct(char *buffer, int *len)
{
    message m;
    *len = 0;

    memcpy(&m.code, buffer + *len, sizeof(uint8_t));
    *len += sizeof(uint8_t);

    uint16_t id_be;
    memcpy(&id_be, buffer + *len, sizeof(uint16_t));
    m.id = ntohs(id_be); // Conversion en little-endian
    *len += sizeof(uint16_t);

    memcpy(&m.lmess, buffer + *len, sizeof(uint8_t));
    *len += sizeof(uint8_t);

    memcpy(&m.lsig, buffer + *len, sizeof(uint8_t));
    *len += sizeof(uint8_t);

    strcpy(m.mess, buffer + *len);
    *len += strlen(m.mess) + 1;

    strcpy(m.sig, buffer + *len);
    *len += strlen(m.sig) + 1;

    uint16_t nb_le;
    memcpy(&nb_le, buffer + *len, sizeof(uint16_t));
    m.nb = ntohs(nb_le);
    *len += sizeof(uint16_t);

    uint32_t numv_le;
    memcpy(&numv_le, buffer + *len, sizeof(uint32_t));
    m.numv = ntohl(numv_le);
    *len += sizeof(uint32_t);

    uint32_t prix_le;
    memcpy(&prix_le, buffer + *len, sizeof(uint32_t));
    m.prix = ntohl(prix_le);
    *len += sizeof(uint32_t);

    uint16_t ip_le[8];
    memcpy(ip_le, buffer + *len, sizeof(ip_le));
    for (int i = 0; i < 8; i++)
    {
        m.ip[i] = ntohs(ip_le[i]);
    }
    *len += sizeof(m.ip);

    uint16_t port_le;
    memcpy(&port_le, buffer + *len, sizeof(uint16_t));
    m.port = ntohs(port_le);
    *len += sizeof(uint16_t);

    strcpy(m.cle, buffer + *len);
    *len += strlen(m.cle) + 1;

    return m;
}

int structs2buf(message *msgs, int count, char *buffer)
{
    int total_size = 0;

    for (int i = 0; i < count; i++)
    {

        printf("count : %d, total_size : %d, sizeof(message) : %ld\n", count, total_size, sizeof(msgs[i]));
        if (total_size + sizeof(msgs[i]) > MTU)
        {
            fprintf(stderr, "Erreur: le buffer est trop petit pour contenir tous les messages\n");
            return -1;
        }

        int msg_size = struct2buf(msgs[i], buffer + total_size);

        if (msg_size <= 0)
        {
            return -1; // Erreur de sérialisation
        }

        total_size += msg_size;
    }
    printf("total_size : %d\n", total_size);

    return total_size;
}

message *buf2structs(char *buffer, int *count, int lenbuffer)
{
    *count = 0;
    int index = 0;
    int buffer_len = lenbuffer;
    int capacity = 4; // Commence petit, double si besoin
    message *msgs = malloc(capacity * sizeof(message));
    if (!msgs)
        return NULL;

    while (index < buffer_len)
    {
        if (*count >= capacity)
        {
            capacity *= 2;
            message *tmp = realloc(msgs, capacity * sizeof(message));
            if (!tmp)
            {
                free(msgs);
                return NULL;
            }
            msgs = tmp;
        }
        initialize_message(&msgs[*count]);
        int read;
        msgs[*count] = buf2struct(buffer + index, &read);

        if (read <= 0)
            break;

        index += read;
        (*count)++;
    }
    if (*count > 0)
    {
        message *tmp = realloc(msgs, (*count) * sizeof(message));
        if (tmp)
            msgs = tmp;
    }
    return msgs;
}