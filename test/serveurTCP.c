#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <arpa/inet.h>
#include "../headers/messages.h"

#define PORT 9999
#define SIZE 1500 // MTU
#define ARG_MAX (1024 * 1024)

int recv_messages(int sockclient, char *buffer, int total, int sock, int r)
{
    while (1)
    {
        printf("Réception du message en cours...\n");
        r = recv(sockclient, buffer + total, ARG_MAX - total - 1, 0);

        if (r < 0)
        {
            perror("recv");
            close(sock);
            close(sockclient);
            return 1;
        }

        if (r == 0)
        {
            printf("Client déconnecté\n");
            break; // Sortir de la boucle si le client se déconnecte
        }

        total += r;
        buffer[total] = '\0';

        printf("Reçu %d octets, total %d octets\n", r, total);

        // Afficher les premiers octets reçus pour le debugging
        printf("Début du buffer: ");
        for (int i = 0; i < (total < 10 ? total : 10); i++)
        {
            printf("%02X ", (unsigned char)buffer[i]);
        }
        printf("\n");

        if (total >= 2 && buffer[total - 2] == '\r' && buffer[total - 1] == '\n')
        {
            printf("Séquence \\r\\n détectée, sortie de la boucle\n");
            break;
        }

        // Éviter un dépassement de buffer
        if (total >= ARG_MAX - 2)
        {
            fprintf(stderr, "Message trop long, buffer plein\n");
            close(sock);
            close(sockclient);
            return 1;
        }
    }
    int res;

    message **m = buf2structs(buffer, &res, total);
    printf("Nb de structure reçu : %d \n", res);
    printf("Message reçu :\n");
    for (int i = 0; i < res; i++)
    {
        printf("\n***********************************\n");
        print_message(m[i]);
    }
    printf("taille du message reçu : %d\n", total);

    free_messages(m, res);
    return 0;
}

int recv_message(int sockclient, char *buffer, int total, int sock, int r)
{
    while (1)
    {
        printf("Réception du message en cours...\n");
        r = recv(sockclient, buffer + total, ARG_MAX - total - 1, 0);

        if (r < 0)
        {
            perror("recv");
            close(sock);
            close(sockclient);
            return 1;
        }

        if (r == 0)
        {
            printf("Client déconnecté\n");
            break; // Sortir de la boucle si le client se déconnecte
        }

        total += r;
        buffer[total] = '\0';

        printf("Reçu %d octets, total %d octets\n", r, total);

        // Afficher les premiers octets reçus pour le debugging
        printf("Début du buffer: ");
        for (int i = 0; i < (total < 10 ? total : 10); i++)
        {
            printf("%02X ", (unsigned char)buffer[i]);
        }
        printf("\n");

        if (total >= 2 && buffer[total - 2] == '\r' && buffer[total - 1] == '\n')
        {
            printf("Séquence \\r\\n détectée, sortie de la boucle\n");
            break;
        }

        // Éviter un dépassement de buffer
        if (total >= ARG_MAX - 2)
        {
            fprintf(stderr, "Message trop long, buffer plein\n");
            close(sock);
            close(sockclient);
            return 1;
        }
    }

    int res;

    printf("Message reçu sous forme de buffer:\n%s\n", buffer);
    message *m = buf2struct(buffer, &res);
    printf("Taille de la structure construite : %d \n", res);
    printf("Message reçu :\n");
    print_message(m);
    printf("taille du message reçu : %d\n", total);

    free_message(m);
    return 0;
}

int serveurTCP()
{
    int sock;
    int b=0, sockclient, l, r=0, s;
    struct sockaddr_in6 adr;
    int total = 0;
    char buffer[ARG_MAX];
    memset(buffer, 0, ARG_MAX);

    sock = socket(PF_INET6, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    int yes = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) < 0)
    {
        perror("setsockopt SO_REUSEADDR");
        close(sock);
        return 1;
    }

    memset(&adr, 0, sizeof(adr));
    adr.sin6_family = AF_INET6;
    adr.sin6_port = htons(PORT);
    adr.sin6_addr = in6addr_any;

    b = bind(sock, (struct sockaddr *)&adr, sizeof(adr));
    if (b < 0)
    {
        perror("bind");
        close(sock);
        return 1;
    }

    l = listen(sock, 0);
    if (l < 0)
    {
        perror("listen");
        close(sock);
        return 1;
    }
    sockclient = accept(sock, NULL, NULL);
    if (sockclient < 0)
    {
        perror("accept");
        close(sock);
        return 1;
    }

    printf("Connexion du client réussie.\n");

    recv_messages(sockclient, buffer, total, sock, r);

    // recv_message(sockclient, buffer, total, sock, r);


    memset(buffer, 0, sizeof(buffer));
    sprintf(buffer, "Bien reçu!\r\n");
    int len = strlen(buffer);

    printf("Message à envoyé : %s\n", buffer);
    total = 0;
    s = 0;
    while (total < len)
    {
        printf("Message en cours d'acheminement...\n");
        s = send(sockclient, buffer + total, len - total, 0);
        if (s < 0)
        {
            close(sock);
            close(sockclient);
            perror("send");
            return 1;
        }
        total += s;
    }

    printf("Message envoyé avec succés\n");

    close(sock);
    close(sockclient);
    return 1;
}

int main()
{
    return serveurTCP();
}