#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <time.h>

#include <net/if.h>
#include "../utils/struct_mess.h"

#define PORT 12348


/**
Rappel pour rejoindre/creer un reseau:
--Le pair P multidiffuse un message CODE = 3 (demande de rejoindre).
-- Si aucune rep après t2, il reessaie jusqu’a 3 fois.
-- Après 3 echecs, il considère qu’il n’y a pas de système actif → il se prepare a creer le système.

-- Si des pairs repondent :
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
2- une socket tcp pour gerer les connexions entrantes (ecoute sur adresse perso)
3-Sockets TCP pour les connexions sortantes (dynamiques) creer a la demande  pour envoyer des
infos d'integration / partage de cles + A FERMER apres utilisation   
 */
#define MAX_PEERS 50
#define JOIN_TIMEOUT 10 // seconds
#define MAX_JOIN_ATTEMPTS 3
// #define LIAISON_IP {0xff02, 0, 0, 0, 0, 0, 0, 0x1}  // Multicast link-local (fixe)
// Meilleures pratiques
#define LIAISON_IP "ff15::1234"   // all nodes on local netwrok
#define ENCHERE_IP "ff15::1235"   //All routers on local network
#define LIAISON_PORT 12345

// #define ENCHERE_IP {0xff0e, 0, 0, 0, 0, 0, 0, 0x1}  // Multicast global (fixe)
#define ENCHERE_PORT 12346

typedef struct {
    uint16_t id;
    uint16_t ip[8]; // adresse perso  IPv6 + port unique à chaque pair (TCP/UDP pour communications directes)
    uint16_t port;
    char public_key[114]; // ED25519 public key (113 bytes + null terminator)
    time_t last_seen;
} Peer;

/*
Pk un self-id ?
--S'identifier dans les messages qu'il envoie (pareil qd qlq envoie : sender_id champ doit etre remplie pour 
savoir qui a envoyer le msg et donc il doit etre stocke qlq part) +pour les signatures */

typedef struct {
    Peer peers[MAX_PEERS];
    int peer_count;
    uint16_t self_id;
    uint16_t liaison_ip[8];    // = LIAISON_IP
    uint16_t liaison_port;     // = LIAISON_PORT
    uint16_t enchere_ip[8];    // = ENCHERE_IP 
    uint16_t enchere_port;     // = ENCHERE_PORT
} AuctionSystem;

// Initialize the auction system
void init_auction_system(AuctionSystem *sys, uint16_t self_id) {
    memset(sys, 0, sizeof(AuctionSystem));
    sys->self_id = self_id;
    sys->peer_count = 0;
}

// Process received peer list
void process_peer_list(AuctionSystem *sys, const message *peer_list) {
    // Store multicast address
    memcpy(sys->enchere_ip, peer_list->ip, sizeof(peer_list->ip));
    sys->enchere_port = peer_list->port;
    
    // TODO: Process the list of peers contained in the message
    // This would involve parsing the concatenated peer info structures
    // and adding them to sys->peers array
    
    printf("Received network info with %d peers\n", peer_list->nb);
}



