#include <openssl/evp.h>
#include "message.h"
#include <messages.h>
#define MAX 1024
#include <peer.h>
#include <network.h>
#include <stdbool.h>
#include <string.h>

// je peux recevoir plusieurs fois un mess de validation d'un même pair ??

bool pas_encore_rep(int *tab, int id, ssize_t size)
{
    for (ssize_t i = 0; i < size; i++)
    {
        if (tab[i] == id)
        {
            printf("dans pas encore rep c'est false\n");
            return false;
        }
    }
    printf("dans pas encore rep c'est true\n");
    return true;
}

// m_pair_q = message à valider
//? besoin de Peer P
int consensus(int udp_sock, message *m_pair_Q, int total_Peer)
{
    if (total_Peer == 1){
        return 0;
    }
    printf("Je suis dans le consensus et y'a %d pairs \n", total_Peer);
    printf("j'attends la rép de %d pairs\n",total_Peer-1);
    // printf("m->code = %d\n",m_pair_Q->code);
    // Convert message to buffer
    char buffer[1024];
    int len = struct2buf(m_pair_Q, buffer);
    if (len < 0)
    {
        return -1;
    }
    ssize_t s = send_message_to_liaison_addr(udp_sock, buffer, len);
    // if (s < 0){
    //     printf("ça c mal send\n");
    // }
    // else{
        // printf("ça s'est bien send\n");
    // }
    int cmp_rep = 0;
    message *recu;
    // struct sockaddr_in6 adr_peer_p;
    // socklen_t size_adr_peer_p;

    // printf("j'ai envoyé mon message\n");
    int *ids = malloc((total_Peer - 1) * sizeof(int));
    // printf("cmp_rep = %d\n",cmp_rep);
    // printf("total_peer = %d\n",total_Peer);
    while (cmp_rep < total_Peer-1)
    {
        printf("dans le while\n");
        memset(&recu, 0, sizeof(recu));
        // int r = reveice_message_udp_and_extract_adr(udp_sock,&receive_message_tcp,&size_adr_peer_p,5);
        int r = receive_message_udp_and_extract_adr(udp_sock, &recu, NULL, NULL, 5);
        if (r == 0)
        {
            // TODO faire la section G
        }
        else if (r == -1)
        {
            // printf("j'ai rien recu\n");
            // TODO JSP encore
            continue;
        }
        else
        {
            // verifier le message
            printf("j'ai recu un message\n");
            // bool res = verifier_msg(&m_pair_Q,msg);
            bool res = recu->code == 1 && memcmp(m_pair_Q->mess, recu->mess, m_pair_Q->lmess) == 0 && pas_encore_rep(ids, recu->id, total_Peer - 1); //&& strcmp(m_pair_Q->sig,recu->sig)
            if (res == true)
            {
                // printf("cmp_rep++");
                printf("message reçu pour recu->id = %d\n", recu->id);
                ids[cmp_rep] = recu->id;
                cmp_rep++;
            }
            else
            {
                printf("c'est pas le bon message\n");
                printf("recu->code = %d et le code bon = %d\n", recu->code, 1);
                printf("m_pair_Q mess = %s et recu->mess = %s\n", m_pair_Q->mess, recu->mess);
                printf("m_pair_Q->l_mess = %d et recu->l_mess = %d\n", m_pair_Q->lmess, recu->lmess);
                continue;
                //TODO SECTION G
            }
            // TODO si on recoit un mess concurrent ?? SECTION F
        }
    }

    // on a reçu le message de tt le monde
    printf("cmp_rep :%d\n", cmp_rep);
    message **a_envoyer = processus_consensus_mess4(cmp_rep, m_pair_Q->mess, m_pair_Q->sig);
    char buf[MTU];
    int t = structs2buf(a_envoyer, total_Peer, buf);
    if (t < 0)
    {
        return -1;
    }
    s = send_message_to_liaison_addr(udp_sock, buf, t);
    if (s < 0)
    {
        return -1;
    }
    printf("Je suis à la fin du consensus tout s'est passé je crois\n");
    return 0;
}

// todo faire une fonction pr que tt les pairs verif si tt le monde à signer

// ?--- pr la partie 4
// //* engendrer une paire de clés (privée,publique) au format ED25519 pour un pair
// int create_key(EVP_PKEY *pkey){
//     EVP_PKEY_CTX *pctx = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
//     if (pctx == NULL) {
//         return -1;
//     }
//     if (EVP_PKEY_keygen_init(pctx) <=0){
//         return -1;
//     }
//     // EVP_PKEY *pkey = NULL;
//     if (EVP_PKEY_generate(pctx,&pkey) <= 0){
//         return -1;
//     }
// }
// //TODO ne pas oublié de libérer la mémoire avc
// /**
//  * EVP_PKEY(pkey);
//  * EVP_PKEY_CTX_free(pctx);
//  */
// //* pour valider un message un pair signe le message avec sa clé privée
// int valid_message(EVP_PKEY *pkey, message *msg){
//     EVP_MD_CTX *mdctx;
//     if ((mdctx = EVP_MD_CTX_create()) == NULL){
//         return -1;
//     }
//     if (EVP_DigestSignInit(mdctx,NULL,NULL,NULL,pkey) != 1){
//         return -1;
//     }
//     // ? on doit récup le contexte de la clé EVP ou pas si oui mettre 2ème paramètre EVP_PKEY_CTX **pctx
//     size_t slen;
//     unsigned char *sig;
//     char buf[MAX];
//     int r = struct2buf(msg,buf);
//     if (EVP_DigestSign(mdctx,NULL,&slen,buf,strlen(buf)) != 1){ // ? pas sûre de faire struct 2 buf
//         return -1;
//     }
//     if (!(sig = malloc(sizeof(*sig)*slen))){
//         return -1;
//     }
//     if (EVP_DigestSign(mdctx,sig,&slen,buf,strlen(buf)) != 1){//TODO maybe a revoir le buf
//         return -1;
//     }
//     /*
//     TODO liberer les vairables alloués qd on utilise plus
//     EVP_MD_CTX_free(mdctx);
//     free(sig);
//     */
// }
// //* verifier un message signé par un autre pair
// int check_message(message *msg){
//     EVP_MD_CTX *mdctx;
//     if ((mdctx = EVP_PD_CTX_create()) == NULL){
//         return -1;
//     }
//     if (EVP_DigestVerifyInit(mdctx,NULL,NULL,pbkey) != 1){
//         return -1;
//     }
//     if (EVP_DigestVerify(mdctx,))
// }
// //* verifier qu'un message est signé par tous les autres pairs
// int sign_check(message *msg){
// }
// bool verifier_msg(message *original,message *recu){
//     return recu->code == 1 && strcmp(original->mess,recu->mess);
// }