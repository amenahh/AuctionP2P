#include "../headers/network.h"
#include "../headers/peers.h"
#include "../headers/struct_mess.h"
#include "../headers/structs/config.h"
#include "../headers/messages.h"
#include "../headers/sales.h"
#include <../structs/sale.h>
#include "../headers/sale_process.h"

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
#include "../headers/utils.h"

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

int inputUser(int stdin_fd, sale **sales_list, int *cmpt_sale, int *vente, int udp_sock, PeerList *peers, time_t *last_enchere)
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
            *vente = 0;
            printf("Entrez un prix de base :\n");
            int prix;
            scanf("%u", &prix);
            demarrer_vente(sales_list, cmpt_sale, vente, udp_sock, peers, last_enchere, prix);
            printf("%s[Vente lancée]%s Vente initialisée avec succès !\n", COLOR_GREEN, COLOR_RESET);
        }
        else if (strcmp(buf, "encherir") == 0)
        {
            uint32_t info[2] = {0};
            prix_numvente(info);
            if (encherir(info, udp_sock, peers, sales_list) == NULL)
            {
                printf("%s[ERREUR]%s Impossible de placer l'enchère.\n", COLOR_RED, COLOR_RESET);
                return -1;
            }
            else
            {
                printf("%s[SUCCÈS]%s Enchère envoyée !\n", COLOR_GREEN, COLOR_RESET);
            }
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

int sale_start(int udpsock, PeerList *list, sale *vente, int prixb)
{
    Peer *super = peer_list_find(list, list->self_id);
    super->cpt += 1; // Incrémente le compteur à chaque vente
    uint32_t numv = ((uint32_t)super->id << 16) | (super->cpt & 0xFFFF);
    super->vente_supervisee = numv;
    uint32_t prix = prixb;
    char buffer[MTU];
    sale_init(vente, numv, prix, super->id);
    message *m = initier_vente(super->id, numv, prix);
    struct2buf(m, buffer);
    // ** DEBUG
    // printf("Message à envoyer : \n");
    // print_message(m);

    int s = send_message_to_liaison_addr(udpsock, m);

    free_message(m);
    return s;
}

message *encherir(uint32_t info[2], int udp_sock, PeerList *list, sale **sales_list)
{
    message *m = encherir_vente(list->self_id, info[1], info[0]);
    char buffer[MTU];
    struct2buf(m, buffer);
    // ** DEBUG
    // printf("Message à envoyer : \n");
    // print_message(m);
    int i = -1;
    if ((i = find_sale(info[1], sales_list)) >= 0 && (sale_is_active(sales_list[i]) == 1))
    {
        int s = send_message_to_liaison_addr(udp_sock, m);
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

void demarrer_vente(sale **sales_list, int *cmpt_sale, int *vente, int udp_sock, PeerList *peers, time_t *last_enchere, int prix)
{
    sale *sale = malloc(sizeof(sale));
    sale_start(udp_sock, peers, sale, prix);
    sales_list[*cmpt_sale] = sale;
    sales_list[*cmpt_sale + 1] = NULL;
    *cmpt_sale = *cmpt_sale + 1;
    *vente = 2;
    *last_enchere = time(NULL);
    // ** DEBUG
    // printf("DEBUG: Vente créée num_vente = %u\n", sale->num_vente);
}

int verifier_enchere(message *msg_copy, sale **sales_list, time_t *last_enchere, uint16_t me_id, int udp_sock, int *last_bidder)
{
    // ** DEBUG
    // for (int j = 0; sales_list[j] != NULL; j++)
    // {
    //     printf("sales_list[%d]->num_vente = %u\n", j, sales_list[j]->num_vente);
    // }
    // printf("msg_copy->numv = %u\n", msg_copy->numv);
    /* -------------------------------------------------------- */
    int i = find_sale(msg_copy->numv, sales_list);
    if (i == -1)
    {
        printf("Vente pas trouvé \n");
        return -1;
    }
    else if (sales_list[i]->superviseur_id == me_id && msg_copy->code == 9)
    {
        printf("%s[INFO]%s Prix courant : %d\n", COLOR_CYAN, COLOR_RESET, sales_list[i]->prix_courant);
        printf("%s[INFO]%s Prix proposé : %d\n", COLOR_CYAN, COLOR_RESET, msg_copy->prix);
        if (sale_is_active(sales_list[i]) == 1 && (sales_list[i]->prix_courant < msg_copy->prix))
        {
            // printf("je suis le superviseur et je renvoie le message avec code 10\n");
            printf("%s[SUCCÈS]%s Nouvelle enchère acceptée pour la vente %u : %u\n", COLOR_GREEN, COLOR_RESET, msg_copy->numv, msg_copy->prix);
            encherir_superviseur(msg_copy);
            //**  DEBUG
            // print_message(msg_copy);
            sale_update(sales_list[i], msg_copy->prix, msg_copy->id);
            printf("%s[Mise à jour]%s Vente #%u : prix courant = %u, encherisseur = %u\n",
                   COLOR_YELLOW, COLOR_RESET, sales_list[i]->num_vente, sales_list[i]->prix_courant, sales_list[i]->encherisseur_en_tete);
            int s = send_message_to_liaison_addr(udp_sock, msg_copy);
            if (s < 0)
            {
                perror("send udp");
                return -1;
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
    // JE SUIS CENSé ENGAGER LE PROCESSUS DE CONSENSUS
    return 0;
}

void terminer_enchere(message *msg_copy, sale **sales_list, int last_bidder, int *vente)
{
    printf("Aucune enchère reçue depuis 5 secondes. Décompte...\n");
    for (int i = 3; i > 0; i--)
    {
        printf("%d...\n", i);
        sleep(1);
    }
    if (msg_copy != NULL)
    { // Ajout de la vérification
        int i = find_sale(msg_copy->numv, sales_list);
        if (i == -1)
        {
            printf("%s[ERREUR]%s Vente non trouvée, impossible de clôturer.\n", COLOR_RED, COLOR_RESET);
        }
        else if (sale_is_active(sales_list[i]))
        {
            sale_close(sales_list[i]);
            printf("%s[CLÔTURE]%s Vente #%u clôturée.\n", COLOR_MAGENTA, COLOR_RESET, sales_list[i]->num_vente);
        }
        if (last_bidder != -1)
            printf("%sLe gagnant est le pair %d%s\n", COLOR_GREEN, last_bidder, COLOR_RESET);
        else
            printf("%sAucun gagnant, aucune enchère reçue.%s\n", COLOR_YELLOW, COLOR_RESET);
    }
    *vente = -1;
    // Ici, tu peux aussi envoyer un message réseau pour annoncer la clôture
}
