#include "../headers/peers.h"
#include "../headers/structs/config.h"

#include "../headers/network.h"
#include "../headers/struct_mess.h"
<<<<<<< HEAD
<<<<<<< HEAD
// #include "../headers/sale_process.h"
// #include "../headers/udp_message_recv.h"
=======
#include "../headers/sale_process.h"
#include "../headers/udp_message_recv.h"
>>>>>>> deroulement-vente
=======
#include "../headers/sale_process.h"
#include "../headers/udp_message_recv.h"
>>>>>>> finalisation-vente
#include <sys/select.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <features.h>
#include <netinet/in.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <../headers/messages.h>

/******************************************************************************************************
***************************FCTS AUXILIARS POUR join_existing_network()
*****************************************************************************************************/

int send_join_request(int udp_sock, message *join_msg)
{
    // Convert message to buffer
    char buffer[1024];
    int len = struct2buf(join_msg, buffer);
    if (len < 0)
    {
        return -1;
    }
    if (send_message_to_liaison_addr(udp_sock, buffer,len) < 0)
    {
        perror("Failed to send join request");
        return -1;
    }
    return 0;
}

int add_responding_peer(PeerList *peers, message *response)
{
    Peer peer = {
        .id = response->id,
        .port = response->port};
    memcpy(peer.ip, response->ip, 16);
    return peer_list_add(peers, &peer);
}

/**
Creer une connexion TCP avec un pair et lui envoie le CODE 5 puis recoit un CODE 50 OU CODE 51
*/
int connect_and_handshake(PeerList *peers, message *response)
{

    int tcp_sock = connect_to_peer(response->ip, response->port);
    if (tcp_sock < 0)
    {
        fprintf(stderr, "Failed to connect to peer\n");
        return -1;
    }

    /*Cette fct creer un msg CODE 5 avec les infos du pair qui essaie de rejoindre le reseau*/
    message conn_req = create_peer_connection_request(
        peers->self_id,
        peers->peers[0].ip,
        peers->peers[0].port,
        peers->peers[0].public_key);

    if (send_message(tcp_sock, &conn_req) < 0)
    {
        perror("Failed to send connection request");
        close_socket(tcp_sock);
        return -1;
    }

    message *confirm_msg;
    if (receive_message_tcp(tcp_sock, &confirm_msg, JOIN_TIMEOUT) <= 0)
    {
        perror("Failed to receive ID confirmation");
        close_socket(tcp_sock);
        return -1;
    }

    if (confirm_msg->code == 51)
    { // ID_CHANGED_CODE
        peers->self_id = confirm_msg->id;
        printf("Assigned new ID: %d\n", peers->self_id);
    }
    else
    {
        printf("RECEIVED CODE: %d\n", confirm_msg->code);
    }

    return tcp_sock; // Return open socket if successful
}

/**
Gere la reception du CODE 7 (prend la liste des pairs envoye avec leurs infos et l'ajoute a sa liste perso) */
void handle_peer_list_sync(int tcp_sock, PeerList *peers)
{
    message *msg;
    if (receive_message_tcp(tcp_sock, &msg, JOIN_TIMEOUT) > 0 && msg->code == 7)
    {
<<<<<<< HEAD
        printf("RECEIVED CODE 7\n");
=======
        // ** DEBUG
        // printf("RECEIVED CODE 7\n");
>>>>>>> finalisation-vente
        peer_list_load(peers, msg);
        memcpy(peers->enchere_ip, msg->ip, 16);
        peers->enchere_port = msg->port;
        print_peer_list(peers);
    }
}

/***************************************************************************************************
**************************************************************************************************** */

