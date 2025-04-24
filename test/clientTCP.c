#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <arpa/inet.h>
#include <net/if.h>
#include "../utils/messages.h"

#define ADDR "fe80::7e57:58ff:fe6d:fcbe"
#define PORT 9999
#define SIZE 1500 // MTU
#define NB 3

static message **build_messages(size_t *out_count)
{
    static uint8_t ip6[16] = {0xfd, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01};
    // message **msgs = processus_consensus_mess4(3, "TT", "SIG");
    message**msgs = rejoindre_enchere_mess6(1, ip6, 344, NB);
    if (!msgs)
    {
        perror("rejoindre_enchere_mess4");
        exit(EXIT_FAILURE);
    }

    // Définir le nombre de messages (NB + 1 pour le message principal)
    *out_count = NB + 1;

    printf("Messages générés :\n");
    for (size_t i = 0; i < *out_count; i++)
    {
        printf("Message %zu : \n", i);
        print_message(msgs[i]);
    }
    return msgs;
}

int clientTCP()
{
    int sock;
    struct sockaddr_in6 adr; // adresse du destinataire (serveur)
    int c, s, rr;            // récupération connect, send et recv
    char buffer[SIZE];
    int total = 0;

    sock = socket(PF_INET6, SOCK_STREAM, 0);

    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    memset(&adr, 0, sizeof(adr));
    adr.sin6_family = AF_INET6;
    adr.sin6_port = htons(PORT);
    adr.sin6_scope_id = if_nametoindex("eth0");
    inet_pton(AF_INET6, ADDR, &adr.sin6_addr);

    printf("Connexion au serveur en cours...\n");
    c = connect(sock, (struct sockaddr *)&adr, sizeof(adr));
    if (c < 0)
    {
        perror("connect");
        return 1;
    }

    printf("Connexion au serveur réussi!\n");

    // Préparation du message :
    size_t count;
    message **msgs = build_messages(&count);
    // 4) sérialisation
    int nbuf = structs2buf(msgs, (int)count, buffer);
    if (nbuf < 0)
    {
        fprintf(stderr, "Erreur de sérialisation (%d)\n", nbuf);
        free(msgs);
        close(sock);
        return 1;
    }

    printf("Buffer à envoyer (longueur %d):\n", nbuf);
    printf("Derniers octets: %02X %02X\n", (unsigned char)buffer[nbuf - 2], (unsigned char)buffer[nbuf - 1]);

    printf("Le buffer à envoyer : %s\n", buffer);
    while (total < nbuf)
    {
        printf("Message en cours d'acheminement...\n");
        s = send(sock, buffer + total, nbuf - total, 0);
        if (s < 0)
        {
            close(sock);
            perror("send");
            return 1;
        }
        total += s;
    }

    printf("Message envoyé avec succes.\n");

    memset(buffer, 0, sizeof(buffer));

    total = 0;
    while (1)
    {

        rr = recv(sock, buffer + total, SIZE - total - 1, 0);
        if (rr < 0)
        {
            perror("recv");
            close(sock);
            return 1;
        }
        total += rr;
        buffer[total] = '\0';

        if (strstr(buffer, "\r\n") != NULL)
            break;
    }

    printf("Message reçu : %s\n", buffer);

    free_messages(msgs, count);
    close(sock);
    return 0;
}

int main()
{
    return clientTCP();
}