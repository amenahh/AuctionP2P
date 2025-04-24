#ifndef STRUCT_MESS_H
#define STRUCT_MESS_H

#define MESS_SIZE 1024 // TODO : à redéfinir
#define SIG_SIZE 113   // TODO : à redéfinir
#define CLE_SIZE 1024  // TODO : à rédéfinir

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

    uint16_t ip[8];     // l'adresse IP (sur 16 octets) (psq on est en IPv6?)
    uint16_t port;      // numéro de port
    char cle[CLE_SIZE]; // clé
} message;

/* Fonction de transformation structure -> buffer.*/
int struct2buf(message m, char *buf);
/* Fonction de debuggage, affichage du message à partir de la structure.*/
void print_message(message m);
/* Initialisation de la structure message avec que des 0.*/
void initialize_message(message *m);
/* Fonction de transformation buffer -> structure. */
message buf2struct(char *buffer);
/* Fonction de constitution du message de l'étape 1 du processus de consensus. */
message processus_consensus_mess1(uint16_t id, char *mess, char *sig);
/* Fonction de constitution du message de l'étape 4 du processus de consensus. */
message processus_consensus_mess4(uint16_t nb, char *mess, char *sig);
/* Fonction de constitution du message de l'étape 1 pour rejoindre une enchère. */
message rejoindre_enchere_mess1();
/* Fonction de constitution du message de l'étape 3 pour rejoindre une enchère. */
message rejoindre_enchere_mess3(uint16_t id, uint16_t ip[8], uint16_t port);
/* Fonction de constitution du message de l'étape 4 pour rejoindre une enchère. */
message rejoindre_enchere_mess4(uint16_t id, uint16_t ip[8], uint16_t port);

message rejoindre_enchere_mess3_bis(uint16_t id, struct in6_addr ip, uint16_t port);
message rejoindre_enchere_mess4_bis(uint16_t id, struct in6_addr ip, uint16_t port);
// Message creation functions
message create_join_request();
message create_peer_info_response(uint16_t id, const uint8_t ip[16], uint16_t port);
message create_peer_connection_request(uint16_t id, const uint8_t ip[16], uint16_t port, const char *public_key);
message create_id_confirmation(uint16_t id);
message create_peer_list(const PeerList *peers, const uint8_t enchere_ip[16], uint16_t enchere_port);

#endif