/**
*Retourne 0 si on est le premier pair a rejoindre
On suppose que le pair P est celui qui essaie de rejoindre le reseau
*/
int join_existing_network(PeerList *peers, int udp_sock)
{
    message join_msg = create_join_request(); /*On creer un message (CODE = 3 )*/

    for (int attempt = 0; attempt < MAX_JOIN_ATTEMPTS; attempt++)
    {
        printf("Attempt %d to join network...\n", attempt + 1);
        /*P (on) envoie le message CODE 3 a l'adresse liaison pour avertir "je veux me connecter/ creer un reseau"*/
        if (send_join_request(udp_sock, &join_msg) < 0)
            continue;

        message *response;
        struct sockaddr_in6 sender_addr;
        socklen_t addr_len = sizeof(sender_addr);

        // TODO A MODIFIER LE EXTRACT ADRESS
        /*Si un reseau existe deja, on est cense recevoir un message UDP UNICAST CODE 4 (ici extraire l'adresse n'est pas important)*/
        int ret = receive_message_udp_and_extract_adr(udp_sock, &response, &sender_addr, &addr_len, 8);
        sleep(1);

        if (ret > 0 && response->code == 4)
        { // PEER_INFO_CODE
            printf("Received peer info from ID %d\n", response->id);

            /*Si un Pair Q nous repond  --> On extrait ses infos + ajouter a notre liste*/
            add_responding_peer(peers, response);
            /*On creer connexion TCP avec un pair Q existant du reseau + P--> Q CODE 5 + Q--> P CODE 50 ou CODE 51  */
            int tcp_sock = connect_and_handshake(peers, response);
            if (tcp_sock < 0)
                continue;

            sleep(1);
            /*P recoit le CODE 7 = voici la liste des autres pairs sur le reseau et leurs infos */
            handle_peer_list_sync(tcp_sock, peers);

            close_socket(tcp_sock);
            return 0;
        }
    }

    return -1; // Failed to join
}

message create_peer_list(PeerList *peers, uint8_t enchere_ip[16], uint16_t enchere_port)
{
    message msg = {0};
    msg.code = 7; // PEER_LIST_CODE as per specifications
    msg.id = peers->self_id;
    msg.nb = peers->count;

    // Set multicast address info
    memcpy(msg.ip, enchere_ip, 16);
    msg.port = enchere_port;

    // Calculate required space for peer info
    size_t peer_info_size = peers->count * (sizeof(uint16_t) * 2); // ID + port
    peer_info_size += peers->count * 16;                           // IPv6 address
    peer_info_size += peers->count * 114;                          // Public key

    // Ensure our message buffer can handle this
    if (peer_info_size > sizeof(msg.mess) - 1)
    {
        fprintf(stderr, "Too many peers to fit in message\n");
        msg.nb = 0; // Indicate error
        return msg;
    }

    // Concatenate all peer info into the message field
    char *ptr = msg.mess;
    for (size_t i = 0; i < peers->count; i++)
    {
        Peer *p = &peers->peers[i];

        // ID (2 bytes, network byte order)
        uint16_t net_id = htons(p->id);
        memcpy(ptr, &net_id, sizeof(net_id));
        ptr += sizeof(net_id);

        // IP (16 bytes)
        memcpy(ptr, p->ip, 16);
        ptr += 16;

        // Port (2 bytes, network byte order)
        uint16_t net_port = htons(p->port);
        memcpy(ptr, &net_port, sizeof(net_port));
        ptr += sizeof(net_port);

        // TODO A MODIFIER AJOUT DES CLES PUBLIQUES
        //  Public key (113 bytes + null terminator)
        //  strncpy(ptr, p->public_key, 113);
        //  ptr += strlen(p->public_key) + 1;
    }

    // Set the actual length of the message
    msg.lmess = ptr - msg.mess;

    return msg;
}

void handle_code6_message(message *msg, PeerList *peers)
{
    // Check if we already know this peer
    Peer *existing = peer_list_find(peers, msg->id);
    if (existing)
    {
        // Update existing peer info
        memcpy(existing->ip, msg->ip, 16);
        existing->port = msg->port;
        strncpy(existing->public_key, msg->cle, sizeof(existing->public_key));
        existing->last_seen = time(NULL);
    }
    else
    {
        // Add new peer to our list
        Peer new_peer = {
            .id = msg->id,
            .port = msg->port};
        memcpy(new_peer.ip, msg->ip, 16);
        strncpy(new_peer.public_key, msg->cle, sizeof(new_peer.public_key));
        new_peer.last_seen = time(NULL);
        peer_list_add(peers, &new_peer);
    }

    printf("Updated peer list with new peer ID %d\n", msg->id);
    print_peer_list(peers);
}

