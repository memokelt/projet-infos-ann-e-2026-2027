/*
 * age_data.h — Mode AGE_DATA : pyramide des âges (liste chaînée).
 */
#ifndef AGE_DATA_H
#define AGE_DATA_H

#include <stdint.h>

#define AGE_MAX    120  /* au-delà, l'âge est considéré comme erroné */
#define NB_TYPES   4    /* 0 = non renseigné, 1 conducteur, 2 passager, 3 piéton */
#define NB_GENDERS 3    /* 0 = non renseigné, 1 masculin, 2 féminin */

/* Un chaînon = un âge. Les chaînons sont rangés par âge croissant. */
typedef struct Chainon {
    uint8_t         age;
    uint32_t        count[NB_TYPES][NB_GENDERS];  /* nb de victimes par type et genre */
    struct Chainon *suivant;                      /* chaînon suivant (âge plus grand) */
} Chainon;

void age_data_run(const char *path);

#endif
