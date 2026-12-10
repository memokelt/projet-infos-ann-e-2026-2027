/*
 * crash_list.c — Listes chaînées de véhicules et de victimes
 * (algorithmes du cours Informatique 3, chapitre I).
 */
#include "crash_list.h"
#include "ui.h"

#include <stdlib.h>

/* Crée un véhicule (sans victime, sans suivant). */
static Vehicle *creationVehicule(uint16_t id, int8_t purpose)
{
    Vehicle *v = xcalloc(1, sizeof(Vehicle));   // malloc + vérification NULL
    v->id = id;
    v->purpose = purpose;
    v->victims = NULL;
    v->suivant = NULL;
    return v;
}

/*
 * Cherche le véhicule id dans la liste et le crée s'il n'existe pas,
 * en gardant la liste triée par id croissant.
 * *trouve reçoit le véhicule. Renvoie la tête de liste.
 *
 * Le type de trajet est renseigné sur la ligne du conducteur et vaut
 * souvent 0 pour les passagers : on garde la première valeur > 0.
 */
Vehicle *ajouterVehicule(Vehicle *pliste, uint16_t id, int8_t purpose, Vehicle **trouve)
{
    Vehicle *nouveau;
    Vehicle *p1;

    /* Cas 1 : liste vide ou id plus petit que le premier -> insertion en tête */
    if (pliste == NULL || id < pliste->id) {
        nouveau = creationVehicule(id, purpose);
        nouveau->suivant = pliste;
        *trouve = nouveau;
        return nouveau;
    }

    /* Cas 2 : on avance tant que l'id suivant est plus petit */
    p1 = pliste;
    while (p1->suivant != NULL && p1->suivant->id < id) {
        p1 = p1->suivant;
    }

    /* Cas 3 : le véhicule existe déjà */
    if (p1->id != id && p1->suivant != NULL && p1->suivant->id == id) {
        p1 = p1->suivant;
    }
    if (p1->id == id) {
        if (p1->purpose <= 0 && purpose > 0) {
            p1->purpose = purpose;
        }
        *trouve = p1;
        return pliste;
    }

    /* Cas 4 : insertion après p1 */
    nouveau = creationVehicule(id, purpose);
    nouveau->suivant = p1->suivant;
    p1->suivant = nouveau;
    *trouve = nouveau;
    return pliste;
}

/* Ajoute une victime en fin de liste (on garde l'ordre du fichier).
 * Renvoie la tête de liste. */
Victim *insertFin(Victim *pliste, Victim donnees)
{
    Victim *nouveau = xcalloc(1, sizeof(Victim));
    Victim *p1;

    *nouveau = donnees;
    nouveau->suivant = NULL;

    if (pliste == NULL) {          // liste vide : le nouveau devient la tête
        return nouveau;
    }
    p1 = pliste;
    while (p1->suivant != NULL) {  // on va jusqu'au dernier chaînon
        p1 = p1->suivant;
    }
    p1->suivant = nouveau;
    return pliste;
}

/* Libère tous les véhicules de la liste et leurs victimes. */
void libererVehicules(Vehicle *pliste)
{
    Vehicle *v;
    Victim *p;
    Victim *p1;

    while (pliste != NULL) {
        v = pliste;
        pliste = pliste->suivant;

        p = v->victims;            // on libère d'abord les victimes du véhicule
        while (p != NULL) {
            p1 = p;
            p = p->suivant;
            free(p1);
        }
        free(v);
    }
}
