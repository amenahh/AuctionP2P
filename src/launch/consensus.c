#include <openssl/evp.h>
#include <message.h>
#include <messages.h>
#define MAX 1024
#include <peer.h>
#include <network.h>
#include <stdbool.h>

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


//* étape 1 et 2consensus
// m_pair_q = message à valider
int etapes(Peer p,int udp_sock,message m_pair_Q,int total_Peer){
    int cmp_rep = 0;
    message msg;
    struct sockaddr_in6 adr_peer_p;
    socklen_t size_adr_peer_p;

    while (cmp_rep < total_Peer){
        memset(&msg,0,sizeof(msg));
        int r = reveice_message_udp_and_extract_adr(udp_sock,&msg,&size_adr_peer_p,5);
        if (r == 0){
            // TODO faire la section G
        }
        else if (r == -1){
            // TODO JSP encore
        }
        else{
            //TODO verifier le message
            // bool res = verifier_msg(&m_pair_Q,msg);
            int bool = recu->code == 1 && strcmp(original->mess,recu->mess);
            if (res == true){
                if ()
                // cmp_rep++;
            }else if(){

            }
        }
    }
}