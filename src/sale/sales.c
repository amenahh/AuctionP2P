#include "../headers/sales.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

void sale_init(sale *v, uint32_t num_sale, uint32_t prix_depart, uint16_t superviseur_id)
{
    v->num_vente = num_sale;
    v->prix_depart = prix_depart;
    v->prix_courant = prix_depart;
    v->superviseur_id = superviseur_id;
    v->encherisseur_en_tete = 0;
    v->active = 1;
}

void sale_update(sale *v, uint32_t nouveau_prix, uint16_t nouvel_encherisseur)
{
    v->prix_courant = nouveau_prix;
    v->encherisseur_en_tete = nouvel_encherisseur;
}

void sale_close(sale *v)
{
    v->active = 0;
}

int sale_is_active(sale v)
{
    return v.active;
}

int find_sale(uint32_t num_vente, sale *sales_list, int cmpt_sale)
{
    // printf("cmpt_sale = %d\n",cmpt_sale);
    // printf("num_vente = %d\n",num_vente);
    for (int i = 0; i < cmpt_sale; i++)
    {
        if (sales_list[i].num_vente == num_vente)
            return i;
    }
    return -1;
}

void sale_print(sale *v)
{
    printf("sale #%u | Prix départ: %u | Prix courant: %u | Superviseur: %u | Enchérisseur en tête: %u | Active: %d\n",
           v->num_vente, v->prix_depart, v->prix_courant, v->superviseur_id, v->encherisseur_en_tete, v->active);
}

// bool is_superviseur(int id, sale *sales_list, int cmpt_sale) {
//     for (int i = 0; i < cmpt_sale ; i++){
//         if (id == sales_list[i].superviseur_id){
//             return true;
//         }
//     }
//     return false;
// }


sale *is_superv(int id, sale *sales_list, int cmpt_sale) {
    for (int i = 0; i < cmpt_sale ; i++){
        if (id == sales_list[i].superviseur_id){
            return &sales_list[i];
        }
    }
    return NULL;
}