void handle_incoming_tcp(int tcp_sock, PeerList *peers)
{
    int client_sock = accept_tcp_connection(tcp_sock);
    if (client_sock < 0)
    {
        perror("Failed to accept TCP connection");
        return;
    }

    message *request;
    if (receive_message_tcp(client_sock, &request, -1) <= 0)
    {
        close_socket(client_sock);
        return;
    }

    switch (request->code)
    {
    case 5:
    { // PEER_CONNECTION_REQUEST
        // Check if ID is available
        message response;
        if (peer_list_find(peers, request->id))
        {
            // ID taken, assign new one
            uint16_t new_id = 1;
            while (peer_list_find(peers, new_id))
                new_id++;

            response = create_id_confirmation(new_id);
            /*On envoie le code 51 avec toutes les ifnos */
            printf("SENDING CODE 51 with new ID\n");

            send_message(client_sock, &response);

            // Update request with new ID
            request->id = new_id;
        }
        else
        {
            response.code = 50; // ID_ACCEPTED_CODE
            // ** DEBUG
            // printf("SENDING CODE 50\n");
            send_message(client_sock, &response);
        }

        /* CODE 6 : On envoie a tous les pairs TCP les identifiants du nouvel arrive ( ID | IP | PORT | CLE)*/

        message peer_info_msg = create_peer_info_broadcast(
            request->id,
            request->ip,
            request->port,
            request->cle);

        // Send to all peers except ourselves and the new peer
        for (size_t i = 0; i < peers->count; i++)
        {
            if (peers->peers[i].id != peers->self_id && peers->peers[i].id != request->id)
            {
                int peer_sock = connect_to_peer(peers->peers[i].ip, peers->peers[i].port);
                if (peer_sock >= 0)
                {
                    send_message(peer_sock, &peer_info_msg);
                    close_socket(peer_sock);
                }
            }
        }

        /*CODE 7 on envoie la liste des pairs deja sur le reseau au nouvel arrive*/
        // Add new peer to our list
        Peer new_peer = {
            .id = request->id,
            .port = request->port};
        memcpy(new_peer.ip, request->ip, 16);
        strncpy(new_peer.public_key, request->cle, sizeof(new_peer.public_key));
        peer_list_add(peers, &new_peer);

        printf("the size is currently : %ld\n", peers->count);
        // Send peer list back
        response = create_peer_list(peers, peers->enchere_ip, peers->enchere_port);
        send_message(client_sock, &response);
        print_peer_list(peers);
        // ** DEBUG
        // printf("SENT CODE 7 to the new pair that joined us\n");
        break;
    }
    case 6:
    {
        handle_code6_message(request, peers);
        printf("***THE PEER LIST MESDAMES ET MESSIEURS***\n");
        print_peer_list(peers);
        break;
    }
    default:
        fprintf(stderr, "Unknown message code: %d\n", request->code);
    }

    close_socket(client_sock);
}

void initialize_1st_peer_info(PeerList *peers)
{
    memset(&peers->peers[0], 0, sizeof(peers->peers[0]));
    peers->self_id = rand() % 65535 + 1;
    peers->peers[0].id = peers->self_id;
    peers->peers[0].port = LIAISON_PORT;
    peers->count = 1;
}

/*La seule adresse ip  qui nous interesse ets celle de l'interface eth0 */
int set_own_ipv6_address(PeerList *peers)
{
    struct ifaddrs *ifaddr, *ifa;
    if (getifaddrs(&ifaddr) == -1)
    {
        perror("getifaddrs failed");
        return -1;
    }

    int ip_found = 0;
    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next)
    {
        if (ifa->ifa_addr == NULL || ifa->ifa_addr->sa_family != AF_INET6)
            continue;

        if (strcmp(ifa->ifa_name, "eth0") == 0)
        {
            struct sockaddr_in6 *addr = (struct sockaddr_in6 *)ifa->ifa_addr;
            memcpy(peers->peers[0].ip, &addr->sin6_addr, 16);
            ip_found = 1;
            break;
        }
    }
    freeifaddrs(ifaddr);
    if (!ip_found)
    {
        fprintf(stderr, "Could not find IPv6 address for eth0\n");
        return -1;
    }
    return 0;
}

/*Intialiser les scokets udp1 pour multicast et tcp pour ecoute */
int initialize_sockets(int *udp_sock, int *tcp_sock)
{
    *udp_sock = create_udp_socket(LIAISON_IP, LIAISON_PORT, "eth0");
    *tcp_sock = create_tcp_listener(LIAISON_PORT);
    return (*udp_sock >= 0 && *tcp_sock >= 0) ? 0 : -1;
}

void initialize_multicast_info(PeerList *peers)
{
    struct in6_addr enchere_addr;
    if (inet_pton(AF_INET6, ENCHERE_IP, &enchere_addr) != 1)
    {
        fprintf(stderr, "Failed to parse ENCHERE_IP\n");
        exit(EXIT_FAILURE);
    }
    memcpy(peers->enchere_ip, &enchere_addr, 16);
    peers->enchere_port = ENCHERE_PORT;
}