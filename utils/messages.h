#ifndef MESSAGES_H
#define MESSAGES_H

#include "struct_mess.h"
#include <stdint.h>

// ^ Processus de consensus
/**
 * @brief Message envoyé par un pair au superviseur.
 *
 * @param id identifiant du pair
 * @param mess message du pair au superviseur
 * @param sig signature du pair
 *
 * @return la structure qui forme le message à envoyer
 */
message processus_consensus_mess1(uint16_t id, char *mess, char *sig);

/**
 * @brief remplir une strcuture avec la signature de chaque pairs (à concaténer dans les message de processus_consensus_mess4)
 */
message signature_individuelle(uint16_t id, char *sig);

/**
 * @brief Message envoyé par le superviseur aux pairs
 *
 * @param nb nombre de pairs ayant signé le message
 * @param mess le message
 * @param sig signature du superviseur
 *
 * @return tableau de structure (car on concatène plusieurs message (voir struct_mess pour des methodes de sérialisation et désérialisation de ces tableaux ))
 */
message *processus_consensus_mess4(uint16_t nb, char *mess, char *sig);

// ^ Rejoindre une enchère
/**
 * @brief Message envoyé par un pair pour rejoindre une enchère
 *
 * @return la structure qui forme le message
 */
message rejoindre_enchere_mess1();

/**
 * @brief Message envoyé par les pairs en réponse au pair qui veut rejoindre l'enchère
 *
 * @param id identifiant du pair (qui réponds)
 * @param ip adressePerso du pair
 * @param port le numéro de port de cette adresse
 *
 * @return la structure qui forme le message
 */
message rejoindre_enchere_mess3(uint16_t id, uint16_t ip[8], uint16_t port);

/**
 * @brief Message envoyé au superviseur pour rejoindre l'enchère
 *
 * @param id identifiant du pair qui veut rejoindre
 * @param ip son adresse IP adressePerso
 * @param port le numero de port de l'adresse
 * @param  cle la cle de ce pair
 *
 * @return  la structure qui forme le message
 */
message rejoindre_enchere_mess4(uint16_t id, uint16_t ip[8], uint16_t port, char *cle);

/**
 * @brief Réponse du superviseur au message 4, si identifiant valide.
 *
 * @return la structure qui forme le message
 */
message identifiant_valide();

/**
 * @brief  Réponse du superviseur au message 4, si identifiant non valide.
 *
 * @param id identifiant choisi par le superviseur et attitré au pair qui viens de rejoindre
 *
 * @return la structure qui forme le message
 */
message identifiant_non_valide(uint16_t id);

message *rejoindre_enchere_mess6(uint16_t id, uint16_t ip[8], uint16_t port, uint16_t nb);

message suffixe_info(uint16_t id, uint16_t ip[8], uint16_t port, char *cle);
#endif