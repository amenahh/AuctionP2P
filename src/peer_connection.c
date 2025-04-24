#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <features.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <netinet/in.h>
#include "../utils/struct_mess.h"

//TODO:
/**
1- Finir les taches 
2- Factoriser le code
3- Ecrire le makefile
4- fix le bug de code 50 et 51
 */
/**
Rappel pour rejoindre/creer un reseau:
--Le pair P multidiffuse un message CODE = 3 (demande de rejoindre).
--I/ Option 1 : Si aucune rep après t2, il reessaie jusqu’a 3 fois.
-- Après 3 echecs, il considère qu’il n’y a pas de système actif → il se prepare a creer le système.

--II/Option 2 : Si des pairs repondent (EN UDP UNICAST A P avec msg : code =4, id, ip , port):
---1.Choisir un pair Q parmi les repondants et etablir connexion TCP avec Q.
---3. Envoyer un message CODE = 5 contenant : l'ID, IP, PORT, CLE publique a Q
---4. Q repond a P avec : Option 1 : (code =50 si id libre OU code=51 + nouvel ID si id non libre)
---5. Q  ensuite envoie un msg TCP a tous les pairs (code =6 + INFO =  ID | IP | PORT | CLE )
---6. Q envoie a P CODE = 7 | ID de q | IP de enchere | PORT de enchere | NB de pairs y compris P et Q| INFO de chaque pair= ID  IP  PORT  CLE
---7 Connexion TCP est fermee
*/
/**
Cmb de sockets differents?
1- Deux sockets udp pour recevoir les infos des adresses liaison et enchere
2- une socket tcp pour gerer les connexions entrantes (ecoute sur adresse perso) SERVEUR (quand qlq essaie de rejoindre le reseau)
3-Sockets TCP pour les connexions sortantes (dynamiques) creer a la demande  pour envoyer des
infos d'integration / partage de cles + A FERMER apres utilisation CLIENT
 */
#define MAX_PEERS 50
#define JOIN_TIMEOUT 10 // seconds
#define MAX_JOIN_ATTEMPTS 3
#define LIAISON_IP "ff15::1234" // all nodes on local netwrok
#define LIAISON_PORT 1234
#define ENCHERE_IP "ff15::1235" // All routers on local network
#define ENCHERE_PORT 12346

typedef struct
{
    uint16_t id;
    struct in6_addr ip; // adresse perso  IPv6 + port unique à chaque pair (TCP/UDP pour communications directes)
    uint16_t port;
    char public_key[114]; // ED25519 public key (113 bytes + null terminator)
    time_t last_seen;
} Peer;

/*
Pk un self-id ?
--S'identifier dans les messages qu'il envoie (pareil qd qlq envoie : sender_id champ doit etre remplie pour
savoir qui a envoyer le msg et donc il doit etre stocke qlq part) +pour les signatures */

typedef struct
{
    Peer peers[MAX_PEERS];
    int peer_count;
    uint16_t self_id;
    uint16_t liaison_ip[8]; // = LIAISON_IP
    uint16_t liaison_port;  // = LIAISON_PORT
    uint16_t enchere_ip[8]; // = ENCHERE_IP
    uint16_t enchere_port;  // = ENCHERE_PORT
} AuctionSystem;


// Fonction pour envoyer le message code=7 au nouveau pair P
void send_code7_to_new_peer(int tcp_sock, AuctionSystem *sys) {
    // Créer le message de base
    message code7_msg;
    memset(&code7_msg, 0, sizeof(message));
    code7_msg.code = 7;
    code7_msg.id = sys->self_id;
    
    // Copier les adresses d'enchères multicast
    memcpy(code7_msg.ip, sys->enchere_ip, sizeof(sys->enchere_ip));
    code7_msg.port = sys->enchere_port;
    
    // Nombre total de pairs (y compris le nouveau)
    code7_msg.nb = sys->peer_count + 1;
    
    // Convertir en buffer
    char buffer[sizeof(message)];
    int offset = struct2buf(code7_msg, buffer);
    
    // Ajouter les infos de chaque pair existant
    for (int i = 0; i < sys->peer_count; i++) {
        // ID
        uint16_t id_be = htons(sys->peers[i].id);
        memcpy(buffer + offset, &id_be, sizeof(uint16_t));
        offset += sizeof(uint16_t);
        
        // IP
        uint16_t ip_be[8];
        for (int j = 0; j < 8; j++) {
            ip_be[j] = htons(sys->peers[i].ip.s6_addr16[j]);
        }
        memcpy(buffer + offset, ip_be, sizeof(ip_be));
        offset += sizeof(ip_be);
        
        // Port
        uint16_t port_be = htons(sys->peers[i].port);
        memcpy(buffer + offset, &port_be, sizeof(uint16_t));
        offset += sizeof(uint16_t);
        
        // Clé publique (dans le projet simplifié, on met des 0)
        memset(buffer + offset, 0, 113);
        offset += 113;
    }
    
    // Envoyer le message complet
    if (send(tcp_sock, buffer, offset, 0) < 0) {
        perror("send code7");
    }
}

