/*
 * year_data.h — Mode YEAR_DATA : statistiques par année (tableau statique).
 */
#ifndef YEAR_DATA_H
#define YEAR_DATA_H

#include <stdint.h>

#define PREMIERE_ANNEE 2005
#define DERNIERE_ANNEE  2024
#define NB_ANNEES   (DERNIERE_ANNEE - PREMIERE_ANNEE + 1)   /* 20 cases */
#define NB_GRAVITES 5                           /* 0 = non renseigné, 1 à 4 */

/* Une case du tableau = une année. */
typedef struct {
    uint32_t nb_accidents;               /* nombre d'accidents distincts */
    uint32_t nb_victimes;               /* nombre de personnes impliquées (lignes) */
    uint32_t gravite[NB_GRAVITES];  /* indexé par le code de gravité */
} StatsAnnee;

void modeAnnees(const char *chemin);

#endif
