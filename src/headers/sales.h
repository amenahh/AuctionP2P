#ifndef SALES_H
#define SALES_H

#include <stdint.h>
#include <../structs/sale.h>

// Initialise une sale
void sale_init(sale *v, uint32_t num_sale, uint32_t prix_depart, uint16_t superviseur_id);

// Met à jour le prix courant et l'enchérisseur en tête
void sale_update(sale *v, uint32_t nouveau_prix, uint16_t nouvel_encherisseur);

// Termine la sale
void sale_close(sale *v);
int find_sale(uint32_t numv, sale *ss, int cmpt_sale);

// Vérifie si la sale est active
int sale_is_active(sale v);

// Affiche les infos d'une sale (pour debug)
void sale_print(sale *v);

sale * is_superv(int id, sale *sales_list, int cmpt_sale);

#endif