/* Fct du pair p qui recoit le code 7 avec les infos de tout le monde ...*/
void process_code7_message(AuctionSystem *sys, const message *msg) {
    // Store multicast address info
    memcpy(sys->enchere_ip, msg->ip, sizeof(msg->ip));
    sys->enchere_port = msg->port;

    // Process each peer info in the message
    const char *peer_data = msg->mess; // Peer info starts here
    int offset = 0;
    
    sys->peer_count = 0; // Reset peer count before adding new ones

    for (int i = 0; i < msg->nb; i++) {
        if (sys->peer_count >= MAX_PEERS) break;

        // Extract peer info (ID, IP, PORT, CLE)
        uint16_t id = ntohs(*(uint16_t*)(peer_data + offset));
        offset += sizeof(uint16_t);

        uint16_t ip[8];
        for (int j = 0; j < 8; j++) {
            ip[j] = ntohs(*(uint16_t*)(peer_data + offset));
            offset += sizeof(uint16_t);
        }

        uint16_t port = ntohs(*(uint16_t*)(peer_data + offset));
        offset += sizeof(uint16_t);

        char cle[114];
        memcpy(cle, peer_data + offset, 113);
        cle[113] = '\0';
        offset += 113;

        // Add to our peer list if not ourselves
        if (id != sys->self_id) {
            sys->peers[sys->peer_count].id = id;
            memcpy(&sys->peers[sys->peer_count].ip, ip, sizeof(ip));
            sys->peers[sys->peer_count].port = port;
            memcpy(sys->peers[sys->peer_count].public_key, cle, sizeof(cle));
            sys->peer_count++;
        }
    }
    printf("Updated peer list with %d peers\n", sys->peer_count);
}

// Fonction pour envoyer le message code=6 à tous les pairs existants
void send_code6_to_all_peers(AuctionSystem *sys, const message *peer_info) {
    for (int i = 0; i < sys->peer_count; i++) {
        // Ne pas s'envoyer le message à soi-même
        if (sys->peers[i].id == sys->self_id) continue;

        // Créer une socket TCP pour chaque pair
        int tcp_sock = socket(AF_INET6, SOCK_STREAM, 0);
        if (tcp_sock < 0) {
            perror("socket TCP for code6");
            continue;
        }

        // Préparer l'adresse du pair
        struct sockaddr_in6 peer_addr;
        memset(&peer_addr, 0, sizeof(peer_addr));
        peer_addr.sin6_family = AF_INET6;
        memcpy(&peer_addr.sin6_addr, &sys->peers[i].ip, sizeof(sys->peers[i].ip));
        peer_addr.sin6_port = htons(sys->peers[i].port);
        peer_addr.sin6_scope_id = if_nametoindex("eth0");

        // Se connecter au pair
        if (connect(tcp_sock, (struct sockaddr *)&peer_addr, sizeof(peer_addr)) < 0) {
            perror("connect TCP for code6");
            close(tcp_sock);
            continue;
        }

        // Créer le message code=6 avec les infos du nouveau pair
        message code6_msg;
        memset(&code6_msg, 0, sizeof(message));
        code6_msg.code = 6;
        code6_msg.id = peer_info->id;
        memcpy(code6_msg.ip, peer_info->ip, sizeof(peer_info->ip));
        code6_msg.port = peer_info->port;
        strncpy(code6_msg.cle, peer_info->cle, sizeof(code6_msg.cle));

        // Convertir en buffer et envoyer
        char buffer[sizeof(message)];
        struct2buf(code6_msg, buffer);
        
        if (send(tcp_sock, buffer, sizeof(buffer), 0) < 0) {
            perror("send code6");
        }

        close(tcp_sock);
    }
}


