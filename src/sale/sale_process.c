#include "../headers/network.h"
#include "../headers/peers.h"
#include "../headers/struct_mess.h"
#include "../headers/structs/config.h"
#include "../headers/messages.h"
#include "../headers/sales.h"
#include <../headers/structs/sale.h>
#include "../headers/sale_process.h"
#include "../headers/utils.h"
#include "../headers/consensus.h"

#include <sys/select.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <errno.h>
#include <time.h>

// & faut que l'user rentre la chaîne "Init vente" (ou un truc comme ça)
// Choix num vente : random (mais attention ca garantie pas l'unicité ) max = 4 294 967 295.
// Concténation le numero random et cpt de peer
// Ajouter à la structure peer le cpt pour savoir combien de vente il a initier
// Ajouter à la strcuture un boolean pour savoir si le mec est superviseur ou pas
//
// Le superviseur supervise les validatiosn d'enchere et la fin de la vente
// multidiffusion sur enchere (message de code 7) => fonction
// & pareil faut attendre une entrée user avec numvente et prix
// chaque pair enchere en diffusant un message sur enchere => fonction
// Quand un pair diffuse une enchere (propose un prix sur une vente), le superviseur multidiffuse le même message avec un code différents
// et le superviseur engage un processus de consensus

int inputUser(int stdin_fd, sale *sales_list, int *cmpt_sale, int *vente, int udp_sock, PeerList *peers, time_t *last_enchere)
{
    char buf[256];
    ssize_t n = read(stdin_fd, buf, sizeof(buf) - 1);
    if (n > 0)
    {
        buf[n] = '\0'; // Assure une chaîne C
        // Enlève le \n final si présent
        char *newline = strchr(buf, '\n');
        if (newline)
            *newline = '\0';

        if (strcmp(buf, "init vente") == 0)
        {
            printf("%s[INFO]%s Initialisation d'une vente...\n", COLOR_CYAN, COLOR_RESET);
            printf("Entrez un prix de base :\n");
            int prix;
            scanf("%u", &prix);
            sale_start(udp_sock, peers, sales_list, cmpt_sale, prix, vente, last_enchere);
                printf("%s[Vente lancée]%s Vente #%u initialisée avec succès !\n", COLOR_GREEN, COLOR_RESET, sales_list[(*cmpt_sale) - 1].num_vente);
        }
        else if (strcmp(buf, "encherir") == 0)
        {
            uint32_t info[2] = {0};
            prix_numvente(info);
            if (encherir(info, udp_sock, peers, sales_list, *cmpt_sale) == NULL)
            {
                printf("%s[ERREUR]%s Impossible de placer l'enchère.\n", COLOR_RED, COLOR_RESET);
                return -1;
            }
            else
            {
                printf("%s[SUCCÈS]%s Enchère envoyée !\n", COLOR_GREEN, COLOR_RESET);
            }
        }
        else if (strcmp(buf, "pairs") == 0)
        {
            print_peer_list(peers);
            return 0;
        }
        else
        {
            printf("%s[ERREUR]%s Commande non reconnue. Essayez \"init vente\" ou \"encherir\".\n", COLOR_RED, COLOR_RESET);
        }
    }

    return 0;
}

void prix_numvente(uint32_t info[2])
{
    printf("%sEntrez un prix : %s", COLOR_GREEN, COLOR_RESET);
    scanf("%u", &info[0]);
    printf("%sEntrez le numero de vente : %s", COLOR_GREEN, COLOR_RESET);
    scanf("%u", &info[1]);
}

int sale_start(int udpsock, PeerList *list, sale *sale_list, int *cmpt_sale, int prixb, int *vente, time_t *last_enchere)
{
    Peer *super = peer_list_find(list, list->self_id);
    super->cpt += 1; // Incrémente le compteur à chaque vente
    uint32_t numv = ((uint32_t)super->id << 16) | (super->cpt & 0xFFFF);
    super->vente_supervisee = numv;
    uint32_t prix = prixb;
    sale_init(&sale_list[*cmpt_sale], numv, prix, super->id);
    *cmpt_sale = (*cmpt_sale) + 1;
    message *m = initier_vente(super->id, numv, prix);
    // ** DEBUG
    // printf("Message à envoyer : \n");
    // print_message(m);
    char buffer[1024];
    int len = struct2buf(m, buffer);
    if (len < 0)
    {
        return -1;
    }

    int s = send_message_to_liaison_addr(udpsock, buffer,len);

    *vente = 2;
    *last_enchere = time(NULL);
    free_message(m);
    return s;
}

message *encherir(uint32_t info[2], int udp_sock, PeerList *list, sale *sales_list, int cmpt_sale)
{
    message *m = encherir_vente(list->self_id, info[1], info[0]);
    char buffer[1024];
    int len = struct2buf(m, buffer);
    if (len < 0)
    {
        return NULL;
    }
    // ** DEBUG
    // printf("Message à envoyer : \n");
    // print_message(m);
    int i = -1;
    if ((i = find_sale(info[1], sales_list, cmpt_sale)) >= 0 && (sale_is_active(sales_list[i]) == 1))
    {
        int s = send_message_to_liaison_addr(udp_sock, buffer,len);
        if (s < 0)
        {
            perror("send udp");
            return NULL;
        }
    }
    else
    {
        printf("Vente annulée, finie ou inexistante\n");
        return NULL;
    }
    return m;
}

