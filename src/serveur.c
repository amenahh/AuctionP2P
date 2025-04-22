#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include "../utils/messages.h"
#include <string.h>
#include <arpa/inet.h>

#define SIZE 1500 // MTU

int serveur(int port)
{
    // Crée un client UDP
    // crée la socket
    // préparer l'adresse de reception

    int sock, res;
    sock = socket(PF_INET6, SOCK_DGRAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }
    printf("Création de la socket\n");
    struct sockaddr_in6 servadr;
    memset(&servadr, 0, sizeof(servadr));
    servadr.sin6_family = AF_INET6;
    servadr.sin6_addr = in6addr_any;
    servadr.sin6_port = htons(port);

    int optval = 0;
    int r = setsockopt(sock, IPPROTO_IPV6, IPV6_V6ONLY, &optval, sizeof(optval));
    if (r < 0)
        perror("erreur : IPv4 impossible");

    if (bind(sock, (struct sockaddr *)&servadr, sizeof(servadr)) < 0)
    {
        perror("bind");
        return 1;
    }
    printf("bind fait\n");
    struct sockaddr_in6 cliadr;
    socklen_t len = sizeof(cliadr);
    char buff[SIZE];
    int recu = recvfrom(sock, buff, SIZE, 0, (struct sockaddr *)&cliadr, &len);

    char client_ip[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, &(cliadr.sin6_addr), client_ip, INET6_ADDRSTRLEN);
    printf("Client connecté - IP: %s, Port: %d\n",
           client_ip,
           ntohs(cliadr.sin6_port));

    if (recu < 0)
    {
        perror("recvfrom");
        return 1;
    }

    message *m = buf2structs(buff, &res, recu);
    printf("Nb de structure reçu : %d \n", res);
    printf("Message reçu :\n");
    for (int i = 0; i < res; i++)
    {
        printf("\n***********************************\n");
        print_message(&m[i]);
    }
    printf("taille du message reçu : %d\n", recu);

    close(sock);
    return 0;
}

int main(int argc, char *argv[])
{
    if (argc < 1)
    {
        fprintf(stderr, "Usage : ./a.out <nom de domaine> <port>");
        return 1;
    }

    if (serveur(atoi(argv[1])) == 0)
    {
        printf("tout est ok\n");
        return 0;
    }
    else
    {
        perror("probleme");
        return 1;
    }
}