// Establish connection with an existing peer to join network
int establish_connection_with_peer(AuctionSystem *sys, int sockfd, const message *peer_info) {
    // Create TCP connection to the peer
    int tcp_sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (tcp_sock < 0) {
        perror("socket TCP");
        return -1;
    }
    
    struct sockaddr_in6 peer_addr;
    memset(&peer_addr, 0, sizeof(peer_addr));
    peer_addr.sin6_family = AF_INET6;
    memcpy(peer_addr.sin6_addr.s6_addr, peer_info->ip, 16);
    peer_addr.sin6_port = htons(peer_info->port);
    
    if (connect(tcp_sock, (struct sockaddr *)&peer_addr, sizeof(peer_addr)) < 0) {
        perror("connect TCP");
        close(tcp_sock);
        return -1;
    }
    
    // Send our info (code 5 message)
    uint16_t my_ip[8]; // TODO: Get our actual IP
    message my_info = rejoindre_enchere_mess4(sys->self_id, my_ip, 8080); // Example port
    char info_buffer[sizeof(message)];
    struct2buf(my_info, info_buffer);
    
    if (send(tcp_sock, info_buffer, sizeof(info_buffer), 0) < 0) {
        perror("send peer info");
        close(tcp_sock);
        return -1;
    }
    
    // Wait for response (ID confirmation)
    char resp_buffer[sizeof(message)];
    ssize_t len = recv(tcp_sock, resp_buffer, sizeof(resp_buffer), 0);
    if (len <= 0) {
        perror("recv ID confirmation");
        close(tcp_sock);
        return -1;
    }
    
    message response = buf2struct(resp_buffer);
    if (response.code == 50) { // ID accepted
        printf("Joined network with ID %d\n", sys->self_id);
    } else if (response.code == 51) { // ID changed
        sys->self_id = response.id;
        printf("Assigned new ID: %d\n", sys->self_id);
    } else {
        fprintf(stderr, "Unexpected response code: %d\n", response.code);
        close(tcp_sock);
        return -1;
    }
    
    // Receive full peer list and multicast info (code 7 message)
    len = recv(tcp_sock, resp_buffer, sizeof(resp_buffer), 0);
    if (len <= 0) {
        perror("recv peer list");
        close(tcp_sock);
        return -1;
    }
    
    message peer_list = buf2struct(resp_buffer);
    if (peer_list.code != 7) {
        fprintf(stderr, "Expected peer list (code 7), got %d\n", peer_list.code);
        close(tcp_sock);
        return -1;
    }
    
    // Process peer list and update our system state
    process_peer_list(sys, &peer_list);
    
    close(tcp_sock);
    return 0;
}
// Handle a new peer wanting to join the network
// int handle_peer_join(AuctionSystem *sys, int sockfd, const struct sockaddr_in6 *multicast_addr) {
//     message join_request = rejoindre_enchere_mess1();
//     char buffer[sizeof(message)];
    
//     // Try to join existing network (3 attempts)
//     for (int attempt = 0; attempt < MAX_JOIN_ATTEMPTS; attempt++) {
//         // Multicast join request
//         struct2buf(join_request, buffer);
//         if (sendto(sockfd, buffer, sizeof(buffer), 0, 
//                   (struct sockaddr *)multicast_addr, sizeof(*multicast_addr)) < 0) {
//             perror("sendto join request");
//             continue;
//         }
        

//            printf("Join request sent. Waiting for responses...\n");
//         // Wait for responses
//         fd_set read_fds; // declare un ensmeble de descripteurs de fichiers a "surveiller"
//         FD_ZERO(&read_fds); // on linitialise a vide
//         FD_SET(sockfd, &read_fds); // on ajoute notre socket a lensemble
        
//         struct timeval timeout = {JOIN_TIMEOUT, 0}; // configurer minuteur a 5 secs
//         // select surveille les descripteurs de 0 a n-1 (c.a.d : 0 a sockfd vu que cest le seul donc le plus grand)
//         // &reads_fds cest lensemble a surveiller
//         // apres select , seuls les descripteurs "prets" resetent dans l'emseble  (ex. read_fs ={4})
//         // arg[1] ecriture , arg[2]= lecture , arg[3]= erreurs
//         int ready = select(sockfd + 1, &read_fds, NULL, NULL, &timeout);
        
//         if (ready > 0) { // si des donnees sont arrivees 
//         printf("ready is >0\n");
//             // Received responses
//             struct sockaddr_in6 responder_addr;
//             socklen_t addr_len = sizeof(responder_addr);
//             char recv_buffer[sizeof(message)];
            
//             ssize_t len = recvfrom(sockfd, recv_buffer, sizeof(recv_buffer), 0,
//                                   (struct sockaddr *)&responder_addr, &addr_len);
//             if (len > 0) {
//                 message response = buf2struct(recv_buffer);
                
//                 // Validate response
//                 if (response.code == 4) { // Peer info response
//                     // Choose a peer to connect to (here we just pick the first responder)
//                     return establish_connection_with_peer(sys, sockfd, &response);
//                 }
//             }
//         }else{
//             printf("ready is <=0, %d \n", ready);
//         }
        
