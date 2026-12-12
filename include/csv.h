/*
 * csv.h — Lecture et vérification du fichier de données.
 *
 * Chaque ligne du fichier décrit UNE victime :
 *   year;id_accident;id_vehicule;location;type_usager;severity;gender;annee_naissance;purpose
 * Le lecteur lit le fichier ligne par ligne (jamais en entier en mémoire)
 * et arrête le programme avec un message explicite à la moindre ligne invalide.
 */
#ifndef CSV_H
#define CSV_H

#include <stdint.h>
#include <stdio.h>

#define NB_COLONNES 9
#define TAILLE_LIGNE_MAX  256   /* une ligne valide fait ~35 caractères */

/* Une ligne du fichier, avec les types les plus petits possibles. */
typedef struct {
    uint32_t id_accident;
    uint16_t annee;
    uint16_t id_vehicule;
    uint16_t annee_naissance;    /* 0 = non renseignée */
    int8_t   place;
    int8_t   type_usager;
    int8_t   gravite;
    int8_t   genre;
    int8_t   trajet;
} Enregistrement;

typedef struct {
    FILE         *fichier;
    const char   *chemin;
    unsigned long num_ligne;     /* numéro de la dernière ligne lue (pour les erreurs) */
    unsigned long nb_lignes_lues;  /* nombre de lignes de données lues */
    int           en_attente;     /* 1 si buffer contient déjà une ligne de données */
    char          tampon[TAILLE_LIGNE_MAX];
} LecteurCsv;

void ouvrirCsv(LecteurCsv *lecteur, const char *chemin);
int  lireEnregistrement(LecteurCsv *lecteur, Enregistrement *enreg);
void fermerCsv(LecteurCsv *lecteur);

#endif
