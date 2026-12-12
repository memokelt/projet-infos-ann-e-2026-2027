/*
 * crash_list.h — Listes chaînées contenues dans un nœud de l'AVL :
 *   accident -> liste de véhicules -> liste de victimes de chaque véhicule.
 */
#ifndef CRASH_LIST_H
#define CRASH_LIST_H

#include <stdint.h>

#define AGE_INCONNU 255   /* valeur de Victime.age quand l'âge est inconnu */

/* Une victime (16 octets avec le pointeur). */
typedef struct Victime {
    struct Victime *suivant;      /* victime suivante du même véhicule */
    uint8_t         age;          /* AGE_INCONNU si inconnu */
    int8_t          genre;
    int8_t          gravite;
    int8_t          type_usager;
    int8_t          place;
} Victime;

/* Un véhicule impliqué dans l'accident. */
typedef struct Vehicule {
    struct Vehicule *suivant;     /* véhicule suivant du même accident */
    Victime         *victimes;    /* liste des victimes liées au véhicule */
    uint16_t         id;          /* id_vehicule */
    int8_t           trajet;      /* type de trajet */
} Vehicule;

Vehicule *ajouterVehicule(Vehicule *pliste, uint16_t id, int8_t trajet, Vehicule **trouve);
Victime  *insertFin(Victime *pliste, Victime donnees);
void     libererVehicules(Vehicule *pliste);

#endif
