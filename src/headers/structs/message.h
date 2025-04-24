#ifndef MESSAGE
#define MESSAGE
#include <stdint.h>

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


#endif