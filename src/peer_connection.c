#include <stdio.h>
#include <stdlib.h>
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


/**
Rappel pour rejoindre/creer un reseau:
--Le pair P multidiffuse un message CODE = 3 (demande de rejoindre).
-- Si aucune rep après t2, il reessaie jusqu’a 3 fois.
-- Après 3 echecs, il considère qu’il n’y a pas de système actif → il se prepare a creer le système.

-- Si des pairs repondent (EN UDP UNICAST A P!):
---Choisir un pair Q parmi les repondants.
---etablir une connexion TLS avec Q.
--- Envoyer un message CODE = 5 contenant :
ID, IP, PORT, CLE publique

--Gerer les reps de Q (CODE = 50 ou 51)
-- Q doit ensuite :
--Notifier les autres pairs (CODE = 6)
--Repondre a P avec la liste des pairs (CODE = 7) DSS
 */
/**
Cmb de sockets differents?
1- une socket udp pour recevoir les infos des adresses mutlicast encheres et liaison
2- une socket tcp pour gerer les connexions entrantes (ecoute sur adresse perso) SERVEUR
3-Sockets TCP pour les connexions sortantes (dynamiques) creer a la demande  pour envoyer des
infos d'integration / partage de cles + A FERMER apres utilisation CLIENT
 */
#define MAX_PEERS 50
#define JOIN_TIMEOUT 10 // seconds
#define MAX_JOIN_ATTEMPTS 3
// #define LIAISON_IP {0xff02, 0, 0, 0, 0, 0, 0, 0x1}  // Multicast link-local (fixe)
// Meilleures pratiques
#define LIAISON_IP "ff15::1234" // all nodes on local netwrok
#define ENCHERE_IP "ff15::1235" // All routers on local network
#define LIAISON_PORT 1234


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

// Initialize the auction system
// void init_auction_system(AuctionSystem *sys, uint16_t self_id)
// {
//     memset(sys, 0, sizeof(AuctionSystem));
//     sys->self_id = self_id;
//     /*option 1: On obtient l'adresse ip de l'interface ETH0 (ce quon va choisir)
//     option 2: on obtient les adresses ip de toutes les interfaces et on choisit une
//     ipv6 approprié (non loopback, lien-local ou globale)*/
//     /*On choisit l'option 1*/

//     // Obtenir l'adresse IPv6 de l'interface eth0
//     struct ifaddrs *ifaddr, *ifa;
//     if (getifaddrs(&ifaddr) == -1)
//     {
//         perror("getifaddrs failed");
//         exit(EXIT_FAILURE);
//     }

//     for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next)
//     {
//         if (ifa->ifa_addr == NULL || ifa->ifa_addr->sa_family != AF_INET6)
//             continue;

//         if (strcmp(ifa->ifa_name, "eth0") == 0)
//         {
//             struct sockaddr_in6 *eth0_addr = (struct sockaddr_in6 *)ifa->ifa_addr;
//             // memcpy(sys->peers[0].ip, eth0_addr->sin6_addr, sizeof(sys->peers[0].ip));
//             memcpy(&sys->peers[0].ip, &eth0_addr->sin6_addr, sizeof(struct in6_addr));

//             break;
//         }
//     }

//     freeifaddrs(ifaddr);

//     // Définir le port personnel
//     sys->peers[0].port = 1234; // Port 1234
//     sys->peers[0].id = self_id;
//     sys->peer_count = 1;

