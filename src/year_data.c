/*
 * year_data.c — Mode YEAR_DATA.
 *
 * Les statistiques sont stockées dans un tableau statique de NB_ANNEES cases
 * (une case par année, indice = année - PREMIERE_ANNEE).
 *
 * Un accident occupe plusieurs lignes (une par personne impliquée). Pour ne
 * compter chaque accident qu'une fois, on utilise pour chaque année un tableau
 * vu[] de 0 et de 1 : vu[id] passe à 1 la première fois qu'on rencontre
 * l'accident numéro id. Comme il faut connaître la taille d'un tableau avant
 * de l'allouer, on lit le fichier deux fois :
 *   1er passage : on cherche le plus grand numéro d'accident (max_id) ;
 *   2e passage  : on remplit les statistiques.
 */
#include "year_data.h"
#include "csv.h"
#include "ui.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 1er passage : renvoie le plus grand id_accident du fichier. */
static uint32_t chercherMaxId(const char *chemin)
{
    LecteurCsv lecteur;
    Enregistrement enr;
    uint32_t max_id = 0;

    ouvrirCsv(&lecteur, chemin);
    while (lireEnregistrement(&lecteur, &enr)) {
        if (enr.id_accident > max_id) {
            max_id = enr.id_accident;
        }
    }
    fermerCsv(&lecteur);
    return max_id;
}

/* Remplit stats[] à partir du fichier. Renvoie le nombre de lignes ignorées
 * (années hors de [PREMIERE_ANNEE ; DERNIERE_ANNEE]). */
static unsigned long charger(const char *chemin, StatsAnnee stats[NB_ANNEES])
{
    LecteurCsv lecteur;
    Enregistrement enr;
    char *vu[NB_ANNEES];          // vu[année][id] = 1 si l'accident a déjà été compté
    unsigned long ignorees = 0;
    uint32_t max_id = chercherMaxId(chemin);

    memset(stats, 0, NB_ANNEES * sizeof(StatsAnnee));
    for (int i = 0; i < NB_ANNEES; i++) {
        vu[i] = allouer(max_id + 1, sizeof(char));   // toutes les cases à 0
    }

    /* 2e passage */
    ouvrirCsv(&lecteur, chemin);
    while (lireEnregistrement(&lecteur, &enr)) {
        if (enr.annee < PREMIERE_ANNEE || enr.annee > DERNIERE_ANNEE) {
            ignorees++;
            continue;
        }
        int indice = enr.annee - PREMIERE_ANNEE;
        StatsAnnee *annee = &stats[indice];
        int grav = (enr.gravite >= 1 && enr.gravite <= 4) ? enr.gravite : 0;

        annee->nb_victimes++;
        annee->gravite[grav]++;
        if (vu[indice][enr.id_accident] == 0) {   // accident pas encore compté
            annee->nb_accidents++;
            vu[indice][enr.id_accident] = 1;
        }
    }
    fermerCsv(&lecteur);

    for (int i = 0; i < NB_ANNEES; i++) {
        free(vu[i]);
    }
    return ignorees;
}

/* Ordre d'affichage des gravités (de la plus grave à la moins grave). */
static const int ORDRE_GRAVITES[NB_GRAVITES] = { 2, 3, 4, 1, 0 };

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

/* Détail d'une année. */
static void afficherAnnee(const StatsAnnee stats[NB_ANNEES], int annee)
{
    const StatsAnnee *s = &stats[annee - PREMIERE_ANNEE];
    char chaine[TAILLE_NOMBRE];
    char titre[64];

    snprintf(titre, sizeof titre, "Statistiques de l'année %d", annee);
    afficherTitre(titre);

    if (s->nb_victimes == 0) {
        printf("  Aucune donnée pour l'année %d dans ce fichier.\n", annee);
        return;
    }

    printf("  Nombre d'accidents      : %s%s%s\n", COULEUR(GRAS), formaterNombre(s->nb_accidents, chaine), COULEUR(NORMAL));
    printf("  Personnes impliquées    : %s", formaterNombre(s->nb_victimes, chaine));
    printf("  (%.2f par accident)\n\n", (double)s->nb_victimes / s->nb_accidents);

    printf("  %sGravité              Nombre       %%%s\n", COULEUR(GRAS), COULEUR(NORMAL));
    afficherSeparateur(62);
    for (int i = 0; i < NB_GRAVITES; i++) {
        int code = ORDRE_GRAVITES[i];
        if (code == 0 && s->gravite[0] == 0) {
            continue;                    /* pas de « non renseigné » à afficher */
        }
        double pourcent = pourcentage(s->gravite[code], s->nb_victimes);
        printf("  ");
        alignerGauche(libelleGravite(code), 17);
        alignerDroite(formaterNombre(s->gravite[code], chaine), 10);
        printf("  %6.2f %%  %s", pourcent, COULEUR(couleurGravite(code)));
        repeter("█", (int)(pourcent / 2.5 + 0.5));      /* 40 caractères = 100 % */
        printf("%s\n", COULEUR(NORMAL));
    }
    unsigned long blesses = (unsigned long)s->gravite[3] + s->gravite[4];
    printf("\n  Total des blessés : %s", formaterNombre(blesses, chaine));
    printf("   |   Taux de mortalité : %.2f %% des personnes impliquées\n",
           pourcentage(s->gravite[2], s->nb_victimes));
}

/* Point d'entrée du mode YEAR_DATA. */
void modeAnnees(const char *chemin)
{
    StatsAnnee stats[NB_ANNEES];          /* tableau statique : 1 case = 1 année */
    char chaine[TAILLE_NOMBRE];

    unsigned long ignorees = charger(chemin, stats);

    unsigned long total = 0;
    for (int i = 0; i < NB_ANNEES; i++) {
        total += stats[i].nb_victimes;
    }
    if (total == 0) {
        erreurFatale("aucune ligne du fichier '%s' ne concerne les années %d à %d",
                    chemin, PREMIERE_ANNEE, DERNIERE_ANNEE);
    }

    afficherTitre("CRASH TECH — Statistiques par année");
    printf("  %s lignes chargées depuis '%s'.\n", formaterNombre(total, chaine), chemin);
    if (ignorees > 0) {
        printf("  %sAttention : %s ligne(s) ignorée(s) (année hors de %d-%d).%s\n",
               COULEUR(JAUNE), formaterNombre(ignorees, chaine), PREMIERE_ANNEE, DERNIERE_ANNEE, COULEUR(NORMAL));
    }

    long choix;
    for (;;) {
        printf("\n  %s1%s. Consulter une année\n", COULEUR(CYAN), COULEUR(NORMAL));
        printf("  %s0%s. Quitter\n", COULEUR(CYAN), COULEUR(NORMAL));
        if (!lireEntier("  Votre choix : ", 0, 1, &choix) || choix == 0) {
            break;
        }
        long annee;
        if (!lireEntier("  Année (2005-2024) : ", PREMIERE_ANNEE, DERNIERE_ANNEE, &annee)) {
            break;
        }
        afficherAnnee(stats, (int)annee);
    }
    printf("  Au revoir !\n");
}
