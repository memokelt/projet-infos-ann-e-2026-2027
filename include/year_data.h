/*
 * year_data.h — Mode YEAR_DATA : statistiques par année (tableau statique).
 */
#ifndef YEAR_DATA_H
#define YEAR_DATA_H

#include <stdint.h>

#define FIRST_YEAR 2005
#define LAST_YEAR  2024
#define NB_YEARS   (LAST_YEAR - FIRST_YEAR + 1)   /* 20 cases */
#define NB_SEVERITIES 5                           /* 0 = non renseigné, 1 à 4 */

/* Une case du tableau = une année. */
typedef struct {
    uint32_t nb_crashes;               /* nombre d'accidents distincts */
    uint32_t nb_victims;               /* nombre de personnes impliquées (lignes) */
    uint32_t severity[NB_SEVERITIES];  /* indexé par le code de gravité */
} YearStats;

void year_data_run(const char *path);

#endif