//         if (attempt < MAX_JOIN_ATTEMPTS - 1) {
//             sleep(1); // Wait before retrying
//         }
//     }
    
//     // If no responses, create new network
//     printf("No existing network found. Creating new network.\n");
//     sys->peer_count = 1; // Only ourselves
//     // Initialize multicast address, etc.
//     return 0;
// }
int handle_peer_join(AuctionSystem *sys, int sockfd, const struct sockaddr_in6 *multicast_addr) {
    message join_request = rejoindre_enchere_mess1();
    char buffer[sizeof(message)];
    
    // Set up proper multicast address
    struct sockaddr_in6 mcast_addr;
    memcpy(&mcast_addr, multicast_addr, sizeof(mcast_addr));
    mcast_addr.sin6_scope_id = if_nametoindex("lo"); // For local testing

    // Try to join existing network (3 attempts)
    for (int attempt = 0; attempt < MAX_JOIN_ATTEMPTS; attempt++) {
        struct2buf(join_request, buffer);
        
        if (sendto(sockfd, buffer, sizeof(buffer), 0, 
                  (struct sockaddr *)&mcast_addr, sizeof(mcast_addr)) < 0) {
            perror("sendto join request");
            continue;
        }

        printf("Join request sent. Waiting for responses...\n");
        
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(sockfd, &read_fds);
        
        struct timeval timeout = {JOIN_TIMEOUT, 0};
        int ready = select(sockfd + 1, &read_fds, NULL, NULL, &timeout);
        
        if (ready > 0) {
            struct sockaddr_in6 responder_addr;
            socklen_t addr_len = sizeof(responder_addr);
            char recv_buffer[sizeof(message)];
            
            ssize_t len = recvfrom(sockfd, recv_buffer, sizeof(recv_buffer), 0,
                                  (struct sockaddr *)&responder_addr, &addr_len);
            if (len > 0) {
                message response = buf2struct(recv_buffer);
                
                if (response.code == 4) { // Peer info response
                    return establish_connection_with_peer(sys, sockfd, &response);
                }
            }
        }
        
        if (attempt < MAX_JOIN_ATTEMPTS - 1) {
            sleep(1); // Wait before retrying
        }
    }
    
    printf("No existing network found. Creating new network.\n");
    sys->peer_count = 1;
    return 0;
}

