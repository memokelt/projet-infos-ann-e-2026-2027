/*
 * crash_list.c — Listes chaînées de véhicules et de victimes
 * (algorithmes du cours Informatique 3, chapitre I).
 */
#include "crash_list.h"
#include "ui.h"

#include <stdlib.h>

/* Crée un véhicule (sans victime, sans suivant). */
static Vehicule *creationVehicule(uint16_t id, int8_t trajet)
{
    Vehicule *v = allouer(1, sizeof(Vehicule));   // malloc + vérification NULL
    v->id = id;
    v->trajet = trajet;
    v->victimes = NULL;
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
Vehicule *ajouterVehicule(Vehicule *pliste, uint16_t id, int8_t trajet, Vehicule **trouve)
{
    Vehicule *nouveau;
    Vehicule *p1;

    /* Cas 1 : liste vide ou id plus petit que le premier -> insertion en tête */
    if (pliste == NULL || id < pliste->id) {
        nouveau = creationVehicule(id, trajet);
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
        if (p1->trajet <= 0 && trajet > 0) {
            p1->trajet = trajet;
        }
        *trouve = p1;
        return pliste;
    }

    /* Cas 4 : insertion après p1 */
    nouveau = creationVehicule(id, trajet);
    nouveau->suivant = p1->suivant;
    p1->suivant = nouveau;
    *trouve = nouveau;
    return pliste;
}

/* Ajoute une victime en fin de liste (on garde l'ordre du fichier).
 * Renvoie la tête de liste. */
Victime *insertFin(Victime *pliste, Victime donnees)
{
    Victime *nouveau = allouer(1, sizeof(Victime));
    Victime *p1;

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
void libererVehicules(Vehicule *pliste)
{
    Vehicule *v;
    Victime *p;
    Victime *p1;

    while (pliste != NULL) {
        v = pliste;
        pliste = pliste->suivant;

        p = v->victimes;            // on libère d'abord les victimes du véhicule
        while (p != NULL) {
            p1 = p;
            p = p->suivant;
            free(p1);
        }
        free(v);
    }
}