void init_auction_system(AuctionSystem *sys, uint16_t self_id)
{
    memset(sys, 0, sizeof(AuctionSystem));
    sys->self_id = self_id;

    struct ifaddrs *ifaddr, *ifa;
    if (getifaddrs(&ifaddr) == -1)
    {
        perror("getifaddrs failed");
        exit(EXIT_FAILURE);
    }

    int ip_found = 0;

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next)
    {
        if (ifa->ifa_addr == NULL || ifa->ifa_addr->sa_family != AF_INET6)
            continue;

        if (strcmp(ifa->ifa_name, "eth0") == 0)
        {
            struct sockaddr_in6 *addr = (struct sockaddr_in6 *)ifa->ifa_addr;
            sys->peers[0].ip = addr->sin6_addr;
            ip_found = 1;
            break;
        }
    }

    freeifaddrs(ifaddr);

    if (!ip_found)
    {
        fprintf(stderr, "Could not find IPv6 address for eth0\n");
        exit(EXIT_FAILURE);
    }

    sys->peers[0].id = self_id;
    sys->peers[0].port = 1234;
    sys->peer_count = 1;

    // Print IPv6 address
    char ip_str[INET6_ADDRSTRLEN];
    inet_ntop(AF_INET6, &sys->peers[0].ip, ip_str, sizeof(ip_str));
    printf("Initialized peer with IP: %s, Port: %d\n", ip_str, sys->peers[0].port);
}

// Process received peer list
void process_peer_list(AuctionSystem *sys, const message *peer_list)
{

    printf("Received peer list with %d peers\n", peer_list->nb);
    // Store multicast address
    memcpy(sys->enchere_ip, peer_list->ip, sizeof(peer_list->ip));
    sys->enchere_port = peer_list->port;

    // TODO: Process the list of peers contained in the message
    // This would involve parsing the concatenated peer info structures
    // and adding them to sys->peers array

    printf("Received network info with %d peers\n", peer_list->nb);
}

