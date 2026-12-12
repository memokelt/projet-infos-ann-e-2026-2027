/*
 * crash_data.c — Mode CRASH_DATA.
 *
 * Chargement : pour chaque ligne (= une victime)
 *   1. on trouve / crée le nœud de l'accident dans l'AVL (clé année + id) ;
 *   2. on trouve / crée le véhicule dans la liste du nœud ;
 *   3. on ajoute la victime à la liste du véhicule.
 * Optimisation : si la ligne concerne le même accident que la précédente
 * (cas fréquent, surtout dans un fichier trié), on réutilise le nœud
 * précédent sans redescendre dans l'arbre.
 */
#include "crash_data.h"
#include "avl.h"
#include "csv.h"
#include "ui.h"

#include <stdio.h>

static Arbre *charger(const char *chemin, unsigned long *nb_accidents, unsigned long *nb_lignes)
{
    LecteurCsv lecteur;
    Enregistrement enr;
    Arbre *racine = NULL;
    Arbre *dernier = NULL;

    *nb_accidents = 0;
    ouvrirCsv(&lecteur, chemin);
    while (lireEnregistrement(&lecteur, &enr)) {
        uint64_t cle = creerCle(enr.annee, enr.id_accident);
        Arbre *accident;

        if (dernier != NULL && dernier->cle == cle) {
            accident = dernier;
        } else {
                        int h = 0;
            racine = insertionAVL(racine, cle, &h, &accident);
            if (accident->vehicules == NULL) {
                (*nb_accidents)++;                 /* nœud qui vient d'être créé */
            }
            dernier = accident;
        }

        Vehicule *vehicule;
        accident->vehicules = ajouterVehicule(accident->vehicules, enr.id_vehicule, enr.trajet, &vehicule);

        Victime victime;
        int age = (int)enr.annee - (int)enr.annee_naissance;
        victime.age = (enr.annee_naissance == 0 || age < 0 || age >= AGE_INCONNU)
                     ? AGE_INCONNU : (uint8_t)age;
        victime.genre = enr.genre;
        victime.gravite = enr.gravite;
        victime.type_usager = enr.type_usager;
        victime.place = enr.place;
        vehicule->victimes = insertFin(vehicule->victimes, victime);
    }
    *nb_lignes = lecteur.nb_lignes_lues;
    fermerCsv(&lecteur);
    return racine;
}

static const char *couleurGravite(int code)
{
    switch (code) {
    case 2: return ROUGE;
    case 3: return JAUNE;
    case 4: return CYAN;
    case 1: return VERT;
    default: return PALE;
    }
}

/* Affiche le récapitulatif complet d'un accident. */
static void afficherAccident(const Arbre *accident)
{
    int annee = (int)(accident->cle / FACTEUR_CLE);
    unsigned long id = (unsigned long)(accident->cle % FACTEUR_CLE);
    int nb_vehicules = 0, nb_victimes = 0;
    int par_gravite[5] = { 0 };
    char titre[64];

    for (const Vehicule *v = accident->vehicules; v != NULL; v = v->suivant) {
        nb_vehicules++;
        for (const Victime *p = v->victimes; p != NULL; p = p->suivant) {
            nb_victimes++;
            par_gravite[(p->gravite >= 1 && p->gravite <= 4) ? p->gravite : 0]++;
        }
    }

    snprintf(titre, sizeof titre, "Accident n°%08lu de %d", id, annee);
    afficherTitre(titre);
    printf("  Clé : %d%08lu   |   %d véhicule(s)   |   %d personne(s) impliquée(s)\n",
           annee, id, nb_vehicules, nb_victimes);
    printf("  Bilan : %s%d tué(s)%s, %s%d blessé(s) grave(s)%s, %s%d blessé(s) léger(s)%s, "
           "%s%d indemne(s)%s\n",
           COULEUR(ROUGE), par_gravite[2], COULEUR(NORMAL), COULEUR(JAUNE), par_gravite[3], COULEUR(NORMAL),
           COULEUR(CYAN), par_gravite[4], COULEUR(NORMAL), COULEUR(VERT), par_gravite[1], COULEUR(NORMAL));

    for (const Vehicule *v = accident->vehicules; v != NULL; v = v->suivant) {
        printf("\n  %s┌─ Véhicule %u%s  —  trajet : %s\n",
               COULEUR(GRAS), v->id, COULEUR(NORMAL), libelleTrajet(v->trajet));
        printf("  │  %s", COULEUR(PALE));
        alignerGauche("N°", 4);
        alignerGauche("Type", 15);
        alignerGauche("Place", 17);
        alignerGauche("Âge", 9);
        alignerGauche("Genre", 15);
        printf("Gravité%s\n", COULEUR(NORMAL));

        int numero = 1;
        for (const Victime *p = v->victimes; p != NULL; p = p->suivant, numero++) {
            char texte[16];
            printf("  │  ");
            snprintf(texte, sizeof texte, "%d", numero);
            alignerGauche(texte, 4);
            alignerGauche(libelleTypeUsager(p->type_usager), 15);
            alignerGauche(libellePlace(p->place), 17);
            if (p->age == AGE_INCONNU) {
                snprintf(texte, sizeof texte, "?");
            } else {
                snprintf(texte, sizeof texte, "%u an%s", p->age, p->age > 1 ? "s" : "");
            }
            alignerGauche(texte, 9);
            alignerGauche(libelleGenre(p->genre), 15);
            printf("%s%s%s\n", COULEUR(couleurGravite(p->gravite)),
                   libelleGravite(p->gravite), COULEUR(NORMAL));
        }
        printf("  └─\n");
    }
}

/* Recherche puis affichage, avec message si l'accident n'existe pas. */
static void rechercherEtAfficher(const Arbre *racine, long annee, long id)
{
        const Arbre *accident = recherche((Arbre *)racine, creerCle((uint16_t)annee, (uint32_t)id));
    if (accident == NULL) {
        printf("\n  %sAucun accident ne correspond à l'année %ld et à l'identifiant %08ld.%s\n",
               COULEUR(JAUNE), annee, id, COULEUR(NORMAL));
    } else {
        afficherAccident(accident);
    }
}

void modeAccidents(const char *chemin)
{
    unsigned long nb_accidents, nb_lignes;
    char chaine[TAILLE_NOMBRE];
    Arbre *racine = charger(chemin, &nb_accidents, &nb_lignes);

    afficherTitre("CRASH TECH — Recherche d'un accident");
    printf("  %s accidents chargés", formaterNombre(nb_accidents, chaine));
    printf(" (%s personnes impliquées).\n", formaterNombre(nb_lignes, chaine));
    printf("  %sHauteur de l'AVL : %d%s\n", COULEUR(PALE), hauteur(racine), COULEUR(NORMAL));

    long choix;
    for (;;) {
        printf("\n  %s1%s. Rechercher un accident (année puis identifiant)\n", COULEUR(CYAN), COULEUR(NORMAL));
        printf("  %s0%s. Quitter\n", COULEUR(CYAN), COULEUR(NORMAL));
        if (!lireEntier("  Votre choix : ", 0, 1, &choix) || choix == 0) {
            break;
        }
        long annee, id;
        if (!lireEntier("  Année de l'accident : ", 1900, 2100, &annee)
            || !lireEntier("  Identifiant (collision_id, ex : 1 ou 00000001) : ",
                             0, (long)FACTEUR_CLE - 1, &id)) {
            break;
        }
        rechercherEtAfficher(racine, annee, id);
    }

    libererArbre(racine);
    printf("  Au revoir !\n");
}
