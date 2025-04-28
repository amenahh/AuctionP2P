#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <arpa/inet.h>
#include "../headers/messages.h"

#define SIZE 1500 // MTU
#define NB 3
// #define ADDR "fdc7:9dd5:2c66:be86:4849:43ff:fe49:79bf"
#define ADDR "fe80::7e57:58ff:fe6d:fcbe"
#define PORT 9999

// construit et renvoie le tableau de messages à envoyer
static message **build_messages(size_t *out_count)
{
    static uint8_t ip6[16] = {0xfd, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01};
    message **msgs = processus_consensus_mess4(3, "TT", "SIG");
    // message**msgs = rejoindre_enchere_mess6(1, ip6, 344, NB);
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

int client()
{
    printf("Taille de la structure %ld \n", sizeof(message));

    int sock = socket(PF_INET6, SOCK_DGRAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }
    struct sockaddr_in6 server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin6_family = AF_INET6;
    server_addr.sin6_port = htons(PORT);
    if (inet_pton(AF_INET6, ADDR, &server_addr.sin6_addr) < 0)
    {
        perror("inet_pton");
        close(sock);
        return 1;
    }

    // 3) préparation des messages
    size_t count;
    message **msgs = build_messages(&count);
    // 4) sérialisation
    char buffer[SIZE];
    int nbuf = structs2buf(msgs, (int)count, buffer);
    if (nbuf < 0)
    {
        fprintf(stderr, "Erreur de sérialisation (%d)\n", nbuf);
        free(msgs);
        close(sock);
        return 1;
    }

    printf("Taille du buffer à envoyé : %d\n", nbuf);

    // 5) envoi
    if (sendto(sock, buffer, nbuf, 0, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("sendto");
        free(msgs);
        close(sock);
        return 1;
    }

    // cleanup
    free_messages(msgs, count);
    close(sock);
    return 0;
}

int main(int argc, char *argv[])
{
    return client();
}