// Establish connection with an existing peer to join network
int establish_connection_with_peer(AuctionSystem *sys, int udp_sock, const message *peer_info) {
    printf("Establishing connection with peer %d\n", peer_info->id);

    /* 1. Create TCP socket with timeout */
    int tcp_sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (tcp_sock < 0) {
        perror("socket TCP creation failed");
        return -1;
    }

    // Set timeout for connection (5 seconds)
    struct timeval timeout = {5, 0};
    if (setsockopt(tcp_sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("setsockopt timeout failed");
        close(tcp_sock);
        return -1;
    }

    /* 2. Connect to the peer */
    struct sockaddr_in6 peer_addr = {0};
    peer_addr.sin6_family = AF_INET6;
    memcpy(&peer_addr.sin6_addr, peer_info->ip, sizeof(peer_info->ip));
    peer_addr.sin6_port = htons(peer_info->port);
    peer_addr.sin6_scope_id = if_nametoindex("eth0");

    if (connect(tcp_sock, (struct sockaddr *)&peer_addr, sizeof(peer_addr)) < 0) {
        perror("TCP connection failed");
        close(tcp_sock);
        return -1;
    }

    /* 3. Send our info (CODE=5) */
    message my_info = {0};
    my_info.code = 5;
    my_info.id = sys->self_id;
    memcpy(my_info.ip, &sys->peers[0].ip, sizeof(sys->peers[0].ip));
    my_info.port = sys->peers[0].port;
    memset(my_info.cle, 0, sizeof(my_info.cle)); // In secure version, use real key

    char info_buffer[sizeof(message)] = {0};
    struct2buf(my_info, info_buffer);

    if (send(tcp_sock, info_buffer, sizeof(info_buffer), 0) < 0) {
        perror("send CODE=5 failed");
        close(tcp_sock);
        return -1;
    }

    /* 4. Receive ID confirmation (CODE=50 or 51) */
    char resp_buffer[sizeof(message)] = {0};
    ssize_t len = recv(tcp_sock, resp_buffer, sizeof(resp_buffer), 0);
    if (len <= 0) {
        perror("recv ID confirmation failed");
        close(tcp_sock);
        return -1;
    }

    message response = buf2struct(resp_buffer);
    uint16_t assigned_id = sys->self_id;

    if (response.code == 51) { // ID changed
        assigned_id = response.id;
        printf("Assigned new ID: %d\n", assigned_id);
    } else if (response.code != 50) { // ID accepted
        fprintf(stderr, "Unexpected response code: %d\n", response.code);
        close(tcp_sock);
        return -1;
    }

    /* 5. Receive network info (CODE=7) */
    len = recv(tcp_sock, resp_buffer, sizeof(resp_buffer), 0);
    if (len <= 0) {
        perror("recv CODE=7 failed");
        close(tcp_sock);
        return -1;
    }

    message peer_list = buf2struct(resp_buffer);
    if (peer_list.code != 7) {
        fprintf(stderr, "Expected CODE=7, got %d\n", peer_list.code);
        close(tcp_sock);
        return -1;
    }

    /* 6. Process the peer list */
    process_code7_message(sys, &peer_list);

    /* 7. Update our own ID if it was changed */
    if (assigned_id != sys->self_id) {
        sys->self_id = assigned_id;
        sys->peers[0].id = assigned_id;
    }

    close(tcp_sock);
    return 0;
}
// int establish_connection_with_peer(AuctionSystem *sys, int sockfd, const message *peer_info)
// {
//     printf("Inside establish_connection_with_peer function\n");
//     /* On doit :
//     1- Etablir une connexion TCP avec le peer Q qui nous a avait envoye un message en UDP unicast
//     2- Envoyer un message CODE = 5 contenant :
//     ID, IP, PORT, CLE publique
//      */
//     /*Create TCP connection to the peer*/
//     int tcp_sock = socket(AF_INET6, SOCK_STREAM, 0);
//     if (tcp_sock < 0)
//     {
//         perror("socket TCP");
//         return -1;
//     }

//     /*On extrait les infos du pair (ip, port) pour savoir ou le contacter*/
//     struct sockaddr_in6 peer_addr;
//     memset(&peer_addr, 0, sizeof(peer_addr));
//     peer_addr.sin6_family = AF_INET6;
//     // memcpy(&peer_addr.sin6_addr, peer_info->ip, 16);
//     memset(&peer_addr.sin6_addr, 0, sizeof(peer_addr.sin6_addr));
//     memcpy(&peer_addr.sin6_addr.s6_addr, peer_info->ip, 16); // Explicitly copy to s6_addr
//     peer_addr.sin6_port = htons(peer_info->port);
//     peer_addr.sin6_scope_id = if_nametoindex("eth0");
//     if (connect(tcp_sock, (struct sockaddr *)&peer_addr, sizeof(peer_addr)) < 0)
//     {
//         printf("Failed to connect to peer\n");
//         perror("connect TCP");
//         close(tcp_sock);
//         return -1;
//     }

//     printf("About to send code 5\n");
//     // Send our info (code 5 message)
//     // uint16_t my_ip[8];                                                    // TODO: Get our actual IP
//     // message my_info = rejoindre_enchere_mess4(sys->self_id, sys->peers[0].ip, 1234); // Example port
//     message my_info = rejoindre_enchere_mess4_bis(sys->self_id, sys->peers[0].ip, sys->peers[0].port);
//     print_message(my_info);
//     char info_buffer[sizeof(message)];
//     struct2buf(my_info, info_buffer);
//     printf("info_buffer: %s\n", info_buffer);
//     if (send(tcp_sock, info_buffer, sizeof(info_buffer), 0) < 0)
//     {
//         perror("send peer info");
//         close(tcp_sock);
//         return -1;
//     }

//     // Wait for response (ID confirmation)
//     char resp_buffer[sizeof(message)];
//     ssize_t len = recv(tcp_sock, resp_buffer, sizeof(resp_buffer), 0);
//     if (len <= 0)
//     {
//         perror("recv ID confirmation");
//         close(tcp_sock);
//         return -1;
//     }

//     message response = buf2struct(resp_buffer);
//     if (response.code == 50)
//     { // ID accepted
//         printf("Joined network with ID %d\n", sys->self_id);
//     }
//     else if (response.code == 51)
//     { // ID changed
//         sys->self_id = response.id;
//         printf("Assigned new ID: %d\n", sys->self_id);
//     }
//     else
//     {
//         fprintf(stderr, "Unexpected response code: %d\n", response.code);
//         close(tcp_sock);
//         return -1;
//     }

//     // Receive full peer list and multicast info (code 7 message)
//     len = recv(tcp_sock, resp_buffer, sizeof(resp_buffer), 0);
//     if (len <= 0)
//     {
//         perror("recv peer list");
//         close(tcp_sock);
//         return -1;
//     }

//     message peer_list = buf2struct(resp_buffer);
//     if (peer_list.code != 7)
//     {
//         fprintf(stderr, "Expected peer list (code 7), got %d\n", peer_list.code);
//         close(tcp_sock);
//         return -1;
//     }

//     // Process peer list and update our system state
//     printf("Abou to call process_peer_list\n");
//     process_code7_message(sys, &peer_list);

//     close(tcp_sock);
//     return 0;
// }
int handle_peer_join(AuctionSystem *sys, int sockfd)
{
    message join_request = rejoindre_enchere_mess1();
    char buffer[sizeof(message)];

    // Set up proper multicast address
    struct sockaddr_in6 mcast_addr;
    memset(&mcast_addr, 0, sizeof(mcast_addr));
    mcast_addr.sin6_family = AF_INET6;
    inet_pton(AF_INET6, LIAISON_IP, &mcast_addr.sin6_addr); // convertit liaison_ip en binaire_+stocker
    mcast_addr.sin6_port = htons(LIAISON_PORT);
    // mcast_addr.sin6_scope_id = if_nametoindex("lo"); // For local testing

    // Try to join existing network (3 attempts)
    for (int attempt = 0; attempt < MAX_JOIN_ATTEMPTS; attempt++)
    {
        struct2buf(join_request, buffer);

        if (sendto(sockfd, buffer, sizeof(buffer), 0, (struct sockaddr *)&mcast_addr, sizeof(mcast_addr)) < 0)
        {
            perror("sendto join request");
            continue;
        }

        printf("Join request sent. Waiting for responses...\n");

        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(sockfd, &read_fds);

        struct timeval timeout = {JOIN_TIMEOUT, 0};
        int ready = select(sockfd + 1, &read_fds, NULL, NULL, &timeout);

        if (ready > 0)
        {
            /*J'ai recu normalement un message unicast udp des pairs*/
            struct sockaddr_in6 responder_addr;
            socklen_t addr_len = sizeof(responder_addr);
            char recv_buffer[sizeof(message)];

            ssize_t len = recvfrom(sockfd, recv_buffer, sizeof(recv_buffer), 0, (struct sockaddr *)&responder_addr, &addr_len);

            if (len > 0)
            {
                message response = buf2struct(recv_buffer);
                char ip_received_str[INET6_ADDRSTRLEN];
                inet_ntop(AF_INET6, response.ip, ip_received_str, sizeof(ip_received_str));
                printf("Received peer IP: %s\n", ip_received_str);
                print_message(response);
                if (response.code == 4)
                { // Peer info response

                    return establish_connection_with_peer(sys, sockfd, &response);
                }
            }
        }

        if (attempt < MAX_JOIN_ATTEMPTS - 1)
        {
            sleep(1); // Wait before retrying
        }
    }

    printf("No existing network found. Creating new network.\n");
    sys->peer_count = 1;
    return 0;
}

int create_udp_liaison_socket()
{
    int sock = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock < 0)
    {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    // A SUPP maybe Allow multiple binds to same port A SUPP MAYBE
    int reuse = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
    {
        perror("setsockopt SO_REUSEADDR failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    // Bind to any address : "jecoute les packets de toutes les interfaces mais seulement sur le port LIAISON_PORT"
    // TODO : A MODIFIER PSK JE PENSE QUE YA QUE INTEFRCAE ETH0 QUI EN VAUT LA PEINE
    struct sockaddr_in6 addr = {0};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(LIAISON_PORT);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("bind failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    /*Join multicast group- liaison adresse*/
    // Je veux écouter sur TOUTES mes interfaces réseau (WiFi, Ethernet, etc.), mais uniquement sur le port LIAISON_PORT"
    // structure pour le groupe multicast (adresse ip)
    struct ipv6_mreq mreq = {0};
    inet_pton(AF_INET6, LIAISON_IP, &mreq.ipv6mr_multiaddr);
    /*Quand des packets arrivent de LIAISON_IP, l'inteface qui va les intercepter est celle chosie par l'os - NI par defaut-*/
    /*mreq.ipv6mr_interface = 0; */
    mreq.ipv6mr_interface = if_nametoindex("eth0");
    // et vu que jecoute que les trucs qui retrent par le port liason , tu as interet a me es mettre dessys
    if (setsockopt(sock, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) /*ADD_MEMBERSHIP= que join_group*/
    {
        perror("setsockopt IPV6_ADD_MEMBERSHIP failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    // A SUPP : Enable multicast loopback -  si tenvoie un msg en multicast tu le recois
    int loop = 1;
    if (setsockopt(sock, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &loop, sizeof(loop)) < 0)
    {
        perror("setsockopt IPV6_MULTICAST_LOOP failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    return sock;
}

int create_tcp_listenning_socket(uint16_t port)
{
    int sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("TCP socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Allow multiple binds to the same port
    int reuse = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
    {
        perror("setsockopt SO_REUSEADDR failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    // Bind the socket to the specified port
    struct sockaddr_in6 addr = {0};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any; // Listen on all interfaces
    addr.sin6_port = htons(port);

    if (bind(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        perror("TCP bind failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    // Start listening for incoming connections
    if (listen(sock, 10) < 0)
    {
        perror("TCP listen failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    return sock;
}

typedef struct
{
    uint8_t code;
    uint16_t id;
} __attribute__((packed)) MessageCode51; // Pas de padding

typedef struct
{
    uint8_t code;
} __attribute__((packed)) MessageCode50; // Pas de padding

void send_code_50(int tcp_socket)
{
    MessageCode50 msg;
    msg.code = 50;
    send(tcp_socket, &msg, sizeof(msg), 0);
}
void send_code_51(int tcp_socket, uint16_t new_id)
{
    MessageCode51 msg;
    msg.code = 51;
    msg.id = htons(new_id);
    send(tcp_socket, &msg, sizeof(msg), 0);
}

uint16_t assign_random_id( AuctionSystem *sys)
{
    uint16_t id;
    int found;

    do
    {
        id = (rand() % 65535) + 1; // 1–65535
        found = 0;
        for (int i = 0; i < sys->peer_count; ++i)
        {
            if (sys->peers[i].id == id)
            {
                found = 1;
                break;
            }
        }
    } while (found);

    return id;
}

void handle_tcp_connection(int client_sock, AuctionSystem *sys)
{

    char resp_buffer[sizeof(message)];
    ssize_t len = recv(client_sock, resp_buffer, sizeof(resp_buffer), 0);

    if (len > 0)
    {
        message response = buf2struct(resp_buffer);
        // printf("Received TCP message: %.*s\n", (int)len, buffer);
        // Process the message or respond to the client
        // send(client_sock, "Message received", 16, 0);
        /*Je verifie si le code==5
        et je repond avec code=50 ou cod2=51 (+id)*/
        printf("HEREEEEE\n");
        print_message(response);
        bool found = false;
        printf("the peer count is : %d\n", sys->peer_count);
        for (int i = 0; i < sys->peer_count; i++)
        {
            if (sys->peers[i].id == response.id)
            {
                printf("the found id is %d\n and the response is is %d\n", sys->peers[i].id, response.id);
                found = true;
                break;
            }
        }
        if (!found)
        {
            printf("found is false\n");
            /* we send a structure that contains code 50 */
            send_code_50(client_sock);
            if (sys->peer_count < MAX_PEERS) {
                sys->peers[sys->peer_count].id = response.id;
                memcpy(&sys->peers[sys->peer_count].ip, response.ip, 16);
                sys->peers[sys->peer_count].port = response.port;
                sys->peer_count++;
            }
            
            // Informer tous les pairs existants
            send_code6_to_all_peers(sys, &response);
            
            // Envoyer les infos réseau au nouveau pair
            send_code7_to_new_peer(client_sock, sys);
        }
        else
        {
            /*We generate a new id that doesnt exceed 16 bytes*/
            printf("found is true\n");

            uint16_t new_id = assign_random_id(sys);
            send_code_51(client_sock, new_id);
            
            // Mettre à jour l'ID dans la réponse
            response.id = new_id;
            
            // Ajouter le nouveau pair à la liste
            if (sys->peer_count < MAX_PEERS) {
                sys->peers[sys->peer_count].id = new_id;
                memcpy(&sys->peers[sys->peer_count].ip, response.ip, 16);
                sys->peers[sys->peer_count].port = response.port;
                sys->peer_count++;
            }
            
            // Informer tous les pairs existants
            send_code6_to_all_peers(sys, &response);
            
            // Envoyer les infos réseau au nouveau pair
            send_code7_to_new_peer(client_sock, sys);
        }
    }
    else if (len == 0)
    {
        printf("Client disconnected\n");
    }
    else
    {
        perror("recv TCP");
    }
    close(client_sock);
}
int main()
{
    AuctionSystem sys;
    init_auction_system(&sys,assign_random_id(&sys)); // Random ID

    printf("the chosen one is : %d\n", sys.peers[0].id);
    // printf("the found id is %d\n and the response is is %d\n", sys->peers[i].id, response.id);



    int udp_sock = create_udp_liaison_socket();
    int tcp_sock = create_tcp_listenning_socket(1234); // TCP socket on port 1234

    if (udp_sock < 0 || tcp_sock < 0)
    {
        fprintf(stderr, "Failed to create sockets\n");
        return 1;
    }

    printf("Listening for UDP messages on port %d\n", LIAISON_PORT);
    printf("Listening for TCP connections on port %d\n", 1234);

    // Try to join existing network
    int join_status = handle_peer_join(&sys, udp_sock);

    if (join_status < 0)
    {
        fprintf(stderr, "Failed to join network\n");
        close(udp_sock);
        return 1;
    }

    // If we're the first peer, we need to listen for new peers
    // if (sys.peer_count == 1)
    // {
        printf("Acting as bootstrap peer. Waiting for others to join...\n");
        fd_set read_fds;
        int max_fd = (udp_sock > tcp_sock ? udp_sock : tcp_sock) + 1;

        // Main loop to handle incoming messages
        while (1)
        {
            FD_ZERO(&read_fds);
            FD_SET(udp_sock, &read_fds);
            FD_SET(tcp_sock, &read_fds);

            int ready = select(max_fd, &read_fds, NULL, NULL, NULL);
            if (ready < 0)
            {
                perror("select failed");
                break;
            }

            // Handle UDP messages
            if (FD_ISSET(udp_sock, &read_fds))
            {
                char buffer[sizeof(message)];
                struct sockaddr_in6 sender_addr;
                socklen_t addr_len = sizeof(sender_addr);

                ssize_t len = recvfrom(udp_sock, buffer, sizeof(buffer), 0,
                                       (struct sockaddr *)&sender_addr, &addr_len);
                if (len > 0)
                {
                    message received_msg = buf2struct(buffer);

                    // Handle join requests (CODE = 3)
                    if (received_msg.code == 3)
                    {
                        printf("Received join request from new peer\n");

                        // Prepare our info (CODE = 4)
                        message response = rejoindre_enchere_mess3_bis(
                            sys.self_id,
                            sys.peers[0].ip,  // Our IP
                            sys.peers[0].port // Our port
                        );

                        char response_buffer[sizeof(message)];
                        struct2buf(response, response_buffer);

                        // Send response directly to the new peer
                        /**A SUPPPPP */
                        char ip_str[INET6_ADDRSTRLEN];
                        inet_ntop(AF_INET6, &sys.peers[0].ip, ip_str, sizeof(ip_str));
                        printf("Sending IP to peer: %s\n", ip_str);

                        if (sendto(udp_sock, response_buffer, sizeof(response_buffer), 0,
                                   (struct sockaddr *)&sender_addr, addr_len) < 0)
                        {
                            perror("sendto response");
                        }
                    }
                }
            }

            // Handle TCP connections
            if (FD_ISSET(tcp_sock, &read_fds))
            {
                struct sockaddr_in6 client_addr;
                socklen_t addr_len = sizeof(client_addr);
                int client_sock = accept(tcp_sock, (struct sockaddr *)&client_addr, &addr_len);
                if (client_sock < 0)
                {
                    perror("accept failed");
                    continue;
                }

                printf("New TCP connection accepted\n");
                handle_tcp_connection(client_sock, &sys);
            }
        }
    // }

    close(udp_sock);
    close(tcp_sock);
    return 0;
}
