/*
 * csv.c — Lecture ligne par ligne et vérification du fichier CSV.
 *
 * Chaque ligne est découpée avec sscanf, qui renvoie le nombre de valeurs
 * qu'il a réussi à lire : s'il n'y en a pas exactement 9, la ligne est invalide.
 */
#include "csv.h"
#include "ui.h"

#include <stdlib.h>
#include <string.h>

/* Lit une ligne dans reader->buffer et enlève le \n (et le \r de Windows).
 * Renvoie 0 à la fin du fichier, 1 sinon. */
static int lireLigne(LecteurCsv *lecteur)
{
    if (fgets(lecteur->tampon, TAILLE_LIGNE_MAX, lecteur->fichier) == NULL) {
        return 0;                                   // fin du fichier
    }
    lecteur->num_ligne++;

    int longueur = strlen(lecteur->tampon);
    if (longueur > 0 && lecteur->tampon[longueur - 1] != '\n' && !feof(lecteur->fichier)) {
        erreurFatale("fichier '%s', ligne %lu : ligne trop longue",
                    lecteur->chemin, lecteur->num_ligne);
    }
    while (longueur > 0 && (lecteur->tampon[longueur - 1] == '\n' || lecteur->tampon[longueur - 1] == '\r')) {
        longueur--;
        lecteur->tampon[longueur] = '\0';
    }
    return 1;
}

/* Ouvre le fichier et saute la ligne d'en-tête si elle existe. */
void ouvrirCsv(LecteurCsv *lecteur, const char *chemin)
{
    lecteur->chemin = chemin;
    lecteur->num_ligne = 0;
    lecteur->nb_lignes_lues = 0;
    lecteur->en_attente = 0;

    lecteur->fichier = fopen(chemin, "r");
    if (lecteur->fichier == NULL) {
        erreurFatale("impossible d'ouvrir le fichier '%s'", chemin);
    }

    if (!lireLigne(lecteur)) {
        erreurFatale("le fichier '%s' est vide", chemin);
    }
    /* Si la 1re ligne commence par un chiffre, c'est déjà une donnée :
     * on la garde pour le prochain appel à lireEnregistrement. Sinon c'est l'en-tête. */
    if (lecteur->tampon[0] >= '0' && lecteur->tampon[0] <= '9') {
        lecteur->en_attente = 1;
    }
}

/* Lit la prochaine ligne de données dans *record.
 * Renvoie 1 si une ligne a été lue, 0 à la fin du fichier. */
int lireEnregistrement(LecteurCsv *lecteur, Enregistrement *enreg)
{
    int annee, id, vehicule, place, type, gravite, genre, naissance, trajet;
    char reste;

    /* On récupère une ligne non vide */
    do {
        if (lecteur->en_attente) {
            lecteur->en_attente = 0;                    // ligne déjà lue par ouvrirCsv
        } else if (!lireLigne(lecteur)) {
            return 0;                               // fin du fichier
        }
    } while (lecteur->tampon[0] == '\0');            // on saute les lignes vides

    /* sscanf renvoie le nombre de valeurs lues :
     * moins de 9 = colonne manquante ou non numérique, 10 = caractères en trop */
    int n = sscanf(lecteur->tampon, "%d;%d;%d;%d;%d;%d;%d;%d;%d%c",
                   &annee, &id, &vehicule, &place, &type,
                   &gravite, &genre, &naissance, &trajet, &reste);
    if (n != 9) {
        erreurFatale("fichier '%s', ligne %lu : ligne invalide "
                    "(9 nombres séparés par ';' attendus)", lecteur->chemin, lecteur->num_ligne);
    }

    /* Vérification des valeurs */
    if (annee < 1900 || annee > 2100) {
        erreurFatale("fichier '%s', ligne %lu : année invalide (%d)",
                    lecteur->chemin, lecteur->num_ligne, annee);
    }
    if (id < 0 || id > 99999999) {
        erreurFatale("fichier '%s', ligne %lu : numéro d'accident invalide (%d)",
                    lecteur->chemin, lecteur->num_ligne, id);
    }
    if (vehicule < 0 || vehicule > 65535 || naissance < 0 || naissance > 2100) {
        erreurFatale("fichier '%s', ligne %lu : véhicule ou année de naissance invalide",
                    lecteur->chemin, lecteur->num_ligne);
    }
    if (place < -1 || place > 127 || type < -1 || type > 127 || gravite < -1 || gravite > 127
        || genre < -1 || genre > 127 || trajet < -1 || trajet > 127) {
        erreurFatale("fichier '%s', ligne %lu : code hors limites",
                    lecteur->chemin, lecteur->num_ligne);
    }

    /* On range les valeurs dans la structure */
    enreg->annee = annee;
    enreg->id_accident = id;
    enreg->id_vehicule = vehicule;
    enreg->place = place;
    enreg->type_usager = type;
    enreg->gravite = gravite;
    enreg->genre = genre;
    enreg->annee_naissance = naissance;
    enreg->trajet = trajet;

    lecteur->nb_lignes_lues++;
    return 1;
}

/* Ferme le fichier ; arrête le programme s'il ne contenait aucune donnée. */
void fermerCsv(LecteurCsv *lecteur)
{
    fclose(lecteur->fichier);
    lecteur->fichier = NULL;
    if (lecteur->nb_lignes_lues == 0) {
        erreurFatale("le fichier '%s' ne contient aucune ligne de données", lecteur->chemin);
    }
}