int verifier_enchere(message *msg_copy, sale *sales_list, time_t *last_enchere, uint16_t me_id, int udp_sock, int *last_bidder, int cmpt_sale,int nombre_peer)
{
    // ** DEBUG
    // for (int j = 0; sales_list[j] != NULL; j++)
    // {
    //     printf("sales_list[%d]->num_vente = %u\n", j, sales_list[j]->num_vente);
    // }
    // printf("msg_copy->numv = %u\n", msg_copy->numv);
    /* -------------------------------------------------------- */
    int i = find_sale(msg_copy->numv, sales_list, cmpt_sale);
    if (i == -1)
    {
        printf("Vente pas trouvé \n");
        return -1;
    }
    else if (sales_list[i].superviseur_id == me_id && msg_copy->code == 9)
    {
        if (sale_is_active(sales_list[i]) == 1 && (sales_list[i].prix_courant < msg_copy->prix))
        {
            printf("%s[SUCCÈS]%s Nouvelle enchère acceptée pour la vente %u.\n", COLOR_GREEN, COLOR_RESET, msg_copy->numv);
            printf("%s[INFO]%s Prix : %u. Pair : %u.\n", COLOR_CYAN, COLOR_RESET, msg_copy->prix, msg_copy->id);
            encherir_superviseur(msg_copy);
            //**  DEBUG
            // print_message(msg_copy);
            sale_update(&sales_list[i], msg_copy->prix, msg_copy->id);
            printf("%s[Mise à jour]%s Vente #%u : prix courant = %u, encherisseur = %u\n",
                   COLOR_YELLOW, COLOR_RESET, sales_list[i].num_vente, sales_list[i].prix_courant, sales_list[i].encherisseur_en_tete);
            
            // char buffer[1024];
            // int len = struct2buf(msg_copy, buffer);
            // if (len < 0)
            // {
            //     return -1;
            // }
            // int s = send_message_to_liaison_addr(udp_sock, buffer,len);
            // if (s < 0)
            // {
            //     perror("send udp");
            //     return -1;
            // }
            
            // JE SUIS CENSé ENGAGER LE PROCESSUS DE CONSENSUS
            int c= consensus(udp_sock,msg_copy,nombre_peer);
            if (c < 0){
                printf("le consensus s'est mal passé rip\n");
            }
            else{
                printf("mais c carré tt ça le consensus passe gg\n");
            }

            *last_enchere = time(NULL);
            *last_bidder = msg_copy->id;
        }
        else
        {
            // TODO : faut envoyer le message code 15
            printf("%s[REFUS]%s Enchère non acceptée : prix trop bas.\n", COLOR_RED, COLOR_RESET);
            return 0;
        }
    }
    return 0;
}

int alerte_fin_enchere(message *msg_copy, sale *sales_list, int udp_sock, time_t *last_enchere, int cmpt_sale)
{
    int i = 0;
    if (msg_copy != NULL)
    {
        i = find_sale(msg_copy->numv, sales_list, cmpt_sale);
        if (i < 0)
        {
            printf("%s[ERREUR]%s Vente non trouvée.\n", COLOR_RED, COLOR_RESET);
            return -1;
        }
    }
    message *m = finalisation_mess1(sales_list[i].superviseur_id, sales_list[i].num_vente, sales_list[i].prix_courant);
    char buffer[1024];
    int len = struct2buf(m, buffer);
    if (len < 0)
    {
        return -1;
    }
    int s = send_message_to_liaison_addr(udp_sock, buffer,len);
    if (s < 0)
    {
        return -1;
    }
    *last_enchere = time(NULL);

    printf("%s[ALERTE]%s 30 seconde sont passées sans nouvelles enchères sur la vente #%u.\n", COLOR_MAGENTA, COLOR_RESET, sales_list[i].num_vente);

    return 0;
}

void finalisation_enchere(message *msg_copy, sale *sales_list, int udp_sock, int last_bidder, int cmpt_sale,int nombre_peer)
{
    int i = 0;

    if (msg_copy != NULL)
        i = find_sale(msg_copy->numv, sales_list, cmpt_sale);

    printf("I : %d\n", i);
    if (i < 0 || !sale_is_active(sales_list[i]))
    {
        printf("%s[ERREUR]%s Vente non trouvée ou déjà clôturer, impossible de clôturer.\n", COLOR_RED, COLOR_RESET);
        return;
    }
    uint16_t id;
    if (last_bidder != -1)
        id = sales_list[i].encherisseur_en_tete;
    else
        id = sales_list[i].superviseur_id;
    message *m = finalisation_mess2(id, sales_list[i].num_vente, sales_list[i].prix_courant);
    printf("%s[ALERTE]%s Aucune enchère reçue depuis 60 secondes. Décompte...\n", COLOR_MAGENTA, COLOR_RESET);
    for (int i = 3; i > 0; i--)
    {
        printf("%d...\n", i);
        sleep(1);
    }
    // char buffer[1024];
    // int len = struct2buf(m, buffer);
    // if (len < 0)
    // {
    //     return;
    // }
    // int s = send_message_to_liaison_addr(udp_sock,buffer,len);
    // if (s < 0)
    //     return;

        // PROCESSUS DE CONSENSUS
    printf("Je vais appeler le consensus\n");
    int c= consensus(udp_sock,m,nombre_peer);
    if (c < 0){
        printf("le consensus s'est mal passé rip\n");
    }
    else{
        printf("mais c carré tt ça le consensus passe gg\n");
    }

    sale_close(&sales_list[i]);
    printf("%s[INFO]%s Fin de la vente #%u, dernier prix : %u par %u.\n", COLOR_CYAN, COLOR_RESET, sales_list[i].num_vente, sales_list[i].prix_courant, id);
    printf("%s[CLÔTURE]%s Vente #%u clôturée.\n", COLOR_MAGENTA, COLOR_RESET, sales_list[i].num_vente);
}