int create_udp_socket() {
    int sock = socket(AF_INET6, SOCK_DGRAM, 0);
    if (sock < 0) {
        perror("socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Allow multiple binds to same port
    int reuse = 1;
    if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        perror("setsockopt SO_REUSEADDR failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    // Bind to any address
    struct sockaddr_in6 addr = {0};
    addr.sin6_family = AF_INET6;
    addr.sin6_addr = in6addr_any;
    addr.sin6_port = htons(LIAISON_PORT); // Use LIAISON_PORT instead of PORT

    if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        perror("bind failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    // Join multicast group
    struct ipv6_mreq mreq = {0};
    inet_pton(AF_INET6, LIAISON_IP, &mreq.ipv6mr_multiaddr);
    mreq.ipv6mr_interface = 0; // Default interface

    if (setsockopt(sock, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
        perror("setsockopt IPV6_ADD_MEMBERSHIP failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    // Enable multicast loopback
    int loop = 1;
    if (setsockopt(sock, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &loop, sizeof(loop)) < 0) {
        perror("setsockopt IPV6_MULTICAST_LOOP failed");
        close(sock);
        exit(EXIT_FAILURE);
    }

    return sock;
}
// int create_udp_socket() {
//     int sock = socket(AF_INET6, SOCK_DGRAM, 0);
//     if (sock < 0) {
//         perror("socket");
//         exit(EXIT_FAILURE);
//     }

//     // Autoriser les multicast
//     int yes = 1;
//     // permet de reutiliser uen adresse/ port apres la fermeture d'un socket psk o.s 
//     // so_reuseaddr pour eviter "adresse already in use"
//     // une interafec = propre adresse ip+ tous lesports possibles
//     setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

//    // Pour recevoir ses propres messages multicast
//     // int loop = 1;
//     // setsockopt(sock, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &loop, sizeof(loop));
    

//     struct sockaddr_in6 addr = {
//         .sin6_family = AF_INET6,
//         .sin6_port = htons(PORT),
//         .sin6_addr = in6addr_any // ecouter sur toutes les interfaces (wifi , ethernet ...)
//    .sin6_scope_id = ifindex  // Explicitly bind to loopback
//     };

// //bind(in6addr_any) means: "Listen for packets arriving on ANY interface"
// // BUT hen you SEND multicast, the system needs to know which physical interface (WiFi/Ethernet) to use to actually transmit the packets
//     if (bind(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
//         perror("bind");
//         close(sock);
//         exit(EXIT_FAILURE);
//     }

//      // ---- Debut : Ajout pour le multicast ----
//     struct ipv6_mreq mreq;

// // pas dinterface specifie , le systeme va choisir par lui meme 
//     // 1. Rejoindre le groupe multicast "liaison"
//     inet_pton(AF_INET6, LIAISON_IP, &mreq.ipv6mr_multiaddr); 
//     mreq.ipv6mr_interface = 0; // Interface par defaut
//     if (setsockopt(sock, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
//         perror("setsockopt(IPV6_ADD_MEMBERSHIP) pour liaison");
//         close(sock);
//         exit(EXIT_FAILURE);
//     }

//     // 2. Rejoindre le groupe multicast "encheres"
//     inet_pton(AF_INET6, ENCHERE_IP, &mreq.ipv6mr_multiaddr);
//     if (setsockopt(sock, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &mreq, sizeof(mreq)) < 0) {
//         perror("setsockopt(IPV6_ADD_MEMBERSHIP) pour encheres");
//         close(sock);
//         exit(EXIT_FAILURE);
//     }
//     // ---- Fin : Ajout pour le multicast ----

//         // Configure multicast output
//     setsockopt(sock, IPPROTO_IPV6, IPV6_MULTICAST_IF, &ifindex, sizeof(ifindex));
    
//     // Enable loopback
//     int loop = 1;
//     setsockopt(sock, IPPROTO_IPV6, IPV6_MULTICAST_LOOP, &loop, sizeof(loop));
    
//     return sock;
// }



void check_socket_config(int sock) {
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
    if (getsockopt(sock, IPPROTO_IPV6, IPV6_ADD_MEMBERSHIP, &mreq, &len) == 0) {
        char addrstr[INET6_ADDRSTRLEN];
        inet_ntop(AF_INET6, &mreq.ipv6mr_multiaddr, addrstr, sizeof(addrstr));
        printf("Joined multicast group: %s on interface %u\n", addrstr, mreq.ipv6mr_interface);
    }
}


int main() {
    AuctionSystem sys;
    init_auction_system(&sys, 1234 + rand() % 1000); // Random ID
    
    int sockfd = create_udp_socket();
    if (sockfd < 0) {
        fprintf(stderr, "Failed to create UDP socket\n");
        return 1;
    }

    // Set up multicast address properly
    struct sockaddr_in6 multicast_addr;
    memset(&multicast_addr, 0, sizeof(multicast_addr));
    multicast_addr.sin6_family = AF_INET6;
    inet_pton(AF_INET6, LIAISON_IP, &multicast_addr.sin6_addr);
    multicast_addr.sin6_port = htons(LIAISON_PORT);
    multicast_addr.sin6_scope_id = if_nametoindex("lo"); // For local testing

    //  Use the correct multicast address and port
    // uint16_t liaison_ip[8] = LIAISON_IP;
    // memcpy(multicast_addr.sin6_addr.s6_addr, liaison_ip, 16);
    inet_pton(AF_INET6, LIAISON_IP, &multicast_addr.sin6_addr); 
    multicast_addr.sin6_port = htons(LIAISON_PORT);
    
    // Try to join existing network
    int join_status = handle_peer_join(&sys, sockfd, &multicast_addr);
    
    if (join_status < 0) {
        fprintf(stderr, "Failed to join network\n");
        close(sockfd);
        return 1;
    }
    
    // If we're the first peer, we need to listen for new peers
    if (sys.peer_count == 1) {
        printf("Acting as bootstrap peer. Waiting for others to join...\n");
        
        // Main loop to handle incoming messages
        while (1) {
            char buffer[sizeof(message)];
            struct sockaddr_in6 sender_addr;
            socklen_t addr_len = sizeof(sender_addr);
            
            ssize_t len = recvfrom(sockfd, buffer, sizeof(buffer), 0,
                                  (struct sockaddr *)&sender_addr, &addr_len);
            
            if (len > 0) {
                message received_msg = buf2struct(buffer);
                
                // Handle join requests (CODE = 3)
                if (received_msg.code == 3) {
                    printf("Received join request from new peer\n");
                    
                    // Prepare our info (CODE = 4)
                    message response = rejoindre_enchere_mess3(
                        sys.self_id, 
                        sys.peers[0].ip, // Our IP
                        sys.peers[0].port // Our port
                    );
                    
                    char response_buffer[sizeof(message)];
                    struct2buf(response, response_buffer);
                    
                    // Send response directly to the new peer
                    if (sendto(sockfd, response_buffer, sizeof(response_buffer), 0,
                              (struct sockaddr *)&sender_addr, addr_len) < 0) {
                        perror("sendto response");
                    }
                }
            }
        }
    }
    
    close(sockfd);
    return 0;
}
// Main function for testing
// int main() {
//     AuctionSystem sys;
//     init_auction_system(&sys, 1234); // Example ID
    
//     // Create UDP socket for multicast with proper configuration
//     int sockfd = create_udp_socket();
//     if (sockfd < 0) {
//         fprintf(stderr, "Failed to create UDP socket\n");
//         return 1;
//     }
//     check_socket_config(sockfd);
//     // Set up multicast address properly
//     struct sockaddr_in6 multicast_addr;
//     memset(&multicast_addr, 0, sizeof(multicast_addr));
//     multicast_addr.sin6_family = AF_INET6;
    
//     // Use the correct multicast address and port
//     // uint16_t liaison_ip[8] = LIAISON_IP;
//     // memcpy(multicast_addr.sin6_addr.s6_addr, liaison_ip, 16);
//     inet_pton(AF_INET6, LIAISON_IP, &multicast_addr.sin6_addr); 
//     multicast_addr.sin6_port = htons(LIAISON_PORT);
    
//     // Try to join existing network
//     int join_status = handle_peer_join(&sys, sockfd, &multicast_addr);
    
//     if (join_status < 0) {
//         fprintf(stderr, "Failed to join network\n");
//         close(sockfd);
//         return 1;
//     }
    
//     // If we're the first peer, we need to listen for new peers
//     if (sys.peer_count == 1) {
//         printf("Acting as bootstrap peer. Waiting for others to join...\n");
        
//         // Main loop to handle incoming messages
//         while (1) {
//             char buffer[sizeof(message)];
//             struct sockaddr_in6 sender_addr;
//             socklen_t addr_len = sizeof(sender_addr);
            
//             ssize_t len = recvfrom(sockfd, buffer, sizeof(buffer), 0,
//                                   (struct sockaddr *)&sender_addr, &addr_len);
            
//             if (len > 0) {
//                 message received_msg = buf2struct(buffer);
                
//                 // Handle join requests (CODE = 3)
//                 if (received_msg.code == 3) {
//                     printf("Received join request from new peer\n");
                    
//                     // Prepare our info (CODE = 4)
//                     message response = rejoindre_enchere_mess3(
//                         sys.self_id, 
//                         sys.peers[0].ip, // Our IP
//                         sys.peers[0].port // Our port
//                     );
                    
//                     char response_buffer[sizeof(message)];
//                     struct2buf(response, response_buffer);
                    
//                     // Send response directly to the new peer
//                     if (sendto(sockfd, response_buffer, sizeof(response_buffer), 0,
//                               (struct sockaddr *)&sender_addr, addr_len) < 0) {
//                         perror("sendto response");
//                     }
//                 }
//             }
//         }
//     }
    
//     close(sockfd);
//     return 0;
// }