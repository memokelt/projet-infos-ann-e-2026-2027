/*
 * crash_list.h — Listes chaînées contenues dans un nœud de l'AVL :
 *   accident -> liste de véhicules -> liste de victimes de chaque véhicule.
 */
#ifndef CRASH_LIST_H
#define CRASH_LIST_H

#include <stdint.h>

#define AGE_UNKNOWN 255   /* valeur de Victim.age quand l'âge est inconnu */

/* Une victime (16 octets avec le pointeur). */
typedef struct Victim {
    struct Victim *suivant;    /* victime suivante du même véhicule */
    uint8_t        age;        /* AGE_UNKNOWN si inconnu */
    int8_t         gender;
    int8_t         severity;
    int8_t         user_type;
    int8_t         location;
} Victim;

/* Un véhicule impliqué dans l'accident. */
typedef struct Vehicle {
    struct Vehicle *suivant;   /* véhicule suivant du même accident */
    Victim         *victims;   /* liste des victimes liées au véhicule */
    uint16_t        id;        /* vehicle_id */
    int8_t          purpose;   /* type de trajet */
} Vehicle;

Vehicle *ajouterVehicule(Vehicle *pliste, uint16_t id, int8_t purpose, Vehicle **trouve);
Victim  *insertFin(Victim *pliste, Victim donnees);
void     libererVehicules(Vehicle *pliste);

#endif
