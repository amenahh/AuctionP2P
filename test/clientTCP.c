#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <arpa/inet.h>
#include <net/if.h>
#include "../headers/messages.h"

#define ADDR "fe80::7e57:58ff:fe6d:fcbe"
#define PORT 9999
#define SIZE 1500 // MTU
#define NB 3

static message **build_messages(size_t *out_count)
{
    static uint8_t ip6[16] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
    char *cle = "L8xZqA7w4BdP1Nf6YeCtV0JMKh3RgU9XiOqEbW5v2mTLsnFdGrAyUkHZCXMp";
    char *sig = "YfZ2qMNsH39bKoA7tVXJgCRWi5mLupQDeFxP0YBnLrUSzTcO4jkdG1hvExMl3AwKaTBcfZNhxVqPdYoCR7MgLnJuKizWyxHsO80apXK5vGtEbJt2NYLQUmoi39HwFzVRqfSTkuMdIpWecAn47BOxs5yZLP2MgU1tdJKaxnhyFmq3ObRlCgzYijVwvxCmDZKq6olHpUJNb3E2xatPfM9guvKT7QsybchNAFLWo5EVXrqiYBzlSm1pGOjdMRfWUm";
    char *mess = "YfZ2qMNsH39bKoA7tVXJgCRWi5mLupQDeFxP0YBnLrUSzTcO4jkdG1hvExMl3AwKaTBcfZNhxVqPdYoCR7MgLnJuKizWyxHsO80apXK5vGtEbJt2NYLQUmoi39HwFzVRqfSTkuMdIpWecAn47BOxs5yZLP2MgU1tdJKaxnhyFmq3ObRlCgzYijVwvxCmDZKq6olHpUJNb3E2xatPfM9guvKT7QsybchNAFLWo5EVXrqiYBzlSm1pGOjdMRfWUm";
    uint16_t id = 65535;
    uint16_t port = 65535;
    uint32_t numv = 4294967295;
    uint32_t prix = 4294967295;
    int code = 14;
    // message **msgs = processus_consensus_mess4(NB, mess, sig);
    message **msgs = rejoindre_enchere_mess6(id, ip6, port, NB);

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

message *build_message()
{
    static uint8_t ip6[16] = {255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255};
    char *cle = "L8xZqA7w4BdP1Nf6YeCtV0JMKh3RgU9XiOqEbW5v2mTLsnFdGrAyUkHZCXMp";
    char *sig = "YfZ2qMNsH39bKoA7tVXJgCRWi5mLupQDeFxP0YBnLrUSzTcO4jkdG1hvExMl3AwKaTBcfZNhxVqPdYoCR7MgLnJuKizWyxHsO80apXK5vGtEbJt2NYLQUmoi39HwFzVRqfSTkuMdIpWecAn47BOxs5yZLP2MgU1tdJKaxnhyFmq3ObRlCgzYijVwvxCmDZKq6olHpUJNb3E2xatPfM9guvKT7QsybchNAFLWo5EVXrqiYBzlSm1pGOjdMRfWUm";
    uint16_t id = 65535;
    uint16_t port = 65535;
    uint32_t numv = 999;
    int prix = 52416;
    int code = 14;
    // message *m = rejoindre_enchere_mess5(id, ip6, port, cle);
    // message *m = initier_vente(id, numv, prix);
    message *m = encherir_vente(id, numv, prix);
    // message *m = finalisation_mess1(i/d, numv, prix);
    // message *m = finalisation_mess2(id,numv, prix);
    // message *m = quitter_enchere(id);
    // message *m = rejet_enchere(code,id, numv, prix);
    // message *m = disparition_superviseur(id, numv);
    // message *m = disparition_pair(id, 3);
    // encherir_superviseur(m);
    if (m == NULL)
    {
        return NULL;
    }
    printf("Message à envoyés : \n");
    print_message(m);

    return m;
}

int buffer_messages(message **m, char *buf, int count)
{
    int nbuf = structs2buf(m, count, buf);
    if (nbuf < 0)
    {
        fprintf(stderr, "Erreur de sérialisation (%d)\n", nbuf);
        free_messages(m, count);
        return -1;
    }

    return nbuf;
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

    // * Préparation du message :
    // message *m = build_message();
    // if (m == NULL)
    // {
    //     perror("build_message");
    //     close(sock);
    //     return 1;
    // }
    // int nbuf = struct2buf(m, buffer);
    // free_message(m);

    // * Plusieurs messages :
    size_t count;
    message **msgs = build_messages(&count);
    // 4) sérialisation
    int nbuf = buffer_messages(msgs, buffer, count);
    if (nbuf <= 0)
    {
        perror("struct2buf");
        return 1;
    }
    free_messages(msgs, count);

    printf("Buffer à envoyer (longueur %d):\n", nbuf);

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

    close(sock);
    return 0;
}

int main()
{
    return clientTCP();
}