//     printf("Initialized peer with IP: ");
//     for (int i = 0; i < 8; i++)
//     {
//         printf("%x", ntohs(sys->peers[0].ip[i]));
//         if (i < 7)
//             printf(":");
//     }
//     printf(", Port: %d\n", sys->peers[0].port);
// }
void init_auction_system(AuctionSystem *sys, uint16_t self_id) {
    memset(sys, 0, sizeof(AuctionSystem));
    sys->self_id = self_id;

    struct ifaddrs *ifaddr, *ifa;
    if (getifaddrs(&ifaddr) == -1) {
        perror("getifaddrs failed");
        exit(EXIT_FAILURE);
    }

    int ip_found = 0;

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL || ifa->ifa_addr->sa_family != AF_INET6)
            continue;

        if (strcmp(ifa->ifa_name, "eth0") == 0) {
            struct sockaddr_in6 *addr = (struct sockaddr_in6 *)ifa->ifa_addr;
            sys->peers[0].ip = addr->sin6_addr;
            ip_found = 1;
            break;
        }
    }

    freeifaddrs(ifaddr);

    if (!ip_found) {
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
int establish_connection_with_peer(AuctionSystem *sys, int sockfd, const message *peer_info)
{
    printf("Inside establish_connection_with_peer function\n");
    /* On doit :
    1- Etablir une connexion TCP avec le peer Q qui nous a avait envoye un message en UDP unicast
    2- Envoyer un message CODE = 5 contenant :
    ID, IP, PORT, CLE publique
     */
    /*Create TCP connection to the peer*/
    int tcp_sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (tcp_sock < 0)
    {
        perror("socket TCP");
        return -1;
    }

    /*On extrait les infos du pair (ip, port) pour savoir ou le contacter*/
    struct sockaddr_in6 peer_addr;
    memset(&peer_addr, 0, sizeof(peer_addr));
    peer_addr.sin6_family = AF_INET6;
    // memcpy(&peer_addr.sin6_addr, peer_info->ip, 16);
    memset(&peer_addr.sin6_addr, 0, sizeof(peer_addr.sin6_addr));
    memcpy(&peer_addr.sin6_addr.s6_addr, peer_info->ip, 16);  // Explicitly copy to s6_addr
    peer_addr.sin6_port = htons(peer_info->port);
    peer_addr.sin6_scope_id = if_nametoindex("eth0");
    if (connect(tcp_sock, (struct sockaddr *)&peer_addr, sizeof(peer_addr)) < 0)
    {
        printf("Failed to connect to peer\n");
        perror("connect TCP");
        close(tcp_sock);
        return -1;
    }

    printf("About to send code 5\n");
    // Send our info (code 5 message)
    // uint16_t my_ip[8];                                                    // TODO: Get our actual IP
    // message my_info = rejoindre_enchere_mess4(sys->self_id, sys->peers[0].ip, 1234); // Example port
    message my_info = rejoindre_enchere_mess4_bis(sys->self_id, sys->peers[0].ip, sys->peers[0].port);
print_message(my_info);
    char info_buffer[sizeof(message)];
    struct2buf(my_info, info_buffer);
    printf("info_buffer: %s\n", info_buffer);
    if (send(tcp_sock, info_buffer, sizeof(info_buffer), 0) < 0)
    {
        perror("send peer info");
        close(tcp_sock);
        return -1;
    }

    // Wait for response (ID confirmation)
    char resp_buffer[sizeof(message)];
    ssize_t len = recv(tcp_sock, resp_buffer, sizeof(resp_buffer), 0);
    if (len <= 0)
    {
        perror("recv ID confirmation");
        close(tcp_sock);
        return -1;
    }

    message response = buf2struct(resp_buffer);
    if (response.code == 50)
    { // ID accepted
        printf("Joined network with ID %d\n", sys->self_id);
    }
    else if (response.code == 51)
    { // ID changed
        sys->self_id = response.id;
        printf("Assigned new ID: %d\n", sys->self_id);
    }
    else
    {
        fprintf(stderr, "Unexpected response code: %d\n", response.code);
        close(tcp_sock);
        return -1;
    }

    // Receive full peer list and multicast info (code 7 message)
    len = recv(tcp_sock, resp_buffer, sizeof(resp_buffer), 0);
    if (len <= 0)
    {
        perror("recv peer list");
        close(tcp_sock);
        return -1;
    }

    message peer_list = buf2struct(resp_buffer);
    if (peer_list.code != 7)
    {
        fprintf(stderr, "Expected peer list (code 7), got %d\n", peer_list.code);
        close(tcp_sock);
        return -1;
    }

    // Process peer list and update our system state
    printf("Abou to call process_peer_list\n");
    process_peer_list(sys, &peer_list);

    close(tcp_sock);
    return 0;
}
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

int create_udp_socket()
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

void check_socket_config(int sock)
{
    int loop;
    socklen_t len = sizeof(loop);
    getsockopt(sock, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &loop, &len);
    printf("Multicast loopback is %s\n", loop ? "ON" : "OFF");

    unsigned int ifindex;
    len = sizeof(ifindex);
    getsockopt(sock, IPPROTO_IPV6, IPV6_MULTICAST_IF, &ifindex, &len);
    printf("Multicast interface index: %u\n", ifindex);

    struct ipv6_mreq mreq;
    len = sizeof(mreq);
    if (getsockopt(sock, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &mreq, &len) == 0)
    {
        char addrstr[INET6_ADDRSTRLEN];
        inet_ntop(AF_INET6, &mreq.ipv6mr_multiaddr, addrstr, sizeof(addrstr));
        printf("Joined multicast group: %s on interface %u\n", addrstr, mreq.ipv6mr_interface);
    }
}

int create_tcp_socket(uint16_t port)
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
void handle_tcp_connection(int client_sock)
{
    char buffer[1024];
    ssize_t len = recv(client_sock, buffer, sizeof(buffer), 0);
    if (len > 0)
    {
        printf("Received TCP message: %.*s\n", (int)len, buffer);
        // Process the message or respond to the client
        send(client_sock, "Message received", 16, 0);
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
    init_auction_system(&sys, 1234 + rand() % 1000); // Random ID

    int udp_sock = create_udp_socket();
    int tcp_sock = create_tcp_socket(1234); // TCP socket on port 1234

    if (udp_sock < 0 || tcp_sock < 0)
    {
        fprintf(stderr, "Failed to create sockets\n");
        return 1;
    }

    printf("Listening for UDP messages on port %d\n", LIAISON_PORT);
    printf("Listening for TCP connections on port %d\n", 1234);

    // multicast_addr.sin6_scope_id = if_nametoindex("lo"); // For local testing bc it says:
    // "if you want to send packets to this multicast adress, you do it through loop back" interface
    // TODO: check wihich interfface is being actually used
    //   Use the correct multicast address and port
    //  uint16_t liaison_ip[8] = LIAISON_IP;
    //  memcpy(multicast_addr.sin6_addr.s6_addr, liaison_ip, 16);
    //  inet_pton(AF_INET6, LIAISON_IP, &multicast_addr.sin6_addr);
    //  multicast_addr.sin6_port = htons(LIAISON_PORT);

    // Try to join existing network
    int join_status = handle_peer_join(&sys, udp_sock);

    if (join_status < 0)
    {
        fprintf(stderr, "Failed to join network\n");
        close(udp_sock);
        return 1;
    }

    // If we're the first peer, we need to listen for new peers
    if (sys.peer_count == 1)
    {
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
                handle_tcp_connection(client_sock);
            }
        }
    }

    close(udp_sock);
    close(tcp_sock);
    return 0;
}
