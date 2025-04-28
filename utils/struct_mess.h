#ifndef STRUCT_MESS_H
#define STRUCT_MESS_H

// TODO : revoir toute les taille
#define MTU 1500 // MTU
#define MESS_SIZE 255
#define SIG_SIZE 255 // TODO : à redéfinir
#define CLE_SIZE 60  // TODO : à rédéfinir

typedef struct
{
    uint8_t code; // code du message
    uint16_t id;  // identifiant du pair

    uint8_t lmess;        // taille du message
    uint8_t lsig;         // taille de la signature
    char mess[MESS_SIZE]; // le message
    char sig[SIG_SIZE];   // la signature

    uint16_t nb;   // nombre de pair qui ont signé le message ou qui ont abandonné la vente (ça depends du message)
    uint32_t numv; // numéro de la vente
    uint32_t prix; // prix de la vente

    uint8_t ip[16];     // l'adresse IP (sur 16 octets) (psq on est en IPv6?)
    uint16_t port;      // numéro de port
    char cle[CLE_SIZE]; // clé
} message;

/**
 * @brief  un message en buffer (sérialisation)
 * @param m strcuture à sérialiser
 * @param buf buffer à remplir
 * @return taille de du buffer (données)
 */
int struct2buf(message *m, char *buf);

/**
 * @brief Fonction de débogage qui permet de faire du pretty printing pour les structures
 * @param m Pointeur ver la structure message à afficher
 */
void print_message(message *m);

/**
 * @brief Initialise une strcuture messages avec des valeurs par défaut
 * @param m Pointeur vers une structure message à initialiser
 */
void initialize_message(message *m);

/**
 * @brief Transfome un buffer en un message (désérialisation)
 * @param buffer Buffer contenant les données sérialisées
 * @param len Pointeur vers un entier pour stocker la taille de la structure construite
 * @return Le message construit avec les données désérialisés
 */
message *buf2struct(char *buffer, int *len);

/**
 * @brief Transforme un tableau de structures message en un buffer pour envoi UDP
 * @param msgs Tableau de structures message à sérialiser
 * @param count Nombre de messages dans le tableau
 * @param buffer Buffer de sortie qui contiendra les données sérialisées
 * @return La taille totale des données écrites dans le buffer
 */
int structs2buf(message **msgs, int count, char *buffer);

/**
 * Transforme un buffer en un tableau de structures message
 * @param buffer Buffer contenant les données sérialisées
 * @param count Pointeur vers un entier qui recevra le nombre de messages dans le buffer
 * @param lenbuffer taille du buffer
 * @return Tableau de structures message (alloué avec un malloc)
 */
message **buf2structs(char *buffer, int *count, int lenbuffer);

void free_messages(message **msgs, int count);
void free_message(message *m);

message create_peer_info_broadcast(uint16_t id, uint8_t ip[16], uint16_t port, char *public_key);
/************
FCTS A SUPP MAYBE
 */
message rejoindre_enchere_mess3_bis(uint16_t id, struct in6_addr ip, uint16_t port);
message rejoindre_enchere_mess4_bis(uint16_t id, struct in6_addr ip, uint16_t port);
// Message creation functions
message create_join_request();
message create_peer_info_response(uint16_t id, uint8_t ip[16], uint16_t port);
message create_peer_connection_request(uint16_t id, uint8_t ip[16], uint16_t port, char *public_key);
message create_id_confirmation(uint16_t id);
message create_peer_list(PeerList *peers, uint8_t enchere_ip[16], uint16_t enchere_port);
#endif
