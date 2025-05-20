#include "../headers/sales.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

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

int sale_is_active(sale *v)
{
    return v->active;
}

int add_sale(sale *s, sale **ss)
{
    if (!s || !ss)
        return -1;
    if (find_sale(s->num_vente, ss) != -1)
        return -1; // déjà présent

    // Cherche la première case libre
    int i = 0;
    while (ss[i] != NULL)
        i++;
    ss[i] = malloc(sizeof(sale));
    if (!ss[i])
        return -1;
    memcpy(ss[i], s, sizeof(sale));
    ss[i + 1] = NULL; // Marque la fin
    return 0;
}

int find_sale(uint32_t numv, sale **ss)
{
    if (!ss)
        return -1;
    for (int i = 0; ss[i] != NULL; i++)
    {
        if (ss[i]->num_vente == numv)
            return i;
    }
    return -1;
}

void sale_print(sale *v)
{
    printf("sale #%u | Prix départ: %u | Prix courant: %u | Superviseur: %u | Enchérisseur en tête: %u | Active: %d\n",
           v->num_vente, v->prix_depart, v->prix_courant, v->superviseur_id, v->encherisseur_en_tete, v->active);
}
